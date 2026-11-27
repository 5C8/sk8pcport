// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Flow::Manager: the game flow state machine (state creation, message routing, state changes).

#include "flowman.h"
#include "FlowFactory.h"
#include "scaffold/profiling/impl/profileimpl.h"

/// The singleton's debug name (allocation name in DynamicMemorySingletonTypeTraits::Construct).
// 0x8446D964
template <>
const char *SingletonHolder<Sk8::Flow::Factory, DynamicMemorySingletonTypeTraits<Sk8::Flow::Factory> >::sName = "Sk8::Flow::TheFactory";

namespace Sk8 {
namespace Flow {

typedef SingletonHolder<Factory, DynamicMemorySingletonTypeTraits<Factory> > TheFactory;

#line 23
ScopedBool::ScopedBool(bool &b) : mB(b) { mB = true; }  // 0x82C1B0E8
ScopedBool::~ScopedBool() { mB = false; }                // 0x82C1B100

/**
  \brief Creates one state of every StateType through the flow factory; no state is active.
*/
#line 31
// 0x82C77578
Manager::Manager()
    : mMutex(NULL, true), mActive(NULL), mUpdate(false)
{
    int type = 0;
    for (States::iterator it = mStates.begin(); it != mStates.end(); ++it)
    {
        *it = TheFactory::Get().Create(static_cast<StateType>(type++), this);
        XCORE_ASSERT(*it != NULL);
    }
}

/// \brief Deletes the states; the queued messages are released.
#line 44
// 0x82C5E0B0
Manager::~Manager()
{
    eastl::for_each(mStates.begin(), mStates.end(), xcore::DeleteItem());
}

/**
  \brief Whether the state of a type is running (has a current state function).
  \param stateType  The state to look at.
*/
#line 51
// 0x82C32A00
bool Manager::IsActive(StateType stateType) const
{
    EA::Thread::AutoMutex lock(const_cast<EA::Thread::Mutex &>(mMutex));  // IsActive is const; the lock is not
    return mStates[stateType]->IsActive();
}

/**
  \brief Delivers the queued messages and updates the active state.

  With no active state, a message goes to the first state that accepts it (FindTargetState), which
  is entered with it. Otherwise the active state filters it: a filtered message is consumed, a
  queued one waits until the active state has ended, and an unfiltered one asks the active state
  to end first. A message the flow cannot take yet stays in the queue for the next update.
*/
#line 59
// 0x82C6A6B8
void Manager::Update()
{
    PROFILE_FUNCTION();

    EA::Thread::AutoMutex lock(mMutex);

    // The state tree must match the states that think they are active.


    DEBUG_SanityCheck();

    // Messages sent while the flow updates (from the states themselves) are allowed: SendMessage
    // only queues them.



    ScopedBool updating(mUpdate);
    for (;;)
    {
        if (mMessages.empty())
        {
            // Nothing left to deliver: update the active state, which may end.
            if (mActive != NULL && mActive->Update())
                ChangeState(NULL);
            return;
        }

        Sk8::Net::Ptr<StateMessage> ptr = mMessages.front();
        if (mActive != NULL)
        {
            switch (mActive->Filter(ptr))
            {
                case FR_NotFiltered:
                    // The active state does not take the message: it has to end first, and the
                    // message waits for the state that takes it.
                    if (!mActive->RequestExit() && !mActive->Update())
                        return;
                    ChangeState(NULL);
                    break;

                case FR_Filtered:
                    // Consumed by the active state, which may have ended with it.
                    mMessages.pop_front();
                    if (!mActive->IsActive())
                    {
                        ChangeState(NULL);
                        return;
                    }
                    break;

                case FR_Queue:
                    // Kept until the active state has ended.
                    if (!mActive->Update())
                        return;
                    ChangeState(NULL);
                    break;
            }
        }
        else
        {
#line 134
            ChangeState(FindTargetState(ptr));
            if (mActive != NULL)
            {
                mActive->Enter(ptr);
                XCORE_ASSERT(mActive->IsActive());
            }
            else
            {
                // No state accepts the message: it is dropped.

                XCORE_SPAM("Couldn't find target state for message %d\n", ptr->mType);
            }
            mMessages.pop_front();
        }
    }

}

/**
  \brief Marks the types of a state, its sub states and its branch states as active.
  \param state         The state to start from (NULL: none).
  \param activeStates  Flags indexed by StateType.
*/
#line 152
// 0x82C1B118
void RecursiveSanityCheck(State *state, bool *activeStates)
{
    while (state != NULL)
    {
        activeStates[state->GetType()] = true;

        RecursiveSanityCheck(state->GetSubState(), activeStates);
        state = state->GetBranchState();
    }

}

/// \brief Asserts that exactly the states in the active state tree are running.
#line 165
// 0x82C32AA8
void Manager::DEBUG_SanityCheck()
{
    bool activeStates[STATE_Count];
    memset(activeStates, 0, sizeof(activeStates));

    RecursiveSanityCheck(mActive, activeStates);

    for (int i = 0; i < STATE_Count; ++i)
    {
        // A running state outside the tree, or one in it that has stopped.
        XCORE_ASSERT_MSG(activeStates[i] == mStates[i]->IsActive(), "State Error! %s shouldn't be active\n", mStates[i]->GetName());
    }

}

/**
  \brief The first state that accepts a message.
  \param msg  The message.
  \return     That state, or NULL.
*/
#line 182
// 0x82C32BB8
State *Manager::FindTargetState(const Sk8::Net::Ptr<StateMessage> &msg)
{
    States::iterator it = mStates.begin(), end = mStates.end();
    for (; it != end; ++it)
    {
        if ((*it)->Accept(msg))
        {
            return *it;
        }
    }

    return NULL;
}

/**
  \brief Makes a state (NULL: none) the active one.
  \param newState  The state; the caller enters it.
*/
#line 197
// 0x82C32C40
void Manager::ChangeState(State *newState)
{
    mActive = newState;

    XCORE_SPAM("Flow: Changing State to: %s\n", newState != NULL ? newState->GetName() : "null");
}

} // namespace Flow
} // namespace Sk8
