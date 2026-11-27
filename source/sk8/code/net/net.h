// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Net::Network: the game's online front end. It forwards input events, messages, transactions and
/// presence to NetworkImpl, which owns the Plasma/Fesl connection, message queues, play-now, achievements,
/// and the pending game invite.

#ifndef NET_NET_H
#define NET_NET_H

#if defined _MSC_VER
    #pragma once
#endif

#include "netinputevent.h"
#include "netconfig.h"
#include "netmassive.h"
#include "netmessagequeue.h"
#include "netoutputevent.h"
#include "netplaynow.h"
#include "netpresencestack.h"
#include "nettransactionmanager.h"

namespace rw {
namespace core {
namespace filesys {

class DeviceDriver;
class INetworkConnection;

} // namespace filesys
} // namespace core
} // namespace rw

namespace Sk8 {
namespace Net {

class NetworkImpl;
class OutputEvent;

/// The game's online front end: forwards input events, messages, transactions, listeners and
/// presence to NetworkImpl.
class Network
{
    NetworkImpl *mImpl;

public:
    Network();

    ~Network();

    bool IsInited();

    void PanicExit();

    void Idle();

    void EnablePresentation(bool enable);

    void UpdatePresentation(float dT);

    int Flush();

    void PostEvent(const InputEvent &event);

    void SendMessage(const Ptr<Message> &message, __int64 destId, bool flush);

    int StartTransaction(const Ptr<ITransaction> &transaction, IEventListener *listener);

    void CancelTransaction(int trasactionId);

    void RegisterListener(IEventListener *listener);

    void UnregisterListener(IEventListener *listener);

    Ptr<IPresenceHandle> PushPresence(const char *debugName);
};

/// State of the online layer behind Network: the Fesl connection and its listeners, message queues,
/// play-now matchmaking, transactions, presence, achievements, game invites and the HTTP file device.
class NetworkImpl : public IEventBroadcaster, public DefConnectionListener
{
    typedef eastl::fixed_vector<IEventListener *,10,1,eastl::allocator> EventListeners;
    Network *mNet;
    Config mConfig;
    eastl::fixed_vector<IEventListener *,10,1,eastl::allocator> mListeners;
    PresenceManager mPresenceManager;
    PresenceStack mPresenceStack;
    DefAssociationManagerListener mAssociationManagerListener;
    InboundMessageQueue mGameManagerListener;
    OutboundMessageQueue mMessageQueue;
    PlayNowManager mPlayNowManager;
    TransactionManager mTransactionManager;
    DefAchievementManagerListener mAchievementManagerListener;
    xcore::StopWatch mTimer;
    Ptr<IPresenceHandle> mPresenceHandler;
    Massive mMassive;
    bool mIsConnectionReady;
    GameInvite mGameInvite;
    rw::core::filesys::INetworkConnection *mNetworkConnection;
    rw::core::filesys::DeviceDriver *mNetworkFileDriver;
    bool mIsBootFlowCompleted;

public:
    NetworkImpl(Network *net);

    void PanicExit();

    virtual ~NetworkImpl();

    void InitDirty();

    void InitHttpFileDevice();

    const Config &GetConfig() const;

    void Idle();

    void UpdatePresentation(float dT);

    void EnablePresentation(bool enable);

    int Flush();

    GameInvite *GetGameInvite();

    bool HasPendingGameInvite();

    void HandleGameInvite();

    void ClearPendingGameInvite();

    void SetBootFlowCompleted(bool isCompleted);

    virtual void BroadcastEvent(const OutputEvent &event, IEventListener *listener);

    virtual void BroadcastMessage(const Ptr<Message> &message, __int64 srcId);

    int StartTransaction(const Ptr<ITransaction> &transaction, IEventListener *listener);

    void CancelTransaction(int transactionId);

    void SendMessage(const Ptr<Message> &message, __int64 destId, bool flush);

    Ptr<IPresenceHandle> PushPresence(const char *debugName);

    void HandleEvent(const InputEvent &event);

    void RegisterListener(IEventListener *listener);

    void UnregisterListener(IEventListener *listener);

private:
    void DoCreateAccount(const InputEvent_CreateAccount &event);

    void DoConnect(const InputEvent_Connect &event);

    void DoDisconnect(const InputEvent_Disconnect &event);

    void DoEnumGames(const InputEvent_EnumGames &event);

    void DoJoinGame(const InputEvent_JoinGame &event);

    void DoJoinGame_UserId(const InputEvent_JoinGame_UserId &event);

    void DoJoinGame_GameInvite(const InputEvent_JoinGame_GameInvite &event);

    void DoLookupGame(const InputEvent_LookupGame &event);

    void DoSetVoiceEnable(const InputEvent_SetVoiceEnable &event);

    void DoLeaveGame(const InputEvent_LeaveGame &event);

    void DoStartGame(const InputEvent_StartGame &event);

    void DoGetFriendList(const InputEvent_GetFriendList &event);

    void DoGetSkatingWith(const InputEvent_GetSkatingWith &event);

    void DoShowPlayerReview(const InputEvent_ShowPlayerReview &event);

    void DoShowFriendsRequest(const InputEvent_ShowFriendsRequest &event);

    void DoShowGamerCard(const InputEvent_ShowGamerCard &event);

    void DoShowMessageCompose(const InputEvent_ShowMessageCompose &event);

    void DoShowGameInvite(const InputEvent_ShowGameInvite &event);

    void DoPlayNow(const InputEvent_PlayNow &event);

    void DoCancelPlayNow(const InputEvent_CancelPlayNow &event);

    void DoGetRecentSkatersList(const InputEvent_GetRecentSkatersList &event);

    void DoAddRecentPlayersToList(const InputEvent_AddRecentPlayersToList &event);

    void DoRemoveRecentPlayersFromList(const InputEvent_RemoveRecentPlayersFromList &event);

    void DoDeleteAllRecentPlayers(const InputEvent_DeleteAllRecentPlayers &event);

    void DoGrantAchievement(const InputEvent_GrantAchievement &event);

    void DoRemoveAchievement(const InputEvent_RemoveAchievement &event);

    void DoLookupProgression(const InputEvent_LookupProgression &event);

    virtual void OnConnectionReady(const Fesl::PersistedLoginInfo *persistedLoginInfo);

    virtual void OnXb360ConnectionGameInviteAccepted(int userIndex, const unsigned __int64 *toJoin);

    virtual void OnConnectionDisconnect();

    virtual void OnConnectionLost(int err);
};

} // namespace Net
} // namespace Sk8

namespace {

void *PlasmaAlloc(unsigned int size, const char *reason, unsigned int at);

void PlasmaFree(void *ptr, unsigned int at);

void PlasmaAsserter(const char *expr, const char *file, long line);

bool IsIgnored(const char *msg);

int DirtyDebugLogger(void *formal, const char *pText);

void PlasmaLogger(void *data, const char *msg);

void *Sk8NetAlloc(unsigned int size, const char *debugName);

void Sk8NetFree(void *ptr);

const char *GetCurrentLocale();

}

#endif // NET_NET_H
