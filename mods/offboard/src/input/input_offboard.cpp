// input/input_offboard.cpp - hooks H17 (FillIntents) and H18 (PlayerStickInput): the pad -> OffBoard intents and the
// camera-relative left stick off board (MOD_DESIGN 1.8 "Input"; lane E input, lane B2 6 chain).
//
// Both run the ported decomp (src/port/src/game/entity/actiongraphinputlistener.cpp, game/ui/playerui.cpp):
//   H17  ActionGraphInputListener::Fill's OffBoard part (sk83 0x82709F78..0x8270A804 + the helpers 0x827088C0) on a
//        per-player sk83-shape listener ("InputExt": DerivedControllerInput's raw states and the 12 hold timers of
//        0x826FAD08 / 0x826FEC20, the last significant stick direction): OB_Jump, OB_LookAtX/Y, OB_DropBoard /
//        ThrowBoard / RetrieveBoard, OB_DoAirBodyTweak, OB_AirBodyTweakX/Y, NewToggleOffBoardState,
//        ToggleOffBoardState, OB_Sprint, OB_Steer, OB_Mag, OB_MagHeld. Skate 1's Fill already makes Dismount /
//        NewDismount (sk83 0x82708108 is the same mapping) and runs after this, so nothing of Skate 1's is replaced
//        (Intents::Insert keeps the first value). Not made: OB_ObjectMv* (pushing, phase 2) and GrabWorld (its pad
//        source is lane B2 open question 8).
//   H18  PlayerUI::UpdateOffBoardStickInput (sk83 0x82A2FC54): off board (not grabbing, not landing on the deck) the
//        left stick of the pad line is turned into the skater's frame (0x82A2A7F8); in an off-board-started wipeout
//        only into the camera frame (DECISIONS default 7: Skate 1's own wipeouts keep their stick).
// Both do nothing unless Active(), and nothing for a player the mod does not know.

#include "glue/port_prelude.h"
#include "offboard_hooks.h"

#include "entity/actor.h"
#include "entity/intents.h"
#include "entity/SkaterManager.h"
#include "ghost/ghost.h"
#include "glue/mod_state.h"
#include "glue/player.h"
#include "graph/graph_internal.h"
#include "input/inputsk8.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_state.h"
#include "presentation/presentation.h"
#include "scaffold/core/input/paddefs.h"
#include "sk8pc/log.h"
#include "sim/sim.h"

#if defined(SK8_MOD_OFFBOARD_PORT) && SK8_MOD_OFFBOARD_PORT
#include "obshared/entity/actiongraphinputlistener.h"
#include "obshared/ui/playerui.h"
#include "state/skaterintentnames_offboard.h"
#endif

#include <math.h>
#include <stdlib.h>
#include <string.h>

#if defined(SK8_MOD_OFFBOARD_PORT) && SK8_MOD_OFFBOARD_PORT

// ---- the Skate 1 bindings obshared/ui/playerui.h declares -----------------------------------------------------------
namespace Sk8 {
namespace OB {

rw::math::vpu::Matrix44Affine MainCameraView::GetMatrix(bool) const
{
    return ::Sk8::Presentation::Get()->GetCameraPresentation().GetMatrix();
}

namespace PlayerUIDetail {
// Skate 1 ui/PlayerUI.cpp anonymous GetLocalActor (0x8309A138), copied (it is file-local there).
const ::Sk8::Actor *GetLocalActor(int playerIndex)
{
    const ::Sk8::Ghost *ghost = ::Sk8::TheSimulation::Get().GetSkaterManager().GetGhost();
    const ::Sk8::Actor *actor = ::Sk8::TheSimulation::Get().GetSkaterManager().FindByIndex(playerIndex);
    if (ghost != NULL)
        return ghost;
    return actor;
}
} // namespace PlayerUIDetail

} // namespace OB
} // namespace Sk8

namespace Mods {
namespace OffBoard {
namespace {

const float kInputFrameTime = 1.0f / 60.0f;   // Fill's dt (the simulation tick)

/// Per-player input extension (MOD_DESIGN 1.7 "InputExt"): the sk83-shape listener whose OffBoard members Skate 1's
/// ActionGraphInputListener lacks (DerivedControllerInput timers, mOffBoardLastStickDirection, mOffBoardSteerSignificant).
struct InputExt
{
    bool used;
    int playerId;
    ::Sk8::OB::Skater::ActionGraphInputListener listener;
    float worldStickX;   // RETAIL: OB_BipedWorldX / Z of the last Fill
    float worldStickZ;
};
InputExt gInputExt[kMaxPlayers];

InputExt *InputExtFor(int playerId)
{
    for (int i = 0; i < kMaxPlayers; ++i)
        if (gInputExt[i].used && gInputExt[i].playerId == playerId)
            return &gInputExt[i];
    for (int i = 0; i < kMaxPlayers; ++i)
    {
        if (gInputExt[i].used)
            continue;
        InputExt &x = gInputExt[i];
        memset(&x.listener, 0, sizeof(x.listener));
        x.used = true;
        x.playerId = playerId;
        x.worldStickX = x.worldStickZ = 0.0f;
        x.listener.mPlayerId = playerId;
        x.listener.mOffBoardLastStickDirection = rw::math::vpu::Vector3(0.0f, 0.0f, 1.0f);   // sk83 ctor (0x822AB7D0)
        return &x;
    }
    return NULL;
}

/// The intents the log reports the first insert of, and the toggle.
const Util::FastString<36> *const kLoggedIntents[] = {
    &::Sk8::OB::Skater::NewToggleOffBoardStateIntent, &::Sk8::OB::Skater::ToggleOffBoardStateIntent,
    &::Sk8::OB::Skater::OB_SprintIntent,              &::Sk8::OB::Skater::OB_SteerIntent,
    &::Sk8::OB::Skater::OB_MagIntent,                 &::Sk8::OB::Skater::OB_MagHeldIntent,
    &::Sk8::OB::Skater::OB_JumpIntent,                &::Sk8::OB::Skater::OB_LookAtXIntent,
    &::Sk8::OB::Skater::OB_LookAtYIntent,             &::Sk8::OB::Skater::OB_DropBoardIntent,
    &::Sk8::OB::Skater::OB_ThrowBoardIntent,          &::Sk8::OB::Skater::OB_RetrieveBoardIntent,
    &::Sk8::OB::Skater::OB_DoAirBodyTweakIntent,      &::Sk8::OB::Skater::OB_AirBodyTweakXIntent,
    &::Sk8::OB::Skater::OB_AirBodyTweakYIntent,
};
const int kNumLoggedIntents = sizeof(kLoggedIntents) / sizeof(kLoggedIntents[0]);
unsigned int gLoggedIntentMask = 0;

/// (Skate 1 never inserts these names, so one present after FillIntents was inserted by it.)
void LogFirstIntents(int playerId, const ::Sk8::Intents &after)
{
    for (int i = 0; i < kNumLoggedIntents; ++i)
    {
        const unsigned int bit = 1u << i;
        if ((gLoggedIntentMask & bit) != 0)
            continue;
        float value = 0.0f;
        if (!after.HasIntent(*kLoggedIntents[i], value))
            continue;
        gLoggedIntentMask |= bit;
        if (i == 0)
            GraphLog("toggle intent NewToggleOffBoardState fired for the first time (player %d): Y -> dismount / mount",
                     playerId);
        else
        {
            char name[Util::FastString<36>::MAX_SIZE];
            kLoggedIntents[i]->ToUpperString(name);
            GraphLog("first %s intent inserted (player %d, value %.3f)", name, playerId, (double)value);
        }
    }
}

/// DECISIONS default 7: whether the skater was off board when its current wipeout started (tracked per actor from
/// Skate 1's PhysOut_State IsWipingOut: the off-board flag is latched while no wipeout runs).
struct WipeoutOrigin
{
    const ::Sk8::Actor *actor;
    bool offBoardBeforeWipeout;
};
WipeoutOrigin gWipeoutOrigins[kMaxPlayers];

WipeoutOrigin *WipeoutOriginFor(const ::Sk8::Actor *actor, bool create)
{
    for (int i = 0; i < kMaxPlayers; ++i)
        if (gWipeoutOrigins[i].actor == actor)
            return &gWipeoutOrigins[i];
    if (!create)
        return NULL;
    for (int i = 0; i < kMaxPlayers; ++i)
        if (gWipeoutOrigins[i].actor == NULL || FindPlayerByActor(gWipeoutOrigins[i].actor) == NULL)
        {
            gWipeoutOrigins[i].actor = actor;
            gWipeoutOrigins[i].offBoardBeforeWipeout = false;
            return &gWipeoutOrigins[i];
        }
    return NULL;
}

void TrackWipeoutOrigin(const ::Sk8::Actor &actor)
{
    const ::Sk8::Physics::PhysOut *physOut = actor.GetPhysOut();
    if (physOut == NULL)
        return;
    WipeoutOrigin *origin = WipeoutOriginFor(&actor, true);
    if (origin != NULL && !GetPhysOutVar(physOut, State, IsWipingOut))
        origin->offBoardBeforeWipeout = ::Sk8::OB::ActorOB::IsOffboard(actor);
}

/// TEST ONLY (OFFBOARD_TEST_SCRIPT="<dur>[ BTN...][ L=x,y];wait <dur>;..."): player 0's pad from a script clocked by its
/// physics updates (dur in seconds, 60 updates per second, counted from the first update the mod sees), so scripted
/// runs start at the same simulation moment whatever the load time. Buttons A B X Y LB RB LT RT; L / R = left / right stick
/// (x right, y up, raw pad deflection: the dead zone is applied as for the pad; a world direction with
/// OFFBOARD_TEST_WORLDSTICK). Replaces the pad while the script runs.
void ApplyTestScript(int playerIndex, InputDevices::CacheLine &cacheLine)
{
    static const char *script = getenv("OFFBOARD_TEST_SCRIPT");
    static int firstUpdate = -1;
    static int lastStep = -1;
    if (script == NULL || playerIndex != 0)
        return;
    const Player *p = FindPlayerById(0);
    if (p == NULL || p->s1Ppi == NULL)
        return;
    const int now = p->s1Ppi->mUpdateCount;
    if (firstUpdate < 0)
    {
        firstUpdate = now;
        sk8pc::Logf("[offboard] TEST: script starts at update %d\n", now);
    }
    const float t = (now - firstUpdate) / 60.0f;
    float start = 0.0f;
    int index = 0;
    for (const char *s = script; *s; ++index)
    {
        const char *end = strchr(s, ';');
        const size_t len = end ? (size_t)(end - s) : strlen(s);
        char step[128];
        const size_t n = len < sizeof(step) - 1 ? len : sizeof(step) - 1;
        memcpy(step, s, n);
        step[n] = 0;
        s += len + (end ? 1 : 0);
        const bool wait = strncmp(step, "wait ", 5) == 0;
        const float dur = (float)atof(wait ? step + 5 : step);
        if (t >= start + dur)
        {
            start += dur;
            continue;
        }
        for (int i = 0; i < 24; ++i)
            cacheLine.Buttons[i] = 0.0f;
        if (index != lastStep)
        {
            lastStep = index;
            sk8pc::Logf("[offboard] TEST: script step %d '%s' at update %d (%.2f s)\n", index, step, now, t);
        }
        if (wait)
            return;
        static const struct { const char *name; int button; } kButtons[] = {
            {"A", 12}, {"B", 13}, {"X", 14}, {"Y", 15}, {"LB", 8}, {"RB", 9}, {"LT", 10}, {"RT", 11},
            {"DU", 0}, {"DD", 1}, {"DL", 2}, {"DR", 3}};   // D-pad (gestures, session 34)
        for (char *tok = strtok(step, " "); tok; tok = strtok(NULL, " "))
        {
            if ((tok[0] == 'L' || tok[0] == 'R') && tok[1] == '=')
            {
                const int base = tok[0] == 'L' ? 16 : 20;      // kXenonPad_LStickR / kXenonPad_RStickR
                float x = (float)atof(tok + 2);
                const char *c = strchr(tok, ',');
                float y = c ? (float)atof(c + 1) : 0.0f;
                // the values are raw pad deflections (as XInput / the Skate 3 verifier script): the pad's dead zone
                // as Skate 1's MapStick (xenonpad.cpp: length 0.25..0.95 -> 0..1)
                const float len = sqrtf(x * x + y * y);
                float scaled = (len - 0.25f) / 0.7f;
                scaled = scaled < 0.0f ? 0.0f : (scaled > 1.0f ? 1.0f : scaled);
                const float k = len < 0.001f ? 0.0f : scaled / len;
                x *= k;
                y *= k;
                cacheLine.Buttons[base + 0] = x > 0.0f ? x : 0.0f;
                cacheLine.Buttons[base + 1] = x < 0.0f ? -x : 0.0f;
                cacheLine.Buttons[base + 2] = y > 0.0f ? y : 0.0f;
                cacheLine.Buttons[base + 3] = y < 0.0f ? -y : 0.0f;
                continue;
            }
            for (const auto &b : kButtons)
                if (strcmp(tok, b.name) == 0)
                    cacheLine.Buttons[b.button] = 1.0f;
        }
        return;
    }
    if (lastStep != index)
    {
        lastStep = index;
        sk8pc::Logf("[offboard] TEST: script done at update %d (%.2f s)\n", now, t);
    }
}

} // namespace
} // namespace OffBoard
} // namespace Mods

namespace Sk8 {
namespace OB {
namespace ActorOB {
bool WipeoutStartedOffBoard(const ::Sk8::Actor &actor)
{
    const ::Mods::OffBoard::WipeoutOrigin *origin = ::Mods::OffBoard::WipeoutOriginFor(&actor, false);
    return origin != NULL && origin->offBoardBeforeWipeout;
}
} // namespace ActorOB
} // namespace OB
} // namespace Sk8

#endif // SK8_MOD_OFFBOARD_PORT

namespace Mods {
namespace OffBoard {

/// TEST ONLY (OFFBOARD_TEST_CARSPOT, glue/car_trace.cpp): the world stick's yaw offset (0: up = +z).
extern float gTestStickYaw;

/// Trace only (OFFBOARD_TRACE_MOVE, physics_hooks.cpp): player 0's left stick (x right, y up) before / after H18.
float gTraceStick[6] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};

// H17: entity/actiongraphinputlistener.cpp ActionGraphInputListener::Fill, after Skate 1's derived input update.
void FillIntents(int playerId, Sk8::Input::InputSK8 *input, Sk8::Intents &actionGraphIntents)
{
#if defined(SK8_MOD_OFFBOARD_PORT) && SK8_MOD_OFFBOARD_PORT
    if (!Active() || input == NULL)
        return;
    Player *player = FindPlayerById(playerId);
    if (player == NULL || player->actor == NULL)
        return;
    InputExt *ext = InputExtFor(playerId);
    if (ext == NULL)
        return;

    ::Sk8::OB::Skater::ActionGraphInputListener &listener = ext->listener;
    listener.mActor = player->actor;
    // sk83 Fill: DerivedControllerInput::Update(input, dt, false, state == 502, state == 104) (0x826FEC20); the
    // bumper-choice states are on-board / pushing ones the mod does not have.
    listener.mDerivedControllerInput.Update(input, kInputFrameTime, false, false, false);
    const ::Sk8::OB::Skater::DerivedControllerInput::RawControllerInput currInput =
        listener.mDerivedControllerInput.mCurrRawControllerInput;
    listener.FillOffBoardButtonIntents(actionGraphIntents, currInput);           // 0x827088C0
    listener.FillOffBoardToggleSprintSteer(actionGraphIntents, 0u);              // 0x82709F78.. (Actor+0x770: none)

    // RETAIL: the world stick Fill inserts as OB_BipedWorldX / Z (glue/physics_hooks.cpp puts it into the PPI)
    ext->worldStickX = currInput.LStickX;
    ext->worldStickZ = currInput.LStickY;
    if (gLoggedIntentMask != (1u << kNumLoggedIntents) - 1u)
        LogFirstIntents(playerId, actionGraphIntents);
#else
    (void)playerId;
    (void)input;
    (void)actionGraphIntents;
#endif
}

// H18: ui/PlayerUI.cpp PlayerUI::Update, before the pad line is posted to the simulation.
void PlayerStickInput(int playerIndex, InputDevices::CacheLine &cacheLine)
{
#if defined(SK8_MOD_OFFBOARD_PORT) && SK8_MOD_OFFBOARD_PORT
    if (!Active())
        return;
    ApplyTestScript(playerIndex, cacheLine);
    const ::Sk8::Actor *actor = ::Sk8::OB::PlayerUIDetail::GetLocalActor(playerIndex);
    if (actor == NULL || FindPlayerByActor(actor) == NULL)
        return;
    TrackWipeoutOrigin(*actor);
    ::Sk8::OB::PlayerUI ui;
    memset(&ui, 0, sizeof(ui));
    ui.mPlayerIndex = playerIndex;
    // TEST ONLY (OFFBOARD_TEST_WORLDSTICK=1): player 0's left stick is a world direction (up = +z, right = +x), turned
    // into the camera frame here, so scripted runs head the same way whatever the camera does.
    static int worldStick = -1;
    if (worldStick < 0)
        worldStick = getenv("OFFBOARD_TEST_WORLDSTICK") ? 1 : 0;
    if (worldStick && playerIndex == 0)
    {
        const float sx = cacheLine.Buttons[16] - cacheLine.Buttons[17], sy = cacheLine.Buttons[18] - cacheLine.Buttons[19];
        const float mag = sqrtf(sx * sx + sy * sy);
        if (mag > 0.0f)
        {
            const rw::math::vpu::Vector3 cz = ::Sk8::Presentation::Get()->GetCameraPresentation().GetMatrix().GetZ();
            // OFFBOARD_TEST_CARSPOT (glue/car_trace.cpp): after the car-spot teleport, stick up = towards the car
            const float a = atan2f((float)cz.GetX(), (float)cz.GetZ()) - (atan2f(sx, sy) + gTestStickYaw);   // right-handed: stick right = camera yaw - 90
            const float x = mag * sinf(a), y = mag * cosf(a);
            cacheLine.Buttons[16] = x > 0.0f ? x : 0.0f;
            cacheLine.Buttons[17] = x < 0.0f ? -x : 0.0f;
            cacheLine.Buttons[18] = y > 0.0f ? y : 0.0f;
            cacheLine.Buttons[19] = y < 0.0f ? -y : 0.0f;
        }
    }
    if (playerIndex == 0)
    {
        gTraceStick[0] = cacheLine.Buttons[16] - cacheLine.Buttons[17];
        gTraceStick[1] = cacheLine.Buttons[18] - cacheLine.Buttons[19];
        gTraceStick[4] = cacheLine.Buttons[20] - cacheLine.Buttons[21];
        gTraceStick[5] = cacheLine.Buttons[22] - cacheLine.Buttons[23];
    }
    ui.UpdateOffBoardStickInput(cacheLine);   // 0x82A2FC54
    if (playerIndex == 0)
    {
        gTraceStick[2] = cacheLine.Buttons[16] - cacheLine.Buttons[17];
        gTraceStick[3] = cacheLine.Buttons[18] - cacheLine.Buttons[19];
    }
#else
    (void)playerIndex;
    (void)cacheLine;
#endif
}

/// RETAIL: the player's world-space left stick from the last Fill (OB_BipedWorldX / Z); 0 before the first one.
void WorldStick(int playerId, float &x, float &z)
{
    x = z = 0.0f;
    for (int i = 0; i < kMaxPlayers; ++i)
    {
        if (gInputExt[i].used && gInputExt[i].playerId == playerId)
        {
            x = gInputExt[i].worldStickX;
            z = gInputExt[i].worldStickZ;
            return;
        }
    }
}

} // namespace OffBoard
} // namespace Mods
