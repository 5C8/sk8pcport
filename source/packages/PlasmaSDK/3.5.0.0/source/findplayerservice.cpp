// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::FindPlayerServiceImpl: the Fesl find-player service ("fpla": enter and leave a location, so friends can
/// find the player there) and KickFromLocationResult, the payload of being kicked from a location.

#include "fesl/findplayerservice.h"
#include "fesl/transaction.h"
#include "fesl/transactionkind.h"
#include "fesl/transactor.h"
#include "fesl/internal/heapstore.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/internal/serviceimpl.h"

#include <string.h>

namespace Fesl {

// The service's name in its transaction kinds.
const char *FIND_PLAYER_SERVICE_NAME = "fpla";

// The service's transactions (named here, and again by FindPlayerServiceImpl::Init).



TransactionKind FIND_PLAYER_TXN_ENTER_LOCATION(FIND_PLAYER_SERVICE_NAME, "EnterLocation");
TransactionKind FIND_PLAYER_TXN_LEAVE_LOCATION(FIND_PLAYER_SERVICE_NAME, "LeaveLocation");
TransactionKind FIND_PLAYER_TXN_KICK_FROM_LOCATION(FIND_PLAYER_SERVICE_NAME, "KickFromLocation");

// The service's transaction kinds, NULL-terminated (GetTransactionKind looks a TXN name up in them).
const TransactionKind *gFeslFindPlayerServiceTxnKinds[4] =
{
    &FIND_PLAYER_TXN_ENTER_LOCATION,
    &FIND_PLAYER_TXN_LEAVE_LOCATION,
    &FIND_PLAYER_TXN_KICK_FROM_LOCATION
};
/// Implementation of the find-player service: EnterLocation and LeaveLocation write the locationId (and killOtherSession).
class FindPlayerServiceImpl : private FindPlayerService, private ServiceImpl
{
    friend Service *CreateFindPlayerService(ServiceHubImpl *shi);
    static bool mInitialized;

    /// Creates the service and initializes its transaction kinds (shi: the service hub the service belongs to).


    // 0x83261918
    FindPlayerServiceImpl(ServiceHubImpl *shi) : ServiceImpl(shi)
    {
        Init();
    }

    void Init()  // 0x83261988
    {
        if (!mInitialized)
        {
            FIND_PLAYER_TXN_ENTER_LOCATION.Init(FIND_PLAYER_SERVICE_NAME, "EnterLocation");
            FIND_PLAYER_TXN_LEAVE_LOCATION.Init(FIND_PLAYER_SERVICE_NAME, "LeaveLocation");
            FIND_PLAYER_TXN_KICK_FROM_LOCATION.Init(FIND_PLAYER_SERVICE_NAME, "KickFromLocation");
            mInitialized = true;
        }
    }

    // 0x83261AA0
    void InitTxn(Transaction *ft, const char *txnType)
    {
        ft->Clear();
        ft->SetKind('fpla');
        ft->AddString("TXN", txnType);
    }

    // 0x83261A30
    virtual void EnterLocation(const char *locationId, bool killOtherSession, Transaction *ft)
    {
        InitTxn(ft, FIND_PLAYER_TXN_ENTER_LOCATION.GetTransactionName());
        ft->AddString("locationId", locationId);
        ft->AddBool("killOtherSession", killOtherSession);
    }

    virtual void LeaveLocation(const char *locationId, Transaction *ft)  // 0x83261AF8
    {
        InitTxn(ft, FIND_PLAYER_TXN_LEAVE_LOCATION.GetTransactionName());
        ft->AddString("locationId", locationId);
    }

    // 0x83261B50
    virtual Transactor *GetTransactor()
    {
        return GetServiceHubImpl()->GetFeslConnTransactor();
    }

    virtual const TransactionKind *GetTransactionKind(const Transaction *ft)  // 0x83261B98
    {
        char txnName[32];

        if (!ft->GetString("TXN", txnName, sizeof(txnName)))
        {
            return NULL;
        }
        for (const TransactionKind *const *ftkpp = gFeslFindPlayerServiceTxnKinds; *ftkpp != NULL; ++ftkpp)
        {
            const char *curName = (*ftkpp)->GetTransactionName();
            if (strcmp(curName, txnName) == 0)
            {
                return *ftkpp;
            }
        }
        return NULL;
    }
};
/**
  \brief Creates the find-player service of a service hub.
  \param shi  The service hub.
  \return     The new service (NULL when out of memory).
*/


bool FindPlayerServiceImpl::mInitialized;  // whether Init named the transaction kinds (once for all instances)

// 0x8322DF98
Service *CreateFindPlayerService(ServiceHubImpl *shi)
{
    return static_cast<FindPlayerService *>(new FindPlayerServiceImpl(shi));
}

// 0x8322E008
FindPlayerService::~FindPlayerService()
{
}

KickFromLocationResult::KickFromLocationResult(Transaction *ft)  // 0x8322E040
{
    ft->GetString("locationId", mLocation, sizeof(mLocation));
}

} // namespace Fesl
