// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateMemcardBase: the base of the memory card flows (boot, load, save, delete, ...).

#ifndef MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDBASE_HPP
#define MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDBASE_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "be/beMemoryCard/dev/include/memcardmanager.hpp"
#include "main/flow/flowman.h"
#include "main/modules/gamemodule.h"
#include "main/sk8appman.h"
#include "scaffold/core/memory/memcategories.h"

namespace Sk8 {
namespace Flow {

/// Base of every memory card flow: the current step of the flow's state machine (the derived flow
/// gives the first one, DefaultState), whether the flow has to exit, and the result of the memory
/// card operation, which EndFlow reports to the flow manager.
class StateMemcardBase
{
    int mCurrentState;
    bool mExitFlow;
    EA::Memcard::MemcardTaskResult mResult;

public:
    StateMemcardBase()
    : mResult(EA::Memcard::MEMCARD_RESULT_SUCCESS)
    {
    }

    virtual ~StateMemcardBase()
    {
    }

    /**
      \brief Ends the flow: resets its state machine, sends the flow manager a
             MESSAGE_Memcard_Operation_Complete with this flow's type and result, and tells the
             memory card manager that the flow is over.
    */
    virtual void EndFlow()
    {
        ResetFlowState();

        Manager &flowMan = SK8App->GetFlowMan();
        StateMessage_Memcard_Operation_Complete *message =
            new (kMemCategory_BE, "FlowMessage", EA::Allocator::MEM_PERM) StateMessage_Memcard_Operation_Complete();
        message->mFlowType = GetFlowType();
        message->mResult = mResult;
        flowMan.SendMessage(Net::Ptr<StateMessage>(message));

        EA::Memcard::MemcardManager::Get()->OnExitFlow();
    }

    virtual void ResetFlowState()
    {
        mCurrentState = DefaultState();
    }

    virtual void SetFlowState(int state)
    {
        mCurrentState = state;
    }

    virtual int GetFlowState()
    {
        return mCurrentState;
    }

    /**
      \brief Makes the flow exit with the given result. A failed operation also frees the data
             buffers of the memory card manager's current file.
      \param result  The result of the memory card operation, reported by EndFlow.
    */
    virtual void ExitFlow(EA::Memcard::MemcardTaskResult result)
    {
        if (result == EA::Memcard::MEMCARD_RESULT_FAIL)
            EA::Memcard::MemcardManager::Get()->DeleteCurrentFileBuffers();
        mResult = result;
        mExitFlow = true;
    }

    virtual bool ShouldExitFlow()
    {
        return mExitFlow;
    }

    /**
      \brief Starts the flow: resets its state machine and its data. With the memory card disabled
             the flow is marked to exit at once.
      \return      True when the flow runs (the memory card is enabled).
    */
    virtual bool StartFlow()
    {
        // An if/else, not mExitFlow = !IsMemcardEnabled(): the binary sets the flag with a
        // compare and branch, which only this form compiles to.
        if (EA::Memcard::MemcardManager::IsMemcardEnabled())
            mExitFlow = false;
        else
            mExitFlow = true;
        ResetFlowState();
        DefaultData();
        return !mExitFlow;
    }

    virtual void DefaultData()
    {
    }

    // The first state of the derived flow's state machine, and the kind of memory card operation
    // the flow performs (sent with MESSAGE_Memcard_Operation_Complete).
    virtual int DefaultState() = 0;

    virtual EA::Memcard::MemcardEntryState GetFlowType() = 0;
};

} // namespace Flow
} // namespace Sk8

#endif // MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDBASE_HPP
