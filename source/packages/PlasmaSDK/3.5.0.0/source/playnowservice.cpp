// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::PlayNowServiceImpl: the Fesl Play Now matchmaking service ("pnow": start, cancel and poll a matchmaking
/// session, with status and debug updates sent back per domain partition) and the readers of its responses.

#include "fesl/debug.h"
#include "fesl/hubsingle.h"
#include "fesl/owner.h"
#include "fesl/transaction.h"
#include "fesl/transactionkind.h"
#include "fesl/transactor.h"
#include "fesl/communicator/plasmauser.h"
#include "fesl/communicator/plasmausermanager.h"
#include "fesl/gamebrowser/playnowoptionsfilter.h"
#include "fesl/playgroupmanager/playgroup.h"
#include "fesl/playgroupmanager/playgroupmanager.h"
#include "fesl/playgroupmanager/playgroupmember.h"
#include "fesl/internal/allocimpl.h"
#include "fesl/internal/heapstore.h"
#include "fesl/internal/playnowserviceimpl.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/internal/util.h"
#include "fesl/internal/gamebrowser/gamebrowserimpl.h"
#include "fesl/internal/gamebrowser/playnowoptionsfilterimpl.h"
#include "fesl/internal/gamebrowser/playnowoptionsimpl.h"
#include "fesl/internal/gamebrowser/playnowoptionspreferenceimpl.h"
#include "fesl/internal/gamebrowser/playnowoptionsthresholdimpl.h"

#include <stdio.h>
#include <string.h>

namespace Fesl {

const char *PLAYNOW_SERVICE_NAME = "pnow";  // the service's name in its transaction kinds

// The service's transactions (PlayNowServiceImpl::Init names them); Update and Status arrive unasked.
TransactionKind PLAYNOW_TXN_START;
TransactionKind PLAYNOW_TXN_CANCEL;
TransactionKind PLAYNOW_TXN_UPDATE;
TransactionKind PLAYNOW_TXN_GET_STATUS;
TransactionKind PLAYNOW_TXN_STATUS_UPDATE;
const TransactionKind *gFeslPlaynowServiceTxnKinds[6] = { &PLAYNOW_TXN_START, &PLAYNOW_TXN_CANCEL, &PLAYNOW_TXN_UPDATE,
    &PLAYNOW_TXN_GET_STATUS, &PLAYNOW_TXN_STATUS_UPDATE };  // NULL-terminated

bool PlayNowServiceImpl::msInitialized;  // whether the transaction kinds are initialized (Init, once for all instances)
const unsigned int PlayNowServiceImpl::PLAYNOW_MAX_FUNCTORS = 2;  // partitions with a session at the same time

/// Error code Start sets when the session's pool is smaller than the play group (no Fesl constant has this value).
enum { kPlayNowErrPoolTooSmall = -103 };










// 0x832312B0
PlayNowServiceImpl::PlayNowServiceImpl(ServiceHubImpl *shi) : ServiceImpl(shi)
{
    Init();
}
// 0x83231340
PlayNowServiceImpl::~PlayNowServiceImpl()
{
    msInitialized = false;
}
// 0x832313D0
void PlayNowServiceImpl::Init()
{
    if (!msInitialized)
    {
        PLAYNOW_TXN_START.Init(PLAYNOW_SERVICE_NAME, "Start");
        PLAYNOW_TXN_CANCEL.Init(PLAYNOW_SERVICE_NAME, "Cancel");
        PLAYNOW_TXN_UPDATE.Init(PLAYNOW_SERVICE_NAME, "Update");
        PLAYNOW_TXN_GET_STATUS.Init(PLAYNOW_SERVICE_NAME, "GetStatus");
        PLAYNOW_TXN_STATUS_UPDATE.Init(PLAYNOW_SERVICE_NAME, "Status");

        GetTransactor()->SetAsyncCallback(PLAYNOW_TXN_UPDATE, _OnUpdate, this);
        GetTransactor()->SetAsyncCallback(PLAYNOW_TXN_STATUS_UPDATE, _OnStatus, this);

        msInitialized = true;
    }
}
/// Starts a Play Now transaction of the given kind.
// 0x83231558
void PlayNowServiceImpl::InitTxn(Transaction *ft, TransactionKind &kind)
{
    ft->Clear();
    ft->SetKind('pnow');
    ft->AddString("TXN", kind.GetTransactionName());
}
/// Builds the Start transaction: the local user and the other members of its play group as players, the pool and
/// session options, ping sites, filters and preferences; the functors get the session's status and debug updates.
// 0x832315B8
void PlayNowServiceImpl::Start(Transaction *ft, PlayNowOptions *theOptions, const DomainPartition *partition, Functor2<Transaction *,void *> &statusFunctor, Functor2<Transaction *,void *> &debugUpdateFunctor)
{
    PlayNowOptionsImpl *options = static_cast<PlayNowOptionsImpl *>(theOptions);
    plasma_eastl::basic_string<char> value;
    value.reserve(256);

    InitTxn(ft, PLAYNOW_TXN_START);
    EncodePartition(ft, "partition.", partition);

    // Player 0 is the local user.
    PlasmaUser *localUser = HubSingle::Instance()->GetPlasmaUserManager()->GetLocalUser();

    // Session-wide settings.
    EncodeDebugThreshold(ft, options->GetDebugThreshold());

    // Option format version.
    ft->AddUInt("version", options->GetVersion());

    // Debug only: forces the host the server assigns.
    if (options->GetDebugHostAssignOverride() != 0)
    {
        ft->AddInt64("players.0.props.{debugHostAssignment}", options->GetDebugHostAssignOverride());
    }

    // The players: the local user, then every other member of the current play group.
    PlayGroup *currentPlayGroup = NULL;
    if (ServiceHubImpl::Instance()->GetPlayGroupManagerBase() != NULL)
        currentPlayGroup = ServiceHubImpl::Instance()->GetPlayGroupManager()->GetCurrentPlayGroup();

    unsigned int playerCount = (currentPlayGroup != NULL) ? currentPlayGroup->GetMemberCount() : 1;
    ft->AddInt("players.[]", playerCount);
    Owner currentUser(localUser->GetUserId(), kOwnerTypeUser);
    EncodePlayerId(ft, "players.0.", currentUser);

    // The members other than the group's owner (the local user) follow as players 1, 2, ...
    if (currentPlayGroup != NULL)
    {
        unsigned int indexCounter = 1;
        char attrName[128];
        for (unsigned int pgCounter = 0; pgCounter < currentPlayGroup->GetMemberCount(); pgCounter++)
        {
            PlayGroupMember *member = currentPlayGroup->GetMemberAtIndex(pgCounter);
            if (!member->IsOwner())
            {
                Owner user(member->GetUser()->GetUserId(), kOwnerTypeUser);
                sprintf(attrName, "players.%i.", indexCounter);
                EncodePlayerId(ft, attrName, user);
                sprintf(attrName, "players.%i.props.{name}", indexCounter++);
                ft->AddString(attrName, member->GetUser()->GetUsername());
            }
        }
    }

    // Player 0's properties: the session options.
    char temp[128];
    const char *propsPrefix = "players.0.props.";

    PlayNowOptions::SessionType sessionType = options->GetSessionType();
    EncodeSessionType(ft, propsPrefix, sessionType);

    // The local user's name.
    sprintf(temp, "%s{name}", propsPrefix);
    const char *localUserName = HubSingle::Instance()->GetPlasmaUserManager()->GetLocalUser()->GetUsername();
    ft->AddString(temp, localUserName);

    EncodeFirewallType(ft, propsPrefix);

    // The pool size: the play group for server searches, else the options' (at least the play group).
    unsigned int maxPGPoolSize = 1;
    if (currentPlayGroup != NULL)
    {
        maxPGPoolSize = currentPlayGroup->GetMemberCount();
    }

    sprintf(temp, "%s{poolMaxPlayers}", propsPrefix);

    if ((sessionType == PlayNowOptions::SESSION_TYPE_LIST_SERVERS) || (sessionType == PlayNowOptions::SESSION_TYPE_FIND_SERVER))
    {
        ft->AddInt(temp, maxPGPoolSize);
    }
    else if (options->GetPoolMaxPlayers() >= playerCount)
    {
        ft->AddInt(temp, options->GetPoolMaxPlayers());
    }
    else
    {
        // The pool cannot hold the play group: the transaction fails.

        FESL_VERIFY(false && "Error encoding PlayNow transaction - Max pool size < # of players in session");
        ft->SetErrorCode(kPlayNowErrPoolTooSmall);
    }

    sprintf(temp, "%s{poolTimeout}", propsPrefix);
    ft->AddInt(temp, options->GetPoolPlayerTimeout());

    // The player count the pool aims for over time ("seconds:count" pairs).
    PlayNowThresholdPairListImpl *pairList;
    sprintf(temp, "%s{poolTargetPlayers}", propsPrefix);

    if ((sessionType == PlayNowOptions::SESSION_TYPE_LIST_SERVERS) || (sessionType == PlayNowOptions::SESSION_TYPE_FIND_SERVER))
    {
        char temp2[128];
        sprintf(temp2, "0:%i", maxPGPoolSize);
        ft->AddString(temp, temp2);
    }
    else
    {
        PlayNowThresholdPairListImpl *pairList = static_cast<PlayNowThresholdPairListImpl *>(options->GetPoolPlayerCountThresholdList());
        pairList->GetThresholdPairListString(value);
        ft->AddString(temp, value.c_str());
    }

    // The properties counted so far: sessionType, name, firewallType, poolMaxPlayers, poolTimeout, poolTargetPlayers.
    int numProps = 6;

    if (options->GetVersion() == 0)
    {
        // Version 0 options have one fit threshold for the whole session.
        ++numProps;
        pairList = static_cast<PlayNowThresholdPairListImpl *>(options->GetPoolPlayerFitThresholdList());
        pairList->GetThresholdPairListString(value);
        sprintf(temp, "%s{fitThreshold}", propsPrefix);
        if (value.empty())
            ft->AddString(temp, "0:0");
        else
            ft->AddString(temp, value.c_str());
    }

    if ((sessionType == PlayNowOptions::SESSION_TYPE_RESET_SERVER) || (sessionType == PlayNowOptions::SESSION_TYPE_ASSIGN_HOST))
    {
        sprintf(temp, "%s{hostSetupTimeout}", propsPrefix);
        ft->AddInt(temp, options->GetHostSetupTimeout());
        ++numProps;
    }
    else if (sessionType == PlayNowOptions::SESSION_TYPE_LIST_SERVERS)
    {
        sprintf(temp, "%s{availableServerCount}", propsPrefix);
        ft->AddBool(temp, true);
        ++numProps;

        sprintf(temp, "%s{maxListServersResult}", propsPrefix);
        ft->AddInt(temp, options->GetListServersMaxCount());
        ++numProps;
    }

    // Ping sites, filters and preferences add their own properties.
    ServiceHubImpl *hubSingleImpl = ServiceHubImpl::Instance();
    GameBrowserImpl *browser = static_cast<GameBrowserImpl *>(hubSingleImpl->GetGameBrowser());
    numProps += browser->EncodePingSites(ft, propsPrefix);



    numProps += EncodeFilters(ft, propsPrefix, options);
    numProps += EncodePreferences(ft, propsPrefix, options);

    // The number of player 0's properties.
    ft->AddInt("players.0.props.{}", numProps);

    AddFunctors(partition, statusFunctor, debugUpdateFunctor);
}
/// Builds the Cancel transaction of a session and forgets the functors of its partition.
// 0x83231EA8
void PlayNowServiceImpl::Cancel(Transaction *ft, __int64 sessionId, const DomainPartition *partition)
{
    InitTxn(ft, PLAYNOW_TXN_CANCEL);

    EncodeSessionId(ft, "", sessionId, partition);

    ClearFunctors(partition);
}
// 0x83231F10
void PlayNowServiceImpl::GetStatus(Transaction *ft, __int64 sessionId, const DomainPartition *partition)
{
    InitTxn(ft, PLAYNOW_TXN_GET_STATUS);

    EncodeSessionId(ft, "", sessionId, partition);
}

// 0x83231F70
Transactor *PlayNowServiceImpl::GetTransactor()
{
    return GetServiceHubImpl()->GetFeslConnTransactor();
}
// 0x83231FB8
const TransactionKind *PlayNowServiceImpl::GetTransactionKind(const Transaction *ft)
{
    char txnName[32];

    if (!ft->GetString("TXN", txnName, sizeof(txnName)))
    {
        return NULL;
    }

    for (const TransactionKind **ftkpp = gFeslPlaynowServiceTxnKinds; *ftkpp != NULL; ftkpp++)
    {
        const char *curName = (*ftkpp)->GetTransactionName();
        if (strcmp(curName, txnName) == 0)
        {
            return *ftkpp;
        }
    }
    return NULL;
}








/// Writes a session id: "<prefix>id.id" and its partition under "<prefix>id.".
// 0x832320A8
void PlayNowServiceImpl::EncodeSessionId(Transaction *ft, const char *prefix, __int64 id, const DomainPartition *partition)
{
    char temp[128];
    sprintf(temp, "%sid.id", prefix);
    ft->AddInt64(temp, id);
    sprintf(temp, "%sid.", prefix);
    EncodePartition(ft, temp, partition);
}







/// Writes a player's owner id and type under prefix.
// 0x83232150
void PlayNowServiceImpl::EncodePlayerId(Transaction *ft, const char *prefix, const Owner &player)
{
    char temp[128];
    sprintf(temp, "%sownerId", prefix);
    ft->AddInt64(temp, player.GetId());
    sprintf(temp, "%sownerType", prefix);
    ft->AddInt(temp, player.GetType());
}







/// Writes a domain partition as "<prefix>partition".
// 0x83232200
void PlayNowServiceImpl::EncodePartition(Transaction *ft, const char *prefix, const DomainPartition *partition)
{
    char temp[128];
    sprintf(temp, "%spartition", prefix);

    char partitionString[100];
    partition->GetDomainPartitionString(partitionString);

    ft->AddString(temp, partitionString);
}
/// Writes a preference's fit thresholds ("0:0" when it has none).
// 0x83232288
void PlayNowServiceImpl::EncodePreferenceFitThresholds(Transaction *ft, const char *prefix, const PlayNowThresholdPairListImpl *fitThresholdList, const char *prefName)
{
    char attrName[128];
    plasma_eastl::basic_string<char> value;


    if (fitThresholdList->GetCount() == 0)
    {
        // No thresholds: any fit is accepted from the start.
        value = "0:0";
    }
    else
    {
        fitThresholdList->GetThresholdPairListString(value);
    }

    sprintf(attrName, "%s{fitThresholds-%s}", prefix, prefName);
    ft->AddString(attrName, value.c_str());
}
/// Writes the string and integer preferences as player 0's properties (with the other play group members' values of
/// the integer ones); returns the number of properties written.
// 0x83232368
int PlayNowServiceImpl::EncodePreferences(Transaction *ft, const char *prefix, PlayNowOptionsImpl *options)
{
    char attrName[128];

    plasma_eastl::basic_string<char> prefAttribName;
    plasma_eastl::basic_string<char> value;

    int numProperties = 0;

    // String preferences.
    options->ResetStringPreferenceIterator();
    PlayNowStringPreferenceImpl *stringPref = static_cast<PlayNowStringPreferenceImpl *>(options->GetNextStringPreference());
    while (stringPref != NULL)
    {
        // The value, its voting method, labels, fit table and weight.

        sprintf(attrName, "%s{pref-%s}", prefix, stringPref->GetName());
        plasma_eastl::basic_string<char> valueStr;
        valueStr.reserve(256);
        stringPref->GetValueString(valueStr);
        ft->AddString(attrName, valueStr.c_str());

        const char *votingMethod;

        switch (stringPref->GetVotingMethod())
        {
            case PlayNowStringPreference::VOTING_METHOD_LOTTERY:
                votingMethod = "lottery";
                break;
            case PlayNowStringPreference::VOTING_METHOD_PLURALITY:
                votingMethod = "plurality";
                break;
            default:
                votingMethod = "undefined";
                FESL_VERIFY(false && "Unknown voting method. Defaulting to undefined.");
                break;
        }
        sprintf(attrName, "%s{prefVotingMethod-%s}", prefix, stringPref->GetName());
        ft->AddString(attrName, votingMethod);

        sprintf(attrName, "%s{fitValues-%s}", prefix, stringPref->GetName());
        stringPref->GetLabelString(value);
        ft->AddString(attrName, value.c_str());

        sprintf(attrName, "%s{fitTable-%s}", prefix, stringPref->GetName());
        stringPref->GetTableString(value);
        ft->AddString(attrName, value.c_str());

        sprintf(attrName, "%s{fitWeight-%s}", prefix, stringPref->GetName());
        ft->AddInt(attrName, stringPref->GetWeight());

        numProperties += 5;

        if (options->GetVersion() != 0)
        {
            // Newer options have fit thresholds per preference.

            EncodePreferenceFitThresholds(ft, prefix, static_cast<PlayNowThresholdPairListImpl *>(stringPref->GetFitThresholdList()), stringPref->GetName());
            ++numProperties;
        }
        // The game attribute the preference is matched against ("U-" marks a user attribute).
        if (strlen(stringPref->GetMatchingGameAttrib()) != 0)
        {
            sprintf(attrName, "%s{prefToGame-%s}", prefix, stringPref->GetName());
            char attribMatchName[64];
            sprintf(attribMatchName, "U-%s", stringPref->GetMatchingGameAttrib());
            ft->AddString(attrName, attribMatchName);

            if (stringPref->GetMatchingOption() != PNOWPREF_MATCHING_OPTION_NORMAL)
            {
                const char *optionText;
                switch (stringPref->GetMatchingOption())
                {
                    case PNOWPREF_MATCHING_OPTION_MATCH_ONLY:
                        optionText = "matchunusedserver";
                        break;
                    default:
                        optionText = "undefined";
                        FESL_VERIFY(false && "Unknown matching option. Defaulting to undefined.");
                        break;
                }

                sprintf(attrName, "%s{prefToGameOps-%s}", prefix, stringPref->GetName());
                ft->AddString(attrName, optionText);
            }

            ++numProperties;
        }

        // Next string preference.
        stringPref = static_cast<PlayNowStringPreferenceImpl *>(options->GetNextStringPreference());
    }

    // Integer preferences.
    options->ResetIntegerPreferenceIterator();
    PlayNowIntegerPreferenceImpl *intPref = static_cast<PlayNowIntegerPreferenceImpl *>(options->GetNextIntegerPreference());
    while (intPref != NULL)
    {
        sprintf(attrName, "%s{pref-%s}", prefix, intPref->GetName());
        ft->AddInt(attrName, intPref->GetValue());

        sprintf(attrName, "%s{aggrPref-%s}", prefix, intPref->GetName());
        ft->AddBool(attrName, intPref->IsGroupPreference());

        // The value of every other play group member, as that player's property.
        PlayGroup *group = NULL;
        if (ServiceHubImpl::Instance()->GetPlayGroupManagerBase() != NULL)
            group = ServiceHubImpl::Instance()->GetPlayGroupManager()->GetCurrentPlayGroup();
        if (group != NULL)
        {
            unsigned int indexCounter = 1;
            for (unsigned int pgCounter = 0; pgCounter < group->GetMemberCount(); pgCounter++)
            {
                PlayGroupMember *member = group->GetMemberAtIndex(pgCounter);
                if (!member->IsOwner())
                {
                    // Numbered as in Start.
                    sprintf(attrName, "players.%i.props.{pref-%s}", indexCounter++, intPref->GetName());
                    ft->AddInt(attrName, intPref->GetValue(member));
                }
            }
        }

        sprintf(attrName, "%s{fitScale-%s}", prefix, intPref->GetName());
        ft->AddInt(attrName, intPref->GetScale());

        sprintf(attrName, "%s{fitWeight-%s}", prefix, intPref->GetName());
        ft->AddInt(attrName, intPref->GetWeight());

        numProperties += 3;

        if (options->GetVersion() != 0)
        {
            // Newer options have fit thresholds per preference.

            EncodePreferenceFitThresholds(ft, prefix, static_cast<PlayNowThresholdPairListImpl *>(intPref->GetFitThresholdList()), intPref->GetName());
            ++numProperties;
        }

        if (strlen(intPref->GetMatchingGameAttrib()) != 0)
        {
            sprintf(attrName, "%s{prefToGame-%s}", prefix, intPref->GetName());
            char attribMatchName[64];
            sprintf(attribMatchName, "U-%s", intPref->GetMatchingGameAttrib());
            ft->AddString(attrName, attribMatchName);

            if (intPref->GetMatchingOption() != PNOWPREF_MATCHING_OPTION_NORMAL)
            {
                const char *optionText;
                switch (intPref->GetMatchingOption())
                {
                    case PNOWPREF_MATCHING_OPTION_MATCH_ONLY:
                        optionText = "matchunusedserver";
                        break;
                    default:
                        optionText = "undefined";
                        FESL_VERIFY(false && "Unknown voting method. Defaulting to undefined.");  // the binary's message (copied from above)
                        break;
                }

                sprintf(attrName, "%s{prefToGameOps-%s}", prefix, intPref->GetName());
                ft->AddString(attrName, optionText);
            }

            ++numProperties;
        }

        intPref = static_cast<PlayNowIntegerPreferenceImpl *>(options->GetNextIntegerPreference());
    }

    return numProperties;
}
/// Writes the game protocol version and every filter (its accepted values joined by '|') as player 0's properties;
/// returns the number of properties written.
// 0x83232F20
int PlayNowServiceImpl::EncodeFilters(Transaction *ft, const char *prefix, PlayNowOptionsImpl *options)
{
    // filter-version and filterToGame-version.
    int numProperties = 2;

    char attribName[128];

    sprintf(attribName, "%s{filter-version}", prefix);
    ft->AddString(attribName, options->GetGameProtocolVersion());

    sprintf(attribName, "%s{filterToGame-version}", prefix);
    ft->AddString(attribName, "version");

    // The filters.

    options->ResetFilterIterator();
    PlayNowFilterImpl *filter = static_cast<PlayNowFilterImpl *>(options->GetNextFilter());
    plasma_eastl::fixed_string<char, 256, 1> filterValues;
    while (filter != NULL)
    {
        // The accepted values, "a|b|c".
        filterValues.clear();
        filter->ResetValueIterator();
        const char *value = filter->GetNextValue();
        while (value != NULL)
        {
            filterValues.append(value);
            value = filter->GetNextValue();
            if (value != NULL)
                filterValues.append("|");
        }




        sprintf(attribName, "%s{filter-%s}", prefix, filter->GetName());
        ft->AddString(attribName, filterValues.c_str());
        ++numProperties;

        // The game attribute the filter is matched against ("U-" marks a user attribute).
        if (strlen(filter->GetMatchingGameAttrib()) != 0)
        {
            sprintf(attribName, "%s{filterToGame-%s}", prefix, filter->GetName());


            char attribMatchName[64];
            sprintf(attribMatchName, "U-%s", filter->GetMatchingGameAttrib());
            ft->AddString(attribName, attribMatchName);
            ++numProperties;
        }
        filter = static_cast<PlayNowFilterImpl *>(options->GetNextFilter());
    }

    return numProperties;
}
// 0x83233258
void PlayNowServiceImpl::EncodeSessionType(Transaction *ft, const char *prefix, PlayNowOptions::SessionType playNowSessionType)
{
    char temp[128];

    const char *sessionType = "";
    switch (playNowSessionType)
    {
        case PlayNowOptions::SESSION_TYPE_FIND_SERVER:
            sessionType = "findServer";
            break;
        case PlayNowOptions::SESSION_TYPE_RESET_SERVER:
            sessionType = "resetServer";
            break;
        case PlayNowOptions::SESSION_TYPE_ASSIGN_HOST:
            sessionType = "assignHost";
            break;
        case PlayNowOptions::SESSION_TYPE_LIST_SERVERS:
            sessionType = "listServers";
            break;
        default:
            FESL_VERIFY(false && "Unknown session type.");
            break;
    }
    sprintf(temp, "%s{sessionType}", prefix);
    ft->AddString(temp, sessionType);
}
/// Writes the server's matchmaking debug level ("off", "high", "med" or "low").
// 0x832333A8
void PlayNowServiceImpl::EncodeDebugThreshold(Transaction *ft, PlayNowOptions::DebugThreshold debugThreshold)
{
    const char *debugThresholdValue = "";

    switch (debugThreshold)
    {
        case PlayNowOptions::DEBUG_THRESHOLD_OFF:
            debugThresholdValue = "off";
            break;

        case PlayNowOptions::DEBUG_THRESHOLD_HIGH:
            debugThresholdValue = "high";
            break;

        case PlayNowOptions::DEBUG_THRESHOLD_MED:
            debugThresholdValue = "med";
            break;

        case PlayNowOptions::DEBUG_THRESHOLD_LOW:
            debugThresholdValue = "low";
            break;

        default:
            FESL_VERIFY(false && "Unknown debug threshold.");
            break;
    }

    ft->AddString("debugLevel", debugThresholdValue);
}
// 0x832334D0
void PlayNowServiceImpl::AddFunctors(const DomainPartition *partition, Functor2<Transaction *,void *> &statusFunctor, Functor2<Transaction *,void *> &debugUpdateFunctor)
{
    for (unsigned int counter = 0; counter < PLAYNOW_MAX_FUNCTORS; counter++)
    {
        if (!mPartitionFunctorMap[counter].mStatusFunctor.IsValid())
        {
            // A free slot.
            mPartitionFunctorMap[counter].mPartition = *partition;
            mPartitionFunctorMap[counter].mStatusFunctor = statusFunctor;
            mPartitionFunctorMap[counter].mDebugUpdateFunctor = debugUpdateFunctor; break;
        } else
            // The partition already has a slot.
            if (mPartitionFunctorMap[counter].mPartition == *partition)
            {

                mPartitionFunctorMap[counter].mStatusFunctor = statusFunctor;
                mPartitionFunctorMap[counter].mDebugUpdateFunctor = debugUpdateFunctor;
                break;
            }
    }
}
// 0x83233748
void PlayNowServiceImpl::ClearFunctors(const DomainPartition *partition)
{
    for (unsigned int counter = 0; counter < PLAYNOW_MAX_FUNCTORS; counter++)
    {
        if (mPartitionFunctorMap[counter].mPartition == *partition)
        {
            mPartitionFunctorMap[counter].mStatusFunctor.Clear();
            mPartitionFunctorMap[counter].mDebugUpdateFunctor.Clear();
        }
    }
}
// 0x83233800
void PlayNowServiceImpl::OnStatus(Transaction *txn)
{
    PlayNowStatusResult result(txn);

    for (unsigned int counter = 0; counter < PLAYNOW_MAX_FUNCTORS; counter++)
    {
        // The slot of the session's partition.
        if (mPartitionFunctorMap[counter].mPartition == *result.GetPlayNowPartition())
        {

            mPartitionFunctorMap[counter].mStatusFunctor(txn, NULL);
            break;
        }
    }
}

/// An Update transaction: debug updates go to the debug functor of their partition; there are no other kinds.
// 0x832338E8
void PlayNowServiceImpl::OnUpdate(Transaction *txn)
{
    PlayNowUpdateResult result(txn);

    if (result.IsDebugUpdate())
    {

        for (unsigned int counter = 0; counter < PLAYNOW_MAX_FUNCTORS; counter++)
        {

            if (mPartitionFunctorMap[counter].mPartition == *result.GetPlayNowPartition())
            {

                mPartitionFunctorMap[counter].mDebugUpdateFunctor(txn, NULL);
                break;
            }
        }
    }
    else
    {

        FESL_VERIFY(false && "Not sure what to do with a non-debug PlayNow Update TXN...");
    }
}





/// Makes the Play Now service.
// 0x83233A30
Service *CreatePlayNowService(ServiceHubImpl *shi)
{
    return static_cast<PlayNowService *>(new PlayNowServiceImpl(shi));
}

// 0x83233AA0
PlayNowService::~PlayNowService()
{
}
/// Reads a Start response: the new session's id and partition.
// 0x83233AD8
PlayNowStartResult::PlayNowStartResult(Transaction *ft) : mPartition("")
{
    mId = ft->GetInt64("id.id", 0);
    char partition[100];
    ft->GetString("id.partition", partition, sizeof(partition));
    mPartition.SetDomainPartition(partition);
}
/// GetAttributes ("props.{name}").
// 0x83233B98
PlayNowStatusResult::PlayNowStatusResult(Transaction *ft) : mPartition(""), mTransaction(ft), mAttributeMap(ft, "props.{", "}")
{
    mId = ft->GetInt64("id.id", 0);

    char partition[100];
    ft->GetString("id.partition", partition, sizeof(partition));
    mPartition.SetDomainPartition(partition);

    mState = PLAYNOW_SESSION_STATE_NULL;
    char temp[64];
    if (ft->GetString("sessionState", temp, sizeof(temp)))
    {
        if (strcmp(temp, "NEW") == 0)
            mState = PLAYNOW_SESSION_STATE_NEW;
        else if (strcmp(temp, "ACTIVE") == 0)
            mState = PLAYNOW_SESSION_STATE_ACTIVE;
        else if (strcmp(temp, "COMPLETE") == 0)
            mState = PLAYNOW_SESSION_STATE_COMPLETE;
        else if (strcmp(temp, "ERROR") == 0)
            mState = PLAYNOW_SESSION_STATE_ERROR;
        else if (strcmp(temp, "CANCELLED") == 0)
            mState = PLAYNOW_SESSION_STATE_CANCELLED;
        else if (strcmp(temp, "DELETED") == 0)
            mState = PLAYNOW_SESSION_STATE_DELETED;
        else
            FESL_VERIFY(false && "Unknown PlayNow session state");
    }
}
/// and the debug trace, copied into mDebugMessage (an empty string when there is none).
// 0x83233DE8
PlayNowUpdateResult::PlayNowUpdateResult(Transaction *ft) : mPartition(""), mDebugMessage(NULL)
{
    AllocNamePusher tempMemPusher("PlayNowUpdateResult");

    mId = ft->GetInt64("id.id", 0);

    char partitionString[100];

    if (!ft->GetString("id.partition", partitionString, sizeof(partitionString)))
        FESL_VERIFY(false && "PlayNowUpdateResult txn sent w/o partition!");
    else
        mPartition.SetDomainPartition(partitionString);

    // The update type.
    mUpdateType[0] = '\0';
    if (!ft->GetString("updateType", mUpdateType, sizeof(mUpdateType)))
    {
        FESL_VERIFY(false && "PlayNowUpdateResult txn sent w/o updateType!");
    }

    mIsDebugUpdate = (strcmp("debug", mUpdateType) == 0);

    // The debug trace (-1: none).
    int debugMessageLen = ft->GetStringLength("debugTrace");
    if (debugMessageLen == -1)
    {
        mDebugMessage = Utilities::StringDup("");
    }
    else
    {
        unsigned int bufSize = debugMessageLen + 1;
        mDebugMessage = static_cast<char *>(AllocatorImpl::InternalInstance()->Alloc(bufSize, ALLOCATION_TYPE_DEFAULT));
        ft->GetString("debugTrace", mDebugMessage, bufSize);
    }
}
// 0x83234060
PlayNowUpdateResult::~PlayNowUpdateResult()
{
    AllocatorImpl::InternalInstance()->Free(mDebugMessage, ALLOCATION_TYPE_DEFAULT);
}
// 0x832340B8
void PlayNowServiceImpl::EncodeFirewallType(Transaction *ft, const char *prefix)
{
    const char *firewallTypeStr;

    GameBrowserFirewallType firewallType = ServiceHubImpl::Instance()->GetGameBrowser()->GetFirewallType();
    switch (firewallType)
    {
        case FIREWALL_TYPE_UNKNOWN:
            firewallTypeStr = "unknown";
            break;
        case FIREWALL_TYPE_OPEN:
            firewallTypeStr = "none";
            break;
        case FIREWALL_TYPE_SIMPLE:
            firewallTypeStr = "simple";
            break;
        case FIREWALL_TYPE_STRICT:
            firewallTypeStr = "strict";
            break;
        default:
            FESL_VERIFY(false && "Unknown firewall type.");
            firewallTypeStr = "";
            break;
    }

    char tagName[64];

    sprintf(tagName, "%s{firewallType}", prefix);
    ft->AddString(tagName, firewallTypeStr);
}

} // namespace Fesl
