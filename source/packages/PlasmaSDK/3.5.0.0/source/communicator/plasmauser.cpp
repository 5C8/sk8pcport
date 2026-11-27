// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::PlasmaUserImpl, a user the Plasma user manager shares between its sources (friends, blocks, game
/// players, ...): ids, the reference counts per source, presence subscription and the presence (PresenceInfo).

#include "fesl/accountservice.h"
#include "fesl/communicator/commlistener.h"
#include "fesl/debug.h"
#include "fesl/gamemanager/gamemanager.h"
#include "fesl/gamemanager/gamemanagergame.h"
#include "fesl/hubsingle.h"
#include "fesl/internal/communicator/communicatorimpl.h"
#include "fesl/internal/messengerservice.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/internal/transactorimpl.h"
#include "fesl/internal/util.h"

#include <string.h>

namespace Fesl {

// The reference the next user gets.
int PlasmaUserImpl::msNextPlasmaRef;
// 0x83371F48
PlasmaUserImpl::PlasmaUserImpl()
{
    Clear();
    mRef = PlasmaUserImpl::msNextPlasmaRef++;
}
// 0x83371FC8
PlasmaUserImpl::~PlasmaUserImpl()
{
    if (mPresenceInfo != NULL)
    {
        delete mPresenceInfo;
    }

    // Callbacks of pending transactions would reach a deleted user.








    MessengerService *messengerService = ServiceHubImpl::Instance()->GetMessengerService();
    if (messengerService != NULL)
    {
        TransactorImpl *messengerTransactorImpl = static_cast<TransactorImpl *>(messengerService->GetTransactor());
        if (messengerTransactorImpl != NULL)
        {
            messengerTransactorImpl->CancelByTransactorObject(this);
        }
    }

    Clear();
}
// 0x833720E8
void PlasmaUserImpl::Clear()
{
    mPresenceInfo = NULL;
    mUserName[0] = 0;
    mUserId = 0;
    mPresenceRefCount = 0;
    mIsXuidSet = false;
    mIsSceNpIdSet = false;
    mTempPresence = false;

    memset(mTypeCounters, 0, sizeof(mTypeCounters));
    mTotalRefs = 0;




}
// 0x83372180
void PlasmaUserImpl::Init(const char *userName, const __int64 id)
{
    SetName(userName);
    SetId(id);
}
// 0x833721C0
void PlasmaUserImpl::SetId(const __int64 id)
{
    if (mUserId == 0)
    {
        mUserId = id;
    }
}
// 0x83372200
void PlasmaUserImpl::SetName(const char *userName)
{
    if (mUserName[0] == 0)
    {
        Utilities::StringCopy(mUserName, sizeof(mUserName), userName);
    }
}
// 0x83372248
void PlasmaUserImpl::ForcefulSetName(const char *userName)
{
    Utilities::StringCopy(mUserName, sizeof(mUserName), userName);
}
// 0x83372280
bool PlasmaUserImpl::GetXuid(unsigned __int64 *xuid) const
{
    if (xuid != NULL && mIsXuidSet)
        memcpy(xuid, &mXuid, sizeof(mXuid));
    return mIsXuidSet;
}
// 0x833722E8
void PlasmaUserImpl::SetXuid(const unsigned __int64 &xuid)
{
    if (!mIsXuidSet)
    {
        mIsXuidSet = true;
        memcpy(&mXuid, &xuid, sizeof(mXuid));
        mXuid = xuid;
    }
}
// 0x83372350
bool PlasmaUserImpl::GetSceNpId(SceNpId *npid) const
{
    if (npid != NULL && mIsSceNpIdSet)
    {
        memcpy(npid, &mSceNpId, sizeof(mSceNpId));
    }

    return mIsSceNpIdSet;
}
// 0x833723B8
void PlasmaUserImpl::SetSceNpId(const SceNpId *npid)
{
    mIsSceNpIdSet = true;
    memcpy(&mSceNpId, npid, sizeof(mSceNpId));
}
// 0x83372400
void PlasmaUserImpl::SetSceNpIdByLookup()
{
    // Nothing to look up on this platform (PS3 user ids only).










}









// 0x83372420
bool PlasmaUserImpl::IsType(PlasmaUserSource type) const
{
    return mTypeCounters[type] > 0;
}
// 0x83372490
void PlasmaUserImpl::AddType(PlasmaUserSource type)
{
    ++mTypeCounters[type];
    ++mTotalRefs;
}
// 0x833724F0
bool PlasmaUserImpl::RemoveType(PlasmaUserSource type)
{
    FESL_VERIFY(mTypeCounters[type] > 0);
    --mTypeCounters[type];
    --mTotalRefs;
    return mTotalRefs == 0;
}
// 0x833725D8
void PlasmaUserImpl::SetReceivingPresenceInternal(const bool presence, Functor1<int> *cb)
{
    if (cb != NULL)
    {
        // Counted subscribers.


        if (presence)
            mPresenceRefCount++;
        else
            mPresenceRefCount--;
    }

    // A change, and for counted subscribers the first one in or the last one out.





    if (presence != IsReceivingPresence() && (cb == NULL || (presence && !IsReceivingPresence() && mPresenceRefCount == 1) || (!presence && mPresenceRefCount == 0)))
    {
        SetReceivingPresenceImmediate(presence);

        char buf[256];
        Transaction txn(buf, sizeof(buf));
        if (presence)
        {
            ServiceHubImpl::Instance()->GetMessengerService()->AddPresence(&txn, GetUsername());
        }
        else
        {
            ServiceHubImpl::Instance()->GetMessengerService()->DelPresence(&txn, GetUsername());
        }


        ServiceHubImpl::Instance()->GetMessengerService()->GetTransactor()->Nonblock(&txn, this, &PlasmaUserImpl::SetReceivingPresenceCb, cb, kCommTxnTimeoutMillis);
    }
    else if (cb != NULL)
    {

        (*cb)(ERR_OK);
    }
    else
    {

        // Nothing to send: the callback gets ERR_OK from the transactor's queue.
        static_cast<TransactorImpl *>(ServiceHubImpl::Instance()->GetMessengerService()->GetTransactor())->QueueError(ERR_OK, this, &PlasmaUserImpl::SetReceivingPresenceCb, NULL);
    }
}
// 0x833728D0
void PlasmaUserImpl::SetReceivingPresenceCb(Transaction *response, void *cb)
{
    int err = static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->TranslateErrorCode(response->GetErrorCode());
    if (err != ERR_OK)
    {

        SetReceivingPresenceImmediate(!IsReceivingPresence());
    }

    if (cb != NULL)
    {

        (*static_cast<Functor1<int> *>(cb))(response->GetErrorCode());
    }
    else
    {
        static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->SetInternalError(response->GetErrorCode());

        static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetDispatcher()->Dispatch(&CommListener::OnReceivingPresenceSet, static_cast<PlasmaUser *>(this), err);
    }
}
// 0x83372A18
void PlasmaUserImpl::HandlePresenceNotice(const MessengerPresenceResult *result)
{
    if (IsReceivingPresence())
    {
        mPresenceInfo->HandlePresenceNotice(result);



        if (mPresenceInfo->IsPlayingSameTitle() && mUserId == 0)
        {
            // OnPresenceNoticeLookupUserIdCb sets the id and tells the listeners.



            char buf[512];
            Transaction txn(buf, sizeof(buf));
            HubSingle::Instance()->GetAccountService()->LookupUserInfo(&txn, NULL, 0, NULL, 0, &mXuid, 1);

            HubSingle::Instance()->GetAccountService()->GetTransactor()->Nonblock(&txn, &PlasmaUserImpl::OnPresenceNoticeLookupUserIdCb, this, kCommTxnTimeoutMillis);
        }
        else
        {


            static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetDispatcher()->Dispatch(&CommListener::OnUserPresenceUpdate, static_cast<PlasmaUser *>(this));
        }
    }
}
// 0x83372C08
void PlasmaUserImpl::OnPresenceNoticeLookupUserIdCb(Transaction *txn, void *voiduser)
{

    PlasmaUserImpl *user = static_cast<PlasmaUserImpl *>(voiduser);
    AccountLookupUserInfoResult result(txn);
    AccountLookupUserInfo info;

    if (!txn->IsInError() && result.GetUserInfoAtIndex(0, &info))
    {
        user->SetId(info.GetUserId());
    }
    static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetDispatcher()->Dispatch(&CommListener::OnUserPresenceUpdate, static_cast<PlasmaUser *>(user));

}
// 0x83372D08
void PlasmaUserImpl::SetReceivingPresenceImmediate(const bool presence)
{
    if (presence && mPresenceInfo == NULL)
    {
        mPresenceInfo = new PresenceInfo;
    }
    else if (!presence && mPresenceInfo != NULL)
    {
        delete mPresenceInfo;
        mPresenceInfo = NULL;
    }
}
// 0x8337A1E0
inline MessengerPresenceStatus PlasmaUserImpl::GetPresenceStatus() const
{

    return mPresenceInfo != NULL ? mPresenceInfo->GetPresenceStatus() : MESSENGER_PRESENCE_UNKNOWN;
}
// 0x8337A258
inline const char *PlasmaUserImpl::GetProductStatusText() const
{
    return mPresenceInfo != NULL ? mPresenceInfo->GetProductStatusText() : NULL;
}
// 0x8337A2D0
inline const char *PlasmaUserImpl::GetTitleString() const
{
    return mPresenceInfo != NULL ? mPresenceInfo->GetTitleString() : NULL;
}
// 0x8337A348
inline const char *PlasmaUserImpl::GetRichPresence() const
{
    return mPresenceInfo != NULL ? mPresenceInfo->GetRichPresence() : NULL;
}
// 0x8337A3C0
inline unsigned int PlasmaUserImpl::GetTitleId() const
{
    return mPresenceInfo != NULL ? mPresenceInfo->GetTitleId() : 0;
}
// 0x8337A438
inline bool PlasmaUserImpl::IsPlayingSameTitle() const
{
    return mPresenceInfo != NULL ? mPresenceInfo->IsPlayingSameTitle() : false;
}
// 0x8337A4B0
inline bool PlasmaUserImpl::IsVoiceEnabled() const
{
    return mPresenceInfo != NULL ? mPresenceInfo->IsVoiceEnabled() : false;
}
// 0x83372E18
bool PlasmaUserImpl::IsJoinable() const
{
    // Already playing with the local user.

    if (HubSingle::Instance()->GetGameManager() != NULL && HubSingle::Instance()->GetGameManager()->GetGame() != NULL && HubSingle::Instance()->GetGameManager()->GetGame()->GetPlayerByUser(const_cast<PlasmaUserImpl *>(this)) != NULL)
    {

        return false;
    }

    return mPresenceInfo != NULL ? mPresenceInfo->IsJoinable() : false;
}
// 0x8337A528
inline bool PlasmaUserImpl::HasSuspendedTextMessages() const
{


    return false;



}
// 0x8337A558
inline bool PlasmaUserImpl::HasSuspendedMessages() const
{


    return false;



}




// 0x83372F80
PresenceInfo::PresenceInfo()
{
    Clear();
}
// 0x83372FD0
PresenceInfo::~PresenceInfo()
{
    Clear();
}
// 0x83373018
void PresenceInfo::Clear()
{
    mPresenceStatus = MESSENGER_PRESENCE_OFFLINE;
    mProductStatusText = NULL;
    mTitleString = NULL;
    mTitleId = 0;
    mIsVoiceEnabled = false;
    mIsJoinable = false;
    mRichPresence = NULL;
    mHasSuspendedTextMessages = false;
    mHasSuspendedMessages = false;
    mArena.Clear();
}
// 0x833730D0
void PresenceInfo::HandlePresenceNotice(const MessengerPresenceResult *result)
{
    mPresenceStatus = result->GetStatus();
    mTitleId = result->GetTitleId();

    mArena.Clear();
    mArena.ReserveStringSpace(result->GetProductText());
    mArena.ReserveStringSpace(result->GetTitleString());
    mArena.ReserveStringSpace(result->GetRichPresence());
    mArena.Preallocate();
    mProductStatusText = mArena.CopyString(result->GetProductText());
    mTitleString = mArena.CopyString(result->GetTitleString());
    mRichPresence = mArena.CopyString(result->GetRichPresence());

    mIsVoiceEnabled = (result->GetAttributes() & MESSENGER_FLAG_VOIP) != 0;
    mIsJoinable = (result->GetAttributes() & MESSENGER_FLAG_INVITES) != 0;
    mHasSuspendedTextMessages = (result->GetAttributes() & MESSENGER_FLAG_BLOCK_TEXT) != 0;
    mHasSuspendedMessages = (result->GetAttributes() & MESSENGER_FLAG_SUSPEND) != 0;
}

// 0x833732F0
bool PresenceInfo::IsPlayingSameTitle() const
{





    return static_cast<CommunicatorImpl *>(HubSingle::Instance()->GetCommunicator())->GetLocalUserInternal()->GetTitleId() == mTitleId;





}
// 0x83373380
void PresenceInfo::ChangeProductStatusText(const char *productStatusText)
{
    char tempTitleString[128];
    if (mTitleString != NULL)
        Utilities::StringCopy(tempTitleString, sizeof(tempTitleString), mTitleString);
    else
        tempTitleString[0] = 0;

    mArena.Clear();
    mArena.ReserveStringSpace(productStatusText);
    mArena.ReserveStringSpace(tempTitleString);
    mArena.Preallocate();
    mProductStatusText = mArena.CopyString(productStatusText);
    mTitleString = mArena.CopyString(tempTitleString);
}

} // namespace Fesl
