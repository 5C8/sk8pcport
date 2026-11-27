// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateMemcardSaveFlow: the memory card flow that saves the profile (game, music player, new skater, options).

#ifndef MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDSAVEFLOW_HPP
#define MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDSAVEFLOW_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "statememcardbase.hpp"
#include "main/flow/FlowState.h"

namespace EA {
namespace Memcard {

class IMemcardFile;

} // namespace Memcard
} // namespace EA

namespace Sk8 {
namespace Flow {

class Manager;

/// Memory card flow that saves the profile; SetFlowType tells it which save it runs (the flow type it reports).
class StateMemcardSaveFlow : public State, public StateMemcardBase
{
public:
    enum
    {
        STATE_TYPE = 21,
    };

    enum FlowState
    {
        FLOW_NONE = -1,
        FLOW_DISABLING_AUTOSAVE_FOR_SAVE = 0,
        FLOW_SAVING_PROFILE = 1,
        FLOW_CARD_CHECK = 2,
        FLOW_CARD_REMOVED = 3,
        FLOW_ENABLE_AUTOSAVE_FOR_SAVE = 4,
        FLOW_PROMPT_DISABLE_AUTOSAVE = 5,
        FLOW_TOTAL = 6,
    };

private:
    EA::Memcard::IMemcardFile *mFile;
    EA::Memcard::MemcardEntryState mMemcardState;

public:
    // 0x82C21320, 0x82C21330 (on one line of the original header)
#line 26
    virtual StateType GetType() const { return STATE_Memcard_SaveFlow; }
    virtual const char *GetName() const { return "StateMemcardSaveFlow"; }

    StateMemcardSaveFlow(Manager *manager);

    void DoSaveFlow(EA::Memcard::IMemcardFile *file);

    // 0x82C209A8
#line 45
    void SetFlowType(EA::Memcard::MemcardEntryState memcardState) { mMemcardState = memcardState; }

private:
    // 0x82C21340
#line 48
    virtual void OnEnterState() {}

    virtual void OnLeaveState();

    virtual bool AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual FilterResult FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual void EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    void SaveFlow(EventType event);

    void StartSaving();

    static void MemcardCallback(EA::Memcard::eMemcardCallback_Type type, void *object);

    static void MemcardMessageSavePromptCallback(int popupId, int index, void *pObject);

    static void MemcardMessageAutoSaveDisableCallback(int popupId, int index, void *pObject);

    static void MemcardMessageCardRemovedCallback(int popupId, int index, void *pObject);

    // 0x82C21348, 0x82C21358
#line 65
    virtual int DefaultState() { return FLOW_NONE; }
    virtual void DefaultData() { mFile = NULL; }

    // 0x82C21368
#line 68
    virtual EA::Memcard::MemcardEntryState GetFlowType() { return mMemcardState; }
};

} // namespace Flow
} // namespace Sk8

#endif // MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDSAVEFLOW_HPP
