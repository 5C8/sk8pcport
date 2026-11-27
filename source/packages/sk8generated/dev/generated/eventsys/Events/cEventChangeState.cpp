// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cEventChangeState: the generated EventSys event that makes a challenge activity enter a state.
/// The assert in the destructor sits on its original line (33).

#include "ceventchangestate.h"
#include "challenge/stategraph/activity.h"

// kQueue and kEventID are initialized in the class; these definitions give them their symbols.
const int cEventChangeState::kQueue;
const unsigned int cEventChangeState::kEventID;
const EventSys::EventDef cEventChangeState::EventDefinition = { kEventID, "cEventChangeState", 0, NULL, 0, NULL, 0 };

// 0x827A6928
cEventChangeState::cEventChangeState(ChallengeRuntime::cActivity *pActivity, unsigned int pStateNameHash)
    : EventSys::Event(sizeof(cEventChangeState))
    , fActivity(pActivity)
    , fStateNameHash(pStateNameHash)
{
}

/**
  \brief Runs the event (the event queue destroys it when its turn comes): activity fActivity
         enters its state named fStateNameHash. Nothing happens without an activity or a name.
*/
// 0x827A6950
cEventChangeState::~cEventChangeState()
{
    if (fActivity != NULL && fStateNameHash != 0)
    {
        ChallengeRuntime::cState *state = fActivity->GetStateByName(fStateNameHash);
        XCORE_ASSERT_MSG(state != NULL, "State %u is not defined for the activity", fStateNameHash);
        fActivity->EnterState(state);
    }
}

/**
  \brief Prints the event and its fields to the EventSys debug output.
  \return  The end of the event in its queue's buffer (fEventSize bytes on).
*/
// 0x827A6D30
const void *cEventChangeState::Print() const
{
    EventSys::Debug::Print<const char *>("cEventChangeState(");
    EventSys::Debug::Print<const char *>(" fActivity=");
    EventSys::Debug::Print(fActivity);
    EventSys::Debug::Print<const char *>(",");
    EventSys::Debug::Print<const char *>(" fStateNameHash=");
    EventSys::Debug::Print(fStateNameHash);
    EventSys::Debug::Print<const char *>(")\n");
    return reinterpret_cast<const char *>(this) + GetSize();
}

// 0x827A6A00
const char *cEventChangeState::GetEventName() const
{
    return "cEventChangeState";
}
