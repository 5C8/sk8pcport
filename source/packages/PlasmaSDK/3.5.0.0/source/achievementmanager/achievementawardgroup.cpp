// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::AchievementAwardGroupImpl: an award group, its award list built from the group's definition, and
/// looking up and evaluating the local user's awards of the group.

#include "fesl/internal/achievementmanager/achievementmanagerimpl.h"
#include "fesl/communicator/plasmauser.h"
#include "fesl/communicator/plasmausermanager.h"
#include "fesl/feslgeneral.h"
#include "fesl/internal/transactorimpl.h"

namespace Fesl {

/// Destroys the award group interface.
// 0x832E62D8
AchievementAwardGroup::~AchievementAwardGroup()
{
}

/// Creates a group without an id or awards.
// 0x832E6308
AchievementAwardGroupImpl::AchievementAwardGroupImpl()
{
    // The SDK cancels the group's pending transactions here, in the constructor (the destructor does not).
    if (GetAchievementTransactor() != NULL)
    {
        GetAchievementTransactor()->CancelByTransactorObject(this);
    }

    mAwardGroupId[0] = 0;
}

/// Destroys the group and its award list.
// 0x832E6388
AchievementAwardGroupImpl::~AchievementAwardGroupImpl()
{
}

/// Returns the number of awards the group's definition holds (0 without a definition).
// 0x832E63D0
int AchievementAwardGroupImpl::GetAwardCount() const
{
    const GroupDefinition *def = GetAM()->GetGroupDefinition(mAwardGroupId);
    if (def != NULL)
    {
        return def->GetAchievementCount();
    }

    return 0;
}

/**
  \brief Reads an attribute of the group's definition (only with the connection to the EA servers).
  \param key        The attribute name.
  \param value      Receives the attribute value.
  \param valueSize  The size of value in bytes.
  \return           true when the group has a definition with that attribute.
*/
// 0x832E6440
bool AchievementAwardGroupImpl::GetAttributeValue(const char *key, char *value, unsigned int valueSize) const
{
    if (!IsConnectedtoEA())
        return false;

    const GroupDefinition *def = GetAM()->GetGroupDefinition(mAwardGroupId);
    if (def != NULL)
    {
        return def->GetAttributeValue(key, value, valueSize);
    }

    return false;
}

/**
  \brief Rebuilds the group's award list from its definition: one award per achievement definition, with the
         local user's grant count and most recent grant date, owned by the local user when connected.
  \return The award list.
*/
// 0x832E64E0
AchievementAwardList *AchievementAwardGroupImpl::GetAwardList()
{
    const plasma_eastl::pair<plasma_eastl::basic_string<char,plasma_eastl::allocator>,LocalUserAchievementData> *iter;

    mAwards.Clear();

    // A copy of the definition (an empty one when the group has none).
    GroupDefinition def;
    const GroupDefinition *oldDef = GetAM()->GetGroupDefinition(mAwardGroupId);
    if (oldDef != NULL)
    {
        def = *oldDef;
    }

    iter = def.GetAchievementsStartIterator();

    while (iter != def.GetAchievementsEndIterator())
    {
        AchievementAwardImpl award;
        award.SetGroupId(iter->second.GetGroupId());
        award.SetAwardId(iter->second.GetAchievementId());
        award.SetGrantCount(iter->second.GetLocalUserGrantCount());

        if (IsConnectedtoEA())
        {
            Owner owner;
            owner.SetId(ServiceHubImpl::Instance()->GetPlasmaUserManager()->GetLocalUser()->GetUserId());
            owner.SetType(kOwnerTypeUser);
            award.SetOwner(&owner);
        }

        award.SetLastGrantTime(iter->second.GetMostRecentDate());

        mAwards.Insert(award);
        ++iter;
    }

    return &mAwards;
}

/// Asks the service to evaluate the local user's awards of the group (EvalAchievementsByGroup); nothing
/// handles the answer.
// 0x832E66E8
void AchievementAwardGroupImpl::Evaluate()
{
    if (!IsConnectedtoEA())
        return;

    char buf[256];
    Transaction ft(buf, sizeof(buf));

    const char *ids[] = { mAwardGroupId };
    Owner owner;
    owner.SetId(ServiceHubImpl::Instance()->GetPlasmaUserManager()->GetLocalUser()->GetUserId());
    owner.SetType(kOwnerTypeUser);

    ServiceHubImpl::Instance()->GetAchievementService()->EvalAchievementsByGroup(&ft, &owner, ids, 1);
    ServiceHubImpl::Instance()->GetAchievementService()->GetTransactor()->Nonblock(&ft);
}

/**
  \brief Starts looking up the local user's grant history of the group's awards (GetAchievementHistoriesByGroup);
         LookUpHistoryCallback fills the awards' history lists and reports OnLookUpAwardGroupHistoryComplete.
  \param dateRange  The dates to look up.
*/
// 0x832E6890
void AchievementAwardGroupImpl::LookUpHistory(FeslDateRange *dateRange)
{
    if (!IsConnectedtoEA())
    {
        GetAMDispatcher()->Dispatch(&AchievementManagerListener::OnLookUpAwardGroupHistoryComplete, static_cast<AchievementAwardGroup *>(this), TranslateAMErrorCode(kAchievementErrorNotConnected));
        return;
    }

    char buf[256];
    Transaction ft(buf, sizeof(buf));

    const char *ids[] = { mAwardGroupId };
    Owner owner;
    owner.SetId(ServiceHubImpl::Instance()->GetPlasmaUserManager()->GetLocalUser()->GetUserId());
    owner.SetType(kOwnerTypeUser);

    ServiceHubImpl::Instance()->GetAchievementService()->GetAchievementHistoriesByGroup(&ft, &owner, ids, 1, dateRange, 0);

    ServiceHubImpl::Instance()->GetAchievementService()->GetTransactor()->Nonblock(&ft, this, &AchievementAwardGroupImpl::LookUpHistoryCallback, NULL, kAchievementTxnTimeoutMillis);
}

/**
  \brief Handles the answer to LookUpHistory: rebuilds the award list, adds each history item to its award's
         history list and reports OnLookUpAwardGroupHistoryComplete.
  \param res       The service's answer.
  \param userData  Unused.
*/
// 0x832E6A70
void AchievementAwardGroupImpl::LookUpHistoryCallback(Transaction *res, void *userData)
{
    if (!res->IsInError())
    {
        GetAwardList();

        AchievementGetAchievementHistoriesByGroupResult flr(res);
        GetAchievementHistoriesByGroupItem item;

        while (flr.GetNextItem(&item))
        {
            AwardHistoryEvent event(&item);
            static_cast<AchievementAwardImpl *>(mAwards.GetById(item.GetAchievementName()))->InsertHistoryEvent(event);
        }

        GetAMDispatcher()->Dispatch(&AchievementManagerListener::OnLookUpAwardGroupHistoryComplete, static_cast<AchievementAwardGroup *>(this), TranslateAMErrorCode(ERR_OK));
    }
    else
    {
        GetAMDispatcher()->Dispatch(&AchievementManagerListener::OnLookUpAwardGroupHistoryComplete, static_cast<AchievementAwardGroup *>(this), TranslateAMErrorCode(res->GetErrorCode()));
    }
}

/// Drops the history lists of the group's awards.
// 0x832E6BC8
void AchievementAwardGroupImpl::DropHistoryList()
{
    for (int i = 0; i < mAwards.GetCount(); ++i)
    {
        mAwards.GetByIndex(i)->DropHistoryList();
    }
}

} // namespace Fesl
