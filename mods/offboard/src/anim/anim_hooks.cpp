// anim/anim_hooks.cpp - the OffBoard mod's animation hooks (offboard_hooks.h H02..H06) and the cadence map
// (anim/anim_api.h). Design: skate3-offboard-decomp docs/MOD_DESIGN.md 1.8 "Andale." / 2.1 H02..H06,
// docs/lane_e2.md 3 + 4.3 (option (b): the phase reaches the clips through a scope opened by Animatable::AddTime),
// docs/lane_f.md 1 (SkaterOffBoardDB).
//
// "Skate 1 unchanged" guarantees:
//  - H02 loads and adds nothing unless DataLoaded().
//  - H03 accepts type 11 only while H02's own database is being read, so Skate 1's databases are judged as before.
//  - H04 builds only type 11 (which only SkaterOffBoardDB has); anything else answers NULL as before.
//  - H06 opens a phase only for an animatable that has a cadence (anim_api.h) while Active(); H05 does nothing
//    outside such a scope, or for a clip without the 0x40000000 flag (no Skate 1 clip has it).

#include "offboard_hooks.h"
#include "anim/anim_api.h"
#include "anim/anim_internal.h"
#include "anim/selectionspace.h"
#include "glue/access.h"
#include "glue/mod_state.h"
#include "support/sk3_fpu.h"

#include "anim/Animatable.h"
#include "anim/database.h"
#include "anim/databasemanager.h"
#include "anim/playbackdata.h"
#include "anim/animtree/animationevalparams.h"
#include "anim/animtree/clip.h"
#include "anim/posebufferext.h"
#include "anim/shared/animsupport.h"
#include "animcmd/animcommandsystem.h"
#include "anim/shared/animformats.h"
#include "scaffold/core/memory/memcategories.h"
#include "xcore/impl/fileloader.h"
#include "xcore/impl/xallocator.h"

#include <atomic>
#include <stdarg.h>
#include <stdio.h>

extern "C" __declspec(dllimport) void __stdcall OutputDebugStringA(const char *lpOutputString);

namespace Mods {
namespace OffBoard {

// ---------------------------------------------------------------------------------------------------------------------
// log
// ---------------------------------------------------------------------------------------------------------------------

void AnimLog(const char *format, ...)
{
    char line[512];
    const int prefix = snprintf(line, sizeof(line), "[offboard] anim: ");
    va_list args;
    va_start(args, format);
    vsnprintf(line + prefix, sizeof(line) - prefix - 2, format, args);
    va_end(args);
    size_t len = 0;
    while (line[len] != 0)
        ++len;
    line[len] = '\n';
    line[len + 1] = 0;
    OutputDebugStringA(line);
}

// ---------------------------------------------------------------------------------------------------------------------
// H02: SkaterOffBoardDB
// ---------------------------------------------------------------------------------------------------------------------

namespace {

typedef SingletonHolder<Anim::DataBaseManager, DynamicMemorySingletonTypeTraits<Anim::DataBaseManager> > TheAnimDataBaseManager;

const char kOffBoardDBFile[] = "data\\anim/SkaterOffBoardDB.abin";

Anim::DataBase *sOffBoardDB = NULL;     // loaded once, never freed (MEM_PERM, like Sim.cpp's animationDB)
bool sOffBoardDBTried = false;
int sPlaybackDatasAdded = 0;

/// H03 accepts type 11 only while this is set (inside LoadOffBoardDB's SetDBContent).
bool sReadingOffBoardDB = false;
int sSelectionSpaceRecords = 0;

/// Record counts of a database buffer, walked as DataBase::SetDBContent walks it (0x8287E2A0).
struct RecordCounts
{
    int clips, phaseBlends, blendSpaces, switchNodes, selectionSpaces, poses, hierarchies, physicsParams, other;
    bool valid;
};

RecordCounts CountRecords(const void *buffer, unsigned int size)
{
    RecordCounts counts = {0, 0, 0, 0, 0, 0, 0, 0, 0, false};
    const char *base = static_cast<const char *>(buffer);
    const char *end = base + size;
    const Anim::DataHeaderSt *hdr = static_cast<const Anim::DataHeaderSt *>(buffer);
    if (size < sizeof(Anim::DataHeaderSt))
        return counts;
    if (hdr->GetType() == Anim::HT_DBINFO)
        hdr = static_cast<const Anim::DataHeaderSt *>(hdr->GetData());
    for (;;)
    {
        const char *at = reinterpret_cast<const char *>(hdr);
        if (at + sizeof(unsigned int) > end)
            return counts;   // ran off the buffer before the terminating zero size
        if (hdr->mSize == 0)
            break;
        if (at + sizeof(Anim::DataHeaderSt) > end || hdr->mSize > (unsigned int)(end - at) || (hdr->mSize & 15) != 0)
            return counts;
        switch ((int)hdr->mType)
        {
            case Anim::HT_DBINFO:          break;
            case Anim::HT_ANIMATION:       ++counts.clips; break;
            case Anim::HT_POSE:            ++counts.poses; break;
            case Anim::HT_HIERARCHY:       ++counts.hierarchies; break;
            case Anim::HT_PHYSICSPARAMS:   ++counts.physicsParams; break;
            case Anim::HT_BLENDSPACE:      ++counts.blendSpaces; break;
            case Anim::HT_PHASEBLEND:      ++counts.phaseBlends; break;
            case Anim::HT_SWITCHNODE:      ++counts.switchNodes; break;
            case kHT_SelectionSpace:       ++counts.selectionSpaces; break;
            default:                       ++counts.other; break;
        }
        hdr = reinterpret_cast<const Anim::DataHeaderSt *>(at + hdr->mSize);
    }
    counts.valid = true;
    return counts;
}

/// sk83 Sim::InitAnimation 0x829F6828 loads the off-board database next to the skater's; here as Sim.cpp loads
/// animationDB (Simulation::Init: new (kMemCategory_Anim, ..., MEM_PERM) Anim::DataBase(TheDataBaseManager::Get()),
/// then DataBase::SetDBContent(file) 0x8287E980, whose load is repeated here so the buffer can be checked first).
Anim::DataBase *LoadModDB(const char *file, bool selectionSpaces, bool quietIfMissing)
{
    xcore::XAllocator &xallocator = SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get();
    xcore::FileLoader &fileLoader = SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> >::Get();
    unsigned int size = 0;
    void *buffer = fileLoader.SyncLoad(file, &size, 1, 16, &xallocator.GetCoreAllocator(kMemCategory_Anim));
    if (buffer == NULL)
    {
        if (!quietIfMissing)
            AnimLog("%s did not load: off-board animations unavailable", file);
        return NULL;
    }

    const RecordCounts counts = CountRecords(buffer, size);
    if (!counts.valid || counts.hierarchies != 1 || counts.other != 0)
    {
        AnimLog("%s is malformed (size %u, valid %d, hierarchies %d, unknown records %d): not used", file,
                size, (int)counts.valid, counts.hierarchies, counts.other);
        delete static_cast<char *>(buffer);   // as DataBase::Clear frees a buffer it owns
        return NULL;
    }

    Anim::DataBase *db = new (kMemCategory_Anim, "Anim::DataBase", EA::Allocator::MEM_PERM) Anim::DataBase(TheAnimDataBaseManager::Get());
    sReadingOffBoardDB = selectionSpaces;
    sSelectionSpaceRecords = 0;
    const bool ok = db->SetDBContent(buffer, Anim::DataBase::E_DELETE);   // the database owns the buffer from here
    sReadingOffBoardDB = false;
    if (!ok)
    {
        // Only an unknown record type fails, and CountRecords found none: H03 was not reached (hook line missing?).
        AnimLog("%s was rejected by DataBase::SetDBContent (H03 missing?): not used", file);
        return NULL;   // left allocated: it holds a manager slot and part of its maps; Skate 1 never frees DBs either
    }

    AnimLog("%s loaded: %u bytes, %d clips, %d phase blends, %d selection spaces (%d accepted by H03), %d blend spaces, "
            "%d switch nodes, %d poses, %d physics params",
            file, size, counts.clips, counts.phaseBlends, counts.selectionSpaces, sSelectionSpaceRecords,
            counts.blendSpaces, counts.switchNodes, counts.poses, counts.physicsParams);
    return db;
}

} // namespace

const ::Anim::DataBase *OffBoardAnimDataBase()
{
    return sOffBoardDB;
}

// H02 sim/Sim.cpp Simulation::Init, per skater PlaybackData, right after `push_back(animDB)`.
// Order matters (lane F 1): animationDB first, so its RIG_TPOSE / BOARD_BACKWARDS* poses and physparams win.
void AddSkaterAnimDatabases(Anim::PlaybackData &playbackData)
{
    if (!DataLoaded())
        return;
    if (!sOffBoardDBTried)
    {
        sOffBoardDBTried = true;
        sOffBoardDB = LoadModDB(kOffBoardDBFile, true, false);
    }
    if (sOffBoardDB == NULL)
        return;
    playbackData.GetDBList().push_back(sOffBoardDB);
    ++sPlaybackDatasAdded;
    AnimLog("SkaterOffBoardDB added to skater playback data #%d (%u databases)", sPlaybackDatasAdded,
            (unsigned int)playbackData.GetDBList().size());
}

// ---------------------------------------------------------------------------------------------------------------------
// H54: Skate 3's hand poses past Skate 1's
// ---------------------------------------------------------------------------------------------------------------------
//
// Skate 1's hands are pose libraries: Sim.cpp evaluates every frame of a hand database's "Poses" clip once and registers
// it as a fixed SQT of the hand's anim command system; a clip's LEFTHAND / RIGHTHAND blend pose keys then name poses by
// that index (Actor::SetUpBlendPoseStream -> SetSQTById). Skate 1 has 45 hand poses, Skate 3 62: Skate 3's off-board
// clips use pose 45 (the hand curled round the deck edge while the board is carried: 553 keys) and 51 (3 keys), which
// the converter used to replace with the nearest Skate 1 pose (34, an open hand). The converter now writes Skate 3's
// poses 45..61 as Skate 1 hand clip values (SkaterOffBoard<Side>Hand.abin, clip OB_POSES; anim_convert.hand_poses) and
// keeps the keys; H54 registers those frames right after Skate 1's, so pose 45 + i is frame i. Skate 1's own clips name
// only poses 0..44, so on board nothing changes. Without the files (data built before session 34, whose keys were
// remapped below 45) nothing is added.

namespace {

const char *const kHandDBFiles[2] = {"data\\anim/SkaterOffBoardLeftHand.abin", "data\\anim/SkaterOffBoardRightHand.abin"};
Anim::DataBase *sHandDB[2] = {NULL, NULL};
bool sHandDBTried[2] = {false, false};

const Anim::AnimationData *HandPosesData(int hand)
{
    if (hand < 0 || hand > 1 || sHandDB[hand] == NULL)
        return NULL;
    const Anim::DataHeaderSt *clip = sHandDB[hand]->GetClipByName(Anim::Name("OB_POSES"));
    return clip != NULL ? static_cast<const Anim::AnimationData *>(clip->GetData()) : NULL;
}

} // namespace

// H54a sim/Sim.cpp Simulation::Init, the hand's ACSParams.MaxRegisteredSQTBuffers (Skate 1: its Poses frame count):
// the poses the mod adds (0 = none: no data, the mod booted off, or no file).
unsigned int ExtraHandPoses(int hand)
{
    if (hand < 0 || hand > 1 || !DataLoaded())
        return 0;
    if (!sHandDBTried[hand])
    {
        sHandDBTried[hand] = true;
        sHandDB[hand] = LoadModDB(kHandDBFiles[hand], false, true);
        if (sHandDB[hand] != NULL && HandPosesData(hand) == NULL)
        {
            AnimLog("%s has no OB_POSES clip: not used", kHandDBFiles[hand]);
            sHandDB[hand] = NULL;   // left allocated, as LoadModDB's failures
        }
        if (sHandDB[hand] == NULL)
            AnimLog("%s not loaded (data built before session 34?): Skate 3's hand poses 45.. unavailable, the carry grip "
                    "stays Skate 1's (rerun sk8convert --skate3)", kHandDBFiles[hand]);
    }
    const Anim::AnimationData *data = HandPosesData(hand);
    return data != NULL ? (unsigned int)data->GetNbFrames() : 0;
}

// H54b sim/Sim.cpp Simulation::Init, after the hand's Poses loop: the database joins the hand's playback data (after
// Skate 1's, so its rig_TPose / IdentityPose answer) and OB_POSES' frames are registered as Sim.cpp registers Poses'.
void RegisterHandPoses(int hand, Anim::PlaybackData &playbackData, void *treePool)
{
    if (ExtraHandPoses(hand) == 0 || treePool == NULL)
        return;
    playbackData.GetDBList().push_back(sHandDB[hand]);
    Anim::AnimTree::Clip *posesClip = static_cast<Anim::AnimTree::Clip *>(
        playbackData.GetAnimTree(*static_cast<AnimTreePool *>(treePool), Anim::Name("OB_POSES"), NULL));
    if (posesClip == NULL)
    {
        AnimLog("hand %d: OB_POSES did not build: hand poses not added", hand);
        return;
    }
    AnimCmdSys::AnimCommandSystem *acs = playbackData.GetAnimCommandSystem();
    const int nbFrames = posesClip->GetNbFrames();

    Anim::PoseBufferExt<AnimCmdSys::SQTExt> buffer;
    buffer.Init(playbackData.GetSkeleton(), EA::Allocator::MEM_TEMP);
    AnimCmdSys::SQTExt *poseSQTs = buffer.GetBuffer();

    Anim::AnimTree::tAnimationEvalParams eparams;
    eparams.ACS = acs;
    eparams.FetchSystem = playbackData.GetFetchSys();
    eparams.UpdateOldTime = false;
    eparams.BlendFrames = AnimCmdSys::FETCHFRAME;

    int first = -1;
    for (int frame = 0; frame < nbFrames; ++frame)
    {
        acs->BeginCommandSet();
        acs->BeginCommands();
        posesClip->SetFrame(frame);
        posesClip->Eval(eparams, true);
        acs->ExtractSQT(poseSQTs);
        acs->EndCommands();
        acs->EndCommandSet();
        acs->Sync();
        const int id = (int)acs->RegisterFixedSQT(poseSQTs);
        if (frame == 0)
            first = id;
    }
    AnimLog("%s hand: Skate 3's hand poses %d..%d registered (%s)", hand == 0 ? "left" : "right", first,
            first + nbFrames - 1, kHandDBFiles[hand]);
}

// ---------------------------------------------------------------------------------------------------------------------
// H03 / H04: SelectionSpace records and nodes
// ---------------------------------------------------------------------------------------------------------------------

// H03 anim/DataBase.cpp SetDBContent, `default:`. sk83 DataBase::SetDBContent 0x82FFE370 files types 6..11 alike into
// mAnimations; Skate 1's (0x8287E2A0) knows 6..8 and rejects the whole database for any other type.
bool IsAnimNodeType(int headerType)
{
    if (headerType != kHT_SelectionSpace || !sReadingOffBoardDB)
        return false;
    ++sSelectionSpaceRecords;
    return true;
}

// H04 anim/DataBase.cpp GetAnimTree, `default:`. treePool is the PoolStack<Animation> the tree is built in,
// constructionMap the (possibly NULL) construction attribute map, both exactly as GetAnimTree got them.
Anim::AnimTree::Animation *BuildAnimNode(const Anim::DataBase &db, void *treePool, const Anim::DataHeaderSt *hdr,
                                         const void *constructionMap)
{
    if (hdr == NULL || treePool == NULL || (int)hdr->mType != kHT_SelectionSpace)
        return NULL;

    SelectionSpace *node = SelectionSpace::Build(db, *static_cast<AnimTreePool *>(treePool), hdr,
                                                 static_cast<const ConstructionMap *>(constructionMap));

    static int sBuilt = 0;
    if (sBuilt < 3)
    {
        char name[37];
        hdr->mName.ToUpperString(name);
        const SelectionSpaceData *data = static_cast<const SelectionSpaceData *>(hdr->GetData());
        AnimLog("selection space node built: %s (%u dimensions, %u entries)%s", name, data->mNbDimensions,
                data->mNbEntries, sBuilt == 2 ? " (further builds not logged)" : "");
    }
    ++sBuilt;
    return node;
}

// ---------------------------------------------------------------------------------------------------------------------
// Cadence map (anim_api.h)
// ---------------------------------------------------------------------------------------------------------------------

namespace {

enum { kMaxCadences = 16 };   // skaters (Sim.cpp kMaxSkaters) with room to spare

struct CadenceSlot
{
    std::atomic<const void *> key;
    std::atomic<float> value;
};

CadenceSlot sCadences[kMaxCadences];    // zero-initialised (static storage)
std::atomic<int> sCadenceCount(0);      // slots in use: lets H06 skip the lookup when nobody set a cadence
bool sCadenceFullLogged = false;

CadenceSlot *FindCadence(const void *key)
{
    for (int i = 0; i < kMaxCadences; ++i)
    {
        if (sCadences[i].key.load(std::memory_order_acquire) == key)
            return &sCadences[i];
    }
    return NULL;
}

} // namespace

// sk83 Animatable::SetCadence 0x826A55F8 (decomp STATUS: verified 1 call): mCadence (+0x393C) = value.
void SetCadence(const ::Anim::IAnimatable *animatable, float cadence)
{
    if (animatable == NULL)
        return;
    CadenceSlot *slot = FindCadence(animatable);
    if (slot == NULL)
    {
        for (int i = 0; i < kMaxCadences && slot == NULL; ++i)
        {
            const void *expected = NULL;
            // Publish the value before the key, so a reader that sees the key also sees a value of this animatable.
            if (sCadences[i].key.load(std::memory_order_relaxed) == NULL)
            {
                sCadences[i].value.store(cadence, std::memory_order_relaxed);
                if (sCadences[i].key.compare_exchange_strong(expected, animatable, std::memory_order_acq_rel))
                {
                    slot = &sCadences[i];
                    sCadenceCount.fetch_add(1, std::memory_order_acq_rel);
                }
            }
        }
        if (slot == NULL)
        {
            if (!sCadenceFullLogged)
            {
                sCadenceFullLogged = true;
                AnimLog("cadence map full (%d animatables): phase-driven clips of further ones play by time", kMaxCadences);
            }
            return;
        }
    }
    slot->value.store(cadence, std::memory_order_release);
}

bool GetCadence(const ::Anim::IAnimatable *animatable, float *cadence)
{
    if (animatable == NULL || sCadenceCount.load(std::memory_order_acquire) == 0)
        return false;
    CadenceSlot *slot = FindCadence(animatable);
    if (slot == NULL)
        return false;
    if (cadence != NULL)
        *cadence = slot->value.load(std::memory_order_acquire);
    return true;
}

void ClearCadence(const ::Anim::IAnimatable *animatable)
{
    if (animatable == NULL)
        return;
    for (int i = 0; i < kMaxCadences; ++i)
    {
        const void *expected = animatable;
        if (sCadences[i].key.compare_exchange_strong(expected, NULL, std::memory_order_acq_rel))
            sCadenceCount.fetch_sub(1, std::memory_order_acq_rel);
    }
}

void ClearAllCadences()
{
    for (int i = 0; i < kMaxCadences; ++i)
    {
        const void *key = sCadences[i].key.load(std::memory_order_acquire);
        if (key != NULL && sCadences[i].key.compare_exchange_strong(key, NULL, std::memory_order_acq_rel))
            sCadenceCount.fetch_sub(1, std::memory_order_acq_rel);
    }
}

// ---------------------------------------------------------------------------------------------------------------------
// H06 / H05: phase-driven clips
// ---------------------------------------------------------------------------------------------------------------------

namespace {

// The phase of the tree being advanced on this thread (lane E2 4.3 option (b): equivalent to sk83's AddTime phase
// argument for the base tree, because every sk83 node passes the phase on unchanged).
thread_local float tCurrentPhase = 0.0f;
thread_local bool tCurrentPhaseValid = false;

std::atomic<bool> sFirstPhaseClipLogged(false);

} // namespace

// H06 anim/Animatable.h Animatable::AddTime, around `currAnim->AddTime(dt, &mAnimProp)`.
// sk83 Animatable::AddTime 0x826A5540 (decomp STATUS: verified 33 calls): `GetCurrAnim()->AddTime(dt, mCadence, &mAnimProp)`.
PhaseScope::PhaseScope(const Anim::Animatable *animatable)
: mSavedPhase(tCurrentPhase),
  mSavedValid(tCurrentPhaseValid)
{
    tCurrentPhaseValid = false;
    if (animatable == NULL || sCadenceCount.load(std::memory_order_acquire) == 0 || !Active())
        return;
    const ::Anim::IAnimatable *key = animatable;   // the interface graph behaviours hold (anim_api.h)
    float cadence;
    if (GetCadence(key, &cadence))
    {
        tCurrentPhase = cadence;
        tCurrentPhaseValid = true;
    }
}

PhaseScope::~PhaseScope()
{
    tCurrentPhase = mSavedPhase;
    tCurrentPhaseValid = mSavedValid;
}

// H05 anim/animtree/clip.cpp Clip::AddTime, first statement. true = the clip was advanced by phase (Skate 1's time
// update is skipped).
// sk83 Clip::AddTime 0x82FE9A70 (decomp STATUS: verified 56 calls): `if (mPhaseDriven) { SetPhase(phase); return; }`;
// mPhaseDriven is AnimationData::mBitField & 0x40000000 (Clip::Init 0x82943868, verified 51 calls), read here from the
// clip's header instead of a new Clip member.
bool ClipAddTimeByPhase(Anim::AnimTree::Clip &clip)
{
    if (!tCurrentPhaseValid)
        return false;
    const Anim::DataHeaderSt *header = Access::ClipHeader(clip);
    if (header == NULL)
        return false;   // Skate 1's own path asserts "no handle"
    const Anim::AnimationData *data = static_cast<const Anim::AnimationData *>(header->GetData());
    if ((data->mBitField & kIsPhaseDrivenFlag) == 0)
        return false;

    // sk83 Clip::SetPhase 0x826F9770 (decomp STATUS: verified 24 calls; toml name Clip::SetFrame(int) is wrong).
    // dt and the AnimProperty are not used: a phase-driven clip never reports "expired or looped".
    const float phase = tCurrentPhase;
    float &time = Access::ClipTime(clip);
    float &oldTime = Access::ClipOldTime(clip);
    oldTime = time;
    // clamp to [0, 1] with fsel (a NaN phase stays NaN through both)
    const float lowClamped = (float)SK3_FSEL(-phase, 0.0f, phase);
    const float length = clip.GetLength();   // virtual (slot 5)
    const float clamped = (float)SK3_FSEL(1.0f - lowClamped, lowClamped, 1.0f);
    const float newTime = length * clamped;
    time = newTime;
    // 1 on the frame the cycle wrapped round (time went backwards), else 0 (bge: NaN gives 1)
    Access::ClipNumLoops(clip) = (newTime >= oldTime) ? 0 : 1;

    if (!sFirstPhaseClipLogged.load(std::memory_order_relaxed) && !sFirstPhaseClipLogged.exchange(true))
    {
        char name[37];
        header->mName.ToUpperString(name);
        AnimLog("first phase-driven clip advanced: %s phase %.3f -> time %.3f of %.3f", name, phase, newTime, length);
    }
    return true;
}

} // namespace OffBoard
} // namespace Mods
