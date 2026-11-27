// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Flow::StateOnlineAchievements: the online flow state that checks the achievements earned online.

#ifndef MAIN_FLOW_STATES_STATEONLINEACHIEVEMENTS_H
#define MAIN_FLOW_STATES_STATEONLINEACHIEVEMENTS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "StateOnlineBase.h"

namespace Sk8 {
namespace Flow {

class Manager;

} // namespace Flow

namespace Net {

class OutputEvent;

} // namespace Net

namespace Flow {

/// Checks the achievements that depend on online data (skate celebrity, post-game and post-upload
/// counts) through a network transaction (mTransaction), keeping the last error in mError.
class StateOnlineAchievements : public StateOnlineBase
{
public:
    enum
    {
        STATE_TYPE = 11,
    };

private:
    int mError;
    Sk8::Net::Ptr<Sk8::Net::ITransaction> mTransaction;

public:
    // 0x82C62908, 0x82C62918 (both on one line of the original header)
    virtual StateType GetType() const { return STATE_OnlineAchievements; }
    virtual const char *GetName() const { return "StateOnlineAchievements"; }

    StateOnlineAchievements(Manager *manager);

    void DoCheckSkateCelebrity();

    void DoCheckPostGameAchievements();

    void DoCheckPostUploadAchievements();

private:
    void CheckSkateCelebrityAchievement(EventType event);

    void CheckPostGameAchievements(EventType event);

    void CheckPostUploadAchievements(EventType event);

    void Reset();

    // 0x82C62928
    virtual bool AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg) { return false; }

    // 0x82C62938
    virtual FilterResult FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg) { return FR_NotFiltered; }

    // Never entered by message (the binary's assert reports line 42 of the original header).
    // 0x82C62948
#line 42
    virtual void EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg) { XCORE_ASSERT(xFAIL); }

    virtual void OnEvent(const Sk8::Net::OutputEvent &event);
};

bool IsValidUploadableContent(Sk8::Net::ContentType ct);

} // namespace Flow
} // namespace Sk8

#endif // MAIN_FLOW_STATES_STATEONLINEACHIEVEMENTS_H
