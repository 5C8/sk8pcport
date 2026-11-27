// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateMemcardLoadAllMediaThumbConversionFlow: the memory card flow that loads the media entries for their thumbnails.

#ifndef MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDLOADALLMEDIATHUMBCONVERSIONFLOW_HPP
#define MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDLOADALLMEDIATHUMBCONVERSIONFLOW_HPP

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

/// Memory card flow that finds the media entries and loads each one for thumbnail conversion.
class StateMemcardLoadAllMediaThumbConversionFlow : public State, public StateMemcardBase
{
public:
    enum
    {
        STATE_TYPE = 36,
    };

    enum FlowState
    {
        FLOW_NONE = -1,
        FLOW_FINDING = 0,
        FLOW_NO_ENTRIES_FOUND_MESSAGE = 1,
        FLOW_TOO_MANY_ENTRIES_MESSAGE = 2,
        FLOW_LOADING = 3,
        FLOW_TOTAL = 4,
    };

private:
    EA::Memcard::IMemcardFile *mMemcardFile;
    int mNumEntries;
    int mCurrentEntry;
    int mPopupID;
    bool mShowingPopup;

public:
    // 0x82C23908, 0x82C23918 (on one line of the original header)
#line 25
    virtual StateType GetType() const { return STATE_Memcard_LoadAllMediaThumbConversionFlow; }
    virtual const char *GetName() const { return "StateMemcardLoadAllMediaThumbConversionFlow"; }

    StateMemcardLoadAllMediaThumbConversionFlow(Manager *manager);

    void DoLoadAllHeadersFlow(EA::Memcard::IMemcardFile *memcardFile);

private:
    // 0x82C23928, 0x82C23930
#line 43
    virtual void OnEnterState() {}
    virtual void OnLeaveState() {}

    virtual bool AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual FilterResult FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual void EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    void MemcardLoadAllHeadersFlow(EventType event);

    static void MemcardCallback(EA::Memcard::eMemcardCallback_Type type, void *object);

    // 0x82C23938, 0x82C20E88, 0x82C23948
#line 56
    virtual int DefaultState() { return FLOW_NONE; }
    virtual void DefaultData() { mNumEntries = 0; mCurrentEntry = 0; mPopupID = 0; mShowingPopup = false; }
    virtual EA::Memcard::MemcardEntryState GetFlowType() { return EA::Memcard::MEMCARD_LOAD_ALL_MEDIA_THUMB_CONVERSION; }

    void LoadNextEntry();

    void SaveHeader();
};

} // namespace Flow
} // namespace Sk8

#endif // MAIN_FLOW_STATES_MEMCARD_STATEMEMCARDLOADALLMEDIATHUMBCONVERSIONFLOW_HPP
