// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Flow::StateOnlineRecentSkaters: the online recent skaters (recent players list) flow state.

#ifndef MAIN_FLOW_STATES_STATEONLINERECENTSKATERS_H
#define MAIN_FLOW_STATES_STATEONLINERECENTSKATERS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "StateOnlineBase.h"

namespace Fesl {

class AssociationListType;

} // namespace Fesl

namespace Sk8 {
namespace Flow {

class Manager;

} // namespace Flow

namespace Net {

class OutputEvent;

} // namespace Net

namespace Flow {

/// The recent skaters state (STATE_OnlineRecentSkaters): keeps the online list of recently met players in sync with
/// the association manager (load, add, delete, save) and the platform's recent player list.
class StateOnlineRecentSkaters : public StateOnlineBase
{
public:
    enum AssociationManagerEvents
    {
        AME_NULL = 0,
        AME_Added = 1,
        AME_Deleted = 2,
        AME_Loaded = 3,
    };

    enum
    {
        STATE_TYPE = 7,
    };

private:
    __int64 mRecentSkaterIds[50];
    Fesl::AssociationListType *mListType;
    bool mHasRecord;
    bool mRecordIsLoaded;
    __int64 mPendingAddUserIds[50];
    StateOnlineRecentSkaters::AssociationManagerEvents mAssociationManagerEvent;
    Sk8::Net::Ptr<Sk8::Net::ITransaction> mTransactionResult;
    bool mHasError;

public:
    // 0x82C41688, 0x82C41698 (on one line of the original header)
#line 30
    virtual StateType GetType() const { return STATE_OnlineRecentSkaters; } virtual const char *GetName() const { return "StateOnlineRecentSkaters"; }

    StateOnlineRecentSkaters(Manager *manager);

    // 0x82C41728 (mTransactionResult releases its transaction)
#line 34
    virtual ~StateOnlineRecentSkaters() {}

    void LoadRecentPlayers();

    void AddRecentPlayers(__int64 newPlayers[], int numberOfNewPlayers);

private:
    void RecentPlayersUpdated(EventType event);

    void DeleteAll(EventType event);

    void AddAll(EventType event);

    void SaveRecentSkaterUserIds(EventType event);

    void GetRecentSkatersUserIds(EventType event);

    void GetRecentPlayerList(EventType event);

    void DeletePlayers(EventType event);

    void AddPlayers(EventType event);

    void UpdateNewRecentSkaterUserIds(EventType event);

    void PS3GetRecentPlayerList(EventType event);

    void PS3DeleteAll(EventType event);

    void Resync();

    void Reset();

    bool IsUserExist(__int64);

    int GetNumberOfRecentSkaters();

    int GetNumberOfPendingAddSkaters();

    bool IsDesynchronized();

#line 70
    virtual bool AcceptImpl(const Sk8::Net::Ptr<StateMessage> &msg) { return false; }
    virtual FilterResult FilterImpl(const Sk8::Net::Ptr<StateMessage> &msg) { return FR_NotFiltered; }
    virtual void EnterImpl(const Sk8::Net::Ptr<StateMessage> &msg) { XCORE_ASSERT(xFAIL); }

    virtual void OnEvent(const Sk8::Net::OutputEvent &event);

    // 0x82C41710: no network messages
#line 76
    virtual void OnMessage(const Sk8::Net::Ptr<Sk8::Net::Message> &msg, __int64 srcId) {}
};

} // namespace Flow
} // namespace Sk8

#endif // MAIN_FLOW_STATES_STATEONLINERECENTSKATERS_H
