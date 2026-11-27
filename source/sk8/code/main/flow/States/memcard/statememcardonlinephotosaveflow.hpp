// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateMemcardOnlinePhotoSaveFlow: the memory card flow that saves online photos.

#ifndef MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDONLINEPHOTOSAVEFLOW_HPP
#define MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDONLINEPHOTOSAVEFLOW_HPP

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

/// Memory card flow that saves an online photo file (prompts, card checks, autosave handling).
class StateMemcardOnlinePhotoSaveFlow : public State, public StateMemcardBase
{
public:
    enum
    {
        STATE_TYPE = 25,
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
    // 0x82C21C88, 0x82C21C98 (on one line of the original header)
#line 26
    virtual StateType GetType() const { return STATE_Memcard_OnlinePhotoSaveFlow; }
    virtual const char *GetName() const { return "StateMemcardOnlinePhotoSaveFlow"; }

    StateMemcardOnlinePhotoSaveFlow(Manager *manager);

    void DoSaveFlow(EA::Memcard::IMemcardFile *file);

private:
    // 0x82C21CA8, 0x82C21CB0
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

    // 0x82C21CB8, 0x82C21CC8, 0x82C21CD8
#line 67
    virtual int DefaultState() { return FLOW_NONE; }
    virtual void DefaultData() { mFile = NULL; }
    virtual EA::Memcard::MemcardEntryState GetFlowType() { return EA::Memcard::MEMCARD_ONLINEPHOTO_SAVE; }
};

} // namespace Flow
} // namespace Sk8

#endif // MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDONLINEPHOTOSAVEFLOW_HPP
