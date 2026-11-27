// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::PlasmaUserImpl, the Plasma user shared by the communicator lists, and PresenceInfo, the presence
/// data it keeps while presence is received.

#ifndef FESL_INTERNAL_COMMUNICATOR_PLASMAUSERIMPL_H
#define FESL_INTERNAL_COMMUNICATOR_PLASMAUSERIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/ps3types.h"
#include "fesl/communicator/plasmauser.h"
#include "fesl/internal/theaterservice.h"
#include "fesl/internal/util.h"

namespace Fesl {

class MessengerPresenceResult;
class PresenceInfo;
class Transaction;

/// A Plasma user (name, user id, XUID or PS3 NP id) shared by the communicator lists: each list that holds
/// it counts a reference per PlasmaUserSource; while presence is received it owns a PresenceInfo.
class PlasmaUserImpl : public PlasmaUser
{
    char mUserName[128];
    __int64 mUserId;
    int mRef;
    unsigned char mTypeCounters[13];
    unsigned char mTotalRefs;
    unsigned __int64 mXuid;
    bool mIsXuidSet;
    SceNpId mSceNpId;
    bool mIsSceNpIdSet;
    PresenceInfo *mPresenceInfo;
    unsigned int mPresenceRefCount;
    bool mTempPresence;
    static int msNextPlasmaRef;

public:
    // 0x83379F50
    virtual const char *GetUsername() const
    {
        return mUserName;
    }

    // 0x83379F80
    virtual __int64 GetUserId() const
    {
        return mUserId;
    }

    // 0x83379FB0
    virtual int GetReference() const
    {
        return mRef;
    }

    virtual bool IsType(PlasmaUserSource type) const;

    // 0x83379FE0
    virtual unsigned __int64 GetXuid() const
    {
        return mXuid;
    }

    virtual bool GetXuid(unsigned __int64 *xuid) const;

    virtual bool GetSceNpId(SceNpId *npid) const;

    // 0x8337A010
    virtual void SetReceivingPresence(const bool presence)
    {
        SetReceivingPresenceInternal(presence, NULL);
    }

    // 0x8337A048
    virtual bool IsReceivingPresence() const
    {
        return mPresenceInfo != NULL;
    }

    virtual MessengerPresenceStatus GetPresenceStatus() const;

    virtual const char *GetProductStatusText() const;

    virtual const char *GetTitleString() const;

    virtual const char *GetRichPresence() const;

    virtual unsigned int GetTitleId() const;

    virtual bool IsPlayingSameTitle() const;

    virtual bool IsVoiceEnabled() const;

    virtual bool IsJoinable() const;

    virtual bool HasSuspendedTextMessages() const;

    virtual bool HasSuspendedMessages() const;

    PlasmaUserImpl();

    virtual ~PlasmaUserImpl();

    void Init(const char *userName, const __int64 id);

    void SetId(const __int64);

    void SetName(const char *userName);

    void ForcefulSetName(const char *userName);

    void SetXuid(const unsigned __int64 &xuid);

    void SetSceNpId(const SceNpId *npid);

    void SetSceNpIdByLookup();

    void AddType(PlasmaUserSource type);

    bool RemoveType(PlasmaUserSource type);

    // 0x8337ADB0
    unsigned char GetTypeCount(unsigned int source) const
    {
        return mTypeCounters[source];
    }

    unsigned char GetTotalRefCount() const;

    void HandlePresenceNotice(const MessengerPresenceResult *result);

    static void OnPresenceNoticeLookupUserIdCb(Transaction *txn, void *voiduser);

    void SetReceivingPresenceInternal(const bool presence, Functor1<int> *cb);

    void SetReceivingPresenceImmediate(const bool presence);

    // 0x833792E0
    void SetTemporaryPresence(bool presence)
    {
        mTempPresence = presence;
    }

    // 0x83379310
    bool GetTemporaryPresence()
    {
        return mTempPresence;
    }

private:
    void Clear();

    void SetReceivingPresenceCb(Transaction *response, void *cb);
};

/// Presence of a PlasmaUserImpl, from the messenger presence notices: status, product status text, title
/// string and id, rich presence, and the voice, joinable and suspended-message flags.
class PresenceInfo : public HeapStore
{
    MessengerPresenceStatus mPresenceStatus;
    char *mProductStatusText;
    char *mTitleString;
    char *mRichPresence;
    unsigned int mTitleId;
    bool mIsVoiceEnabled : 1;
    bool mIsJoinable : 1;
    bool mHasSuspendedTextMessages : 1;
    bool mHasSuspendedMessages : 1;
    AllocationArena mArena;

public:
    // 0x8337A588
    virtual MessengerPresenceStatus GetPresenceStatus() const
    {
        return mPresenceStatus;
    }

    // 0x8337A5B8
    virtual const char *GetProductStatusText() const
    {
        return mProductStatusText;
    }

    // 0x8337A5E8
    virtual const char *GetTitleString() const
    {
        return mTitleString;
    }

    // 0x8337A618
    virtual unsigned int GetTitleId() const
    {
        return mTitleId;
    }

    virtual bool IsPlayingSameTitle() const;

    // 0x8337A648
    virtual bool IsVoiceEnabled() const
    {
        return mIsVoiceEnabled;
    }

    // 0x8337A680
    virtual bool IsJoinable() const
    {
        return mIsJoinable;
    }

    // 0x8337A6B8
    virtual bool HasSuspendedTextMessages() const
    {
        return mHasSuspendedTextMessages;
    }

    // 0x8337A6F0
    virtual bool HasSuspendedMessages() const
    {
        return mHasSuspendedMessages;
    }

    // 0x8337A728
    virtual const char *GetRichPresence() const
    {
        return mRichPresence;
    }

    PresenceInfo();

    virtual ~PresenceInfo();

    static void *operator new(unsigned int, void *);

    // 0x8337A1A8
    static void *operator new(unsigned int size)
    {
        return HeapStore::newObject(size, "PresenceInfo");
    }

    static void *operator new[](unsigned int);

    void HandlePresenceNotice(const MessengerPresenceResult *result);

    void ChangeProductStatusText(const char *productStatusText);

private:
    void Clear();
};

} // namespace Fesl

#endif // FESL_INTERNAL_COMMUNICATOR_PLASMAUSERIMPL_H
