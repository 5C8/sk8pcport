// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateMemcardOnlineFootageSaveFlow: the memory card flow that saves online footage.

#ifndef MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDONLINEFOOTAGESAVEFLOW_HPP
#define MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDONLINEFOOTAGESAVEFLOW_HPP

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

/// Memory card flow that saves an online footage file (prompts, card checks, autosave handling).
class StateMemcardOnlineFootageSaveFlow : public State, public StateMemcardBase
{
public:
    enum
    {
        STATE_TYPE = 26,
    };

    enum FlowState
    {
        FLOW_NONE = -1,
        FLOW_PROMPT_SAVE = 0,
        FLOW_DISABLING_AUTOSAVE_FOR_SAVE = 1,
        FLOW_SAVING_PROFILE = 2,
        FLOW_CARD_CHECK = 3,
        FLOW_CARD_REMOVED = 4,
        FLOW_ENABLE_AUTOSAVE_FOR_SAVE = 5,
        FLOW_PROMPT_DISABLE_AUTOSAVE = 6,
        FLOW_TOTAL = 7,
    };

private:
    EA::Memcard::IMemcardFile *mFile;

public:
    // 0x82C21F80, 0x82C21F90 (on one line of the original header)
#line 26
    virtual StateType GetType() const { return STATE_Memcard_OnlineFootageSaveFlow; }
    virtual const char *GetName() const { return "StateMemcardOnlineFootageSaveFlow"; }

    StateMemcardOnlineFootageSaveFlow(Manager *manager);

    void DoSaveFlow(EA::Memcard::IMemcardFile *file);

private:
    // 0x82C21FA0, 0x82C21FA8
#line 50
    virtual void OnEnterState() {}
    virtual void OnLeaveState() {}

    virtual bool AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual FilterResult FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual void EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    void SaveFlow(EventType event);

    void StartSaving();

    static void MemcardCallback(EA::Memcard::eMemcardCallback_Type type, void *object);

    static void MemcardMessageSavePromptCallback(int popupId, int index, void *pObject);

    static void MemcardMessageAutoSaveDisableCallback(int popupId, int index, void *pObject);

    static void MemcardMessageCardRemovedCallback(int popupId, int index, void *pObject);

    // 0x82C21FB0, 0x82C21FC0, 0x82C21FD0
#line 67
    virtual int DefaultState() { return FLOW_NONE; }
    virtual void DefaultData() { mFile = NULL; }
    virtual EA::Memcard::MemcardEntryState GetFlowType() { return EA::Memcard::MEMCARD_ONLINEFOOTAGE_SAVE; }
};

} // namespace Flow
} // namespace Sk8

#endif // MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDONLINEFOOTAGESAVEFLOW_HPP
