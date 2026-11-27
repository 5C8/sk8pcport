// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Default Plasma (FESL) listeners of the online network: each one keeps the event broadcaster
/// it reports to and implements the listener callbacks the game does not handle as empty bodies.

#ifndef NET_NETLISTENERS_H
#define NET_NETLISTENERS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/fixed_vector.h"
#include "fesl/achievementmanager/achievementmanagerlistener.h"
#include "fesl/associationmanager/associationmanagerlistener.h"
#include "fesl/communicator/commlistener.h"
#include "fesl/connection.h"
#include "fesl/gamebrowser/gamebrowserlistener.h"
#include "fesl/gamemanager/gamemanagerlistener.h"

namespace Sk8 {
namespace Net {

class IEventBroadcaster;
struct NetUserData;

/// Achievement manager listener: looks up the achievement progression of a list of users (at most
/// 100 per lookup) and reports promotions and awards.
class DefAchievementManagerListener : public Fesl::AchievementManagerListener
{
    typedef eastl::fixed_vector<__int64,100,1,eastl::allocator> ProgessionLookupUsers;
protected:
    IEventBroadcaster *mBroadcaster;
    eastl::fixed_vector<__int64,100,1,eastl::allocator> mUsers;
    bool mInLookup;

public:
    DefAchievementManagerListener(IEventBroadcaster *broadcaster)
    : mBroadcaster(broadcaster),
      mInLookup(false)
    {
    }

    void ClearLookups();

    void DoLookup(const __int64 *users, unsigned int count);

protected:
    void DoLookupInternal();

    virtual void OnPromote(Fesl::AchievementLevelSequence *seq, int err);

    virtual void OnDemote(Fesl::AchievementLevelSequence *seq, int err);

    virtual void OnLookUpSequenceHistoryComplete(Fesl::AchievementLevelSequence *seq, int err);

    virtual void OnLookUpAwardHistoryComplete(Fesl::AchievementAward *award, int err);

    virtual void OnGrant(Fesl::AchievementAward *award, int err);

    virtual void OnRemove(Fesl::AchievementAward *award, int err);

    virtual void OnLookUpAwardGroupHistoryComplete(Fesl::AchievementAwardGroup *group, int err);

    virtual void OnLookUpAwardsComplete(int err);

    virtual void OnLookUpSequencesComplete(int err);

    virtual void OnAwardsGranted(Fesl::AchievementAwardList *awardsGranted, int err, Fesl::AwardErrorMap *map);

    virtual void OnAwardsRemoved(Fesl::AchievementAwardList *awardsRemoved, int err, Fesl::AwardErrorMap *map);

    virtual void OnPromoteInSequenceComplete(Fesl::AchievementLevelSequenceList *seqList, int err, Fesl::SequenceErrorMap *map);

    virtual void OnDemoteInSequenceComplete(Fesl::AchievementLevelSequenceList *seqList, int err, Fesl::SequenceErrorMap *map);
};

/// Association manager (friends, blocked and recent player lists) listener.
class DefAssociationManagerListener : public Fesl::AssociationManagerListener
{
protected:
    IEventBroadcaster *mBroadcaster;

public:
    DefAssociationManagerListener(IEventBroadcaster *broadcaster)
    : mBroadcaster(broadcaster)
    {
    }

    virtual void OnListLoaded(const Fesl::AssociationList *list, int err);

    virtual void OnAssociationsAdded(const Fesl::AssociationList *list, const Fesl::AssociationListOutcomeCollection *err, int a3);

    virtual void OnAssociationsDeleted(const Fesl::AssociationList *list, const Fesl::AssociationListOutcomeCollection *err, int a3);
};

/// Connection (login, accounts, LAN) listener.
class DefConnectionListener : public Fesl::ConnectionListener
{
protected:
    IEventBroadcaster *mBroadcaster;

public:
    DefConnectionListener(IEventBroadcaster *broadcaster)
    : mBroadcaster(broadcaster)
    {
    }

protected:
    virtual void OnConnectionInitialized()
    {
    }

    virtual void OnConnectionInitializedFail(int err)
    {
    }

    virtual void OnXb360ConnectionGameInviteAccepted(int, const unsigned __int64 *) = 0;

    virtual void OnConnectionReady(const Fesl::PersistedLoginInfo *persistedLoginInfo);

    virtual void OnConnectionLANReady()
    {
    }

    virtual void OnConnectionNoAuthReady()
    {
    }

    virtual void OnConnectionDisconnect();

    virtual void OnConnectionFail(int err);

    virtual void OnConnectionLANFail(int err)
    {
    }

    virtual void OnConnectionLost(int err);

    virtual void OnConnectionPrepareForCreateAccountError(int err)
    {
    }

    virtual void OnConnectionCreateAccountError(int err)
    {
    }

    virtual void OnConnectionCreateAccountError(int err, int validationErrors, const Fesl::NameValuePair<int> *a3);

    virtual void OnConnectionCreateSubAccountError(int err)
    {
    }

    virtual void OnConnectionLoginAccountError(int err, int numValidationErrors, const Fesl::NameValuePair<int> *validationErrors)
    {
    }

    virtual void OnConnectionLoginAccountError(int err);

    virtual void OnConnectionLoginSubAccountError(int err)
    {
    }

    virtual void OnConnectionDisableSubAccountError(int err)
    {
    }

    virtual void OnConnectionDisplayLoginAccount()
    {
    }

    virtual void OnConnectionProfileSelected();

    virtual void OnConnectionDisplayCreateAccount(const char *tosText, const Fesl::CreateAccountCountryList *countryList);

    virtual void OnConnectionDisplaySubAccounts(const Fesl::SubAccountList *subAccountList)
    {
    }

    virtual void OnConnectionDisplaySuggestedAccountNames(const Fesl::CreateAccountSuggestedNameList *namesResult, Fesl::CreateAccountParameters *params)
    {
    }

    virtual void OnConnectionDisplaySuggestedSubAccountNames(const Fesl::CreateAccountSuggestedNameList *namesResult, Fesl::CreateAccountParameters *params)
    {
    }

    virtual void OnPS3ConnectionNpBasicEvent(int event, int retCode, unsigned int reqId);

    virtual void OnPS3ConnectionNpBasicEventData(int event, const SceNpUserInfo *userInfo, void *data, unsigned int dataSize);
};

/// Game browser (lobbies, game lists, play now) listener.
class DefGameBrowserListener : public Fesl::GameBrowserListener
{
protected:
    IEventBroadcaster *mBroadcaster;

public:
    DefGameBrowserListener(IEventBroadcaster *broadcaster)
    : mBroadcaster(broadcaster)
    {
    }

protected:
    virtual void OnLobbyList(int err);

    virtual void OnTotalActivePlayerCount(int count, int err)
    {
    }

    virtual void OnLobbyActivePlayerCount(Fesl::GameBrowserLobby *lobby, int err)
    {
    }

    virtual void OnGameList(Fesl::GameBrowserLobby *lobby, int err);

    virtual void OnGameData(Fesl::GameBrowserGame *game, int err)
    {
    }

    virtual void OnGamePing(int lr, int gr)
    {
    }

    virtual void OnLookupPlayersAndDetailsComplete(Fesl::GameBrowserGame *game, int err)
    {
    }

    virtual void OnRefreshGameComplete(Fesl::GameBrowserGame *game, int err)
    {
    }

    virtual void OnLookupGameComplete(Fesl::GameBrowserGame *game, const Fesl::LookupByUserKey *err, int a3);

    virtual void OnPlayNowStarted(int err)
    {
    }

    virtual void OnPlayNowCancelled(int err, Fesl::PlayNowCancelReason reason, const Fesl::AttributeMap *attributes)
    {
    }

    virtual void OnPlayNowStatus(const Fesl::AttributeMap *attributes)
    {
    }

    virtual void OnPlayNowJoinGame(int lobby, int game, const Fesl::AttributeMap *customAttributes, float matchQuality)
    {
    }

    virtual void OnPlayNowListGames(int availableServerCount, const Fesl::AttributeMap *customAttributes)
    {
    }

    virtual void OnPlayNowCreateGame(const Fesl::GameManagerCreateGameParamsEx *newGameParams, const Fesl::AttributeMap *attributes, float matchQuality)
    {
    }

    virtual void OnPlayNowDebugMessage(const char *message)
    {
    }
};

/// Game manager (hosted or joined game, players, host migration) listener.
class DefGameManagerListener : public Fesl::GameManagerListener
{
protected:
    IEventBroadcaster *mBroadcaster;

public:
    DefGameManagerListener(IEventBroadcaster *broadcaster)
    : mBroadcaster(broadcaster)
    {
    }

protected:
    virtual void OnGameJoined(Fesl::GameManagerGame *game, int err, int denialReason, const Fesl::DecodingBuffer *buf);

    virtual void OnGameQueued(Fesl::GameManagerQueuedGame *game);

    virtual void OnQueuePositionUpdated(Fesl::GameManagerQueuedGame *game);

    virtual void OnLeaveQueuedGameComplete(Fesl::GameManagerQueuedGame *game);

    virtual void OnQueuedGameDestroyed(Fesl::GameManagerQueuedGame *game)
    {
    }

    virtual void OnPlayerJoin(Fesl::GameManagerPlayer *player);

    virtual void OnPlayerLeave(Fesl::GameManagerPlayer *player, int reason);

    virtual void OnReceive(int from, const char *data, unsigned int dataSize, bool unsafe)
    {
    }

    virtual void OnLeaveGameComplete();

    virtual void OnGameDisconnected(int reason);

    virtual void OnGameCreated(Fesl::GameManagerHostedGame *game, int err);

    virtual void OnGameDestroyed();

    virtual void OnGameStart(int err);

    virtual void OnGameEnd()
    {
    }

    virtual void OnGameInterrupted()
    {
    }

    virtual void OnPlayerRequestedEntry(const char *name, __int64 id, int ref, const Fesl::AttributeMap *requestAttributes, const __int64 *group, unsigned int groupCount, __int64 playGroupRef)
    {
    }

    virtual void OnQueuedPlayerEntry(const Fesl::GameManagerQueuedPlayer *player, const Fesl::AttributeMap *requestAttributes, __int64 *usersInGroup, unsigned int numPlayersInGroup, __int64)
    {
    }

    virtual void OnAvailableSlotCountUpdate(int numAvailableSlots)
    {
    }

    virtual void OnQueuedKickResult(const Fesl::GameManagerQueuedPlayer *player, int err)
    {
    }

    virtual void OnDequeueResult(const Fesl::GameManagerQueuedPlayer *player, int err)
    {
    }

    virtual void OnQueuedPlayerExit(const Fesl::GameManagerQueuedPlayer *player)
    {
    }

    virtual void OnHostMigrationStart(int formal)
    {
    }

    virtual void OnHostMigrationFinish()
    {
    }

    virtual void OnReserveSeatsComplete(int err)
    {
    }

    virtual void OnClearReservationsComplete(int err)
    {
    }

    virtual void OnGameReset(const Fesl::AttributeMap *attributes, const __int64 *reservations, unsigned int reservationCount, const char *resetTicket, int maxPlayers)
    {
    }

    virtual void OnGameReclaim()
    {
    }

    virtual void OnSpeakingStatusChanged(Fesl::GameManagerPlayer *player, Fesl::GameManagerSpeakerStatus status);
};

/// Messenger (presence, friends, invites, text messages) listener.
class DefMessengerListener : public Fesl::CommListener
{
protected:
    IEventBroadcaster *mBroadcaster;

public:
    DefMessengerListener(IEventBroadcaster *broadcaster)
    : mBroadcaster(broadcaster)
    {
    }

    virtual void GetPresence(Fesl::PlasmaUser *, NetUserData &) = 0;

    virtual void OnUserPresenceUpdate(Fesl::PlasmaUser *from);

    virtual void OnReceivingPresenceSet(Fesl::PlasmaUser *changed, int err)
    {
    }

    virtual void OnLocalPresenceUpdated(Fesl::CommLocalUser *user, int err)
    {
    }

    virtual void OnAddFriend(Fesl::CommFriend *player, int err);

    virtual void OnRemoveFriend(Fesl::CommFriend *player, int err);

    virtual void OnPendingFriendResponse(Fesl::CommFriend *from, bool response)
    {
    }

    virtual void OnPendingFriendResponseSent(Fesl::CommFriend *to, bool response, int err)
    {
    }

    virtual void OnBlockUser(Fesl::CommBlockedUser *user, int err)
    {
    }

    virtual void OnUnblockUser(Fesl::CommBlockedUser *user, int err)
    {
    }

    virtual void OnSetBlockType(Fesl::CommBlockedUser *user, int err)
    {
    }

    virtual void OnAddRecentPlayer(Fesl::CommRecentPlayer *user, int err)
    {
    }

    virtual void OnRemoveRecentPlayer(Fesl::CommRecentPlayer *user, int err)
    {
    }

    virtual void OnGameInviteSent(Fesl::PlasmaUser *to, int err)
    {
    }

    virtual void OnGameInviteReceived(Fesl::PlasmaUser *from)
    {
    }

    virtual void OnGameInviteResponse(Fesl::PlasmaUser *from, bool response)
    {
    }

    virtual void OnGameInviteResponseSent(Fesl::PlasmaUser *to, bool response, int err)
    {
    }

    virtual void OnGameInviteRevoked(Fesl::PlasmaUser *from)
    {
    }

    virtual void OnGameInviteCancelled(Fesl::PlasmaUser *to, int err)
    {
    }

    virtual void OnMessageSent(Fesl::PlasmaUser *to, Fesl::CommTextMessage *msg, int err)
    {
    }

    virtual void OnChatMessageReceived(Fesl::CommTextMessage *msg)
    {
    }

    virtual void OnMessageBroadcasted(int err, int errCount, Fesl::PlasmaUser **users, int *errCodes)
    {
    }

    virtual void OnAppMessageReceived(const char *sender, const char *msg)
    {
    }

    virtual void OnFindUserResult(Fesl::CommUserList *foundUsers, int err)
    {
    }

    virtual void OnAdminGag(Fesl::CommLocalUser *user, bool isGagged)
    {
    }

    virtual void OnSystemMessage(Fesl::CommTextMessage *message)
    {
    }

    virtual void OnEmailForwardingChanged(Fesl::CommLocalUser *user, int err)
    {
    }
};

void UpdateSequence(Fesl::AchievementLevelSequence *seq, IEventBroadcaster *broadcaster);

} // namespace Net
} // namespace Sk8

#endif // NET_NETLISTENERS_H
