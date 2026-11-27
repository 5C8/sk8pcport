// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ActionGraphInputListener: turns a player's controller state and input messages into the action graph's intents.

#include "actiongraphinputlistener.h"

#include "actor.h"
#include "intents.h"
#include "generated/eventsys/messages/cmsginputevent.h"
#include "generated/eventsys/messages/cmsginputpattern.h"
#include "generated/eventsys/messages/cmsginputpatternheld.h"
#include "input/gameinputman.h"
#include "rw/core/stdc/string.h"
#include "rw/math/vpu/detail/xbox2/trig_operation_inline.h"
#include "scaffold/core/confman/consolevar.h"
#include "sim/sim.h"
#include "state/content/skaterintentnames.h"

namespace Sk8 {
namespace Skater {

const int ActionGraphInputListener::MAX_EVENT_POOL = 20;

/// Debug override for the board trick an ollie pattern plays: the console variable
/// Controller_SelectATrick/kSelectedTrick picks one of the tricks (or "Nothing", the default), kTrickHeight its height.
namespace AnimBoardTricks {

/// Board trick animation ids (ollie, flips, shuvits, hardflips, laserflips and their 360 versions, then the nollie
/// variants N_*) and the trick height.
enum eAnimBoardTrick
{
    eAnimBoardTrick_Ollie = 0,
    eAnimBoardTrick_Kickflip = 1,
    eAnimBoardTrick_Heelflip = 2,
    eAnimBoardTrick_PopShuvit = 3,
    eAnimBoardTrick_FSPopShuvit = 4,
    eAnimBoardTrick_VarialKickflip = 5,
    eAnimBoardTrick_VarialHeelflip = 6,
    eAnimBoardTrick_Hardflip = 7,
    eAnimBoardTrick_InwardHeelflip = 8,
    eAnimBoardTrick_360PopShuvit = 9,
    eAnimBoardTrick_FS360PopShuvit = 10,
    eAnimBoardTrick_360Flip = 11,
    eAnimBoardTrick_Laserflip = 12,
    eAnimBoardTrick_360Hardflip = 13,
    eAnimBoardTrick_360InwardHeelflip = 14,
    eAnimBoardTrick_Nollie = 15,
    eAnimBoardTrick_N_Kickflip = 16,
    eAnimBoardTrick_N_Heelflip = 17,
    eAnimBoardTrick_N_PopShuvit = 18,
    eAnimBoardTrick_N_FSPopShuvit = 19,
    eAnimBoardTrick_N_VarialKickflip = 20,
    eAnimBoardTrick_N_VarialHeelflip = 21,
    eAnimBoardTrick_N_Hardflip = 22,
    eAnimBoardTrick_N_InwardHeelflip = 23,
    eAnimBoardTrick_N_360PopShuvit = 24,
    eAnimBoardTrick_N_FS360PopShuvit = 25,
    eAnimBoardTrick_N_360Flip = 26,
    eAnimBoardTrick_N_Laserflip = 27,
    eAnimBoardTrick_N_360Hardflip = 28,
    eAnimBoardTrick_N_360InwardHeelflip = 29,
    eAnimBoardTrick_Count = 30,     ///< Number of selectable tricks; as a kSelectedTrick value: "Nothing".
};

/// The trick heights kTrickHeight selects.
enum eAnimBoardTrickHeight
{
    LOW = 0,
    MED = 1,
    HIGH = 2,
};

/// The intent names of the selectable tricks, in kSelectedTrick's order.
static const Util::FastString<36> kAnimBoardTrickName[eAnimBoardTrick_Count] =
{
    "Ollie", "Kickflip", "Heelflip", "PopShuvit", "FSPopShuvit", "VarialKickflip", "VarialHeelflip", "Hardflip",
    "InwardHeelflip", "360PopShuvit", "FS360PopShuvit", "360Flip", "Laserflip", "360Hardflip", "360InwardHeelflip",
    "Nollie", "N_Kickflip", "N_Heelflip", "N_PopShuvit", "N_FSPopShuvit", "N_VarialKickflip", "N_VarialHeelflip",
    "N_Hardflip", "N_InwardHeelflip", "N_360PopShuvit", "N_FS360PopShuvit", "N_360Flip", "N_Laserflip",
    "N_360Hardflip", "N_360InwardHeelflip"
};

static cVarEnumRef kSelectedTrick("Controller_SelectATrick", "kSelectedTrick", "Select A Trick", eAnimBoardTrick_Count,
                                  "Ollie,Kickflip,Heelflip,PopShuvit,FSPopShuvit,VarialKickflip,VarialHeelflip,Hardflip,"
                                  "InwardHeelflip,360PopShuvit,FS360PopShuvit,360Flip,Laserflip,360Hardflip,"
                                  "360InwardHeelflip,Nollie,N_Kickflip,N_Heelflip,N_PopShuvit,N_FSPopShuvit,"
                                  "N_VarialKickflip,N_VarialHeelflip,N_Hardflip,N_InwardHeelflip,N_360PopShuvit,"
                                  "N_FS360PopShuvit,N_360Flip,N_Laserflip,N_360Hardflip,N_360InwardHeelflip,Nothing",
                                  NULL);
static cVarEnumRef kTrickHeight("Controller_SelectATrick", "kTrickHeight", "Trick Height", 2, "LOW, MED, HIGH", NULL);

} // namespace AnimBoardTricks

/**
  \brief Reads this frame's sticks, triggers and buttons from the player's input.
  \param input       The player's input.
  \param useSensors  Unused.
*/
// 0x82A3C368
void DerivedControllerInput::RawControllerInput::Update(Sk8::Input::InputSK8 *input, bool useSensors)
{
    LStickX = input->getGP_LStickXValue();
    LStickY = input->getGP_LStickYValue();
    RStickX = input->getGP_RStickXValue();
    RStickY = input->getGP_RStickYValue();
    LTrigger = input->getGP_LTriggerValue();
    RTrigger = input->getGP_RTriggerValue();
    LStickIn = input->getGP_LStickInState();
    RStickIn = input->getGP_RStickInState();
    LBumper = input->getGP_LBumperState();
    RBumper = input->getGP_RBumperState();
    UDPad = input->getGP_UDPadState();
    DDPad = input->getGP_DDPadState();
    LDPad = input->getGP_LDPadState();
    RDPad = input->getGP_RDPadState();
    XFace = input->getGP_XFaceState();
    YFace = input->getGP_YFaceState();
    AFace = input->getGP_AFaceState();
    BFace = input->getGP_BFaceState();
}

/**
  \brief Moves the current state to the last one and reads the new current state.
  \param input       The player's input.
  \param useSensors  Passed on to RawControllerInput::Update.
*/
// 0x82A3C788
void DerivedControllerInput::Update(Sk8::Input::InputSK8 *input, bool useSensors)
{
    mLastRawControllerInput = mCurrRawControllerInput;
    mCurrRawControllerInput.Update(input, useSensors);
}

/**
  \brief Creates the listener for a player and registers it for the input events, patterns and held patterns the
         game input broadcaster posts.
  \param actor     The skater.
  \param playerId  The player's input index.
*/
// 0x82A56020
ActionGraphInputListener::ActionGraphInputListener(const Sk8::Actor *actor, int playerId)
    : mPlayerId(playerId)
    , mActor(actor)
    , mGenerateHeldPatternIntent(false)
    , mCandidatePatternForHolding(NULL)
    , Ollie("InputPattern", "Ollie", 0.0f)
    , Kickflip("InputPattern", "Kickflip", 0.0f)
    , Heelflip("InputPattern", "Heelflip", 0.0f)
    , N_Kickflip("InputPattern", "N_Kickflip", 0.0f)
    , N_Heelflip("InputPattern", "N_Heelflip", 0.0f)
{
    mInputEventListener = TheSimulation::Get().GetInputManager().GetBroadcaster().AddHandler(
        this, &ActionGraphInputListener::ReceiveInputEventMsg, 0);
    mInputPatternListener = TheSimulation::Get().GetInputManager().GetBroadcaster().AddHandler(
        this, &ActionGraphInputListener::ReceivePatternMsg, 0);
    mInputPatternHeldListener = TheSimulation::Get().GetInputManager().GetBroadcaster().AddHandler(
        this, &ActionGraphInputListener::ReceivePatternHeldMsg, 0);
}

/**
  \brief Unregisters the message handlers (the SmartHandle members do it).
*/
// 0x82A4AC48
ActionGraphInputListener::~ActionGraphInputListener()
{
}

/**
  \brief Drops the events collected so far.
*/
// 0x82A44918
void ActionGraphInputListener::Clear()
{
    mEvents.clear();
}

/**
  \brief Tells whether an event was collected.
  \param event  The event looked for.
  \return       Whether it is among the collected events.
*/
// 0x82A414D0
bool ActionGraphInputListener::HasEvent(const Sk8::ActionGraphEvent &event) const
{
    const EventPool::const_iterator it = eastl::find(mEvents.begin(), mEvents.end(), event);
    return it != mEvents.end();
}

/**
  \brief Reads the player's controller and adds this frame's intents: buttons, triggers, the stick angles and
         magnitudes mapped to turning, crouching, sliding and manuals, then one intent per collected input
         event and pattern.
  \param actionGraphIntents  The intents the action graph evaluates this frame.
*/
// 0x82A576E0
void ActionGraphInputListener::Fill(Sk8::Intents &actionGraphIntents)
{
    Sk8::Input::InputSK8 *input = TheSimulation::Get().GetInputManager().GetInput(mPlayerId);
    mDerivedControllerInput.Update(input, false);
    SK8_MOD_offboard(Mods::OffBoard::FillIntents(mPlayerId, input, actionGraphIntents);)  // MOD(offboard): OffBoard intents (sk83 Fill 0x82709F78..)
    const DerivedControllerInput::RawControllerInput &currInput = mDerivedControllerInput.GetCurrRawControllerInput();

    // Stick angles are measured from the stick's -Y direction, positive towards +X, in (-PI, PI].
    const bool rightStickActive = currInput.RStickX != 0.0f || currInput.RStickY != 0.0f;
    const float rightStickAngle = rightStickActive
        ? (float)rw::math::vpu::ATan2(rw::math::vpu::VecFloat(currInput.RStickX), rw::math::vpu::VecFloat(-currInput.RStickY))
        : 0.0f;
    const float rightStickMag = rightStickActive
        ? (float)rw::math::vpu::Sqrt(rw::math::vpu::VecFloat(currInput.RStickX * currInput.RStickX + currInput.RStickY * currInput.RStickY))
        : 0.0f;

    const bool leftStickActive = currInput.LStickX != 0.0f || currInput.LStickY != 0.0f;
    const float leftStickAngle = leftStickActive
        ? (float)rw::math::vpu::ATan2(rw::math::vpu::VecFloat(currInput.LStickX), rw::math::vpu::VecFloat(-currInput.LStickY))
        : 0.0f;
    const float leftStickMag = leftStickActive
        ? (float)rw::math::vpu::Sqrt(rw::math::vpu::VecFloat(currInput.LStickX * currInput.LStickX + currInput.LStickY * currInput.LStickY))
        : 0.0f;
    const float absLeftStickAngle = rw::math::fpu::Abs(leftStickAngle);

    // D-pad gestures (not while the left bumper is held).
    const bool gestureUp = !currInput.LBumper && mDerivedControllerInput.GetUDPadRise();
    const bool gestureDown = !currInput.LBumper && mDerivedControllerInput.GetDDPadRise();
    const bool gestureLeft = !currInput.LBumper && mDerivedControllerInput.GetLDPadRise();
    const bool gestureRight = !currInput.LBumper && mDerivedControllerInput.GetRDPadRise();

    const bool wipeOutRecover = mDerivedControllerInput.GetAFaceRise() || mDerivedControllerInput.GetXFaceRise();
    const bool newRightPush = mDerivedControllerInput.GetAFaceRise();
    const bool rightPush = currInput.AFace;
    const bool newLeftPush = mDerivedControllerInput.GetXFaceRise();
    const bool leftPush = currInput.XFace;
    const bool leftGroundGrab = currInput.LTrigger == 1.0f;
    const bool rightGroundGrab = currInput.RTrigger == 1.0f;
    const bool leftAirGrab = currInput.LTrigger > 0.0f;
    const bool rightAirGrab = currInput.RTrigger > 0.0f;
    const bool newDismount = mDerivedControllerInput.GetBFaceRise();
    const bool brake = currInput.BFace;
    const bool exitGrind = mDerivedControllerInput.GetXFaceRise() || mDerivedControllerInput.GetAFaceRise() ||
                           mDerivedControllerInput.GetBFaceRise();

    // Turning: the stick's X while it is pushed towards -Y; pulled towards +Y, its magnitude signed by the side,
    // faded out between 2.35 and 3.05 radians from -Y.
    const float signedLeftStickMag = (currInput.LStickX >= 0.0f) ? leftStickMag : -leftStickMag;
    float turn;
    if (currInput.LStickY > 0.0f)
    {
        if (absLeftStickAngle > 3.05f)
        {
            turn = 0.0f;
        }
        else if (absLeftStickAngle > 2.35f)
        {
            turn = signedLeftStickMag * ((3.05f - absLeftStickAngle) * 1.4285713f);   // 1 / (3.05 - 2.35)
        }
        else
        {
            turn = signedLeftStickMag;
        }
    }
    else
    {
        turn = currInput.LStickX;
    }

    // Hard turn: the stick pushed well over to a side (0.91 to 1.39 radians), strongest at 0.91.
    const bool hardTurning = leftStickMag > 0.9f && absLeftStickAngle <= 1.39f && absLeftStickAngle >= 0.91f;
    const float hardTurnAmount = rw::math::fpu::Max((absLeftStickAngle - 1.39f) * -2.0833335f, 0.001f);  // 1 / (0.91 - 1.39)
    const float hardTurn = (leftStickAngle >= 0.0f) ? hardTurnAmount : -hardTurnAmount;
    const float hardTurnCrouch = hardTurning ? rw::math::fpu::Abs(hardTurn * 0.85f) : 0.0f;

    // Crouch: the stick pulled back past 1.92 radians (full at 2.35) or a trigger. The stick's share is multiplied
    // out, so only the triggers set the amount.
    const bool stickCrouching = absLeftStickAngle > 1.92f;
    float stickCrouch;
    if (stickCrouching)
    {
        stickCrouch = (absLeftStickAngle < 2.35f)
            ? (absLeftStickAngle - 1.92f) * 2.3255818f * leftStickMag   // 1 / (2.35 - 1.92)
            : leftStickMag;
    }
    else
    {
        stickCrouch = 0.0f;
    }
    const bool crouching = stickCrouching || currInput.LTrigger > 0.0f || currInput.RTrigger != 0.0f;
    const float crouch = rw::math::fpu::Max(stickCrouch * 0.0f, rw::math::fpu::Max(currInput.LTrigger, currInput.RTrigger));

    // Powerslides: the stick pushed fully between -PI/2 and 2 radians (right) or -2 and PI/2 (left), fading to
    // 0 at +-2; the slide starts within 0.91 radians of -Y.
    const bool leftStickFull = leftStickMag > 0.9f;
    const bool rightSliding = leftStickFull && leftStickAngle < 2.0f && leftStickAngle > -rw::math::fpu::HALF_PI;
    const bool rightSlideStart = leftStickFull && leftStickAngle < 0.91f && leftStickAngle > 0.0f;
    const float rightSlide = rightSliding ? (2.0f - leftStickAngle) * 0.28004956f : 0.0f;   // 1 / (2 + PI/2)
    const bool leftSliding = leftStickFull && leftStickAngle > -2.0f && leftStickAngle < rw::math::fpu::HALF_PI;
    const bool leftSlideStart = leftStickFull && leftStickAngle > -0.91f && leftStickAngle < -0.0f;
    const float leftSlide = leftSliding ? -((leftStickAngle + 2.0f) * 0.28004956f) : 0.0f;

    // Manuals on the right stick's Y; pushed past 0.9 it also brakes, scaled from 0 at 0.9 to 1 at 1.
    float manualBrakeAmount = (rightStickMag - 0.9f) * 9.999998f;                            // 1 / (1 - 0.9)
    if (!(currInput.RStickY > 0.0f))
    {
        manualBrakeAmount = -manualBrakeAmount;
    }
    const bool manualBraking = rightStickMag > 0.9f;
    const float manualBrake = manualBraking ? manualBrakeAmount : 0.0f;
    const bool manualing = currInput.RStickY != 0.0f;
    float manual;
    if (currInput.RStickY > 0.0f)
    {
        manual = rightStickMag;
    }
    else
    {
        manual = (currInput.RStickY < 0.0f) ? -rightStickMag : 0.0f;
    }

    // The left stick's angle measured from +Y instead.
    const float autoPumpAngle = (leftStickAngle >= 0.0f) ? rw::math::fpu::PI - leftStickAngle
                                                         : -rw::math::fpu::PI - leftStickAngle;

    const bool noInput = !(leftStickActive || rightStickActive || currInput.BFace || newRightPush || currInput.AFace ||
                           newLeftPush || currInput.XFace || leftGroundGrab || rightGroundGrab || leftAirGrab ||
                           rightAirGrab);

    if (wipeOutRecover)
        actionGraphIntents.Insert(WipeOutRecoverIntent, 1.0f);
    if (exitGrind)
        actionGraphIntents.Insert(ExitGrindIntent, 1.0f);
    if (gestureDown)
        actionGraphIntents.Insert(GestureDownIntent, 1.0f);
    if (gestureLeft)
        actionGraphIntents.Insert(GestureLeftIntent, 1.0f);
    if (gestureRight)
        actionGraphIntents.Insert(GestureRightIntent, 1.0f);
    if (gestureUp)
        actionGraphIntents.Insert(GestureUpIntent, 1.0f);
    if (leftGroundGrab)
        actionGraphIntents.Insert(LeftGroundGrabIntent, 1.0f);
    if (rightGroundGrab)
        actionGraphIntents.Insert(RightGroundGrabIntent, 1.0f);
    if (leftAirGrab)
        actionGraphIntents.Insert(LeftAirGrabIntent, 1.0f);
    if (rightAirGrab)
        actionGraphIntents.Insert(RightAirGrabIntent, 1.0f);
    if (brake)
        actionGraphIntents.Insert(BrakeIntent, 1.0f);
    if (newRightPush || newLeftPush)
        actionGraphIntents.Insert(NewPushIntent, 1.0f);
    if (rightPush)
    {
        actionGraphIntents.Insert(RightPushIntent, 1.0f);
        actionGraphIntents.Insert(PushingIntent, 1.0f);
    }
    if (leftPush)
    {
        actionGraphIntents.Insert(LeftPushIntent, 1.0f);
        actionGraphIntents.Insert(PushingIntent, 1.0f);
    }
    if (currInput.LStickX != 0.0f)
        actionGraphIntents.Insert(BodySpinIntent, currInput.LStickX);
    if (currInput.RStickX != 0.0f || currInput.RStickY != 0.0f)
    {
        actionGraphIntents.Insert(TweakXIntent, currInput.RStickX);
        actionGraphIntents.Insert(TweakYIntent, currInput.RStickY);
    }
    if (rightStickMag != 0.0f)
    {
        actionGraphIntents.Insert(BoardAdjustAngleIntent, rightStickAngle);
        actionGraphIntents.Insert(BoardAdjustMagIntent, rightStickMag);
    }
    if (currInput.LStickX != 0.0f)
        actionGraphIntents.Insert(KickTurnIntent, currInput.LStickX);
    if (-currInput.LStickX != 0.0f)
        actionGraphIntents.Insert(GrindBalanceXIntent, -currInput.LStickX);
    if (rightStickActive)
    {
        actionGraphIntents.Insert(AnticMagIntent, rightStickMag);
        actionGraphIntents.Insert(AnticAngleIntent, rightStickAngle);
    }
    if (leftStickActive)
    {
        actionGraphIntents.Insert(AutoPumpAngleIntent, autoPumpAngle);
        actionGraphIntents.Insert(AutoPumpMagIntent, leftStickMag);
    }
    if (noInput)
        actionGraphIntents.Insert(NoInputIntent, 1.0f);
    if (hardTurning)
    {
        actionGraphIntents.Insert(HardTurnCrouchIntent, hardTurnCrouch);
        actionGraphIntents.Insert(HardTurnIntent, hardTurn);
    }
    if (crouching)
        actionGraphIntents.Insert(CrouchIntent, crouch);
    if (brake)
    {
        actionGraphIntents.Insert(DismountIntent, 1.0f);
        if (newDismount)
            actionGraphIntents.Insert(NewDismountIntent, 1.0f);
    }
    if (turn != 0.0f)
        actionGraphIntents.Insert(TurnIntent, turn);
    if (rightSlideStart)
        actionGraphIntents.Insert(RightSlideStartIntent, 1.0f);
    if (leftSlideStart)
        actionGraphIntents.Insert(LeftSlideStartIntent, 1.0f);
    if (leftSlide != 0.0f)
        actionGraphIntents.Insert(LeftSlideIntent, leftSlide);
    if (rightSlide != 0.0f)
        actionGraphIntents.Insert(RightSlideIntent, rightSlide);
    if (manualing)
        actionGraphIntents.Insert(ManualIntent, manual);
    if (manualBraking)
        actionGraphIntents.Insert(ManualBrakeIntent, manualBrake);

    // A flip pattern was held (ReceivePatternHeldMsg): one hold intent.
    if (mGenerateHeldPatternIntent)
    {
        actionGraphIntents.Insert(HoldPatternIntent, 1.0f);
        mGenerateHeldPatternIntent = false;
    }

    // The input events and patterns received since the last Clear: each one's name is an intent.
    for (EventPool::const_iterator it = mEvents.begin(), end = mEvents.end(); it != end; ++it)
    {
        const Sk8::ActionGraphEvent &event = *it;
        switch (event.GetEventId())
        {
        case Sk8::ActionGraphEvent::InputEvent:
            actionGraphIntents.Insert(Sk8::Input::EnumTraits<Sk8::Input::eInputEvent>::GetString(event.GetInputEvent()),
                                      1.0f);
            break;

        case Sk8::ActionGraphEvent::InputPattern:
            if (event == Ollie && AnimBoardTricks::kSelectedTrick != AnimBoardTricks::eAnimBoardTrick_Count)
            {
                // Debug: an ollie plays the trick selected on the console instead.
                actionGraphIntents.Insert(TrickIntent, 1.0f);
                actionGraphIntents.Insert(AnimBoardTricks::kAnimBoardTrickName[AnimBoardTricks::kSelectedTrick], 1.0f);
                switch (AnimBoardTricks::kTrickHeight)
                {
                case AnimBoardTricks::LOW:
                    actionGraphIntents.Insert(TrickHeightIntent, 0.0f);
                    break;
                case AnimBoardTricks::MED:
                    actionGraphIntents.Insert(TrickHeightIntent, 0.5f);
                    break;
                default:
                    actionGraphIntents.Insert(TrickHeightIntent, 1.0f);
                    break;
                }
            }
            else
            {
                const char *patternName = event.GetPatternName();
                actionGraphIntents.Insert(TrickIntent, 1.0f);
                actionGraphIntents.Insert(patternName, 1.0f);
                actionGraphIntents.Insert(GestureSpeedIntent, event.GetPatternSpeed());
            }
            break;
        }
    }
}

/**
  \brief Collects an input event of this listener's player.
  \param msg  The input event message.
*/
// 0x82A52920
void ActionGraphInputListener::ReceiveInputEventMsg(const cMsgInputEvent &msg)
{
    if (msg.GetInputIndex() == mPlayerId)
    {
        mEvents.push_back(Sk8::ActionGraphEvent(Sk8::ActionGraphEvent::InputEvent, msg.GetInputEvent()));
    }
}

/**
  \brief Collects an input pattern of this listener's player; a kickflip or heelflip (regular or nollie) becomes
         the candidate a held-pattern message can match.
  \param msg  The input pattern message.
*/
// 0x82A529D0
void ActionGraphInputListener::ReceivePatternMsg(const cMsgInputPattern &msg)
{
    if (msg.GetInputIndex() == mPlayerId)
    {
        const Sk8::ActionGraphEvent agEvent(msg.GetMatch());
        mEvents.push_back(agEvent);

        if (agEvent == Kickflip || agEvent == Heelflip || agEvent == N_Kickflip || agEvent == N_Heelflip)
        {
            mCandidatePatternForHolding = msg.GetMatch().pattern->GetName();
        }
    }
}

/**
  \brief A pattern of this listener's player is held: when it is the candidate flip, the next Fill adds the hold
         intent.
  \param msg  The held pattern message.
*/
// 0x82A3C7C0
void ActionGraphInputListener::ReceivePatternHeldMsg(const cMsgInputPatternHeld &msg)
{
    if (msg.GetInputIndex() == mPlayerId && mCandidatePatternForHolding != NULL &&
        rw::core::stdc::StringNoCaseCompare(msg.GetPatternName(), mCandidatePatternForHolding) == 0)
    {
        mGenerateHeldPatternIntent = true;
    }
}

} // namespace Skater
} // namespace Sk8
