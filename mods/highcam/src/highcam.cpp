// highcam.cpp - the High Cam mod (mods/highcam/README.md): Skate 3's high camera for Skate 1's on-board camera.
//
// Skate 3 (sk83_na_m) keeps two camera graphs, cameragraph_low.xml (the default) and cameragraph_high.xml (the "High
// Cam" option: festate_options.cpp 0x82755868 toggles profile settings +180; CameraManager 0x82695AA0 copies it into
// the camera options every frame; the graph condition IsCameraTypeActive 0x830E58A0 compares it with each set's
// type). The two graphs have the same states and differ only in the shots they choose. Skate 1 has one graph, close
// to Skate 3's low one, so the mod keeps Skate 1's graph and offers Skate 3's high shot wherever that graph offers
// the shot it replaces (kShotMap below, from the state-by-state comparison in tools/build_highcam_data.py).

#include "highcam_hooks.h"
#include "highcam_internal.h"
#include "sk8mods/sk8mods.h"
#include "camera/controllers/game/shotdatabase.h"
#include "camera/controllers/game/shotmanager.h"
#include "camera/controllers/game/shotdefinition.h"
#include "camera/controllers/game/shotinstance.h"
#include "camera/controllers/game/gamecameracontroller.h"
#include "camera/controllers/game/framecomposer.h"
#include "script/luamanager.h"
#include "sim/sim.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_air.h"
#include "physics/output/data/physout_state.h"
#include "physics/output/data/physout_skateboardreckoning.h"
#include "physics/output/data/physout_systemreckoning.h"
#include "physics/output/data/physout_grinds.h"
#include "camera/controllers/game/rig.h"
#include "entity/actor.h"
#include "input/inputsk8.h"
#include "sk8pc/log.h"
#include "sk8pc/options.h"
#include "sk8pc/paths.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <chrono>
#include <mutex>

namespace Mods {
namespace HighCam {

namespace {

const char kName[] = "highcam";
const char kShotFile[] = "data\\script\\camera\\highcam_definitions.lua";   // the overlay's shots (LoadShots)
bool gDataLoaded = false;

/// Whether a game path maps to a file that exists (the overlay serves it when its index lists it).
bool OverlayFilePresent(const char *gamePath)
{
    char path[sk8pc::kMaxPath];
    if (!sk8pc::MapGamePath(gamePath, path, sizeof(path)))
        return false;
    FILE *f = fopen(path, "rb");
    if (f == NULL)
    {
        sk8pc::Logf("[highcam] no %s\n", path);
        return false;
    }
    fclose(f);
    return true;
}

/// Skate 1 shot -> Skate 3 high shot. Skate 3's high graph (state, low shot -> high shot):
///   OnBoard/Ground/Forwards  bl_chase -> bl_high_chase. The high graph has no Turning, Road or OllieAnticipation
///                            states, so those fall through to Forwards: Skate 1's BL_Turning, BL_Road,
///                            BL_Road_Turning and OllieAnticipation take bl_high_chase too.
///   OnBoard/Ground/Manual    bl_manual -> high_manual.
///   OnBoard/Air/...          bl_air -> bl_high_air (every bl_air state; LowOllie and the re-entry shots stay).
///   OnBoard/Grinding         ledge left / right / default -> GrindingDefault {high_grind_left, high_grind_right}:
///                            Skate 1's BL_GrindLeft / BL_GrindRight and its default pair BL_BSGrind2 / BL_FSGrind2.
///   Reentry / LowAir / Air_Up Skate 1's LowAir (2 m, 0 deg, trajectory weighted): Skate 3's high Reentry Short /
///                            Low air states choose bl_high_air.
///   GrindExitAir*            BL_GrindExit is Skate 1's airborne grind exit; Skate 3's high graph has no grind-exit
///                            state and is then in Air -> bl_high_air (GrindExitGround already uses BL_Chase).
/// Everything else (wipeouts, low ollies, re-entry, Megaramp, NPC chase) is the same shot in both of Skate 3's sets
/// or has no Skate 3 counterpart, and stays Skate 1's.
const struct { const char *low; const char *high; } kShotMap[] = {
    { "BL_Chase", "bl_high_chase" },
    { "BL_Turning", "bl_high_chase" },
    { "BL_Road", "bl_high_chase" },
    { "BL_Road_Turning", "bl_high_chase" },
    { "OllieAnticipation", "bl_high_chase" },
    { "BL_GrindExit", "bl_high_air" },
    { "LowAir", "bl_high_air" },
    { "BL_Manual", "high_manual" },
    { "BL_Air", "bl_high_air" },
    { "BL_GrindLeft", "high_grind_left" },
    { "BL_BSGrind2", "high_grind" },
    { "BL_GrindRight", "high_grind_right" },
    { "BL_FSGrind2", "high_grind" },
};

/// An overlay built before session 31 has no high_grind (retail's GrindingDefault shot): the default grinds then take
/// the side shots, as the sk83-based mod did.
const char *FallbackShot(const char *high, const char *low)
{
    if (_stricmp(high, "high_grind") != 0)
        return NULL;
    return _stricmp(low, "BL_BSGrind2") == 0 ? "high_grind_left" : "high_grind_right";
}

// The shots the overlay's shot file defines (build_highcam_data.py / sk8convert --skate3): they keep Skate 3's arm /
// framing values and need Skate 3's pivot (HC6) and reference offset (HC7). Read from the file, so a converter that
// converts more of retail's tree (session 31: retail's bl_high_chase is 18 shots, sk83's 15) needs no code change.
enum { kMaxShotNames = 64, kShotNameLen = 48 };
char gShotNames[kMaxShotNames][kShotNameLen];
int gNumShotNames = 0;

void ReadShotNames()
{
    gNumShotNames = 0;
    char path[sk8pc::kMaxPath];
    if (!sk8pc::MapGamePath(kShotFile, path, sizeof(path)))
        return;
    FILE *f = fopen(path, "rb");
    if (f == NULL)
        return;
    char line[2048];
    while (fgets(line, sizeof(line), f) != NULL && gNumShotNames < kMaxShotNames)
    {
        const char *shot = strstr(line, "Shot{ name = \"");
        if (shot == NULL)
            continue;
        shot += strlen("Shot{ name = \"");
        const char *end = strchr(shot, '"');
        if (end == NULL || end - shot >= kShotNameLen)
            continue;
        memcpy(gShotNames[gNumShotNames], shot, end - shot);
        gShotNames[gNumShotNames][end - shot] = 0;
        ++gNumShotNames;
    }
    fclose(f);
}

} // namespace

bool Active()
{
    return gDataLoaded && sk8mods::Enabled(kName);
}

void OnBoot()
{
    sk8mods::Register(kName, "HIGH CAM", false);
    // The high shots are loaded whatever the setting (one small Lua file, unused while off), so the MODS row switches
    // the camera live: Skate 3's option takes effect at once too (its graph condition reads the setting every frame).
    // The data (built from the player's Skate 3 by sk8convert --skate3) counts only when the shot file is there and the
    // drop predictor's file parses.
    gDataLoaded = sk8mods::RegisterOverlay(kName) > 0 && OverlayFilePresent(kShotFile) && LoadDropData();
    if (gDataLoaded)
        ReadShotNames();
    sk8mods::SetDataLoaded(kName, gDataLoaded);
    if (!gDataLoaded)
        sk8mods::SetDataMissing(kName, "NEEDS SKATE 3 DATA",
                                "start " SK8MODS_GAME_EXE " --skate3-data, or run \"sk8convert --skate3 <your Skate 3 .iso or folder>\" in the game folder (mods/highcam/README.md)");
    sk8pc::Logf("[highcam] boot: %s, data %s (%d high shots)\n", sk8mods::EnabledAtBoot(kName) ? "on" : "off", gDataLoaded ? "loaded" : "not loaded", gNumShotNames);
}

void LoadShots()
{
    if (!gDataLoaded)
        return;
    // ShotDatabase::Load left Lua::Binding::gShotDatabase on the database being filled: the file's Group / Shot
    // calls add to it (Group "HighCam"; not a camera graph state, so MapGroupsToCameraGraph files the shots under
    // "*unsorted*", where FindShot still finds them by name).
    ::Sk8::TheSimulation::Get().GetLuaManager().Launch("camera\\highcam_definitions.lua", Lua::Launch_NonTask);
}

const char *ShotName(const char *name, const Sk8::Camera::ShotDatabase *database)
{
    if (!gDataLoaded || name == NULL || !sk8mods::Enabled(kName))
        return name;
    for (unsigned int i = 0; i < sizeof(kShotMap) / sizeof(kShotMap[0]); ++i)
    {
        if (_stricmp(name, kShotMap[i].low) == 0)
        {
            if (database == NULL)
                return name;
            if (database->FindShot(kShotMap[i].high) != NULL)
                return kShotMap[i].high;
            const char *fallback = FallbackShot(kShotMap[i].high, kShotMap[i].low);
            return (fallback != NULL && database->FindShot(fallback) != NULL) ? fallback : name;
        }
    }
    return name;
}

// ---- live switching (HC3 / HC4) ----------------------------------------------------------------------------------
// Skate 1's camera graph offers shots only when a graph state begins (CameraChooseShot::Begin: ClearShotChoices,
// AddShotChoice..., MakeShotChoice). Skate 3 re-resolves its graph every frame, so flipping its option moves the camera
// to the other set's shot at once, with that shot's transition. Here each ShotManager's last offered names (the low
// ones, before mapping) are kept; when the setting differs from the one they were mapped with, the same names are
// offered again (mapped the new way) and the choice made with the chosen shot's own transition time.
namespace {
enum { kMaxManagers = 8, kMaxChoices = 4, kNameLen = 64 };
struct ManagerRecord
{
    Sk8::Camera::ShotManager *manager;
    char names[kMaxChoices][kNameLen];
    int count;
    char pending[kMaxChoices][kNameLen];
    int pendingCount;
    bool mappedWith;
    bool replaying;
    // high-shot weight (HC6 / HC7): 1 while the camera plays one of the converted high shots, 0 otherwise, moving
    // between the two over each shot change's transition (shots that clone the previous one keep it)
    const void *lastShot;
    const char *lastShotName;
    float weight, weightFrom, weightTo;
    float anchorOffset;   // HC6 offset applied last update (moves at most kAnchorOffsetStep per update)
    int lastAnchorId;     // HC6 anchor change: the anchor of the last update (-1: none yet)
    bool anchorCut;       // HC6: the current (grind) anchor was taken at once (its change came while a high shot played)
    float lastPos[3], lastVel[3];   // the adjusted anchor of the last update and its velocity
    float carry[3], carryTime;      // the gap at the last (non-grind) anchor change, let go over kCarryTime
    bool anchorChanged;   // HC14: the anchor changed this update; the rig re-derives its trackers (armcollision.cpp)
    const Sk8::Camera::FrameComposer *composer;
    const Sk8::Camera::GameCameraController *controller;   // this manager's camera (set by the anchor update, HC6)
    // off board (the OffBoard mod's states): the weight goes to 0 within kOffBoardBlendTime whatever the shots do
    bool offBoard;
    float offBoardFrom, offBoardTime;
    // re-entry airs (Skate 1's LowAir -> bl_high_air): retail's Reentry states leave with 0.5 s, DefaultAir with 1.0 s
    bool offerReentry;    // the last bl_high_air offer came from LowAir
    bool airFromReentry;  // the current bl_high_air was chosen from LowAir
    // live switch on (HC4): the pivot moves at once and the rig is re-derived around it (HC14); the low shot's side of the
    // transition keeps the camera's elevation through a bias on the rig's requested elevation that goes with (1 - amount)
    bool liveSwitch, liveSwitchPending, liveBiasSet, liveSwitchArmed;
    float liveBias;
};
ManagerRecord gManagers[kMaxManagers];
std::recursive_mutex gLock;   // the camera controllers may update on more than one thread

ManagerRecord *RecordOf(Sk8::Camera::ShotManager *manager)
{
    for (int i = 0; i < kMaxManagers; ++i)
        if (gManagers[i].manager == manager)
            return &gManagers[i];
    for (int i = 0; i < kMaxManagers; ++i)
        if (gManagers[i].manager == NULL)
        {
            memset(&gManagers[i], 0, sizeof(gManagers[i]));
            gManagers[i].manager = manager;
            gManagers[i].lastAnchorId = -1;
            return &gManagers[i];
        }
    return NULL;
}
} // namespace

const char *ShotNameFor(const char *name, Sk8::Camera::ShotManager *manager)
{
    std::lock_guard<std::recursive_mutex> guard(gLock);
    ManagerRecord *r = (manager != NULL && name != NULL) ? RecordOf(manager) : NULL;
    if (r != NULL && !r->replaying && r->pendingCount < kMaxChoices)
    {
        strncpy(r->pending[r->pendingCount], name, kNameLen - 1);
        r->pending[r->pendingCount][kNameLen - 1] = 0;
        ++r->pendingCount;
    }
    const char *mapped = ShotName(name, manager != NULL ? manager->GetShotDatabase() : NULL);
    if (r != NULL && mapped != NULL && _stricmp(mapped, "bl_high_air") == 0)
        r->offerReentry = _stricmp(name, "LowAir") == 0;
    // Skate 3's high graph picks its LowOllie state (the chase framing kept through the air) only for a low hop:
    // cameragraph_high.xml LowOllie = PredictedAirTime > 0.2 and PredictedMaxHeight < 1.0 and PredictedLandingHeight > -0.5
    // (and LaunchInclineAngle > -3); Skate 1's graph for max height < 1.5 and landing > -2.0. Off a 1 m funbox (kk1: 0.73 s
    // of air, landing below the take-off) Skate 1 kept the chase framing (-10 deg all through the air) where Skate 3's
    // DefaultAir framed the kicker air with bl_high_air (fb2: -14 -> -36 deg). While on, a LowOllie Skate 3's conditions
    // reject is offered as bl_high_air.
    if (r != NULL && r->controller != NULL && name != NULL && _stricmp(name, "LowOllie") == 0 && gDataLoaded && sk8mods::Enabled(kName) &&
        manager->GetShotDatabase() != NULL && manager->GetShotDatabase()->FindShot("bl_high_air") != NULL)
    {
        const Sk8::Camera::GameCameraController *c = r->controller;
        const bool trajValid = c->GetPhysOut()->GetAir()->GetIsTrajValid();
        const float airTime = trajValid ? c->GetPhysOut()->GetAir()->GetTrajTotalTime() : 0.0f;
        const bool lowOllie = airTime > 0.2f && c->GetTrajectoryHeight() < 1.0f && c->GetTrajectoryLandingHeight() > -0.5f;
        if (!lowOllie)
            mapped = "bl_high_air";
    }
    // (sk83's high GrindingDefault offered both side shots on every grind; retail's offers high_grind, and its ledge states
    // one side each, as kShotMap does.)
    return mapped;
}

float TransitionTime(Sk8::Camera::ShotManager *manager, const Sk8::Camera::ShotDefinition *previous, const Sk8::Camera::ShotDefinition *next, float duration)
{
    // Skate 3's high graph leaves its states with transitionOut: Air (DefaultAir) 1.0 s, LowOllie 0.5 s, the grinds 0.3 s
    // (retail; sk83 0). Skate 1's Air / Grind states set none, so the next shot's own time applied (bl_high_chase 2.0 s
    // after every landing).
    static int trace = -1;   // HIGHCAM_TRACE=1: every shot change (bring-up evidence)
    if (trace < 0)
        trace = getenv("HIGHCAM_TRACE") ? 1 : 0;
    if (trace)
        sk8pc::Logf("[highcam] shot %s -> %s (%.2f s)\n", previous ? previous->GetName() : "-", next ? next->GetName() : "-", duration);
    if (previous == NULL || next == NULL || !gDataLoaded || !sk8mods::Enabled(kName))
        return duration;
    const char *from = previous->GetName();
    if (from == NULL)
        return duration;
    // Skate 1's graph enters Air with BL_Air (-> bl_high_air) and picks its LowOllie substate one update later; LowOllie
    // clones the camera as it is then (UsePreviousShot). Skate 3's graph picks LowOllie in the same frame, so its camera
    // keeps the chase framing through a low ollie (ho83: pitch -13.9 all through the air). With bl_high_air cut in for
    // that one update the clone was the air framing (arm 3 m, framing -10 deg) and the landing blended 2 s back from it
    // (hom1: pitch -30 deg after the landing). Entering bl_high_air from the ground therefore blends over 0.25 s (a real
    // air converges in a quarter second), and leaving LowOllie takes Skate 3's LowOllie transitionOut, 0.5 s.
    const char *to = next->GetName();
    std::lock_guard<std::recursive_mutex> guard(gLock);
    ManagerRecord *r = manager != NULL ? RecordOf(manager) : NULL;
    const bool fromReentry = r != NULL && r->airFromReentry;
    if (r != NULL && to != NULL && _stricmp(to, "bl_high_air") == 0)
        r->airFromReentry = r->offerReentry;
    if (to != NULL && _stricmp(to, "bl_high_air") == 0 && _stricmp(from, "bl_high_chase") == 0)
        return 0.25f;
    if (_stricmp(from, "LowOllie") == 0)
        return 0.5f;
    // retail: Air/Reentry/ShortAir, LowAir and SpineTransfer leave with 0.5 s, Air/DefaultAir with 1.0 s
    if (_stricmp(from, "bl_high_air") == 0)
        return fromReentry ? 0.5f : 1.0f;
    if (_stricmp(from, "high_air") == 0 || _stricmp(from, "high_bigair") == 0)
        return 1.0f;
    // retail's grind states: GrindingLedgeLeft / Right (high_grind_left / right) in 1.0 s, GrindingDefault (high_grind)
    // in 0.5 s, all out 0.3 s (sk83: out 0). Skate 1 has no GrindingStop camera state (retail: stop_grind, out 0).
    if (_stricmp(from, "high_grind_left") == 0 || _stricmp(from, "high_grind_right") == 0 || _stricmp(from, "high_grind") == 0)
        return 0.3f;
    if (to != NULL && (_stricmp(to, "high_grind_left") == 0 || _stricmp(to, "high_grind_right") == 0))
        return 1.0f;
    if (to != NULL && _stricmp(to, "high_grind") == 0)
        return 0.5f;
    return duration;
}

namespace {
/// The shots the overlay converted (ReadShotNames; not e.g. the OffBoard mod's off-board shots): they keep Skate 3's arm /
/// framing values and need Skate 3's pivot (HC6) and reference offset (HC7).
bool IsConvertedHighShot(const char *name)
{
    if (name == NULL)
        return false;
    for (int i = 0; i < gNumShotNames; ++i)
        if (_stricmp(name, gShotNames[i]) == 0)
            return true;
    return false;
}

void UpdateWeight(ManagerRecord *r, Sk8::Camera::ShotManager *manager, bool offBoard, float dT)
{
    const Sk8::Camera::ShotInstance *current = manager->GetCurrentShot();
    const char *name = current != NULL ? current->GetName() : NULL;
    const float previous = r->weight;
    const bool shotChanged = (const void *)current != r->lastShot || name != r->lastShotName;
    if (shotChanged)
    {
        r->weightFrom = r->weight;
        if (offBoard)
            r->weightTo = 0.0f;
        else if (current != NULL && current->GetToggleParameterValue(Sk8::Camera::UsePreviousShot))
            r->weightTo = r->weight;   // LowOllie, re-entry, grind exit: they clone the framing as it is
        else
            r->weightTo = (gDataLoaded && IsConvertedHighShot(name)) ? 1.0f : 0.0f;
        if (r->liveSwitchArmed && !offBoard && r->weightFrom <= 0.0f && r->weightTo >= 1.0f)
        {
            r->liveSwitch = r->liveSwitchPending = true;
            r->liveBiasSet = false;
        }
        r->liveSwitchArmed = false;
        r->lastShot = current;
        r->lastShotName = name;
    }
    else
        r->liveSwitchArmed = false;
    float amount = 1.0f;
    if (current != NULL && manager->GetTransitionDuration() > 0.0f)
        amount = manager->GetInterpolationAmount();
    r->weight = r->weightFrom + (r->weightTo - r->weightFrom) * amount;
    if (r->liveSwitch)
    {
        if (offBoard || !sk8mods::Enabled(kName) || amount >= 1.0f || r->weightTo < 1.0f)
            r->liveSwitch = r->liveSwitchPending = r->liveBiasSet = false;
        else if (r->weight < 1e-4f)
            r->weight = 1e-4f;   // the rig runs the high-shot hooks from the switch on (HC10 / HC14)
    }
    // Off board the camera is the OffBoard mod's (Skate 3's off-board camera, which no high setting changes): the
    // high shot's pivot / reference offsets blend out with the shot transition into the off-board shot (offboard_ground:
    // 1.0 s), so the arm hooks hand over when that transition ends, as on any shot change. An off-board shot that clones
    // the previous one (offboard_low_air / offboard_air after an air dismount) or one without a transition would keep
    // them: from then on they let go within kOffBoardBlendTime (an S curve). Nothing of High Cam is left once off board.
    // (A 0.5 s cap on every dismount handed the arm over mid-transition: a 0.74 m camera step, tc2.)
    const float kOffBoardBlendTime = 0.5f;
    static int trace = -1;   // HIGHCAM_TRACE=1: the off-board blend-out
    if (trace < 0)
        trace = getenv("HIGHCAM_TRACE") ? 1 : 0;
    if (offBoard)
    {
        if (!r->offBoard)
        {
            r->offBoard = true;
            r->offBoardTime = -1.0f;   // the time blend has not started
            r->weightFrom = r->weight;
            r->weightTo = 0.0f;
            if (trace && r->weight > 0.0f)
                sk8pc::Logf("[highcam] off board: manager %p high-shot weight %.3f -> 0\n", (void *)manager, r->weight);
        }
        const bool followsShot = current != NULL && manager->GetTransitionDuration() > 0.0f && amount < 1.0f &&
                                 !current->GetToggleParameterValue(Sk8::Camera::UsePreviousShot);
        // the time blend starts when the shots would not take the weight to 0 smoothly: a cloned / instant off-board
        // shot (a shot change that drops it at once) or one that keeps it; a transition that just ended is already at 0
        if (!followsShot && (r->offBoardTime >= 0.0f || (previous > 0.0f && (r->weight > 0.0f || shotChanged))))
        {
            if (r->offBoardTime < 0.0f)
            {
                r->offBoardTime = 0.0f;
                r->offBoardFrom = previous;
            }
            r->offBoardTime += dT;
            const float s = r->offBoardTime >= kOffBoardBlendTime ? 1.0f : r->offBoardTime / kOffBoardBlendTime;
            r->weight = r->offBoardFrom * (1.0f - s * s * (3.0f - 2.0f * s));
            if (trace && r->offBoardTime >= kOffBoardBlendTime && r->offBoardTime - dT < kOffBoardBlendTime)
                sk8pc::Logf("[highcam] off board: manager %p high-shot weight 0 (time blend %.3f s)\n", (void *)manager, r->offBoardTime);
        }
    }
    else
        r->offBoard = false;
}
} // namespace

void AdjustAnchor(Sk8::Camera::GameCameraController *controller, int anchorId, const rw::math::vpu::Vector3 &up,
                  const rw::math::vpu::Vector3 &anchorPointPos, float dT, bool &teleported,
                  rw::math::vpu::Vector3 &anchorPos)
{
    // (a) The arm pivot. Skate 3 (measured: standing 0.3 m above the deck; riding up a quarter pipe the camera stays 2.9 m
    // back / 1.4 m up from the near-vertical deck, eqp1) hangs the arm 0.3 m along the board's up axis; Skate 1 hangs it
    // 0.5 m (the skateboard anchor) + the rig YOffset 0.5 m along the skeleton root's up axis. A compensation of the arm
    // (world frame) only holds on flat ground: up a transition the up axis turns towards the camera and the camera sat
    // 0.7 m too low and too far back (hdm1: 0.74 m above the deck, pitch +4 deg at take-off; Skate 3 1.42 m, -23 deg).
    // The offset only belongs to the board anchors and moves at most 0.7 m over 0.2 s (an instant change on the air ->
    // board anchor switch entered the anchor velocity and threw the camera 3 m for an update, hdm5).
    const float kAnchorOffsetStep = 0.7f / 12.0f;
    // (b) The anchor change. Skate 3's CameraMan::UpdateRigSubjectMatrix (0x830F63B8), when the shot's anchor differs
    // from the last one, takes the new anchor without a velocity (UpdateAnchor with dT 0) and flags the rig; the rig
    // (Iris::Rig::UpdateAnchorChange 0x830F74D0) then re-derives heading, elevation and arm length from the camera
    // position to the new anchor and sets its trackers to them at once: the camera stays where it is and the shot's
    // smoothing takes it to the new framing. Skate 1 moves its anchor with a fixed table (GetAnchorTransitionTime): the
    // skateboard / air -> hips change of bl_high_air is a cut (a 0.60 m camera step on the quarter-pipe take-off, hdm7;
    // Skate 3 eqp1 at most 0.08 m), the air -> grind change a 0.5 s S curve. That blend starts from the last anchor,
    // which already holds the pivot offset (a), so the offset counted twice at its start: with the camera re-derived
    // from the new anchor (HC14), the grind anchor sank 1.4 m below the deck and rose back over the 0.5 s, and the
    // reference height (5 % per update in a grind) took the camera down with it (gr10: 1.09 m above the deck at +20
    // updates, Skate 3 rl3 1.52). As Skate 3, a change to the grind anchor while a high shot plays takes the new anchor point at once and
    // keeps the anchor velocity (teleported: Skate 1 then leaves it); the change is flagged for HC14 in the rig's
    // positioner update (armcollision.cpp ApplyAnchorChange; sessions 11-16 carried the gap instead, which kept the air
    // arm into a grind). Other changes keep the carry: done the Skate 3 way the 1 m kicker take-off lost ~4 deg of pitch
    // (kk5 -31 deg in the air, kk2 -35, Skate 3 fb2 -36), not investigated further.
    if (!gDataLoaded || controller == NULL)
        return;
    std::lock_guard<std::recursive_mutex> guard(gLock);
    ManagerRecord *r = RecordOf(controller->GetShotManager());
    if (r == NULL)
        return;
    r->composer = &controller->GetFrameComposer();
    r->controller = controller;
    // An Anchor-0 shot hangs from the skateboard anchor on the ground, the air anchor (COM) while the trajectory is valid
    // and the grind anchor in a grind (GameCameraController::UpdateAnchor); the pivot offset applies to all three (session
    // 8's arm compensation did too: a standing ollie keeps Skate 3's framing, hom5 vs ho83).
    typedef Sk8::Camera::GameCameraController GCC;
    const bool boardAnchor = anchorId == GCC::AP_SKATEBOARD || anchorId == GCC::AP_AIR || anchorId == GCC::AP_GRIND;
    const float target = boardAnchor ? -0.7f * (r->liveSwitch ? 1.0f : r->weight) : 0.0f;
    const float d = target - r->anchorOffset;
    r->anchorOffset += d > kAnchorOffsetStep ? kAnchorOffsetStep : (d < -kAnchorOffsetStep ? -kAnchorOffsetStep : d);
    // (c) High Cam switched on live: the low shot's camera hangs from Skate 1's pivot (1.0 m up) at a negative elevation
    // (-16 deg standing); blending its angles towards the high shot's while the pivot sank and the arm grew took the camera
    // down to 0.13 m above the deck, pitched up 18 deg (tog3, session 31), where retail, whose low camera already hangs
    // from the 0.3 m pivot at +7 deg, rises steadily (hi6: 0.52 -> 1.80 m). Here the pivot moves at once and the rig is
    // re-derived around it as at an anchor change (HC14: the camera stays, its elevation from the new pivot, +7 deg), and
    // the low shot's side of the transition keeps that elevation (ElevationCorrection: a bias with (1 - amount)).
    if (r->liveSwitchPending && boardAnchor && !teleported && dT > 0.0f)
    {
        r->liveSwitchPending = false;
        r->anchorOffset = target;
        r->anchorChanged = true;
        teleported = true;
        r->carryTime = 0.5f;
    }
    const float kCarryTime = 0.5f;
    if (teleported || dT <= 0.0f)
        r->carryTime = kCarryTime;
    if (r->lastAnchorId >= 0 && anchorId != r->lastAnchorId)
    {
        r->anchorCut = r->weight > 0.0f && anchorId == GCC::AP_GRIND;
        if (r->anchorCut && !teleported && dT > 0.0f)
        {
            r->anchorChanged = true;
            teleported = true;
            r->carryTime = kCarryTime;
        }
        else if (!teleported && dT > 0.0f && r->weight > 0.0f)
        {
            // the other changes keep sessions 11-16's carry: the gap is let go over kCarryTime with an S curve
            for (int i = 0; i < 3; ++i)
                r->carry[i] = r->lastPos[i] + r->lastVel[i] * dT -
                              (static_cast<float>(i == 0 ? anchorPos.GetX() : (i == 1 ? anchorPos.GetY() : anchorPos.GetZ())) +
                               static_cast<float>(i == 0 ? up.GetX() : (i == 1 ? up.GetY() : up.GetZ())) * r->anchorOffset);
            r->carryTime = 0.0f;
        }
    }
    r->lastAnchorId = anchorId;
    const rw::math::vpu::Vector3 &from = r->anchorCut ? anchorPointPos : anchorPos;
    float pos[3] = {
        static_cast<float>(from.GetX()) + static_cast<float>(up.GetX()) * r->anchorOffset,
        static_cast<float>(from.GetY()) + static_cast<float>(up.GetY()) * r->anchorOffset,
        static_cast<float>(from.GetZ()) + static_cast<float>(up.GetZ()) * r->anchorOffset,
    };
    if (r->carryTime < kCarryTime)
    {
        const float s = 0.5f - 0.5f * cosf(3.14159265f * (r->carryTime / kCarryTime));   // 0 -> 1, S curve
        for (int i = 0; i < 3; ++i)
            pos[i] += r->carry[i] * (1.0f - s);
        r->carryTime += dT;
    }
    for (int i = 0; i < 3; ++i)
    {
        r->lastVel[i] = (!teleported && dT > 0.0f) ? (pos[i] - r->lastPos[i]) / dT : 0.0f;
        r->lastPos[i] = pos[i];
    }
    anchorPos.Set(pos[0], pos[1], pos[2]);
}

void AdjustReferencePoints(const Sk8::Camera::FrameComposer *composer, const Sk8::Physics::PhysOut *physOut,
                           rw::math::vpu::Vector3 &boardPos, rw::math::vpu::Vector3 &grindPos)
{
    // Retail Skate 3 frames the deck (Iris subject SkateboardPosition) + ReferenceBoardOffset (1.0 m on every high shot)
    // along the up axis (FrameComposer::CalculateReferencePoint 0x82E01070). Skate 1 frames the deck too, but keeps it on
    // the ground from rising above the last ground position, which put the look-at point ~5 cm below the deck: standing,
    // the camera stood where retail's does (2.60 m back, 1.80 m up) but pitched -15.2 deg against retail's -14.1 (=
    // atan(0.80 / 2.60) less the 3 deg FramingPitch: retail looks at the deck + 1.0 exactly). Session 31.
    if (!gDataLoaded || composer == NULL || physOut == NULL)
        return;
    float w = 0.0f;
    {
        std::lock_guard<std::recursive_mutex> guard(gLock);
        for (int i = 0; i < kMaxManagers; ++i)
            if (gManagers[i].manager != NULL && gManagers[i].composer == composer)
                w = gManagers[i].weight;
    }
    if (w <= 0.0f)
        return;
    const rw::math::vpu::VecFloat vw(w);
    const rw::math::vpu::Vector3 deckLift = (physOut->GetSkateboardReckoning()->GetDeckPosition() - boardPos) * vw;
    const rw::math::vpu::Vector3 offset = physOut->GetSystemReckoning()->GetUpVector() * vw;
    if (!physOut->GetGrinds()->GetIsGrinding())
        grindPos = grindPos + deckLift;   // outside grinds the grind point is the board point
    boardPos = boardPos + deckLift + offset;
    grindPos = grindPos + offset;
}

float BlendSpeed(const char *shotName, Sk8::Camera::Rig *rig, float speed)
{
    // Retail's blend type 1 (ShotManager2 blend value): |rig velocity . subject forward| in 3D (sk83 and Skate 1: the
    // horizontal subject speed). bl_high_chase_down blends its slow / fast leaves on it (8..15 m/s).
    if (!gDataLoaded || rig == NULL || !sk8mods::Enabled(kName) || !IsConvertedHighShot(shotName))
        return speed;
    const rw::math::vpu::Vector3 v = rig->GetSubjectVelocity();
    const rw::math::vpu::Vector3 z = rig->GetSubjectMatrix().GetZ();
    return fabsf(static_cast<float>(rw::math::vpu::Dot(v, z)));
}

namespace {
ManagerRecord *RecordOfRig(const Sk8::Camera::Rig *rig)
{
    for (int i = 0; i < kMaxManagers; ++i)
        if (gManagers[i].manager != NULL && gManagers[i].controller != NULL &&
            const_cast<Sk8::Camera::GameCameraController *>(gManagers[i].controller)->GetRig() == rig)
            return &gManagers[i];
    return NULL;
}
} // namespace

bool LiveSwitchAnchorChange(const Sk8::Camera::Rig *rig)
{
    std::lock_guard<std::recursive_mutex> guard(gLock);
    const ManagerRecord *r = RecordOfRig(rig);
    return r != NULL && r->liveSwitch && !r->liveBiasSet;
}

void SetLiveSwitchBias(const Sk8::Camera::Rig *rig, float bias)
{
    std::lock_guard<std::recursive_mutex> guard(gLock);
    ManagerRecord *r = RecordOfRig(rig);
    if (r == NULL || !r->liveSwitch)
        return;
    r->liveBias = bias;
    r->liveBiasSet = true;
    static int trace = -1;
    if (trace < 0)
        trace = getenv("HIGHCAM_TRACE") ? 1 : 0;
    if (trace)
        sk8pc::Logf("[highcam] live switch: rig re-derived around the high pivot, elevation bias %.1f deg\n", bias * 57.29578f);
}

float LiveSwitchBias(const Sk8::Camera::Rig *rig)
{
    std::lock_guard<std::recursive_mutex> guard(gLock);
    ManagerRecord *r = RecordOfRig(rig);
    if (r == NULL || !r->liveSwitch || !r->liveBiasSet)
        return 0.0f;
    const float amount = r->manager->GetTransitionDuration() > 0.0f ? r->manager->GetInterpolationAmount() : 1.0f;
    return r->liveBias * (1.0f - amount);
}

float LookStickUpDown(const Sk8::Camera::Rig *rig)
{
    // Iris::Subject::GetLookStickPosition (retail 0x82DFD838, subject +480): the right stick. Skate 1: the actor's input.
    const Sk8::Actor *actor = NULL;
    {
        std::lock_guard<std::recursive_mutex> guard(gLock);
        const ManagerRecord *r = RecordOfRig(rig);
        actor = r != NULL ? r->controller->GetActor() : NULL;
    }
    Sk8::Input::InputSK8 *input = actor != NULL ? const_cast<Sk8::Actor *>(actor)->GetInput() : NULL;
    return input != NULL ? input->getRightAnalogStickUDValue() : 0.0f;
}

float HighShotWeightOfRig(const Sk8::Camera::Rig *rig)
{
    if (!gDataLoaded || rig == NULL)
        return 0.0f;
    std::lock_guard<std::recursive_mutex> guard(gLock);
    for (int i = 0; i < kMaxManagers; ++i)
        if (gManagers[i].manager != NULL && gManagers[i].controller != NULL &&
            const_cast<Sk8::Camera::GameCameraController *>(gManagers[i].controller)->GetRig() == rig)
            return gManagers[i].weight;
    return 0.0f;
}

void ReferenceHeight(const Sk8::Camera::Rig *rig, float targetHeight, bool blending, float &referenceHeight)
{
    if (blending || targetHeight > 1e30f || referenceHeight > 1e30f)   // MAX_FLOAT: not set yet
        return;
    float w = HighShotWeightOfRig(rig);
    {
        // the live switch moves the pivot at once (AdjustAnchor (c)): the reference height too
        std::lock_guard<std::recursive_mutex> guard(gLock);
        const ManagerRecord *r = RecordOfRig(rig);
        if (r != NULL && r->liveSwitch)
            w = 1.0f;
    }
    if (w > 0.0f)
        referenceHeight += (targetHeight - referenceHeight) * w;
}

bool TakeAnchorChange(const Sk8::Camera::Rig *rig)
{
    if (!gDataLoaded || rig == NULL)
        return false;
    std::lock_guard<std::recursive_mutex> guard(gLock);
    for (int i = 0; i < kMaxManagers; ++i)
        if (gManagers[i].manager != NULL && gManagers[i].controller != NULL &&
            const_cast<Sk8::Camera::GameCameraController *>(gManagers[i].controller)->GetRig() == rig)
        {
            const bool changed = gManagers[i].anchorChanged;
            gManagers[i].anchorChanged = false;
            return changed;
        }
    return false;
}

bool SkaterOffBoard(const Sk8::Physics::PhysOut *physOut)
{
    // physics states 800.. are the OffBoard mod's (Skate 1 has none), so this is false without that mod
    return physOut != NULL && static_cast<int>(physOut->GetState()->GetPhysicsState()) >= 800;
}

void UpdateShotManager(Sk8::Camera::ShotManager *manager, Sk8::Camera::GameCameraController *controller, float dT)
{
    // Test runs only: HIGHCAM_TEST_TOGGLE = "s1,s2,..." flips the setting (as the MODS row does) at those seconds after
    // the start, so the live switch can be scripted.
    std::lock_guard<std::recursive_mutex> guard(gLock);
    static const char *toggles = getenv("HIGHCAM_TEST_TOGGLE");
    static int nextToggle = 0;
    if (toggles != NULL)
    {
        const char *t = toggles;
        for (int i = 0; i < nextToggle && t != NULL; ++i)
            t = strchr(t, ',') ? strchr(t, ',') + 1 : NULL;
        static const std::chrono::steady_clock::time_point base = std::chrono::steady_clock::now();
        if (t != NULL && *t && std::chrono::duration<float>(std::chrono::steady_clock::now() - base).count() >= (float)atof(t))
        {
            sk8mods::SetEnabled(kName, (nextToggle % 2) == 0);   // on, off, on, ...
            sk8pc::Logf("[highcam] test toggle -> %s\n", sk8mods::Enabled(kName) ? "on" : "off");
            ++nextToggle;
        }
    }
    ManagerRecord *r = RecordOf(manager);
    if (r == NULL)
        return;
    UpdateWeight(r, manager, controller != NULL && SkaterOffBoard(controller->GetPhysOut()), dT);
    const bool on = gDataLoaded && sk8mods::Enabled(kName);
    if (r->pendingCount > 0)   // a graph state offered new shots since the last update
    {
        memcpy(r->names, r->pending, sizeof(r->names));
        r->count = r->pendingCount;
        r->pendingCount = 0;
        r->mappedWith = on;
        return;
    }
    if (r->count == 0 || r->mappedWith == on)
        return;
    // offered again even when no name maps (e.g. the replay cameras): SetShot keeps a shot that is already current
    r->mappedWith = on;
    // the shot change it makes (SetShot runs UpdateTime, so UpdateWeight sees it at once) into the high shots from none is
    // the live switch on
    r->liveSwitchArmed = on && r->weight <= 0.0f && controller != NULL && !SkaterOffBoard(controller->GetPhysOut());
    r->replaying = true;
    manager->ClearShotChoices();
    for (int i = 0; i < r->count; ++i)
        manager->AddShotChoice(r->names[i]);
    manager->MakeShotChoice(0.0f);
    r->replaying = false;
    r->liveSwitchArmed = false;
    sk8pc::Logf("[highcam] live switch %s: %s -> re-chosen\n", on ? "on" : "off", r->names[0]);
}

} // namespace HighCam
} // namespace Mods
