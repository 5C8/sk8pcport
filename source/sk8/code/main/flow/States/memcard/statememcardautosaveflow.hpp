// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateMemcardAutoSaveFlow: the memory card flow that saves the profile automatically.

#ifndef MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDAUTOSAVEFLOW_HPP
#define MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDAUTOSAVEFLOW_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "statememcardbase.hpp"
#include "main/flow/FlowState.h"

namespace Sk8 {
namespace Flow {

class Manager;

/// Memory card flow that autosaves the profile: finds it, saves it, handles a removed card and disabled autosave.
class StateMemcardAutoSaveFlow : public State, public StateMemcardBase
{
public:
    enum
    {
        STATE_TYPE = 27,
    };

    enum FlowState
    {
        FLOW_NONE = -1,
        FLOW_CONFIRM_CARD_REMOVED = 0,
        FLOW_CONFIRM_AUTOSAVE_DISABLED = 1,
        FLOW_SAVING_PROFILE = 2,
        FLOW_MANUAL_SAVE = 3,
        FLOW_FINDING_PROFILE_FOR_AUTOSAVE = 4,
        FLOW_ENABLE_AUTOSAVE = 5,
        FLOW_PROMPT_DISABLE_AUTOSAVE = 6,
        FLOW_TOTAL = 7,
    };

private:
    bool mAutosaveEntryFound;
    int mPopup;
    bool mDoingManualSave;

public:
    // 0x82C22288, 0x82C22298 (on one line of the original header)
#line 25
    virtual StateType GetType() const { return STATE_Memcard_AutoSaveFlow; }
    virtual const char *GetName() const { return "StateMemcardAutoSaveFlow"; }

    StateMemcardAutoSaveFlow(Manager *manager);

    void DoAutoSaveFlow();

private:
    // 0x82C222A8, 0x82C222B0
#line 47
    virtual void OnEnterState() {}
    virtual void OnLeaveState() {}

    virtual bool AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual FilterResult FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual void EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    void AutoSaveFlow(EventType event);

    void DoingManualSave(EventType event);

    static void MemcardCallback(EA::Memcard::eMemcardCallback_Type type, void *object);

    static void MemcardMessageSavePromptCallback(int popupId, int index, void *pObject);

    static void MemcardMessageAutoSaveDisableCallback(int popupId, int index, void *pObject);

    // 0x82C222B8, 0x82C222C8, 0x82C222E8
#line 63
    virtual int DefaultState() { return FLOW_NONE; }
    virtual void DefaultData() { mAutosaveEntryFound = false; mPopup = -1; mDoingManualSave = false; }
    virtual EA::Memcard::MemcardEntryState GetFlowType() { return EA::Memcard::MEMCARD_AUTO_SAVE; }
};

} // namespace Flow
} // namespace Sk8

#endif // MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDAUTOSAVEFLOW_HPP
