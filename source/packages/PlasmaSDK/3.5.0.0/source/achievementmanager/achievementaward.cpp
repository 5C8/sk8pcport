// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::AchievementAwardImpl: an achievement award, its grant count and history, and granting, removing and
/// evaluating it (online through the achievement service, offline through the local achievement data).

#include "fesl/internal/achievementmanager/achievementmanagerimpl.h"
#include "fesl/communicator/plasmauser.h"
#include "fesl/communicator/plasmausermanager.h"
#include "fesl/feslgeneral.h"
#include "fesl/internal/transactorimpl.h"
#include "fesl/telemetrymanager.h"

#include <xbox.h>
#include <xtl.h>

namespace Fesl {

/// Destroys the award interface.
// 0x832E4EC0
AchievementAward::~AchievementAward()
{
}

/// Creates an award without ids, owner or grants.
// 0x832E4EF0
AchievementAwardImpl::AchievementAwardImpl()
{
    mAwardGroupId[0] = 0;
    mAchievementId[0] = 0;
    mGrantCount = 0;
}

/// Destroys the award, cancelling the achievement transactions still pending for it.
// 0x832E4F80
AchievementAwardImpl::~AchievementAwardImpl()
{
    if (GetAchievementTransactor() != NULL)
    {
        GetAchievementTransactor()->CancelByTransactorObject(this);
    }
}

/// Reads an attribute of the award's definition.
/// \param key        The attribute name.
/// \param value      Receives the attribute value.
/// \param valueSize  The size of value in bytes.
/// \return           true when the award has a definition with that attribute.
// 0x832E4FF8
bool AchievementAwardImpl::GetAttributeValue(const char *key, char *value, unsigned int valueSize) const
{
    const LocalUserAchievementData *def = GetAM()->GetAchievementDefinition(mAchievementId, mAwardGroupId);

    if (def != NULL)
    {
        return def->GetAttributeValue(key, value, valueSize);
    }
    return false;
}

/// Tells whether the award can be granted offline (its definition says so).
// 0x832E5078
bool AchievementAwardImpl::IsOfflineAward() const
{
    const LocalUserAchievementData *data = GetAM()->GetAchievementDefinition(mAchievementId, mAwardGroupId);
    if (data != NULL)
        return data->IsOfflineAchievement();
    return false;
}

/// Tells whether the award's owner is the local user (which needs the connection to the EA servers).
// 0x832E50E0
bool AchievementAwardImpl::IsLocalOwner() const
{
    return IsConnectedtoEA() && mOwner.GetId() == ServiceHubImpl::Instance()->GetPlasmaUserManager()->GetLocalUser()->GetUserId();
}

/// Takes the grant count from the local achievement data when that data is the owner's: when the owner
/// is the local user, or without a connection (offline, every award is the local user's).
// 0x832E51C8
void AchievementAwardImpl::SyncGrantCount()
{
    if (IsLocalOwner() || !IsConnectedtoEA())
    {
        const LocalUserAchievementData *def = GetAM()->GetAchievementDefinition(mAchievementId, mAwardGroupId);
        if (def != NULL)
        {
            mGrantCount = def->GetLocalUserGrantCount();
        }
    }
}

/// Returns when the award was last granted to its owner.
/// \return The local user's most recent grant date from the local achievement data, another owner's last grant
/// time as the service reported it, or NULL without a connection or a definition.
// 0x832E5268
const FeslDateTime *AchievementAwardImpl::GetLastGrantTime()
{
    if (!IsConnectedtoEA())
        return NULL;

    if (IsLocalOwner())
    {
        const LocalUserAchievementData *def = GetAM()->GetAchievementDefinition(mAchievementId, mAwardGroupId);
        if (def != NULL)
            return def->GetMostRecentDate();
        return NULL;
    }
    return &mLastGrantTime;
}
/// Starts looking up the award's grant history (GetAchievementHistories); LookUpHistoryCallback fills the
/// history list and reports OnLookUpAwardHistoryComplete.
/// \param dateRange  The dates to look up.
// 0x832E5308
void AchievementAwardImpl::LookUpHistory(FeslDateRange *dateRange)
{
    mHistoryEvents.Clear();
    if (!IsConnectedtoEA())
    {
        TransactorImpl *transactorImpl = static_cast<TransactorImpl *>(ServiceHubImpl::Instance()->GetAchievementService()->GetTransactor());
        transactorImpl->QueueError(TranslateAMErrorCode(kAchievementErrorNotConnected), this, &AchievementAwardImpl::LookUpHistoryCallback, NULL);
        return;
    }
    char buf[256];
    Transaction ft(buf, sizeof(buf));
    const char *ids[] = { mAchievementId };
    ServiceHubImpl::Instance()->GetAchievementService()->GetAchievementHistories(&ft, &mOwner, ids, 1, dateRange, 0);
    ServiceHubImpl::Instance()->GetAchievementService()->GetTransactor()->Nonblock(&ft, this, &AchievementAwardImpl::LookUpHistoryCallback, NULL, kAchievementTxnTimeoutMillis);
}
/// Handles the answer to LookUpHistory: adds each history item to the history list and reports
/// OnLookUpAwardHistoryComplete.
/// \param res       The service's answer.
/// \param userData  Unused.
// 0x832E54C0
void AchievementAwardImpl::LookUpHistoryCallback(Transaction *res, void *userData)
{
    if (!res->IsInError())
    {
        AchievementGetAchievementHistoriesResult flr(res);
        GetAchievementHistoriesItem item;

        while (flr.GetNextItem(&item))
        {
            AwardHistoryEvent event(&item);
            mHistoryEvents.Insert(event);
        }

        GetAMDispatcher()->Dispatch(&AchievementManagerListener::OnLookUpAwardHistoryComplete, static_cast<AchievementAward *>(this), TranslateAMErrorCode(ERR_OK));
    }
    else
    {
        GetAMDispatcher()->Dispatch(&AchievementManagerListener::OnLookUpAwardHistoryComplete, static_cast<AchievementAward *>(this), TranslateAMErrorCode(res->GetErrorCode()));
    }
}

/// Grants an offline award in the local achievement data (once: an offline award has a grant count of 0
/// or 1).
/// \param def  The award's definition (a copy); its grant count goes up.
/// \return     0, kAchievementErrorGrantFailed for an award that is not an offline award, or
/// kAchievementErrorAlreadyGranted when the local user already has it.
// 0x832E55E0
int AchievementAwardImpl::GrantOfflineAchievement(LocalUserAchievementData &def)
{
    if (def.IsOfflineAchievement())
    {
        FESL_VERIFY(def.GetLocalUserGrantCount() >= 0);
        if (def.GetLocalUserGrantCount() == 0)
        {
            def.IncrementGrantCount();
            GetAM()->UpdateAchievementDefinition(&def);
        }
        else
            return kAchievementErrorAlreadyGranted;
    }
    else
    {
        return kAchievementErrorGrantFailed;
    }

    return 0;
}

/// Grants the award (OnGrant): offline awards locally and as Xbox 360 achievements (the grant request manager
/// reports those), the rest through the service (SetAchievements, GrantCallback), which needs the connection.
// 0x832E56D0
void AchievementAwardImpl::Grant()
{
    const LocalUserAchievementData *search = GetAM()->GetAchievementDefinition(mAchievementId, mAwardGroupId);
    FESL_VERIFY(search != NULL);
    LocalUserAchievementData def(*search);

    if (IsConnectedtoEA())
    {
        if (IsLocalOwner() && def.IsOfflineAchievement())
        {
            int err = GrantOfflineAchievement(def);
            if (err != 0)
            {
                TransactorImpl *transactorImpl = static_cast<TransactorImpl *>(ServiceHubImpl::Instance()->GetAchievementService()->GetTransactor());
                transactorImpl->QueueError(TranslateAMErrorCode(err), this, &AchievementAwardImpl::GrantCallback, NULL);
                return;
            }

            if (def.GetXbox360Id() != kNoXbox360Id)
            {
                Xb360AchievementGrantRequest *req = GetAM()->GetXb360AchievementGrantRequestManager()->GetFreeGrantObject();
                req->SetOwner(mOwner);
                req->SetContext(SINGLE_GRANT_OWNER_CONNECTED_TO_EA);
                req->AllocateUserAchievements(1);
                req->SetAchievement(this);
                req->GetUserAchievements()->dwAchievementId = def.GetXbox360Id();
                req->GetUserAchievements()->dwUserIndex = ConnectionImpl::Instance()->GetActiveUserIndex();
                XUserWriteAchievements(1, req->GetUserAchievements(), req->GetOverlapped());
                return;
            }
        }

        char buf[256];
        Transaction ft(buf, sizeof(buf));
        const char *ids[] = { mAchievementId };

        ServiceHubImpl::Instance()->GetAchievementService()->SetAchievements(&ft, &mOwner, ids, 1, GetAM()->GetAchievementSourceInfo());
        ServiceHubImpl::Instance()->GetAchievementService()->GetTransactor()->Nonblock(&ft, this, &AchievementAwardImpl::GrantCallback, NULL, kAchievementTxnTimeoutMillis);
    }
    else
    {
        if (def.IsOfflineAchievement())
        {
            int err = GrantOfflineAchievement(def);
            if (err != 0 || def.GetXbox360Id() == kNoXbox360Id)
            {
                // Offline, the grant ends here: report it (or the error) right away.
                GetAMDispatcher()->Dispatch(&AchievementManagerListener::OnGrant, static_cast<AchievementAward *>(this), TranslateAMErrorCode(err));
                return;
            }
            else
            {
                Xb360AchievementGrantRequest *req = GetAM()->GetXb360AchievementGrantRequestManager()->GetFreeGrantObject();
                req->SetOwner(mOwner);
                req->SetContext(SINGLE_GRANT_OWNER_NOT_CONNECTED_TO_EA);
                req->AllocateUserAchievements(1);
                req->SetAchievement(this);
                req->GetUserAchievements()->dwAchievementId = def.GetXbox360Id();
                req->GetUserAchievements()->dwUserIndex = ConnectionImpl::Instance()->GetActiveUserIndex();
                XUserWriteAchievements(1, req->GetUserAchievements(), req->GetOverlapped());
                return;
            }
        }
        else
        {
            GetAMDispatcher()->Dispatch(&AchievementManagerListener::OnGrant, static_cast<AchievementAward *>(this), TranslateAMErrorCode(kAchievementErrorNotConnected));
        }
    }
}

/// Handles the service's answer to Grant: counts the grant of the local user's online award in the local
/// data, takes the grant time the service reports, and reports OnGrant.
/// \param res       The service's answer.
/// \param userData  Unused.
// 0x832E5BA0
void AchievementAwardImpl::GrantCallback(Transaction *res, void *userData)
{
    int error = res->GetErrorCode();
    AchievementValidationErrorResponse errResult(res);
    char name[32];

    // A field validation error turns a successful answer into a failure.
    while (error == 0 && errResult.GetNextFieldValidationError(name, sizeof(name), error))
    {
    }

    if (error == 0)
    {
        const LocalUserAchievementData *search = GetAM()->GetAchievementDefinition(mAchievementId, mAwardGroupId);
        LocalUserAchievementData def(*search);

        // GrantOfflineAchievement already counted an offline award.
        if (!def.IsOfflineAchievement() && IsLocalOwner())
        {
            def.IncrementGrantCount();
            GetAM()->UpdateAchievementDefinition(&def);
        }

        AchievementSetAchievementResult flr(res);
        SetAchievementItem item;
        if (flr.GetNextItem(&item))
        {
            def.SetMostRecentDate(item.GetMostRecentTimeAwarded());
            SetLastGrantTime(item.GetMostRecentTimeAwarded());
            GetAM()->UpdateAchievementDefinition(&def);
        }

        TelemetryHelperLogEvent('ACHI', 'EVNG', NULL);
        GetAMDispatcher()->Dispatch(&AchievementManagerListener::OnGrant, static_cast<AchievementAward *>(this), TranslateAMErrorCode(ERR_OK));
    }
    else
    {
        if (res->GetErrorCode() == kServiceErrorSetAchievement)
            GetAMDispatcher()->Dispatch(&AchievementManagerListener::OnGrant, static_cast<AchievementAward *>(this), TranslateAMErrorCode(kAchievementErrorGrantFailed));
        else
            GetAMDispatcher()->Dispatch(&AchievementManagerListener::OnGrant, static_cast<AchievementAward *>(this), TranslateAMErrorCode(error));
    }
}

/// Removes the award from its owner (UnsetAchievements, RemoveCallback), which needs the connection and
/// an award the owner has. The result is reported with OnRemove.
// 0x832E5DD8
void AchievementAwardImpl::Remove()
{
    if (!IsConnectedtoEA())
    {
        GetAMDispatcher()->Dispatch(&AchievementManagerListener::OnRemove, static_cast<AchievementAward *>(this), TranslateAMErrorCode(kAchievementErrorNotConnected));
        return;
    }

    if (!IsGranted())
    {
        TransactorImpl *transactorImpl = static_cast<TransactorImpl *>(ServiceHubImpl::Instance()->GetAchievementService()->GetTransactor());
        transactorImpl->QueueError(TranslateAMErrorCode(kAchievementErrorNotGranted), this, &AchievementAwardImpl::RemoveCallback, NULL);
        return;
    }

    char buf[256];
    Transaction ft(buf, sizeof(buf));
    const char *ids[] = { mAchievementId };

    ServiceHubImpl::Instance()->GetAchievementService()->UnsetAchievements(&ft, &mOwner, ids, 1, GetAM()->GetAchievementSourceInfo());
    ServiceHubImpl::Instance()->GetAchievementService()->GetTransactor()->Nonblock(&ft, this, &AchievementAwardImpl::RemoveCallback, NULL, kAchievementTxnTimeoutMillis);
}

/// Handles the service's answer to Remove: takes the grant back from the local user's data and reports
/// OnRemove.
/// \param res       The service's answer.
/// \param userData  Unused.
// 0x832E5FF0
void AchievementAwardImpl::RemoveCallback(Transaction *res, void *userData)
{
    int error = res->GetErrorCode();
    AchievementValidationErrorResponse errResult(res);
    char name[32];

    // A field validation error turns a successful answer into a failure.
    while (error == 0 && errResult.GetNextFieldValidationError(name, sizeof(name), error))
    {
    }

    if (error == 0)
    {
        const LocalUserAchievementData *search = GetAM()->GetAchievementDefinition(mAchievementId, mAwardGroupId);
        LocalUserAchievementData def(*search);

        if (IsLocalOwner())
        {
            def.DecrementGrantCount();
            GetAM()->UpdateAchievementDefinition(&def);
        }

        TelemetryHelperLogEvent('ACHI', 'EVNR', NULL);
        GetAMDispatcher()->Dispatch(&AchievementManagerListener::OnRemove, static_cast<AchievementAward *>(this), TranslateAMErrorCode(ERR_OK));
    }
    else
    {
        if (res->GetErrorCode() == kServiceErrorUnsetAchievement)
            GetAMDispatcher()->Dispatch(&AchievementManagerListener::OnRemove, static_cast<AchievementAward *>(this), TranslateAMErrorCode(kAchievementErrorRemoveFailed));
        else
            GetAMDispatcher()->Dispatch(&AchievementManagerListener::OnRemove, static_cast<AchievementAward *>(this), TranslateAMErrorCode(error));
    }
}

/// Asks the service to evaluate the award for its owner (EvalAchievements); nothing handles the answer.
// 0x832E61A8
void AchievementAwardImpl::Evaluate()
{
    if (!IsConnectedtoEA())
        return;

    char buf[256];
    Transaction ft(buf, sizeof(buf));
    const char *ids[] = { mAchievementId };

    ServiceHubImpl::Instance()->GetAchievementService()->EvalAchievements(&ft, &mOwner, ids, 1);
    ServiceHubImpl::Instance()->GetAchievementService()->GetTransactor()->Nonblock(&ft);
}

} // namespace Fesl
