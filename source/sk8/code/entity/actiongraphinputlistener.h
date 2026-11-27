// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ActionGraphInputListener: turns a player's controller input and Hermes input messages into action graph events.

#ifndef ENTITY_ACTIONGRAPHINPUTLISTENER_H
#define ENTITY_ACTIONGRAPHINPUTLISTENER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "actiongraphevent.h"
#include "eventsys/runtime/hermes.h"
#include "xcore/containers/xfixed_vector.h"
#include "anim/posebufferext.h"
#include "EASTL/fixed_vector.h"
#include "entity/iskatermotiongraph.h"
#include "rw/math/vpu/matrix44affine.h"
#include "xcore/containers/xcontainer_common.h"

class cMsgInputEvent;
class cMsgInputPattern;
class cMsgInputPatternHeld;

namespace Sk8 {

class Actor;
namespace Input {

class InputSK8;

} // namespace Input

class Intents;

namespace Skater {

/// The skater's controller state for this frame and the last one, and the button presses (rises) between them.
struct DerivedControllerInput
{
    /// One frame's raw controller state: stick and trigger axes and one bit per button.
    struct RawControllerInput
    {
        float LStickX;
        float LStickY;
        float RStickX;
        float RStickY;
        float LTrigger;
        float RTrigger;
        unsigned int LStickIn : 1;
        unsigned int RStickIn : 1;
        unsigned int LBumper : 1;
        unsigned int RBumper : 1;
        unsigned int UDPad : 1;
        unsigned int DDPad : 1;
        unsigned int LDPad : 1;
        unsigned int RDPad : 1;
        unsigned int XFace : 1;
        unsigned int YFace : 1;
        unsigned int AFace : 1;
        unsigned int BFace : 1;

        // 0x82A3A398
        // Sticks and triggers centred, all buttons released.
        RawControllerInput()
        {
            LStickX = 0.0f;
            LStickY = 0.0f;
            RStickX = 0.0f;
            RStickY = 0.0f;
            LTrigger = 0.0f;
            RTrigger = 0.0f;
            LStickIn = 0;
            RStickIn = 0;
            LBumper = 0;
            RBumper = 0;
            UDPad = 0;
            DDPad = 0;
            LDPad = 0;
            RDPad = 0;
            XFace = 0;
            YFace = 0;
            AFace = 0;
            BFace = 0;
        }

        void Update(Sk8::Input::InputSK8 *input, bool useSensors);
    };

private:
    DerivedControllerInput::RawControllerInput mLastRawControllerInput;
    DerivedControllerInput::RawControllerInput mCurrRawControllerInput;

public:
    // 0x82A3A3D8
    DerivedControllerInput()
    {
    }

    void Update(Sk8::Input::InputSK8 *input, bool useSensors);

    // 0x82A3A448
    const DerivedControllerInput::RawControllerInput &GetCurrRawControllerInput() const
    {
        return mCurrRawControllerInput;
    }

    bool GetLTriggerRiseTo1();

    bool GetRTriggerRiseTo1();

    bool GetLStickInRise();

    bool GetRStickInRise();

    bool GetLBumperRise();

    bool GetRBumperRise();

    // 0x82A3A458
    bool GetUDPadRise()
    {
        return !mLastRawControllerInput.UDPad && mCurrRawControllerInput.UDPad;
    }

    // 0x82A3A498
    bool GetDDPadRise()
    {
        return !mLastRawControllerInput.DDPad && mCurrRawControllerInput.DDPad;
    }

    // 0x82A3A4D8
    bool GetLDPadRise()
    {
        return !mLastRawControllerInput.LDPad && mCurrRawControllerInput.LDPad;
    }

    // 0x82A3A518
    bool GetRDPadRise()
    {
        return !mLastRawControllerInput.RDPad && mCurrRawControllerInput.RDPad;
    }

    // 0x82A3A558
    bool GetXFaceRise()
    {
        return !mLastRawControllerInput.XFace && mCurrRawControllerInput.XFace;
    }

    bool GetYFaceRise();

    // 0x82A3A598
    bool GetAFaceRise()
    {
        return !mLastRawControllerInput.AFace && mCurrRawControllerInput.AFace;
    }

    // 0x82A3A5D8
    bool GetBFaceRise()
    {
        return !mLastRawControllerInput.BFace && mCurrRawControllerInput.BFace;
    }
};

/// Listens to a player's input events and patterns (Hermes messages) and fills the action graph's intents with the
/// events they produce (ollie, flips) for that frame.
class ActionGraphInputListener
{
    typedef xcore::xfixed_vector<Sk8::ActionGraphEvent,20,2,1,0> EventPool;
    const int mPlayerId;
    const Sk8::Actor *mActor;
    DerivedControllerInput mDerivedControllerInput;
    Hermes::SmartHandle mInputEventListener;
    Hermes::SmartHandle mInputPatternListener;
    Hermes::SmartHandle mInputPatternHeldListener;
    bool mGenerateHeldPatternIntent;
    const char *mCandidatePatternForHolding;
    static const int MAX_EVENT_POOL;
    xcore::xfixed_vector<Sk8::ActionGraphEvent,20,2,1,0> mEvents;
    const Sk8::ActionGraphEvent Ollie;
    const Sk8::ActionGraphEvent Kickflip;
    const Sk8::ActionGraphEvent Heelflip;
    const Sk8::ActionGraphEvent N_Kickflip;
    const Sk8::ActionGraphEvent N_Heelflip;

public:
    ActionGraphInputListener(const Sk8::Actor *actor, int playerId);

    ~ActionGraphInputListener();

    void Clear();

    void Fill(Sk8::Intents &actionGraphIntents);

    void ReceiveInputEventMsg(const cMsgInputEvent &msg);

    void ReceivePatternMsg(const cMsgInputPattern &msg);

    void ReceivePatternHeldMsg(const cMsgInputPatternHeld &msg);

private:
    bool HasEvent(const Sk8::ActionGraphEvent &event) const;
};

} // namespace Skater
} // namespace Sk8

#endif // ENTITY_ACTIONGRAPHINPUTLISTENER_H
