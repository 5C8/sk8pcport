// port/online/game/puppets.cpp - the replay frames of an online game (docs/online/README.md, "Netcode").
//
// Each console simulates only its own skater: a player's skater spawns from that player's own commands
// (PlayerUI::ResetPlayer), which no other console runs, so the simulation holds the local skater alone.
// SkaterPresentation::DoSubmit records the simulation's skaters into the frame the presentation restores; its hooks
// (online_hooks.h) hand the local skater's record to the client and add each remote player's skater after it, from
// that player's frames as the playout shows them. The presentation then draws, blends and records a remote skater as
// it does a replayed one, with the recipe the online flow registered for that player's peer id.
//
// A frame is the skater's SkaterPresentation::Data (sk1net's header words) and its pose as floats (SK1NET_BONE_LANES a
// bone: scale, rotation, translation): bone 0 the hips and bone 1 the board transform (Data::localHipsT and
// localSkateboardT, which the header's words 0 to 31 do not carry), then WriteSkater's compressed pose decoded: the
// 4-short rotations, the 3-short rotations (hands, face), the translations.

#include "online_hooks.h"
#include "facts.h"
#include "turns.h"
#include "watching.h"

#include "hub/hub_internal.h"
#include "sk1net.h"

#include "be/be.h"
#include "be/be_players.h"
#include "camera/cameraframe.h"
#include "challenge/online/challengeonlinemanager.h"
#include "command/commanddata.h"
#include "dataman/dataprovider.h"
#include "entity/actor.h"
#include "entity/SkaterManager.h"
#include "fe/cac/cacmanager.h"
#include "presentation/PresentationObjects.h"
#include "presentation/skater/skaterpresentation.h"
#include "sim/sim.h"
#include "sk8pc/log.h"

#include <math.h>
#include <string.h>

namespace Sk8Online {

namespace {

typedef Sk8::SkaterPresentation::Data SkaterData;
typedef Sk8::AudioPresentation::SkaterData AudioData;

static_assert(sizeof(SkaterData) == SK1NET_HEADER_WORDS * 4, "a frame's header is SkaterPresentation::Data");
static_assert(sizeof(AudioData) % 4 == 0, "an audio record travels as words");
static_assert(sizeof(Sk8::Physics::SkeletonCollisionInfoAudio) == 27 * 4, "the collision record: 16 forces and speeds, 8 surfaces, the contact flags, 2 impacts");

const int kAudioWords = sizeof(AudioData) / 4;

// WriteSkater's work buffers (95 bones each) and their units.
const int kMostBones = 95;
const int kHeadBones = 2;
const int kMostPoseBones = kHeadBones + 3 * kMostBones;
const float kRotationUnits = 32767.0f;
const float kTranslationRange = 0.5f;
// A bone without a rotation or translation of its own.
const float kNeutralBone[SK1NET_BONE_LANES] = { 1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f };
// Ticks between the log's lines on each remote skater's playout, and between the trace's lines
// (SK8_ONLINE_TRACE_FRAMES=1: the local skater's root at its tick, each remote skater's at the moment shown).
const unsigned int kLogTicks = 600;
const unsigned int kTraceTicks = 30;
// A camera as the frames carry it: position, rotation quaternion, vertical field of view.
const int kCameraValues = 8;
// A shown camera that moves farther than this (m) in a tick has cut, not moved (the playout's CAMERA_CUT).
const float kCameraCut = 4.0f;
// A frame's game words: the player's challenge state, then its trick HUD and visual director records (watching.cpp).
const unsigned int kFrameWords = SK1NET_MAX_FRAME_WORDS;
static_assert(kMostFactWords + kHudWords + kVisualWords <= kFrameWords, "a frame's game words fit");

// A remote player's skater this tick.
struct Remote
{
    bool shown;
    bool wasShown;
    bool submitted;
    __int64 peer;
    SkaterData header;
    bool teleported;
    double moment;
    float pose[kMostPoseBones * SK1NET_BONE_LANES];
    bool repeated;
    unsigned int audioFloatCount;
    unsigned int audioWordCount;
    float audioFloats[kAudioWords];
    unsigned int audioWords[kAudioWords];
    unsigned int factCount;
    unsigned int facts[kMostFactWords];
    bool hasCamera;
    float camera[kCameraValues];
};

struct State
{
    bool active;
    Sk1NetClient *client;
    int localIndex;
    unsigned int poseBones;
    int bonesQ4;
    int bonesQ3;
    int bonesT;
    Remote remotes[Sk8::PLAYER_GHOST];
    bool hasLocalData;
    bool hasLocalPose;
    SkaterData localData;
    float localPose[kMostPoseBones * SK1NET_BONE_LANES];
    bool hasLocalAudio;
    AudioData localAudio;
    bool hasLocalCamera;
    float localCamera[kCameraValues];
    bool spectating;
    int spectated;
    rw::math::vpu::Matrix44Affine spectateMatrix;
    float spectateFOV;
    unsigned int ticks;
};

State gState;

// How each word of an audio record travels: a float (with the pose samples), a position's x, y or z (a float relative
// to the frame's root), a word (every tick), or not at all (what the receiver sets itself, and the vectors' w).
enum AudioKind
{
    kAudioWord,
    kAudioFloat,
    kAudioPositionX,
    kAudioPositionY,
    kAudioPositionZ,
    kAudioSkip
};

struct AudioLayout
{
    unsigned char kinds[kAudioWords];
    unsigned int floats;
    unsigned int words;
};

int AudioWordOf(const AudioData &data, const void *field)
{
    return static_cast<int>(reinterpret_cast<const char *>(field) - reinterpret_cast<const char *>(&data)) / 4;
}

void MarkAudio(AudioLayout &layout, const AudioData &data, const void *field, int count, AudioKind kind)
{
    const int word = AudioWordOf(data, field);
    for (int i = 0; i < count; ++i)
        layout.kinds[word + i] = static_cast<unsigned char>(kind);
}

void MarkAudioVector(AudioLayout &layout, const AudioData &data, const rw::math::vpu::Vector3 &vector, bool position)
{
    const int word = AudioWordOf(data, &vector);
    for (int axis = 0; axis < 3; ++axis)
        layout.kinds[word + axis] = static_cast<unsigned char>(position ? kAudioPositionX + axis : kAudioFloat);
    layout.kinds[word + 3] = kAudioSkip;
}

// AudioPresentation::SkaterData's words by kind (AudioPresentation::DoSubmit fills it).
const AudioLayout &AudioRecordLayout()
{
    static AudioLayout layout;
    static bool made = false;
    if (!made)
    {
        AudioData data;
        memset(&data, 0, sizeof(data));
        memset(&layout, 0, sizeof(layout));
        MarkAudio(layout, data, &data.playerIndex, 1, kAudioSkip);
        MarkAudio(layout, data, &data.local, 1, kAudioSkip);   // local and ghosted
        MarkAudioVector(layout, data, data.skaterPos, true);
        MarkAudioVector(layout, data, data.skaterLook, false);
        MarkAudioVector(layout, data, data.skaterVel, false);
        MarkAudioVector(layout, data, data.boardPos, true);
        MarkAudioVector(layout, data, data.boardLook, false);
        MarkAudioVector(layout, data, data.boardVel, false);
        const float *floats[] = { &data.turn, &data.boardSpeed, &data.playerSpeed, &data.grindImpact, &data.wheelSlide, &data.timeInAir, &data.timeToLand,
                                  &data.jumpHeight, &data.jumpFraction, &data.deckTilt, &data.playerAngularVel, &data.leftFootYSpeed, &data.rightFootYSpeed,
                                  &data.leftFootAngularSpeed, &data.rightFootAngularSpeed, &data.deckSlideSpeed, &data.deckContactForce,
                                  &data.absorptionCompression };
        for (size_t i = 0; i < sizeof(floats) / sizeof(floats[0]); ++i)
            MarkAudio(layout, data, floats[i], 1, kAudioFloat);
        for (int wheel = 0; wheel < 4; ++wheel)
            MarkAudioVector(layout, data, data.wheelPos[wheel], true);
        MarkAudioVector(layout, data, data.deckLocalXYZAngularSpeed, false);
        MarkAudioVector(layout, data, data.boardUp, false);
        // SkeletonCollisionInfoAudio: the parts' contact forces and slide speeds, their surfaces, the groin and face
        // contacts, the vehicle and skater impacts.
        const void *collision = &data.skeletonCollisionInfo;
        const int collisionWord = AudioWordOf(data, collision);
        MarkAudio(layout, data, collision, 16, kAudioFloat);
        layout.kinds[collisionWord + 25] = kAudioFloat;
        layout.kinds[collisionWord + 26] = kAudioFloat;
        MarkAudio(layout, data, &data.character, 1, kAudioSkip);
        for (int word = 0; word < kAudioWords; ++word)
        {
            if (layout.kinds[word] == kAudioWord)
                ++layout.words;
            else if (layout.kinds[word] != kAudioSkip)
                ++layout.floats;
        }
        made = true;
        sk8pc::Logf("[online] audio records: %d words, %u floats and %u words travel\n", kAudioWords, layout.floats, layout.words);
    }
    return layout;
}

// The local skater's audio record as it travels, its positions relative to root.
void EncodeAudio(const AudioData &data, const float *root, float *floats, unsigned int *words)
{
    const AudioLayout &layout = AudioRecordLayout();
    const unsigned int *raw = reinterpret_cast<const unsigned int *>(&data);
    for (int word = 0; word < kAudioWords; ++word)
    {
        float value;
        memcpy(&value, &raw[word], sizeof(value));
        switch (layout.kinds[word])
        {
            case kAudioWord: *words++ = raw[word]; break;
            case kAudioFloat: *floats++ = value; break;
            case kAudioPositionX: *floats++ = value - root[0]; break;
            case kAudioPositionY: *floats++ = value - root[1]; break;
            case kAudioPositionZ: *floats++ = value - root[2]; break;
            default: break;
        }
    }
}

// A remote skater's audio record from the one it sent, its positions moved to root.
void DecodeAudio(const Remote &remote, const float *root, AudioData &data)
{
    const AudioLayout &layout = AudioRecordLayout();
    unsigned int *raw = reinterpret_cast<unsigned int *>(&data);
    const float *floats = remote.audioFloats;
    const unsigned int *words = remote.audioWords;
    memset(&data, 0, sizeof(data));
    for (int word = 0; word < kAudioWords; ++word)
    {
        float value = 0.0f;
        switch (layout.kinds[word])
        {
            case kAudioWord: raw[word] = *words++; continue;
            case kAudioFloat: value = *floats++; break;
            case kAudioPositionX: value = *floats++ + root[0]; break;
            case kAudioPositionY: value = *floats++ + root[1]; break;
            case kAudioPositionZ: value = *floats++ + root[2]; break;
            default: continue;
        }
        memcpy(&raw[word], &value, sizeof(value));
    }
}

// TEST ONLY: SK8_ONLINE_TEST_NO_PUPPETS=1 adds no remote skater to the presentation or the audio (frames still flow);
// =picture leaves out the presentation's, =audio the audio's.
int NoPuppetsMask()
{
    static int mask = -1;
    if (mask < 0)
    {
        char value[16] = { 0 };
        mask = 0;
        if (GetEnvironmentVariableA("SK8_ONLINE_TEST_NO_PUPPETS", value, sizeof(value)) != 0)
            mask = strcmp(value, "picture") == 0 ? 1 : strcmp(value, "audio") == 0 ? 2 : value[0] == '1' ? 3 : 0;
    }
    return mask;
}

bool NoPuppets()
{
    return (NoPuppetsMask() & 1) != 0;
}

bool NoRemoteAudio()
{
    return (NoPuppetsMask() & 2) != 0;
}

bool Tracing()
{
    static int tracing = -1;
    if (tracing < 0)
    {
        char value[8] = { 0 };
        tracing = GetEnvironmentVariableA("SK8_ONLINE_TRACE_FRAMES", value, sizeof(value)) != 0 && value[0] == '1' ? 1 : 0;
    }
    return tracing != 0;
}

void TraceRoot(const char *who, double tick, const SkaterData &data)
{
    const float *position = reinterpret_cast<const float *>(&data.root.pos);
    sk8pc::Logf("[online] trace %s tick %.1f at %.3f %.3f %.3f speed %.2f\n", who, tick, position[0], position[1], position[2], data.boardSpeed);
}

// The header words travel as the game lays Data out: the root at word 32, the board speed at word 42, the flags'
// teleport bit at word 43 bit 24 (sk1net::remote::FLAGS_WORD). Checked once; another layout sends and shows no frames.
bool LayoutMatches()
{
    static int matches = -1;
    if (matches < 0)
    {
        SkaterData data;
        memset(&data, 0, sizeof(data));
        data.wasteleported = 1;
        unsigned int words[SK1NET_HEADER_WORDS];
        memcpy(words, &data, sizeof(words));
        const char *base = reinterpret_cast<const char *>(&data);
        matches = (reinterpret_cast<const char *>(&data.root) - base == 32 * 4 && reinterpret_cast<const char *>(&data.boardSpeed) - base == 42 * 4
                   && words[43] == (1u << 24) && sk1net_header_words() == SK1NET_HEADER_WORDS) ? 1 : 0;
        if (!matches)
            sk8pc::Logf("[online] SkaterPresentation::Data is not laid out as the replay frames carry it: no frames\n");
    }
    return matches != 0;
}

// Why this console sends and shows no frames: 0 when it does.
int OfflineReason()
{
    Hub *hub = TheHub();
    if (!Enabled() || hub == NULL || hub->Client() == NULL)
        return 1;
    if (hub->Game() == NULL)
        return 2;
    if (!Sk8::TheSimulation::Get().IsNetworkGame())
        return 3;
    // The create-a-skater screen's presentation shows no skaters of the game (DoSubmit submits none).
    if (SingletonHolder<Sk8::FE::CaCManager, DynamicMemorySingletonTypeTraits<Sk8::FE::CaCManager> >::Get().IsActive())
        return 6;
    return 0;
}

Sk8::BE::PlayersBackEnd *Players()
{
    return static_cast<Sk8::BE::PlayersBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PLAYERS));
}

short Quantize(float value, float units)
{
    float scaled = value * units;
    if (scaled > 32767.0f)
        scaled = 32767.0f;
    else if (scaled < -32767.0f)
        scaled = -32767.0f;
    return static_cast<short>(scaled >= 0.0f ? scaled + 0.5f : scaled - 0.5f);
}

// A transform as a bone: its axes' lengths, its rotation and its translation.
void MatrixToBone(const rw::math::vpu::Matrix44Affine &matrix, float *bone)
{
    rw::math::vpu::Matrix44Affine unit = matrix;
    float *axes = reinterpret_cast<float *>(&unit);
    for (int axis = 0; axis < 3; ++axis)
    {
        float *row = axes + axis * 4;
        const float length = sqrtf(row[0] * row[0] + row[1] * row[1] + row[2] * row[2]);
        bone[axis] = length;
        if (length > 1e-6f)
        {
            row[0] /= length;
            row[1] /= length;
            row[2] /= length;
        }
    }
    bone[3] = 1.0f;
    const rw::math::vpu::Quaternion rotation = rw::math::vpu::QuaternionFromMatrix44Affine(unit, rw::math::vpu::VecFloat(0.0f));
    const float *lanes = reinterpret_cast<const float *>(&rotation);
    for (int lane = 0; lane < 4; ++lane)
        bone[4 + lane] = lanes[lane];
    const float *translation = axes + 12;
    bone[8] = translation[0];
    bone[9] = translation[1];
    bone[10] = translation[2];
    bone[11] = 0.0f;
}

rw::math::vpu::Matrix44Affine BoneToMatrix(const float *bone)
{
    rw::math::vpu::Matrix44Affine matrix = rw::math::vpu::Matrix44AffineFromQuaternionTranslation(
        rw::math::vpu::Quaternion(bone[4], bone[5], bone[6], bone[7]), rw::math::vpu::Vector3(bone[8], bone[9], bone[10]));
    float *axes = reinterpret_cast<float *>(&matrix);
    for (int axis = 0; axis < 3; ++axis)
    {
        axes[axis * 4 + 0] *= bone[axis];
        axes[axis * 4 + 1] *= bone[axis];
        axes[axis * 4 + 2] *= bone[axis];
    }
    return matrix;
}

void LogPlayout(int playerID, __int64 peer)
{
    unsigned int held = 0;
    unsigned int counted = 0;
    sk1net_remote_held(gState.client, static_cast<uint64_t>(peer), &held, &counted);
    unsigned int runs = 0;
    unsigned int samples = 0;
    sk1net_remote_received(gState.client, static_cast<uint64_t>(peer), &runs, &samples);
    uint32_t status[4] = { 0, 0, 0, 0 };
    if (!sk1net_remote_status(gState.client, static_cast<uint64_t>(peer), status))
        sk8pc::Logf("[online] skater %d (%lld): no frames\n", playerID, peer);
    else
        sk8pc::Logf("[online] skater %d (%lld): %u frames to tick %u, the last on tick %u of %u; %u of %u ticks held at the newest sample; "
                    "%u runs and %u samples came\n", playerID, peer, status[0], status[1], status[2], status[3], held, counted, runs, samples);
}

// A remote player's skater this tick, from its owner's frames.
void ShowRemote(int playerID, const Sk8::SkaterManager &skaters)
{
    Remote &remote = gState.remotes[playerID];
    remote.wasShown = remote.shown;
    remote.shown = false;
    remote.submitted = false;
    Sk8::BE::PlayersBackEnd *players = Players();
    remote.peer = players->GetPlayerType(playerID) != Sk8::BE::PT_None ? players->GetPlayerPeerID(playerID) : -1;
    if (remote.peer > 0 && playerID != gState.localIndex && skaters.FindByIndex(playerID) == NULL)
    {
        Sk1NetShown shown;
        if (sk1net_remote_frame(gState.client, static_cast<uint64_t>(remote.peer), &shown) && shown.pose_bones == gState.poseBones)
        {
            remote.shown = true;
            memcpy(remote.pose, shown.pose, shown.pose_bones * SK1NET_BONE_LANES * sizeof(float));
            memcpy(&remote.header, shown.header, sizeof(remote.header));
            remote.teleported = shown.teleported != 0;
            remote.moment = shown.moment;
            remote.repeated = shown.repeated != 0;
            // The frame's game words: the challenge state, then the records of what the player's console shows.
            const unsigned int factCount = FactWords(shown.facts, shown.fact_count);
            if (factCount != remote.factCount)
                sk8pc::Logf("[online] skater %d challenge state in: %u words\n", playerID, factCount);
            remote.factCount = factCount;
            memcpy(remote.facts, shown.facts, factCount * sizeof(unsigned int));
            TakeRemoteRecords(playerID, shown.facts + factCount, shown.fact_count - factCount, shown.moment > 0.0 ? static_cast<unsigned int>(shown.moment) : 0, true);
            remote.hasCamera = shown.has_camera != 0;
            memcpy(remote.camera, shown.camera, sizeof(remote.camera));
            const AudioLayout &audio = AudioRecordLayout();
            const bool hasAudio = shown.audio_float_count == audio.floats && shown.audio_word_count == audio.words;
            static bool loggedAudio = false;
            if (!hasAudio && !loggedAudio)
            {
                sk8pc::Logf("[online] skater %d sent an audio record of %u floats and %u words\n", playerID, shown.audio_float_count, shown.audio_word_count);
                loggedAudio = true;
            }
            remote.audioFloatCount = hasAudio ? shown.audio_float_count : 0;
            remote.audioWordCount = hasAudio ? shown.audio_word_count : 0;
            if (hasAudio)
            {
                memcpy(remote.audioFloats, shown.audio_floats, shown.audio_float_count * sizeof(float));
                memcpy(remote.audioWords, shown.audio_words, shown.audio_word_count * sizeof(unsigned int));
            }
            if (Tracing() && gState.ticks % kTraceTicks == 0)
                TraceRoot("remote", remote.moment, remote.header);
        }
        if (gState.ticks % kLogTicks == 0)
            LogPlayout(playerID, remote.peer);
    }
    if (!remote.shown)
        TakeRemoteRecords(playerID, NULL, 0, 0, false);
    if (remote.shown != remote.wasShown)
        sk8pc::Logf("[online] skater %d (%lld) %s\n", playerID, remote.peer, remote.shown ? "shows" : "no longer shows");
}

} // namespace

void BeginSkaterSubmit(const Sk8::SkaterManager &skaters, int bonesQ4, int bonesQ3, int bonesT)
{
    gState.active = false;
    static int lastReason = -1;
    int reason = OfflineReason();
    const int poseBones = kHeadBones + bonesQ4 + bonesQ3 + bonesT;
    if (reason == 0 && !LayoutMatches())
        reason = 4;
    if (reason == 0 && (bonesQ4 < 0 || bonesQ3 < 0 || bonesT < 0 || 8 * bonesQ4 + 6 * bonesQ3 > 8 * kMostBones || bonesT > kMostBones))
        reason = 5;
    // This console's own player: the online game's slot of its peer. (The skater manager's local index is the player
    // the camera follows: a challenge's Online.SwitchCamera moves it to the player watched.)
    const int ownPlayer = Sk8::Challenge::ChallengeOnlineManager::GetLocalPlayerIndex();
    if (reason != lastReason)
    {
        // 1 no client, 2 no game, 3 not a network game, 4 another Data layout, 5 a pose past WriteSkater's buffers,
        // 6 the create-a-skater screen.
        if (reason == 0)
            sk8pc::Logf("[online] replay frames on: player %d, %d pose bones\n", ownPlayer, poseBones);
        else
            sk8pc::Logf("[online] replay frames off (%d)\n", reason);
        lastReason = reason;
        ForgetRecords();
    }
    if (reason != 0)
    {
        for (int i = 0; i < Sk8::PLAYER_GHOST; ++i)
            gState.remotes[i].shown = false;
        return;
    }
    gState.active = true;
    gState.client = TheHub()->Client();
    gState.localIndex = ownPlayer;
    gState.bonesQ4 = bonesQ4;
    gState.bonesQ3 = bonesQ3;
    gState.bonesT = bonesT;
    gState.poseBones = static_cast<unsigned int>(poseBones);
    gState.hasLocalData = false;
    gState.hasLocalPose = false;
    ++gState.ticks;
    sk1net_tick(gState.client);
    for (int i = 0; i < Sk8::PLAYER_GHOST; ++i)
    {
        ShowRemote(i, skaters);
        if (gState.remotes[i].shown && gState.remotes[i].factCount != 0)
            ApplyFacts(i, gState.remotes[i].facts, gState.remotes[i].factCount);
    }
}

unsigned int RemoteSkaterCount(unsigned int skaterCount)
{
    if (!gState.active || NoPuppets())
    {
        for (int i = 0; i < Sk8::PLAYER_GHOST; ++i)
            gState.remotes[i].submitted = false;
        return 0;
    }
    unsigned int added = 0;
    for (int i = 0; i < Sk8::PLAYER_GHOST; ++i)
    {
        Remote &remote = gState.remotes[i];
        remote.submitted = remote.shown && skaterCount + added < Sk8::PLAYER_COUNT;
        if (remote.submitted)
            ++added;
    }
    return added;
}

void SubmitSkaterData(const void *skaterData)
{
    const SkaterData &data = *static_cast<const SkaterData *>(skaterData);
    if (gState.active && data.playerIndex == gState.localIndex)
    {
        gState.localData = data;
        gState.hasLocalData = true;
    }
}

void SubmitRemoteData(DataSystem::DataProvider *provider, unsigned int skaterCount, unsigned int &submittedCount, int &poseOffset)
{
    if (!gState.active)
        return;
    const int poseSize = 6 * (gState.bonesT + gState.bonesQ3) + 8 * gState.bonesQ4;
    for (int i = 0; i < Sk8::PLAYER_GHOST; ++i)
    {
        const Remote &remote = gState.remotes[i];
        if (!remote.submitted)
            continue;
        SkaterData data = remote.header;
        data.localHipsT = BoneToMatrix(remote.pose);
        data.localSkateboardT = BoneToMatrix(remote.pose + SK1NET_BONE_LANES);
        data.peerId = remote.peer;
        data.playerIndex = i;
        data.ghosted = 0;
        data.local = 0;
        data.collideable = 1;
        data.wasteleported = remote.header.wasteleported || remote.teleported;
        // An opacity for its owner's main camera only (the camera close to the skater) is not this console's.
        if (data.opacityMainCameraOnly)
        {
            data.opacityMainCameraOnly = 0;
            data.opacity = 255;
        }
        data.poseBufferOffset = (skaterCount - submittedCount) * sizeof(SkaterData) + poseOffset;
        provider->SubmitData(&data, sizeof(SkaterData), __alignof(SkaterData));
        ++submittedCount;
        poseOffset += poseSize;
    }
}

void CaptureLocalPose(int playerID, const void *rotations, const void *translations)
{
    if (!gState.active || playerID != gState.localIndex)
        return;
    float *bone = gState.localPose + kHeadBones * SK1NET_BONE_LANES;
    const short *q = static_cast<const short *>(rotations);
    for (int i = 0; i < gState.bonesQ4; ++i, bone += SK1NET_BONE_LANES, q += 4)
    {
        memcpy(bone, kNeutralBone, sizeof(kNeutralBone));
        for (int lane = 0; lane < 4; ++lane)
            bone[4 + lane] = q[lane] / kRotationUnits;
    }
    for (int i = 0; i < gState.bonesQ3; ++i, bone += SK1NET_BONE_LANES, q += 3)
    {
        memcpy(bone, kNeutralBone, sizeof(kNeutralBone));
        // QuatDecompressQuantize3: w the positive root that makes the rotation unit length.
        const float x = q[0] / kRotationUnits;
        const float y = q[1] / kRotationUnits;
        const float z = q[2] / kRotationUnits;
        const float rest = 1.0f - (x * x + y * y + z * z);
        bone[4] = x;
        bone[5] = y;
        bone[6] = z;
        bone[7] = rest > 0.0f ? sqrtf(rest) : 0.0f;
    }
    const short *t = static_cast<const short *>(translations);
    for (int i = 0; i < gState.bonesT; ++i, bone += SK1NET_BONE_LANES, t += 3)
    {
        memcpy(bone, kNeutralBone, sizeof(kNeutralBone));
        for (int lane = 0; lane < 3; ++lane)
            bone[8 + lane] = t[lane] * (kTranslationRange / kRotationUnits);
    }
    gState.hasLocalPose = true;
}

void SubmitRemotePoses(DataSystem::DataProvider *provider)
{
    if (!gState.active)
        return;
    for (int i = 0; i < Sk8::PLAYER_GHOST; ++i)
    {
        const Remote &remote = gState.remotes[i];
        if (!remote.submitted)
            continue;
        // As WriteSkater lays a pose out: the rotations, then the translations.
        short rotations[kMostBones * 4];
        short translations[kMostBones * 3];
        const float *bone = remote.pose + kHeadBones * SK1NET_BONE_LANES;
        short *q = rotations;
        for (int b = 0; b < gState.bonesQ4; ++b, bone += SK1NET_BONE_LANES)
        {
            for (int lane = 0; lane < 4; ++lane)
                *q++ = Quantize(bone[4 + lane], kRotationUnits);
        }
        for (int b = 0; b < gState.bonesQ3; ++b, bone += SK1NET_BONE_LANES)
        {
            // QuatCompressQuantize3 keeps w positive: q and -q are the same rotation.
            const float sign = bone[7] < 0.0f ? -1.0f : 1.0f;
            for (int lane = 0; lane < 3; ++lane)
                *q++ = Quantize(sign * bone[4 + lane], kRotationUnits);
        }
        short *t = translations;
        for (int b = 0; b < gState.bonesT; ++b, bone += SK1NET_BONE_LANES)
        {
            for (int lane = 0; lane < 3; ++lane)
                *t++ = Quantize(bone[8 + lane], kRotationUnits / kTranslationRange);
        }
        provider->SubmitData(rotations, static_cast<int>((q - rotations) * sizeof(short)), 2);
        provider->SubmitData(translations, static_cast<int>((t - translations) * sizeof(short)), 2);
    }
}

void EndSkaterSubmit()
{
    if (!gState.active || !gState.hasLocalData || !gState.hasLocalPose)
        return;
    MatrixToBone(gState.localData.localHipsT, gState.localPose);
    MatrixToBone(gState.localData.localSkateboardT, gState.localPose + SK1NET_BONE_LANES);
    if (Tracing() && gState.ticks % kTraceTicks == 0)
        TraceRoot("local", sk1net_local_tick(gState.client), gState.localData);
    Sk1NetFrame frame;
    memcpy(frame.header, &gState.localData, sizeof(frame.header));
    frame.pose = gState.localPose;
    frame.pose_bones = gState.poseBones;
    // The newest audio record (AudioPresentation submits before or after this presentation), its positions relative
    // to this frame's root.
    float audioFloats[kAudioWords];
    unsigned int audioWords[kAudioWords];
    const AudioLayout &audio = AudioRecordLayout();
    frame.audio_floats = audioFloats;
    frame.audio_words = audioWords;
    frame.audio_float_count = 0;
    frame.audio_word_count = 0;
    if (gState.hasLocalAudio)
    {
        EncodeAudio(gState.localAudio, reinterpret_cast<const float *>(&gState.localData.root.pos), audioFloats, audioWords);
        frame.audio_float_count = audio.floats;
        frame.audio_word_count = audio.words;
    }
    frame.camera = gState.localCamera;
    frame.camera_count = gState.hasLocalCamera ? kCameraValues : 0;
    // The game's words: the challenge state, then the records of what this console shows of its skater (the trick HUD,
    // the visual director), which a console watching it shows in their place.
    unsigned int words[kFrameWords];
    const unsigned int factCount = LocalFacts(gState.localIndex, words);
    unsigned int wordCount = factCount;
    wordCount += LocalHud(words + wordCount);
    wordCount += LocalVisuals(words + wordCount);
    frame.facts = words;
    frame.fact_count = wordCount;
    static unsigned int sentFacts = 0;
    if (factCount != sentFacts)
    {
        sk8pc::Logf("[online] challenge state out: %u words\n", factCount);
        sentFacts = factCount;
    }
    // As the Skate 2 port sends: shorter runs while the skater plays the round, a sample every tick while the others
    // watch it (a teleport ends a run too: the frame's teleport bit).
    int flags = 0;
    if (LocalPlays())
        flags |= SK1NET_FRAME_PLAYING;
    if (LocalWatched())
        flags |= SK1NET_FRAME_WATCHED;
    static int loggedFlags = -1;
    if (flags != loggedFlags)
    {
        loggedFlags = flags;
        sk8pc::Logf("[online] frames out: %s\n", (flags & SK1NET_FRAME_WATCHED) != 0 ? "a sample every tick (the other players watch this skater)"
                                                 : (flags & SK1NET_FRAME_PLAYING) != 0 ? "runs of 2 ticks (this skater plays the round)"
                                                                                         : "runs of 3 ticks");
    }
    sk1net_submit_frame(gState.client, &frame, flags);
}

bool RemoteSkaterShown(int playerIndex)
{
    return gState.active && playerIndex >= 0 && playerIndex < Sk8::PLAYER_GHOST && playerIndex != gState.localIndex && gState.remotes[playerIndex].shown;
}

bool ReplayFramesOn()
{
    return gState.active;
}

int WatchedPlayer()
{
    const Sk8::SkaterManager &skaters = Sk8::TheSimulation::Get().GetSkaterManager();
    const int watched = skaters.GetLocalIndex();
    return skaters.GetLocal() == NULL && RemoteSkaterShown(watched) ? watched : -1;
}

namespace {

// A camera matrix's axes are mirrored (its determinant is negative): one axis is turned before the rotation is taken,
// and back after.
bool Mirrored(const rw::math::vpu::Matrix44Affine &matrix)
{
    const float *m = reinterpret_cast<const float *>(&matrix);
    const float det = m[0] * (m[5] * m[10] - m[6] * m[9]) - m[1] * (m[4] * m[10] - m[6] * m[8]) + m[2] * (m[4] * m[9] - m[5] * m[8]);
    return det < 0.0f;
}

void TurnAxis(rw::math::vpu::Matrix44Affine &matrix)
{
    float *m = reinterpret_cast<float *>(&matrix);
    m[0] = -m[0];
    m[1] = -m[1];
    m[2] = -m[2];
}

bool gCameraMirrored = false;

// The player whose camera this console shows, or -1 for its own game camera: the skater manager's local index (the
// player a challenge's camera switch watches) when that is another player, shown from its frames with its camera.
// Once shown, that player's camera stays until the switch moves on: a tick of its frames without a camera, or without
// its skater, keeps the last one.
int ShownCamera()
{
    if (!gState.active || OfflineReason() != 0)
        return -1;
    const int watched = Sk8::TheSimulation::Get().GetSkaterManager().GetLocalIndex();
    if (watched < 0 || watched >= Sk8::PLAYER_GHOST || watched == gState.localIndex)
        return -1;
    if (gState.spectating && gState.spectated == watched)
        return watched;
    return RemoteSkaterShown(watched) && gState.remotes[watched].hasCamera ? watched : -1;
}

} // namespace

bool CameraFollowsRemote()
{
    return ShownCamera() >= 0;
}

const Sk8::Actor *CameraSkater(const Sk8::Actor *actor)
{
    if (actor != NULL || OfflineReason() != 0)
        return actor;
    const Sk8::SkaterManager &skaters = Sk8::TheSimulation::Get().GetSkaterManager();
    const int own = Sk8::Challenge::ChallengeOnlineManager::GetLocalPlayerIndex();
    if (own < 0 || own >= Sk8::PLAYER_GHOST || skaters.GetLocalIndex() == own)
        return actor;
    return skaters.FindByIndex(own);
}

void SubmitCameraFrames(Sk8::Camera::CameraFrame *frames, unsigned int count)
{
    if (count == 0 || !gState.active || OfflineReason() != 0)
    {
        gState.hasLocalCamera = false;
        gState.spectating = false;
        return;
    }
    // The game camera, as the frames carry it. It follows this console's own skater, also while another player's
    // camera is shown (CameraSkater), so the frames carry it all along, as the Skate 2 port's do.
    rw::math::vpu::Matrix44Affine own = frames[0].GetMatrix();
    static int loggedMirror = -1;
    gCameraMirrored = Mirrored(own);
    if (loggedMirror != (gCameraMirrored ? 1 : 0))
    {
        sk8pc::Logf("[online] the game camera's axes are %s\n", gCameraMirrored ? "mirrored" : "a rotation");
        loggedMirror = gCameraMirrored ? 1 : 0;
    }
    if (gCameraMirrored)
        TurnAxis(own);
    float ownBone[SK1NET_BONE_LANES];
    MatrixToBone(own, ownBone);
    const float ownCamera[kCameraValues] = { ownBone[8], ownBone[9], ownBone[10], ownBone[4], ownBone[5], ownBone[6], ownBone[7], frames[0].GetFOV() };
    memcpy(gState.localCamera, ownCamera, sizeof(ownCamera));
    gState.hasLocalCamera = true;
    const int watched = ShownCamera();
    if (watched < 0)
    {
        if (gState.spectating)
            sk8pc::Logf("[online] the camera follows this console's skater again\n");
        gState.spectating = false;
        return;
    }
    // The camera of the player watched, from its frames, or its last one; a switch, or a jump of it (its player's
    // teleport), is a cut.
    const bool switched = !gState.spectating || gState.spectated != watched;
    rw::math::vpu::Matrix44Affine matrix = gState.spectateMatrix;
    float fov = gState.spectateFOV;
    if (RemoteSkaterShown(watched) && gState.remotes[watched].hasCamera)
    {
        const float *camera = gState.remotes[watched].camera;
        const float bone[SK1NET_BONE_LANES] = { 1.0f, 1.0f, 1.0f, 1.0f, camera[3], camera[4], camera[5], camera[6], camera[0], camera[1], camera[2], 0.0f };
        matrix = BoneToMatrix(bone);
        if (gCameraMirrored)
            TurnAxis(matrix);
        fov = camera[7];
    }
    const float *to = reinterpret_cast<const float *>(&matrix) + 12;
    const float *from = reinterpret_cast<const float *>(&gState.spectateMatrix) + 12;
    const float dx = to[0] - from[0];
    const float dy = to[1] - from[1];
    const float dz = to[2] - from[2];
    const bool cut = switched || dx * dx + dy * dy + dz * dz > kCameraCut * kCameraCut;
    for (unsigned int i = 0; i < count; ++i)
    {
        frames[i].SetMatrixPrevious(cut ? matrix : gState.spectateMatrix);
        frames[i].SetMatrix(matrix);
        frames[i].SetFOV(fov);
        frames[i].SetHardCut(cut);
    }
    if (switched)
        sk8pc::Logf("[online] the camera follows player %d's\n", watched);
    gState.spectateMatrix = matrix;
    gState.spectateFOV = fov;
    gState.spectating = true;
    gState.spectated = watched;
}

bool RemoteSkaterMoment(int playerIndex, double *moment)
{
    if (!RemoteSkaterShown(playerIndex))
        return false;
    *moment = gState.remotes[playerIndex].moment;
    return true;
}

bool RemoteSkaterSpeed(int playerIndex, float *speed)
{
    if (!RemoteSkaterShown(playerIndex))
        return false;
    *speed = gState.remotes[playerIndex].header.boardSpeed;
    return true;
}

unsigned int AddRemoteAudio(void *skaterData, unsigned int count)
{
    AudioData *skaters = static_cast<AudioData *>(skaterData);
    if (!gState.active)
    {
        gState.hasLocalAudio = false;
        return count;
    }
    // The own skater's record (its actor's player, not the record's local flag: the camera's player is the local one).
    const Sk8::SkaterManager &manager = Sk8::TheSimulation::Get().GetSkaterManager();
    for (unsigned int i = 0; i < count && i < manager.GetCount(); ++i)
    {
        if (manager.GetActor(i)->GetPlayerID() == gState.localIndex)
        {
            gState.localAudio = skaters[i];
            gState.hasLocalAudio = true;
        }
    }
    // The player a challenge watches is the local skater, as the original's camera switch (SetLocalIndex) made it on
    // every console: its record sounds as the local skater's does, and the microphones follow it (AudioPresentation's
    // local skater, MicrophoneMan::UpdateCameras), as in the Skate 2 port.
    int localRecord = -1;
    for (int i = 0; i < Sk8::PLAYER_GHOST && count < Sk8::PLAYER_COUNT && !NoRemoteAudio(); ++i)
    {
        const Remote &remote = gState.remotes[i];
        if (!remote.shown || remote.audioFloatCount == 0)
            continue;
        AudioData &data = skaters[count];
        DecodeAudio(remote, reinterpret_cast<const float *>(&remote.header.root.pos), data);
        data.playerIndex = static_cast<int>(count);
        data.local = i == manager.GetLocalIndex();
        if (data.local)
            localRecord = i;
        data.ghosted = false;
        data.character = Sk8::Audio::eSk8Character_Player;
        if (remote.repeated)
        {
            // The tick's one-off events (landings, banked points) were heard when it was shown first.
            data.flLanded = data.frLanded = data.rlLanded = data.rrLanded = 0;
            data.score = 0;
            data.wipedoutTrickScore = 0;
            data.announcerscore = 0;
        }
        if (Tracing() && gState.ticks % kTraceTicks == 0)
        {
            const float *position = reinterpret_cast<const float *>(&data.boardPos);
            sk8pc::Logf("[online] trace audio %d speed %.2f wheels %d pushing %d board at %.3f %.3f %.3f\n", i, data.boardSpeed, data.numWheelsOnGround,
                        static_cast<int>(data.isGenerallyPushing), position[0], position[1], position[2]);
        }
        ++count;
    }
    static int loggedLocal = -1;
    if (localRecord != loggedLocal)
    {
        if (localRecord >= 0)
            sk8pc::Logf("[online] the sound follows player %d's skater\n", localRecord);
        else
            sk8pc::Logf("[online] the sound follows this console's skater again\n");
        loggedLocal = localRecord;
    }
    return count;
}

void WatchedAudioHips(float *hips)
{
    const int watched = WatchedPlayer();
    if (watched < 0 || NoRemoteAudio() || gState.remotes[watched].audioFloatCount == 0)
        return;
    // Where the local skater's hips are, for the sound regions the world painter has there: the watched player's, as its
    // record (AddRemoteAudio) has them.
    const Remote &remote = gState.remotes[watched];
    AudioData data;
    DecodeAudio(remote, reinterpret_cast<const float *>(&remote.header.root.pos), data);
    const float *position = reinterpret_cast<const float *>(&data.skaterPos);
    hips[0] = position[0];
    hips[1] = position[1];
    hips[2] = position[2];
}

} // namespace Sk8Online
