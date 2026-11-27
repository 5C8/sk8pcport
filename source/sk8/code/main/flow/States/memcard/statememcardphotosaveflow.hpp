// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateMemcardPhotoSaveFlow: the memory card flow that saves photos.

#ifndef MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDPHOTOSAVEFLOW_HPP
#define MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDPHOTOSAVEFLOW_HPP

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

/// Memory card flow that saves a photo file (prompts, card checks, autosave handling).
class StateMemcardPhotoSaveFlow : public State, public StateMemcardBase
{
public:
    enum
    {
        STATE_TYPE = 24,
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
    // 0x82C21990, 0x82C219A0 (on one line of the original header)
#line 26
    virtual StateType GetType() const { return STATE_Memcard_PhotoSaveFlow; }
    virtual const char *GetName() const { return "StateMemcardPhotoSaveFlow"; }

    StateMemcardPhotoSaveFlow(Manager *manager);

    void DoSaveFlow(EA::Memcard::IMemcardFile *file);

private:
    // 0x82C219B0, 0x82C219B8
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

    // 0x82C219C0, 0x82C219D0, 0x82C219E0
#line 67
    virtual int DefaultState() { return FLOW_NONE; }
    virtual void DefaultData() { mFile = NULL; }
    virtual EA::Memcard::MemcardEntryState GetFlowType() { return EA::Memcard::MEMCARD_PHOTO_SAVE; }
};

} // namespace Flow
} // namespace Sk8

#endif // MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDPHOTOSAVEFLOW_HPP
