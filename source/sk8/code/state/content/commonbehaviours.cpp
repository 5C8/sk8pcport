// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Common state graph behaviours: debug text on the overlay, pedestrian speech events and music chase
/// triggers, registered with the state graph behaviour factory.

#include "audio/music/musicsystem.h"
#include "debug/debugoverlay.h"
#include "interfaces/ipedestrian.h"
#include "livingworld/entity/pedestrian/Pedestrian.h"
#include "rw/core/stdc/string.h"
#include "state/statebehaviour.h"
#include "state/statecontext.h"
#include "state/statefactory.h"
#include "state/StateState.h"

#include <string.h>

namespace Sk8 {
namespace Behaviours {

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;
typedef SingletonHolder<Sk8::Audio::MusicSystem, DynamicMemorySingletonTypeTraits<Sk8::Audio::MusicSystem> > TheMusicSystem;

// The classes live only in this file; their members are defined in the class bodies (the linker map flags
// them inline). None of them keeps per-context state: CreateInstance returns no instance.

/// Prints the text "text" at "x", "y" on the debug overlay for "numFrames" frames when its state begins.
class PrintText2D : public StateGraph::Behaviour
{
public:
    enum
    {
        eMaxPrintStr = 1024,
    };

private:
    unsigned int x;
    unsigned int y;
    unsigned int numFrames;
    char szText[1024];

public:
    // 0x83007E68
    PrintText2D(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr)
    {
        x = (unsigned int)attr.GetFloat("x");
        y = (unsigned int)attr.GetFloat("y");
        numFrames = (unsigned int)attr.GetFloat("numFrames");
        strncpy(szText, attr.GetString("text"), eMaxPrintStr);
    }

    // 0x83007FA0
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x83007FB0
    virtual void Begin(StateGraph::Context &context) const
    {
        Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
        overlay.DrawText2DPersistent(x, y, xcore::tRGBA(0.5f, 0.5f, 0.0f, 1.0f), true, numFrames, "[ %s ]", szText);
    }

    // 0x83007F90
    virtual void Update(StateGraph::Context &context) const
    {
    }

    // 0x83007F98
    virtual void End(StateGraph::Context &context) const
    {
    }
};

// The speech event names, in ePedestrianAudioState order: each name is its enumerator without the
// ePedestrianAudioState_ prefix.
#define SK8_PEDESTRIAN_AUDIO_STATES(X) \
    X(PedestrianWandering) X(PedestrianAvoidJump) X(PedestrianAvoidSkater) X(PedestrianChooseAvoidancePath) \
    X(PedestrianCollisionKnockdown) X(PedestrianCollisionStanding) X(PedestrianRecoveringFromCollision) \
    X(PedestrianColliding) X(PedestrianDoWarning) X(PedestrianWitnessCollision) X(PedestrianLongCheer) \
    X(PedestrianShortCheer) X(PedestrianStopCheer) X(PedestrianBored) X(PedestrianShout) X(GreetPlayer) \
    X(PictureTaking) X(BumpedWhileTakingPictures) X(PhotographerGreetsPlayer) X(GreetingProcess) \
    X(SecurityInvestigating) X(SecurityWatchWarnedSkater) X(SecurityGuardIssueWarning) \
    X(SecurityGuardIssueWarningOne) X(SecurityGuardIssueWarningTwo) X(SecurityAttemptTakeDown) \
    X(PedestrianPissedOff) X(SecurityChaseStarted) X(SecurityAlmostCaught) X(SecurityChaseCaught) \
    X(SecurityChaseEscape) X(SecurityChaseResting) X(SecurityReturnToGuardArea) X(SecurityGuardArea) \
    X(SecurityWaitingForSkaterToLeaveArea) X(PedestrianRestFromChase) X(PedestrianConverseNeutral) \
    X(PedestrianConversePositive) X(PedestrianConverseNegative) X(PedestrianConverseNeutralBye) \
    X(PedestrianConversePositiveBye) X(PedestrianConverseNegativeBye) X(PedestrianConverseNeutralGreet) \
    X(PedestrianConversePositiveGreet) X(PedestrianConverseNegativeGreet) X(PedestrianStern) \
    X(PedestrianWarnDefault) X(PedestrianRunMedDefault) X(PedestrianRunDefault) X(PedestrianFleeDefault) \
    X(PedestrianRunFromHonker) X(PedestrianRunFastDefault) X(RecognitionHeroOne) X(RecognitionHeroTwo) \
    X(RecognitionHeroThree) X(RecognitionAntiHeroOne) X(RecognitionAntiHeroTwo) X(RecognitionAntiHeroThree) \
    X(PedestrianOnCellPhone) X(PedestrianCellHello) X(PedestrianCellGoodBye) X(PedestrianStopped) \
    X(PedestrianBriskWalk) X(PedestrianIdle) X(PedestrianWalk) X(PedGrunt)

// One link of the name lookup in the SendSpeechEvent constructor: "if the name matches, take its state, else".
#define SK8_MATCH_PEDESTRIAN_AUDIO_STATE(name) \
    if (rw::core::stdc::StringCompare(eventName, #name) == 0) \
        mState = Sk8::Audio::ePedestrianAudioState_##name; \
    else

/// Sets the pedestrian audio state named by "speechevent" (PedestrianWandering ... PedGrunt) on the pedestrian
/// when its state begins. An unknown name gives ePedestrianAudioState_Max.
class SendSpeechEvent : public StateGraph::Behaviour
{
public:
    enum
    {
        eMaxEventNameLen = 64,
    };

private:
    Sk8::Audio::ePedestrianAudioState mState;

public:
    // 0x83008130
    SendSpeechEvent(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr)
    {
        char eventName[eMaxEventNameLen];
        strncpy(eventName, attr.GetString("speechevent"), eMaxEventNameLen);

        // The PDB puts the whole lookup on one line: the original expanded it from a list like this one.
        // Each branch stores mState itself (one store after a shared tail does not match the binary).
        SK8_PEDESTRIAN_AUDIO_STATES(SK8_MATCH_PEDESTRIAN_AUDIO_STATE)
            mState = Sk8::Audio::ePedestrianAudioState_Max;
    }

    // 0x83008C28
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x83008C38
    virtual void Begin(StateGraph::Context &context) const
    {
        Sk8::Pedestrian *pedestrian = static_cast<Sk8::Pedestrian *>(UCOM::QueryInterface<Sk8::IPedestrian>(context.GetEntity()));
        if (pedestrian != NULL)
            pedestrian->SetAudioState(mState);
    }

    // 0x83008C18
    virtual void Update(StateGraph::Context &context) const
    {
    }

    // 0x83008C20
    virtual void End(StateGraph::Context &context) const
    {
    }
};

#undef SK8_MATCH_PEDESTRIAN_AUDIO_STATE
#undef SK8_PEDESTRIAN_AUDIO_STATES

/// Sends the music system a chase trigger, from "state" (Chase, ChaseCaught, ChaseEscape, ChaseCooldown or
/// ChaseOver): switched on when its state begins (change 1), held while it runs (0), off when it ends (-1).
class SuggestMusicState : public StateGraph::Behaviour
{
    Sk8::Audio::MusicSystem::eChaseTrigger mChaseTrigger;
    char mTriggerName[16];

public:
    /**
      \brief Reads the chase trigger from attribute "state".
      \param parent  The state the behaviour belongs to.
      \param attr    The behaviour's attributes. An unknown "state" leaves the trigger CHASE_MAX, named
                     "CHASE_UNKNOWN??".
    */
    // 0x83008D70
    SuggestMusicState(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mChaseTrigger(Sk8::Audio::MusicSystem::CHASE_MAX)
    {
        const char *state = attr.GetString("state");

        if (strcmp(state, "Chase") == 0)
        {
            mChaseTrigger = Sk8::Audio::MusicSystem::CHASE_BEGIN;
            strcpy(mTriggerName, "CHASE_BEGIN");
        }
        else if (strcmp(state, "ChaseCaught") == 0)
        {
            mChaseTrigger = Sk8::Audio::MusicSystem::CHASE_CAUGHT;
            strcpy(mTriggerName, "CHASE_CAUGHT");
        }
        else if (strcmp(state, "ChaseEscape") == 0)
        {
            mChaseTrigger = Sk8::Audio::MusicSystem::CHASE_ESCAPE;
            strcpy(mTriggerName, "CHASE_ESCAPE");
        }
        else if (strcmp(state, "ChaseCooldown") == 0)
        {
            mChaseTrigger = Sk8::Audio::MusicSystem::CHASE_COOLDOWN;
            strcpy(mTriggerName, "CHASE_COOLDOWN");
        }
        else if (strcmp(state, "ChaseOver") == 0)
        {
            mChaseTrigger = Sk8::Audio::MusicSystem::CHASE_END;
            strcpy(mTriggerName, "CHASE_END");
        }
        else
        {
            strcpy(mTriggerName, "CHASE_UNKNOWN??");
        }
    }

    // 0x830090C8
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x830090D8
    virtual void Begin(StateGraph::Context &context) const
    {
        TheMusicSystem::Get().ChaseTrigger(mChaseTrigger, 1, mTriggerName);
    }

    // 0x83009168
    virtual void Update(StateGraph::Context &context) const
    {
        TheMusicSystem::Get().ChaseTrigger(mChaseTrigger, 0, mTriggerName);
    }

    // 0x830091F8
    virtual void End(StateGraph::Context &context) const
    {
        TheMusicSystem::Get().ChaseTrigger(mChaseTrigger, -1, mTriggerName);
    }
};

/// The factory the behaviours register with.
typedef StateGraph::Factory<StateGraph::Behaviour, StateGraph::State> tBehaviourFactory;
typedef SingletonHolder<tBehaviourFactory, DynamicMemorySingletonTypeTraits<tBehaviourFactory> > tBehaviourFactorySingleton;

// Registration with the behaviour factory: 0x841E38C0 ... 0x841E3960, dynamic initializers in this order.
static bool RegisteredSendSpeechEvent = tBehaviourFactorySingleton::Instance().RegisterNewClass<SendSpeechEvent>("SendSpeechEvent");
static bool RegisteredSuggestMusicState = tBehaviourFactorySingleton::Instance().RegisterNewClass<SuggestMusicState>("SuggestMusicState");
static bool RegisteredPrintText2D = tBehaviourFactorySingleton::Instance().RegisterNewClass<PrintText2D>("PrintText2D");

} // namespace Behaviours
} // namespace Sk8
