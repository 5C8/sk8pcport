// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::PresenceService: subscribing to other users' presence and setting the user's own presence.

#ifndef FESL_PRESENCESERVICE_H
#define FESL_PRESENCESERVICE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "service.h"

namespace Fesl {

class PresenceStatusInfo;
class ServiceHubImpl;
class Transaction;

/// The presence service: subscribes to (and unsubscribes from) the presence of a list of users by
/// user id, and sets the presence status of the logged-in user.
class PresenceService : public Service
{
public:
    /// Presence status of a user.
    enum PresenceStatus
    {
        STATUS_OFFLINE = 0,
        STATUS_CHAT = 1,
        STATUS_AWAY = 2,
        STATUS_XA = 3,
        STATUS_GAME = 4,
        STATUS_DND = 5,
        STATUS_UNKNOWN = 6,
    };

    /// Presence flags of a user (bit mask).
    enum PresenceFlags
    {
        FLAG_NONE = 0,
        FLAG_VOIP_CAPABLE = 1,
        FLAG_GAME_JOINABLE = 2,
        FLAG_SUSPEND_MESSAGES = 4,
    };















































































    virtual ~PresenceService() {}  // 0x8326B4A0

    virtual void PresenceSubscribe(Transaction *ft, const __int64 *users, unsigned int numUsers) = 0;

    virtual void PresenceUnsubscribe(Transaction *ft, const __int64 *users, unsigned int numUsers) = 0;

    virtual void SetPresenceStatus(Transaction *ft, const PresenceStatusInfo *statusInfo) = 0;
};

/// A user in presence requests and notifications: Plasma user id, Xbox Live XUID and name.
class PresenceUserInfo
{
    __int64 mId;
    unsigned __int64 mXuid;
    char mName[32];

public:
    PresenceUserInfo(const __int64 id, const char *name, unsigned __int64 xuid);

    PresenceUserInfo();























































    virtual ~PresenceUserInfo() {}  // 0x8326A460

    const __int64 GetId() const;

















    void SetId(__int64 id) { mId = id; }  // 0x8326A700

    const char *GetName() const;

    void SetName(const char *name);

    const unsigned __int64 GetXuid() const;

































    void SetXuid(unsigned __int64 xuid) { mXuid = xuid; }  // 0x8326A730
};

/// The presence of a user: status, flags (PresenceFlags), title id, and the status, product, session
/// id, extra and title texts.
class PresenceStatusInfo
{
    PresenceService::PresenceStatus mStatus;
    int mFlags;
    unsigned int mTitleId;
    char mStatusText[128];
    char mProductText[128];
    char mSessionIdText[128];
    char mExtraText[256];
    char mTitleText[128];

public:
    PresenceStatusInfo();

    // Inline and empty (the final map has it only as an inline COMDAT; the members are plain data).
    ~PresenceStatusInfo() {}





























    int GetFlags() const { return mFlags; }  // 0x8326B050










    void SetFlags(int flags) { mFlags = flags; }  // 0x8326A7D8









    PresenceService::PresenceStatus GetStatus() const { return mStatus; }  // 0x8326B080











    void SetStatus(PresenceService::PresenceStatus status) { mStatus = status; }  // 0x8326A808









    const char *GetStatusText() const { return mStatusText; }  // 0x8326B0B0

    void SetStatusText(const char *statusText);























    const char *GetProductText() const { return mProductText; }  // 0x8326B0E0

    void SetProductText(const char *productText);



















    const char *GetSessionIdText() const { return mSessionIdText; }  // 0x8326B110

    void SetSessionIdText(const char *sessionIdText);


























    unsigned int GetTitleId() const { return mTitleId; }  // 0x8326B140














    void SetTitleId(unsigned int titleId) { mTitleId = titleId; }  // 0x8326A838

    const char *GetTitleText() const;

    void SetTitleText(const char *titleText);



































    const char *GetExtraText() const { return mExtraText; }  // 0x8326B170

    void SetExtraText(const char *extraText);
};

/// Outcome of a presence request for one user: the user and the error code the server returned for it.
class PresenceRequestOutcome
{
    PresenceUserInfo mPlayerInfo;
    int mErrorCode;
































public:
    PresenceRequestOutcome(PresenceUserInfo &playerInfo, int errorCode)  // 0x8326A4E0
        : mPlayerInfo(playerInfo), mErrorCode(errorCode) {}

    ~PresenceRequestOutcome() {}  // 0x8326A7B0

    const PresenceUserInfo *GetPlayerInfo() const;

    int GetErrorCode() const;
};

Service *CreatePresenceService(ServiceHubImpl *shi);

/// Payload of the asynchronous presence status event: the user (owner), whether it belongs to the initial
/// status download, and the status (show, status, product).
class PresenceAsyncPresenceStatusEventResult
{
    bool mInitialStatusDownload;
    PresenceUserInfo mUserInfo;
    PresenceStatusInfo mStatusInfo;

public:
    PresenceAsyncPresenceStatusEventResult(Transaction *ft);

    ~PresenceAsyncPresenceStatusEventResult();

    const PresenceUserInfo *GetUserInfo() const;

    bool IsInitialStatusDownload() const;

    const PresenceStatusInfo *GetStatusInfo() const;
};

/// Per-user outcomes of a presence (un)subscribe request (responses.N.owner and responses.N.outcome).
class PresenceSubscriptionBaseResult
{
    PresenceRequestOutcome *mOutcomes;
    unsigned int mNumOutcomes;

public:
    PresenceSubscriptionBaseResult(const Transaction *ft);

    ~PresenceSubscriptionBaseResult();

    unsigned int GetCount() const;

    const PresenceRequestOutcome *GetByIndex(unsigned int index) const;
};

} // namespace Fesl

#endif // FESL_PRESENCESERVICE_H
