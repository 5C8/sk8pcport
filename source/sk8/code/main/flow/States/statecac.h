// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Flow::StateCAC: the flow state of create-a-skater (CaC).

#ifndef MAIN_FLOW_STATES_STATECAC_H
#define MAIN_FLOW_STATES_STATECAC_H

#if defined _MSC_VER
    #pragma once
#endif

#include "main/flow/FlowState.h"

namespace EA {
namespace Memcard {

class IMemcardFile;

} // namespace Memcard
} // namespace EA

namespace Sk8 {
namespace BE {

class CACPartDB;

} // namespace BE

class BackEndState_CaC;
namespace FE {

class CaCManager;

} // namespace FE

namespace Flow {

class Manager;

/// Create-a-skater: loads the CaC parts database and manager, runs the details and edit screens
/// (mStartCommand says which flow entered it; mCACCategoriesAllowed limits the editable categories),
/// takes the snapshot, saves through the memory card flow and unloads again on exit.
class StateCAC : public State
{
public:
    enum
    {
        STATE_TYPE = 22,
    };

private:
    Sk8::FE::eCACFlowCommands mStartCommand;
    bool mCACCategoriesAllowed[7];
    Sk8::BE::CACPartDB *mPartsDB;
    Sk8::FE::CaCManager *mCACManager;
    Sk8::BackEndState_CaC *mCACScreenManager;
    unsigned int mGarbageCollectedStamp;
    bool mDoResetStreamer;
    EA::Memcard::MemcardEntryState mMemcardEntryState;
    EA::Memcard::IMemcardFile *mMemcardFile;

public:
    // 0x82C35750
    virtual StateType GetType() const
    {
        return STATE_CAC;
    }

    // 0x82C35760
    virtual const char *GetName() const
    {
        return "StateCAC";
    }

    StateCAC(Manager *manager);

    void DoCAC(int command);

    void DoCAC(Sk8::FE::eCACFlowCommands command);

    // 0x82C20B28
    Sk8::FE::eCACFlowCommands GetFromFlow() const
    {
        return mStartCommand;
    }

protected:
    virtual bool AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual FilterResult FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual void EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg);

    virtual void OnEnterState();

    virtual void OnLeaveState();

private:
    void InitCACDatabase(EventType event);

    void CACDetails(EventType event);

    void WaitForLoad(EventType event);

    void EditCharacter(EventType event);

    void TakeSnapshot(EventType event);

    void BackToCACDetails(EventType event);

    void WaitForUnload(EventType event);

    void MemcardFlow(EventType event);

    void HandleRequestExit();

    void AllowAllCategories();
};

} // namespace Flow
} // namespace Sk8

#endif // MAIN_FLOW_STATES_STATECAC_H
