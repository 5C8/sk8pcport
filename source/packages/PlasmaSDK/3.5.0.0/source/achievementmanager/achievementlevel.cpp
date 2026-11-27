// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::AchievementLevelSequenceImpl: a level sequence (a sequence award group whose awards are its levels),
/// its current level, attributes and history, and promoting and demoting its owner through the achievement
/// service.

#include "fesl/internal/achievementmanager/achievementmanagerimpl.h"
#include "fesl/communicator/plasmauser.h"
#include "fesl/communicator/plasmausermanager.h"
#include "fesl/feslgeneral.h"
#include "fesl/internal/transactorimpl.h"
#include "fesl/telemetrymanager.h"

namespace Fesl {

/// Destroys the level sequence interface.
// 0x832E6C78
AchievementLevelSequence::~AchievementLevelSequence()
{
}

/// Creates a level sequence without group id, owner or level.
// 0x832E6CA8
AchievementLevelSequenceImpl::AchievementLevelSequenceImpl()
{
    mSequenceGroupId[0] = 0;
    mCurrLevelDisplayName[0] = 0;
    mIthLevelDisplayName[0] = 0;
    mCurrentLevel = -1;
}

/// Destroys the level sequence, cancelling the achievement transactions still pending for it.
// 0x832E6D38
AchievementLevelSequenceImpl::~AchievementLevelSequenceImpl()
{
    if (GetAchievementTransactor() != NULL)
    {
        GetAchievementTransactor()->CancelByTransactorObject(this);
    }
}

/// Tells whether the sequence's owner is the local user (which needs the connection to the EA servers).
// 0x832E6DA0
bool AchievementLevelSequenceImpl::IsLocalOwner() const
{
    return IsConnectedtoEA() && mOwner.GetId() == ServiceHubImpl::Instance()->GetPlasmaUserManager()->GetLocalUser()->GetUserId();
}

/// Returns the number of levels (the awards of the sequence's group), 0 without a group definition or -1
/// without a connection.
// 0x832E6E88
int AchievementLevelSequenceImpl::GetLevelCount() const
{
    if (!IsConnectedtoEA()) return -1;

    const GroupDefinition *def = GetAM()->GetGroupDefinition(mSequenceGroupId);
    if (def != NULL)
        return def->GetAchievementCount();
    return 0;
}

/// Returns the owner's current level: for the local user the highest sequence position the local user has
/// been granted (-1 for none), for other owners the level last read from the service; -1 without a
/// connection.
// 0x832E6F10
int AchievementLevelSequenceImpl::GetCurrentLevel()
{
    if (!IsConnectedtoEA()) return -1;

    if (IsLocalOwner())
    {
        const GroupDefinition *def = GetAM()->GetGroupDefinition(mSequenceGroupId);
        int level = -1;

        const plasma_eastl::pair<plasma_eastl::basic_string<char,plasma_eastl::allocator>,LocalUserAchievementData> *iter = def->GetAchievementsStartIterator();
        while (iter != def->GetAchievementsEndIterator())
        {
            const LocalUserAchievementData *data = &iter->second;
            if (data->GetSequencePosition() > level && data->GetLocalUserGrantCount() > 0)
            {
                level = data->GetSequencePosition();
            }
            ++iter;
        }
        mCurrentLevel = level;
    }

    return mCurrentLevel;
}

/// Reads an attribute of the owner's current level.
/// \param key        The attribute name.
/// \param value      Receives the attribute value (empty when there is none).
/// \param valueSize  The size of value in bytes.
/// \return           true when the current level has that attribute.
// 0x832E7028
bool AchievementLevelSequenceImpl::GetCurrentLevelAttributeValue(const char *key, char *value, unsigned int valueSize)
{
    if (!IsConnectedtoEA()) return false;

    *value = 0;
    const GroupDefinition *def = GetAM()->GetGroupDefinition(mSequenceGroupId);

    if (def != NULL)
    {
        mCurrentLevel = GetCurrentLevel();
        return def->GetAttributeValueAtLevel(mCurrentLevel, key, value, valueSize);
    }
    return false;
}

/// Reads an attribute of one level of the sequence.
/// \param index      The level.
/// \param key        The attribute name.
/// \param value      Receives the attribute value (empty when there is none).
/// \param valueSize  The size of value in bytes.
/// \return           true when the level has that attribute.
// 0x832E7100
bool AchievementLevelSequenceImpl::GetLevelAttributeValueAtIndex(int index, const char *key, char *value, unsigned int valueSize) const
{
    if (!IsConnectedtoEA()) return false;

    const GroupDefinition *def = GetAM()->GetGroupDefinition(mSequenceGroupId);
    *value = 0;
    if (def != NULL)
        return def->GetAttributeValueAtLevel(index, key, value, valueSize);
    return false;
}

/// Reads an attribute of the sequence's group definition.
/// \param key        The attribute name.
/// \param value      Receives the attribute value.
/// \param valueSize  The size of value in bytes.
/// \return           true when the group definition has that attribute.
// 0x832E71B8
bool AchievementLevelSequenceImpl::GetSequenceAttributeValue(const char *key, char *value, unsigned int valueSize) const
{
    if (!IsConnectedtoEA()) return false;

    const GroupDefinition *def = GetAM()->GetGroupDefinition(mSequenceGroupId);
    if (def != NULL)
        return def->GetAttributeValue(key, value, valueSize);
    return false;
}

/// Asks the service to evaluate the sequence's group for its owner (EvalAchievementsByGroup); nothing
/// handles the answer.
// 0x832E7258
void AchievementLevelSequenceImpl::Evaluate()
{
    if (!IsConnectedtoEA()) return;

    char buf[256];
    Transaction ft(buf, sizeof(buf));
    const char *ids[] = { mSequenceGroupId };

    ServiceHubImpl::Instance()->GetAchievementService()->EvalAchievementsByGroup(&ft, &mOwner, ids, 1);
    ServiceHubImpl::Instance()->GetAchievementService()->GetTransactor()->Nonblock(&ft);
}

/// Promotes the owner to the next level: grants the next level's award (SetAchievements, PromoteCallback).
/// The result is reported with OnPromote.
// 0x832E7388
void AchievementLevelSequenceImpl::Promote()
{
    FESL_VERIFY(IsConnectedtoEA());

    // For the local user GetCurrentLevel recounts the level from the local data.
    mCurrentLevel = GetCurrentLevel();

    const GroupDefinition *def = GetAM()->GetGroupDefinition(mSequenceGroupId);
    if (def != NULL)
    {
        if (mCurrentLevel >= def->GetAchievementCount() - 1)
        {
            // Already at the top level.
            TransactorImpl *transactorImpl = static_cast<TransactorImpl *>(ServiceHubImpl::Instance()->GetAchievementService()->GetTransactor());

            transactorImpl->QueueError(TranslateAMErrorCode(kAchievementErrorAlreadyGranted), this, &AchievementLevelSequenceImpl::PromoteCallback, NULL);
            return;
        }

        // Grant the next level's award; PromoteCallback moves mCurrentLevel up.
        int nextLevel = mCurrentLevel + 1;
        const LocalUserAchievementData *data = def->GetAchievementDefinitionAtLevel(nextLevel);
        if (data != NULL)
        {
            char buf[256];
            Transaction ft(buf, sizeof(buf));

            const char *ids[] = { data->GetAchievementId() };

            ServiceHubImpl::Instance()->GetAchievementService()->SetAchievements(&ft, &mOwner, ids, 1, GetAM()->GetAchievementSourceInfo());

            ServiceHubImpl::Instance()->GetAchievementService()->GetTransactor()->Nonblock(&ft, this, &AchievementLevelSequenceImpl::PromoteCallback, NULL, kAchievementTxnTimeoutMillis);
            return;
        }
    }

    // No group definition, or no award for the next level.
    TransactorImpl *transactorImpl = static_cast<TransactorImpl *>(ServiceHubImpl::Instance()->GetAchievementService()->GetTransactor());

    transactorImpl->QueueError(TranslateAMErrorCode(kAchievementErrorPromoteFailed), this, &AchievementLevelSequenceImpl::PromoteCallback, NULL);
}

/// Handles the service's answer to Promote: moves up one level, counts the local user's grant of the new
/// level in the local data and reports OnPromote.
/// A field validation error in an otherwise successful answer is reported with the transaction's own error
/// code (0), as the shipped code does, although the promotion is not counted.
/// \param res       The service's answer.
/// \param userData  Unused.
// 0x832E7688
void AchievementLevelSequenceImpl::PromoteCallback(Transaction *res, void *userData)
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
        ++mCurrentLevel;

        // The local user's data counts the new level's award as granted.
        if (IsLocalOwner())
        {
            const GroupDefinition *def = GetAM()->GetGroupDefinition(mSequenceGroupId);
            if (def != NULL)
            {
                const LocalUserAchievementData *data = def->GetAchievementDefinitionAtLevel(mCurrentLevel);
                if (data != NULL)
                {
                    LocalUserAchievementData updateDef(*data);
                    updateDef.SetLocalUserGrantCount(1);
                    GetAM()->UpdateAchievementDefinition(&updateDef);
                }
            }
        }

        TelemetryHelperLogEvent('ACHI', 'EVNP', NULL);

        GetAMDispatcher()->Dispatch(&AchievementManagerListener::OnPromote, static_cast<AchievementLevelSequence *>(this), TranslateAMErrorCode(ERR_OK));
    }
    else
    {
        // The transaction's error code, not the field validation error.
        GetAMDispatcher()->Dispatch(&AchievementManagerListener::OnPromote, static_cast<AchievementLevelSequence *>(this), TranslateAMErrorCode(res->GetErrorCode()));
    }
}

/// Demotes the owner by one level: removes the current level's award (UnsetAchievements, DemoteCallback).
/// The first level cannot be removed, and an owner without a level cannot be demoted. The result is
/// reported with OnDemote.
/// The current level is read again first (GetCurrentLevel), as in Promote.
// 0x832E7840
void AchievementLevelSequenceImpl::Demote()
{
    FESL_VERIFY(IsConnectedtoEA());

    // For the local user GetCurrentLevel recounts the level from the local data.
    mCurrentLevel = GetCurrentLevel();

    // Level 0 is the lowest level: its award is not removed.
    if (mCurrentLevel == 0)
    {
        TransactorImpl *transactorImpl = static_cast<TransactorImpl *>(ServiceHubImpl::Instance()->GetAchievementService()->GetTransactor());

        transactorImpl->QueueError(TranslateAMErrorCode(kAchievementErrorLowestLevel), this, &AchievementLevelSequenceImpl::DemoteCallback, NULL);
        return;
    }

    // The owner has no level.
    if (mCurrentLevel == -1)
    {
        TransactorImpl *transactorImpl = static_cast<TransactorImpl *>(ServiceHubImpl::Instance()->GetAchievementService()->GetTransactor());

        transactorImpl->QueueError(TranslateAMErrorCode(kAchievementErrorNotGranted), this, &AchievementLevelSequenceImpl::DemoteCallback, NULL);
        return;
    }

    const GroupDefinition *def = GetAM()->GetGroupDefinition(mSequenceGroupId);
    if (def != NULL)
    {
        // Remove the current level's award; DemoteCallback moves mCurrentLevel down.
        const LocalUserAchievementData *data = def->GetAchievementDefinitionAtLevel(mCurrentLevel);
        if (data != NULL)
        {
            char buf[256];
            Transaction ft(buf, sizeof(buf));

            const char *ids[] = { data->GetAchievementId() };

            ServiceHubImpl::Instance()->GetAchievementService()->UnsetAchievements(&ft, &mOwner, ids, 1, GetAM()->GetAchievementSourceInfo());

            ServiceHubImpl::Instance()->GetAchievementService()->GetTransactor()->Nonblock(&ft, this, &AchievementLevelSequenceImpl::DemoteCallback, NULL, kAchievementTxnTimeoutMillis);
            return;
        }
    }

    // No group definition, or no award for the current level.
    TransactorImpl *transactorImpl = static_cast<TransactorImpl *>(ServiceHubImpl::Instance()->GetAchievementService()->GetTransactor());

    transactorImpl->QueueError(TranslateAMErrorCode(kAchievementErrorDemoteFailed), this, &AchievementLevelSequenceImpl::DemoteCallback, NULL);
}

/// Handles the service's answer to Demote: takes the local user's grant of the current level back in the
/// local data, moves down one level and reports OnDemote.
/// A field validation error in an otherwise successful answer is reported with the transaction's own error
/// code (0), as the shipped code does, although the demotion is not counted.
/// \param res       The service's answer.
/// \param userData  Unused.
// 0x832E7BA8
void AchievementLevelSequenceImpl::DemoteCallback(Transaction *res, void *userData)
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
        // The local user's data no longer counts the level's award as granted.
        if (IsLocalOwner())
        {
            const GroupDefinition *def = GetAM()->GetGroupDefinition(mSequenceGroupId);
            if (def != NULL)
            {
                const LocalUserAchievementData *data = def->GetAchievementDefinitionAtLevel(mCurrentLevel);
                if (data != NULL)
                {
                    LocalUserAchievementData updateDef(*data);
                    updateDef.SetLocalUserGrantCount(0);
                    GetAM()->UpdateAchievementDefinition(&updateDef);
                }
            }
        }

        TelemetryHelperLogEvent('ACHI', 'EVND', NULL);

        --mCurrentLevel;

        GetAMDispatcher()->Dispatch(&AchievementManagerListener::OnDemote, static_cast<AchievementLevelSequence *>(this), TranslateAMErrorCode(ERR_OK));
    }
    else
    {
        // The transaction's error code, not the field validation error.
        GetAMDispatcher()->Dispatch(&AchievementManagerListener::OnDemote, static_cast<AchievementLevelSequence *>(this), TranslateAMErrorCode(res->GetErrorCode()));
    }
}

/// Starts looking up the sequence's history (GetAchievementHistoriesByGroup); LookUpHistoryCallback fills
/// the history list and reports OnLookUpSequenceHistoryComplete.
/// Needs the connection: without one the failed verify is reported, but the request is still sent
/// (unlike AchievementAwardImpl::LookUpHistory, which queues an error then).
/// \param dateRange  The dates to look up.
// 0x832E7D60
void AchievementLevelSequenceImpl::LookUpHistory(FeslDateRange *dateRange)
{
    mHistoryList.Clear();

    // Only reported: the request below is sent either way.
    FESL_VERIFY(IsConnectedtoEA());

    char buf[256];
    Transaction ft(buf, sizeof(buf));

    const char *ids[] = { mSequenceGroupId };

    ServiceHubImpl::Instance()->GetAchievementService()->GetAchievementHistoriesByGroup(&ft, &mOwner, ids, 1, dateRange, 0);
    ServiceHubImpl::Instance()->GetAchievementService()->GetTransactor()->Nonblock(&ft, this, &AchievementLevelSequenceImpl::LookUpHistoryCallback, NULL, kAchievementTxnTimeoutMillis);
}

/// Handles the answer to LookUpHistory: adds each history item to the history list and reports
/// OnLookUpSequenceHistoryComplete.
/// \param res       The service's answer.
/// \param userData  Unused.
// 0x832E7EE8
void AchievementLevelSequenceImpl::LookUpHistoryCallback(Transaction *res, void *userData)
{
    if (!res->IsInError())
    {
        AchievementGetAchievementHistoriesByGroupResult flr(res);
        GetAchievementHistoriesByGroupItem item;

        while (flr.GetNextItem(&item))
        {
            LevelHistoryEvent event(&item);
            mHistoryList.Insert(event);
        }

        GetAMDispatcher()->Dispatch(&AchievementManagerListener::OnLookUpSequenceHistoryComplete, static_cast<AchievementLevelSequence *>(this), TranslateAMErrorCode(ERR_OK));
    }
    else
    {
        GetAMDispatcher()->Dispatch(&AchievementManagerListener::OnLookUpSequenceHistoryComplete, static_cast<AchievementLevelSequence *>(this), TranslateAMErrorCode(res->GetErrorCode()));
    }
}

/// Sets the owner's current level (the level the service reported for another owner); levels outside the
/// sequence are ignored.
/// \param currLevel  The level.
// 0x832E8008
void AchievementLevelSequenceImpl::SetCurrentLevel(int currLevel)
{
    const GroupDefinition *def = GetAM()->GetGroupDefinition(mSequenceGroupId);

    if (currLevel >= 0 && currLevel < def->GetAchievementCount())
    {
        mCurrentLevel = currLevel;
    }
}

} // namespace Fesl
