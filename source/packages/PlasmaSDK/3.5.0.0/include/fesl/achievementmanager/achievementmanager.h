// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AchievementManager: the Plasma achievement (award) manager interface; OfflineAwardIdTuple.

#ifndef FESL_ACHIEVEMENTMANAGER_ACHIEVEMENTMANAGER_H
#define FESL_ACHIEVEMENTMANAGER_ACHIEVEMENTMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/manager.h"

namespace Fesl {

class AchievementAward;
class AchievementAwardGroup;
class AchievementAwardGroupList;
class AchievementAwardList;
class AchievementLevelSequence;
class AchievementLevelSequenceList;
class AchievementManagerImpl;
class AchievementManagerListener;
class Owner;
class ServiceHubImpl;

template <typename T, int N>
class Dispatcher;

/// Achievement manager (created by CreateAchievementManager, implemented by AchievementManagerImpl): listeners,
/// the local (offline) achievement data and its import/export, the user's own award groups, awards and level
/// sequences, look-ups of other owners' awards and level sequences by id, and granting, removing and evaluating awards.
class AchievementManager : public Manager
{
public:
    virtual ~AchievementManager();

    virtual void AddListener(AchievementManagerListener *aml) = 0;

    virtual void RemoveListener(AchievementManagerListener *aml) = 0;

    virtual int GetLastInternalError() const = 0;

    virtual void ClearLocalAchievementData() = 0;

    virtual int ImportLocalAchievementData(void *localData, unsigned int localDataSize) = 0;

    virtual void ExportLocalAchievementData(void *buffer, unsigned int bufSize) = 0;

    virtual unsigned int GetLocalAchievementDataSize() const = 0;

    virtual unsigned int GetMaxLocalAchievementDataSize() const = 0;

    virtual AchievementAwardGroupList *GetMyGroups() = 0;

    virtual AchievementAwardGroup *GetMyGroupById(const char *groupId) = 0;

    virtual AchievementAward *GetMyAwardById(const char *awardId) = 0;

    virtual AchievementLevelSequenceList *GetMySequences() = 0;

    virtual AchievementLevelSequence *GetMySequenceById(const char *sequenceId) = 0;

    virtual void LookUpAwardsByGroupId(Owner *owners, unsigned int numOwners, const char **groupIds, unsigned int numGroupIds) = 0;

    virtual void LookUpAwardsByAwardId(Owner *owners, unsigned int numOwners, const char **awardIds, unsigned int numAwardIds) = 0;

    virtual AchievementAwardList *GetAwardList() = 0;

    virtual void DropAwardList() = 0;

    virtual void LookUpSequencesById(Owner *owners, unsigned int numOwners, const char **seqIds, unsigned int numSeqIds) = 0;

    virtual AchievementLevelSequenceList *GetSequenceList() = 0;

    virtual void DropSequenceList() = 0;

    virtual void GrantAwards(const Owner *owner, const char **awardIds, unsigned int numAwardIds) = 0;

    virtual void RemoveAwards(const Owner *owner, const char **awardIds, unsigned int numAwardIds) = 0;

    virtual void EvaluateAwards(const Owner *owner, const char **awardIds, unsigned int numAwardIds) const = 0;

    virtual void EvaluateAwardsByGroup(const Owner *owner, const char **groupIds, unsigned int numGroupIds) const = 0;

    virtual void EvaluateSequence(const Owner *owner, const char **seqIds, unsigned int numSeqIds) const = 0;
};

/// One award of the offline achievement table (68 bytes; TitleParameters::SetOfflineAwardIdTuples): the achievement
/// id, its group id and the Xbox 360 achievement id it is granted as (-1 until set).
class OfflineAwardIdTuple
{
    char mAchievementId[32];
    char mGroupId[32];
    int mXbox360Id;

public:
    // 0x82CBDFA8
    OfflineAwardIdTuple()
    {
        mAchievementId[0] = 0;
        mXbox360Id = -1;
        mGroupId[0] = 0;
    }

    void SetAchievementId(const char *achievementId);

    // 0x83275550
    const char *GetAchievementId() const
    {
        return mAchievementId;
    }

    void SetGroupId(const char *groupId);

    // 0x83275580
    const char *GetGroupId() const
    {
        return mGroupId;
    }

    // 0x82CBDFC8
    void SetXbox360Id(int xbox360Id)
    {
        mXbox360Id = xbox360Id;
    }

    // 0x832755B0
    int GetXbox360Id() const
    {
        return mXbox360Id;
    }
};

AchievementManagerImpl *GetAM();

Dispatcher<AchievementManagerListener,8> *GetAMDispatcher();

int TranslateAMErrorCode(int err);

Manager *CreateAchievementManager(ServiceHubImpl *shi);

} // namespace Fesl

#endif // FESL_ACHIEVEMENTMANAGER_ACHIEVEMENTMANAGER_H
