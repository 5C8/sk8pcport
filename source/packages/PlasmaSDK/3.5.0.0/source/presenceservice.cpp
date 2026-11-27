// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::PresenceServiceImpl: the Fesl presence service ("pres"), its response readers and presence info classes.

#include "fesl/presenceservice.h"
#include "fesl/transactionkind.h"
#include "fesl/internal/attributemapimpl.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/internal/serviceimpl.h"
#include "fesl/internal/titleparametersimpl.h"

#include <stdio.h>
#include <string.h>

namespace Fesl {

const char *PRESENCE_SERVICE_NAME = "pres";  // the service's name in its transaction kinds (PresenceServiceImpl::Init)

TransactionKind PRESENCE_TXN_PRESENCE_SUBSCRIBE;
TransactionKind PRESENCE_TXN_PRESENCE_UNSUBSCIBE;
TransactionKind PRESENCE_TXN_SET_PRESENCE_STATUS;
TransactionKind PRESENCE_TXN_ASYNC_PRESENCE_STATUS_EVENT;
const TransactionKind *gPresenceServiceTxnKinds[5] = { &PRESENCE_TXN_PRESENCE_SUBSCRIBE, &PRESENCE_TXN_PRESENCE_UNSUBSCIBE,
    &PRESENCE_TXN_SET_PRESENCE_STATUS, &PRESENCE_TXN_ASYNC_PRESENCE_STATUS_EVENT };  // NULL-terminated

/// The presence service (12 bytes): subscribes to or unsubscribes from the presence of users and sets the user's own
/// presence status; static helpers encode user id lists and decode PresenceUserInfo and status strings.
class PresenceServiceImpl : public PresenceService, public ServiceImpl
{
protected:
    static bool sInitialized;

public:






    // 0x8326A9E8
    PresenceServiceImpl(ServiceHubImpl *shi) : ServiceImpl(shi)
    {
        Init();
    }

    // 0x8326AA58
    void Init()
    {
        if (!sInitialized)
        {
            PRESENCE_TXN_PRESENCE_SUBSCRIBE.Init(PRESENCE_SERVICE_NAME, "PresenceSubscribe");
            PRESENCE_TXN_PRESENCE_UNSUBSCIBE.Init(PRESENCE_SERVICE_NAME, "PresenceUnsubscribe");
            PRESENCE_TXN_SET_PRESENCE_STATUS.Init(PRESENCE_SERVICE_NAME, "SetPresenceStatus");
            PRESENCE_TXN_ASYNC_PRESENCE_STATUS_EVENT.Init(PRESENCE_SERVICE_NAME, "AsyncPresenceStatusEvent");
            sInitialized = true;
        }
    }
    // 0x8326AB20
    virtual Transactor *GetTransactor()
    {
        return GetServiceHubImpl()->GetFeslConnTransactor();
    }
    // 0x8326AB68
    virtual const TransactionKind *GetTransactionKind(const Transaction *ft)
    {
        char txnName[32];

        if (!ft->GetString("TXN", txnName, sizeof(txnName)))
        {
            return NULL;
        }
        for (const TransactionKind **ftkpp = gPresenceServiceTxnKinds; *ftkpp != NULL; ftkpp++)
        {
            const char *curName = (*ftkpp)->GetTransactionName();
            if (strcmp(curName, txnName) == 0)
            {
                return *ftkpp;
            }
        }
        return NULL;
    }

    // 0x8326ACB0
    void InitTxn(Transaction *ft, const char *txnName)
    {
        ft->Clear();
        ft->SetKind('pres');
        ft->AddString("TXN", txnName);
    }
    // 0x8326AC58
    virtual void PresenceSubscribe(Transaction *ft, const __int64 users[], unsigned int numUsers)
    {
        InitTxn(ft, PRESENCE_TXN_PRESENCE_SUBSCRIBE.GetTransactionName());
        EncodeUserIdRequests(ft, users, numUsers);
    }
    // 0x8326AD08
    virtual void PresenceUnsubscribe(Transaction *ft, const __int64 users[], unsigned int numUsers)
    {
        InitTxn(ft, PRESENCE_TXN_PRESENCE_UNSUBSCIBE.GetTransactionName());
        EncodeUserIdRequests(ft, users, numUsers);
    }
    // 0x8326AD60
    virtual void SetPresenceStatus(Transaction *ft, const PresenceStatusInfo *statusInfo)
    {
        InitTxn(ft, PRESENCE_TXN_SET_PRESENCE_STATUS.GetTransactionName());

        const char *statusEnumString = GetPresenceStatusStringFromStatus(statusInfo->GetStatus());
        ft->AddString("status.show", statusEnumString);

        if (statusInfo->GetStatusText()[0] != 0)
            ft->AddString("status.status", statusInfo->GetStatusText());

        if (statusInfo->GetProductText()[0] != 0)
            ft->AddString("status.prod", statusInfo->GetProductText());

        StringMapAttributeMap<32,256> attribs(6);

        // The title id is always the one of TitleParameters.
        unsigned int titleId = GetServiceHubImpl()->GetTitleParameters()->GetTitleInfo()->GetXb360TitleId();
        FESL_VERIFY((titleId == statusInfo->GetTitleId() || statusInfo->GetTitleId() == 0) && "Warning: ignoring specified titleId in favor of the one set in TitleParameters...");
        attribs.SetInt("titleid", titleId);

        // The other attributes only when set: the game session, the game's extra text and the flags (each a "true"
        // attribute: voiceenabled, passive, joinable).





        if (statusInfo->GetSessionIdText()[0] != 0)
            attribs.SetString("sessionid", statusInfo->GetSessionIdText());

        if (statusInfo->GetExtraText()[0] != 0)
            attribs.SetString("extra", statusInfo->GetExtraText());

        int flags;
        flags = statusInfo->GetFlags();
        if (flags & FLAG_VOIP_CAPABLE)
            attribs.SetString("voiceenabled", "true");

        if (flags & FLAG_SUSPEND_MESSAGES)
            attribs.SetString("passive", "true");

        if (flags & FLAG_GAME_JOINABLE)
            attribs.SetString("joinable", "true");

        attribs.WriteToTxnAsMap(ft, "status.attributes.{", "}");

    }



    /// Writes the user id list: "requests.[]" and each "requests.<i>.userId"; nothing for an empty list.
    // 0x8326B1A0
    static void EncodeUserIdRequests(Transaction *ft, const __int64 users[], unsigned int numUsers)
    {
        if (users == NULL || numUsers == 0)
            return;

        char nameBuf[256];
        ft->AddInt("requests.[]", numUsers);



        for (unsigned int i = 0; i < numUsers; i++)
        {
            sprintf(nameBuf, "requests.%d.userId", i);
            ft->AddInt64(nameBuf, users[i]);
        }
    }


    /// Reads a user (prefix + ".id", ".name", ".xuid") into userInfo.
    // 0x8326A608
    static void DecodePresenceUserInfo(const Transaction *ft, const char *prefix, PresenceUserInfo &userInfo)
    {
        char attribNameBuffer[64];
        char name[32];
        sprintf(attribNameBuffer, "%s.id", prefix);
        userInfo.SetId(ft->GetInt64(attribNameBuffer, 0));

        // (An empty name when the field is missing.)
        name[0] = 0;
        sprintf(attribNameBuffer, "%s.name", prefix);
        ft->GetString(attribNameBuffer, name, sizeof(name));
        userInfo.SetName(name);

        // The Xbox LIVE user id.
        sprintf(attribNameBuffer, "%s.xuid", prefix);
        unsigned __int64 xuid = ft->GetInt64(attribNameBuffer, 0);
        userInfo.SetXuid(xuid);
    }




    /// The status of a status string ("chat", "away", ...); STATUS_UNKNOWN for anything else.
    // 0x8326A868
    static PresenceService::PresenceStatus GetPresenceStatusFromString(const char *statusString)
    {
        if (strcmp(statusString, "chat") == 0)
            return STATUS_CHAT;
        else if (strcmp(statusString, "away") == 0)
            return STATUS_AWAY;
        else if (strcmp(statusString, "dnd") == 0)
            return STATUS_DND;
        else if (strcmp(statusString, "xa") == 0)
            return STATUS_XA;
        else if (strcmp(statusString, "game") == 0)
            return STATUS_GAME;
        else if (strcmp(statusString, "disc") == 0)
            return STATUS_OFFLINE;
        else if (strcmp(statusString, "unknown") == 0)
            return STATUS_UNKNOWN;

        // (Not a status the server sends.)
        FESL_VERIFY(false && "Unknown presence status.");
        return STATUS_UNKNOWN;
    }




    /// The status string of a status (what SetPresenceStatus sends as status.show).
    // 0x8326B280
    static const char *GetPresenceStatusStringFromStatus(PresenceService::PresenceStatus status)
    {
        switch (status)
        {
            case STATUS_CHAT:
                return "chat";
            case STATUS_AWAY:
                return "away";
            case STATUS_DND:
                return "dnd";
            case STATUS_XA:
                return "xa";
            case STATUS_OFFLINE:
                return "disc";
            case STATUS_GAME:
                return "game";
            case STATUS_UNKNOWN:
                return "unknown";
        }

        // (Not a PresenceStatus.)
        FESL_VERIFY(false && "Unknown presence status.");
        return "unknown";
    }
};

bool PresenceServiceImpl::sInitialized;  // whether the transaction kinds are initialized (Init, once for all instances)

// PresenceSubscriptionBaseResult


/// Reads the outcome of each user of a (un)subscribe request ("responses.<i>.owner" and ".outcome") into an array
/// allocated from the Fesl allocator.
// 0x83234248
PresenceSubscriptionBaseResult::PresenceSubscriptionBaseResult(const Transaction *ft)
{
    AllocNamePusher tempMemPusher("PresenceSubscriptionBaseResult");

    mNumOutcomes = ft->GetInt("responses.[]", 0);
    mOutcomes = NULL;

    if (mNumOutcomes == 0)
    {
        return;
    }

    unsigned int arraySize;
    arraySize = mNumOutcomes * sizeof(PresenceRequestOutcome);
    mOutcomes = (PresenceRequestOutcome *)AllocatorImpl::InternalInstance()->Alloc(arraySize, ALLOCATION_TYPE_DEFAULT);

    int errCode;
    char buffer[64];

    PresenceUserInfo userInfo;

    for (unsigned int i = 0; i < mNumOutcomes; i++)
    {
        sprintf(buffer, "responses.%d.owner", i);
        PresenceServiceImpl::DecodePresenceUserInfo(ft, buffer, userInfo);

        sprintf(buffer, "responses.%d.outcome", i);
        errCode = ft->GetInt(buffer, 0);

        // Constructed in place in the array.
        new (&mOutcomes[i]) PresenceRequestOutcome(userInfo, errCode);
    }
}
// 0x83234420
PresenceSubscriptionBaseResult::~PresenceSubscriptionBaseResult()
{
    // (The outcomes were constructed in place: destroyed in place, then the array is freed.)
    for (unsigned int i = 0; i < mNumOutcomes; i++)
        mOutcomes[i].~PresenceRequestOutcome();
    AllocatorImpl::InternalInstance()->Free(mOutcomes, ALLOCATION_TYPE_DEFAULT);
}

// PresenceAsyncPresenceStatusEventResult
// 0x832344C8
PresenceAsyncPresenceStatusEventResult::PresenceAsyncPresenceStatusEventResult(Transaction *ft)
{

    PresenceServiceImpl::DecodePresenceUserInfo(ft, "owner", mUserInfo);


    mInitialStatusDownload = (ft->GetInt("initial", 0) != 0);

    char buffer[256] = "";
    ft->GetString("status.show", buffer, sizeof(buffer));
    mStatusInfo.SetStatus(PresenceServiceImpl::GetPresenceStatusFromString(buffer));

    ft->GetString("status.status", buffer, sizeof(buffer));
    mStatusInfo.SetStatusText(buffer);

    ft->GetString("status.prod", buffer, sizeof(buffer));
    mStatusInfo.SetProductText(buffer);

    TransactionAttributeMap attribs(ft, "status.attributes.{", "}");

    attribs.GetString("sessionid", buffer, sizeof(buffer));
    mStatusInfo.SetSessionIdText(buffer);

    unsigned int titleId = attribs.GetInt("titleid", 0);
    mStatusInfo.SetTitleId(titleId);

    attribs.GetString("extra", buffer, sizeof(buffer));
    mStatusInfo.SetExtraText(buffer);

    attribs.GetString("title", buffer, sizeof(buffer));
    mStatusInfo.SetTitleText(buffer);

    // The flags.

    int flags = 0;

    attribs.GetString("voiceenabled", buffer, sizeof(buffer));
    if (strcmp(buffer, "true") == 0)
        flags |= PresenceService::FLAG_VOIP_CAPABLE;

    attribs.GetString("passive", buffer, sizeof(buffer));
    if (strcmp(buffer, "true") == 0)
        flags |= PresenceService::FLAG_SUSPEND_MESSAGES;

    attribs.GetString("joinable", buffer, sizeof(buffer));
    if (strcmp(buffer, "true") == 0)
        flags |= PresenceService::FLAG_GAME_JOINABLE;

    mStatusInfo.SetFlags(flags);
}

// PresenceUserInfo

// 0x832347C8
PresenceUserInfo::PresenceUserInfo() : mId(0)
{
    mXuid = 0;
    mName[0] = 0;
}
// 0x83234828
PresenceUserInfo::PresenceUserInfo(const __int64 id, const char *name, unsigned __int64 xuid)
{
    mId = id;
    Utilities::StringCopy(mName, sizeof(mName), name);
    mXuid = xuid;
}

// 0x832348A0
void PresenceUserInfo::SetName(const char *name)
{
    Utilities::StringCopy(mName, sizeof(mName), name);
}

// PresenceStatusInfo
// 0x832348D8
PresenceStatusInfo::PresenceStatusInfo()
{
    mStatus = PresenceService::STATUS_OFFLINE;
    mFlags = 0;
    mTitleId = 0;
    mStatusText[0] = 0;
    mProductText[0] = 0;
    mSessionIdText[0] = 0;
    mExtraText[0] = 0;
    mTitleText[0] = 0;
}
// 0x83234968
void PresenceStatusInfo::SetStatusText(const char *statusText)
{
    Utilities::StringCopy(mStatusText, sizeof(mStatusText), statusText);
}
// 0x832349A0
void PresenceStatusInfo::SetProductText(const char *productText)
{
    Utilities::StringCopy(mProductText, sizeof(mProductText), productText);
}
// 0x832349D8
void PresenceStatusInfo::SetSessionIdText(const char *sessionIdText)
{
    Utilities::StringCopy(mSessionIdText, sizeof(mSessionIdText), sessionIdText);
}
// 0x83234A10
void PresenceStatusInfo::SetExtraText(const char *extraText)
{
    Utilities::StringCopy(mExtraText, sizeof(mExtraText), extraText);
}
// 0x83234A48
void PresenceStatusInfo::SetTitleText(const char *titleText)
{
    Utilities::StringCopy(mTitleText, sizeof(mTitleText), titleText);
}

// PresenceService



/// Makes the presence service.
// 0x83234A80
Service *CreatePresenceService(ServiceHubImpl *shi)
{
    return static_cast<PresenceService *>(new PresenceServiceImpl(shi));
}

} // namespace Fesl
