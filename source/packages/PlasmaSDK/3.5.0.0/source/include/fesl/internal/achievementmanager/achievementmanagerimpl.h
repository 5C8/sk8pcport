// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::AchievementManagerImpl, the Plasma achievement manager, and the achievement and group definitions it
/// keeps (GenericDescription, LocalUserAchievementData, GroupDefinition).

#ifndef FESL_INTERNAL_ACHIEVEMENTMANAGER_ACHIEVEMENTMANAGERIMPL_H
#define FESL_INTERNAL_ACHIEVEMENTMANAGER_ACHIEVEMENTMANAGERIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "achievementawardgrouplistimpl.h"
#include "achievementlevellistimpl.h"
#include "fesl/achievementmanager/achievementmanager.h"
#include "fesl/internal/connection/connectionimpl.h"
#include "fesl/internal/idler.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/internal/achievementservice.h"
#include "fesl/internal/heapstore.h"
#include "fesl/internal/achievementmanager/achievementawardlistimpl.h"
#include "fesl/xboxtypes.h"

#include <xtl.h>    // xbox.h (XUSER_*, XOVERLAPPED) needs the Windows types xtl.h brings first

namespace Fesl {

class AchievementAward;
class GroupDefinition;
class LocalUserAchievementData;
class Owner;
class Transaction;
class TransactorImpl;

/// The timeout of the achievement service transactions the awards, groups and level sequences send.
enum { kAchievementTxnTimeoutMillis = 10000 };

/// Achievement manager error codes (passed through TranslateAMErrorCode to the listeners). The names are
/// inferred from where the SDK raises them.
enum
{
    kAchievementErrorChecksum = -703,       ///< Imported local achievement data whose checksum does not match.
    kAchievementErrorNotConnected = -707,   ///< The operation needs the connection to the EA servers (IsConnectedtoEA).
    kAchievementErrorGrantFailed = -710,    ///< An offline grant of an online award, or the service's error 19020 on a grant.
    kAchievementErrorRemoveFailed = -711,   ///< The service's error 19021 on a removal.
    kAchievementErrorAlreadyGranted = -712, ///< An offline award the local user already has; a promotion past the top level.
    kAchievementErrorLowestLevel = -713,    ///< A demotion from the first level (level 0).
    kAchievementErrorPromoteFailed = -714,  ///< A promotion without a group definition or an award for the next level.
    kAchievementErrorDemoteFailed = -715,   ///< A demotion without a group definition or an award for the current level.
    kAchievementErrorDataVersion = -716,    ///< Imported local achievement data of an unknown version.
    kAchievementErrorNotGranted = -717,     ///< Removal of an award the owner does not have; a demotion without a level.
    kAchievementErrorXbox360Write = -718,   ///< A failed Xbox 360 achievement write (XUserWriteAchievements).
    kAchievementErrorBadOfflineTuple = -720 ///< An offline award tuple without an achievement or group id.
};

/// Errors of the achievement service that the award operations report with their own error codes.
enum
{
    kServiceErrorSetAchievement = 19020,   ///< The service refused SetAchievements.
    kServiceErrorUnsetAchievement = 19021  ///< The service refused UnsetAchievements.
};

/// The Xbox 360 id of an achievement that has no Xbox 360 achievement.
enum { kNoXbox360Id = -1 };

/**
  \brief Returns the transactor of the achievement service.
  \return The achievement service's transactor, or NULL when the service is not allocated.
*/
// 0x832F1C68
inline TransactorImpl *GetAchievementTransactor()
{
    AchievementService *service = ServiceHubImpl::Instance()->GetAchievementService();

    return (service != NULL) ? static_cast<TransactorImpl *>(service->GetTransactor()) : NULL;
}

/// The attributes (name/value map), group id and display name shared by achievement and group definitions.
class GenericDescription
{
    typedef plasma_eastl::vector_map<plasma_eastl::basic_string<char,plasma_eastl::allocator>,plasma_eastl::basic_string<char,plasma_eastl::allocator>,plasma_eastl::less<plasma_eastl::basic_string<char,plasma_eastl::allocator> >,plasma_eastl::allocator,plasma_eastl::vector<plasma_eastl::pair<plasma_eastl::basic_string<char,plasma_eastl::allocator>,plasma_eastl::basic_string<char,plasma_eastl::allocator> >,plasma_eastl::allocator> > AttributesContainer;
protected:
    AttributesContainer mAttributeMap;
    char mGroupId[32];
    plasma_eastl::basic_string<char,plasma_eastl::allocator> *mDisplayName;

public:
    GenericDescription(const GenericDescription &rhs);

    GenericDescription();

    virtual ~GenericDescription();

    const GenericDescription &operator=(const GenericDescription &rhs);

    // 0x832F23D8
    const char *GetGroupId() const
    {
        return mGroupId;
    }

    // 0x832F3970
    void SetGroupId(const char *id)
    {
        Utilities::StringCopy(mGroupId, sizeof(mGroupId), id);
    }

    // 0x832F3248
    const char *GetDisplayName() const
    {
        if (mDisplayName != NULL)
            return mDisplayName->c_str();
        else
            return NULL;
    }

    // 0x832F3B08
    void SetDisplayName(plasma_eastl::basic_string<char,plasma_eastl::allocator> *name)
    {
        mDisplayName = name;
    }

    bool GetAttributeValue(const char *name, char *value, unsigned int valueSize) const;

    void SetAttributeValue(const char *name, const char *value);
};

/// An achievement (award) definition with the local user's data: achievement id, Xbox 360 achievement id (-1 if
/// none), position in its sequence, local grant count, most recent grant date and whether it is an offline one.
class LocalUserAchievementData : public GenericDescription
{
    char mAchievementId[32];
    int mXbox360Id;
    int mPosition;
    int mLocalUserGrantCount;
    FeslDateTime mMostRecentDate;
    bool mOfflineAchievement;

public:
    LocalUserAchievementData();

    LocalUserAchievementData(const LocalUserAchievementData &rhs);

    const LocalUserAchievementData &operator=(const LocalUserAchievementData &rhs);

    const LocalUserAchievementData &Update(const LocalUserAchievementData &rhs);

    virtual ~LocalUserAchievementData();

    void ClearUserData();

    // 0x832F2408
    const char *GetAchievementId() const
    {
        return mAchievementId;
    }

    // 0x832F39A8
    void SetAchievementId(const char *id)
    {
        Utilities::StringCopy(mAchievementId, sizeof(mAchievementId), id);
    }

    // 0x832F1F10
    int GetXbox360Id() const
    {
        return mXbox360Id;
    }

    // 0x832F39E0
    void SetXbox360Id(int xbox360Id)
    {
        mXbox360Id = xbox360Id;
    }

    // 0x832F4140
    bool IsXbox360Achievement() const
    {
        return mXbox360Id != -1;
    }

    // 0x832F28C8
    int GetSequencePosition() const
    {
        return mPosition;
    }

    // 0x832F3C28
    void SetSequencePosition(int position)
    {
        mPosition = position;
    }

    // 0x832F1DD0
    int GetLocalUserGrantCount() const
    {
        return mLocalUserGrantCount;
    }

    // 0x832F28F8
    void SetLocalUserGrantCount(int count)
    {
        mLocalUserGrantCount = count;
    }

    // 0x832F1ED8
    void IncrementGrantCount()
    {
        ++mLocalUserGrantCount;
    }

    // 0x832F20C8
    void DecrementGrantCount()
    {
        if (mLocalUserGrantCount > 0)
            --mLocalUserGrantCount;
    }

    // 0x832F2030
    void SetMostRecentDate(const FeslDateTime *date)
    {
        if (date != NULL)
            mMostRecentDate = *date;
    }

    // 0x832F1E00
    const FeslDateTime *GetMostRecentDate() const
    {
        return &mMostRecentDate;
    }

    // 0x832F1D00
    bool IsOfflineAchievement() const
    {
        return mOfflineAchievement;
    }

    // 0x832F3A10
    void SetOfflineAchievementStatus(bool status)
    {
        mOfflineAchievement = status;
    }

    void ToString(char *buf) const;

    void FromString(int version, char *str);
};

/// An achievement group definition: an award group or a level sequence (GroupType) and its achievement
/// definitions by achievement id (the sequence levels in order).
class GroupDefinition : public GenericDescription
{
    GroupType mType;
    plasma_eastl::vector_map<plasma_eastl::basic_string<char,plasma_eastl::allocator>,LocalUserAchievementData,plasma_eastl::less<plasma_eastl::basic_string<char,plasma_eastl::allocator> >,plasma_eastl::allocator,plasma_eastl::vector<plasma_eastl::pair<plasma_eastl::basic_string<char,plasma_eastl::allocator>,LocalUserAchievementData>,plasma_eastl::allocator> > mAchievements;

public:
    GroupDefinition(const GroupDefinition &rhs);

    GroupDefinition();

    virtual ~GroupDefinition();

    const GroupDefinition &operator=(const GroupDefinition &rhs);

    // 0x832F3DD8
    bool IsSequence() const
    {
        return mType == ACHIEVEMENT_MANAGER_GROUP_TYPE_SEQUENCE;
    }

    GroupType GetGroupType() const;

    // 0x832F3A40
    void SetGroupType(GroupType type)
    {
        mType = type;
    }

    const LocalUserAchievementData *GetAchievementDef(const char *achievementId) const;

    void AddAchievementDefinition(const LocalUserAchievementData *def);

    void UpdateAchievementDefinition(const LocalUserAchievementData *def);

    void DropOnlineOnlyAchievements();

    void ClearUserData(bool clearXbox360Data);

    // 0x832F2220
    int GetAchievementCount() const
    {
        return mAchievements.size();
    }

    // 0x832F2438
    const plasma_eastl::pair<plasma_eastl::basic_string<char,plasma_eastl::allocator>,LocalUserAchievementData> *GetAchievementsStartIterator() const
    {
        return mAchievements.begin();
    }

    // 0x832F2470
    const plasma_eastl::pair<plasma_eastl::basic_string<char,plasma_eastl::allocator>,LocalUserAchievementData> *GetAchievementsEndIterator() const
    {
        return mAchievements.end();
    }

    const char *GetDisplayNameAtLevel(int level) const;

    bool GetAttributeValueAtLevel(int level, const char *key, char *value, unsigned int valueSize) const;

    const LocalUserAchievementData *GetAchievementDefinitionAtLevel(int level) const;
};

/// One asynchronous Xbox 360 achievement write (1344 bytes): the XOVERLAPPED of the write, its owner, grant
/// context, award or award list, the error map and the XUSER_ACHIEVEMENT array that AllocateUserAchievements makes.
class Xb360AchievementGrantRequest
{
    _XOVERLAPPED mOverlapped;
    Owner mOwner;
    Xb360GrantContext mGrantContext;
    AchievementAward *mAward;
    AchievementAwardListImpl *mList;
    AwardErrorMapImpl mErrorMap;
    XUSER_ACHIEVEMENT *mUserAchievements;

public:
    Xb360AchievementGrantRequest();

    ~Xb360AchievementGrantRequest();

    void Clear();

    _XOVERLAPPED *GetOverlapped();

    Owner *GetOwner();

    void SetOwner(Owner &owner);

    Xb360GrantContext GetContext();

    void SetContext(Xb360GrantContext context);

    void SetAchievement(AchievementAward *award);

    AchievementAward *GetAchievement();

    void SetAchievementAwardList(AchievementAwardList *list);

    AchievementAwardList *GetAchievementAwardList();

    AwardErrorMapImpl *GetErrorMap();

    void SetErrorMap(AwardErrorMapImpl &errorMap);

    void AddAwardToErrorList(int err);

    XUSER_ACHIEVEMENT *GetUserAchievements();

    void AllocateUserAchievements(unsigned int num);
};

/// Pool of 50 Xb360AchievementGrantRequest (67200 bytes, allocated through HeapStore): GetFreeGrantObject hands
/// out an unused request and Idle checks the pending writes and reports their result to the achievement manager
/// listeners.
class Xb360AchievementGrantRequestManager : public HeapStore
{
    Xb360AchievementGrantRequest mRequests[50];

public:
    Xb360AchievementGrantRequestManager();

    Xb360AchievementGrantRequest *GetFreeGrantObject();

    void Idle();
};

/// The Plasma achievement manager: keeps the group and achievement definitions and the local user's achievement
/// data (import/export, offline and Xbox 360 achievements), looks up, grants, removes and evaluates awards and
/// level sequences through the achievement service, and is a connection subsystem (ConnSubSystemListener).
class AchievementManagerImpl : public AchievementManager, public Idler, public HeapStore, private ConnSubSystemListener
{
    AchievementSourceInfo mSourceInfo;
    int mLastInternalError;
    ServiceHubImpl *mServiceHubImpl;
    int mXB360AchievementCount;
    unsigned int mNumOfflineAchievements;
    ConnSubSystemState mSubSystemState;
    int mSubSystemConnectError;
    AchievementAwardListImpl mCurrentAwardView;
    AchievementAwardGroupListImpl mCurrentAwardGroupView;
    AchievementLevelSequenceListImpl mCurrentSequenceView;
    AchievementAwardListImpl mLookupAwardList;
    AchievementLevelSequenceListImpl mLookupSeuqenceList;
    Dispatcher<AchievementManagerListener,8> mDispatcher;
    plasma_eastl::vector_map<plasma_eastl::basic_string<char,plasma_eastl::allocator>,GroupDefinition,plasma_eastl::less<plasma_eastl::basic_string<char,plasma_eastl::allocator> >,plasma_eastl::allocator,plasma_eastl::vector<plasma_eastl::pair<plasma_eastl::basic_string<char,plasma_eastl::allocator>,GroupDefinition>,plasma_eastl::allocator> > mGroupDefinitions;
    plasma_eastl::list<FeslDateTime,plasma_eastl::allocator> mDates;
    plasma_eastl::list<plasma_eastl::basic_string<char,plasma_eastl::allocator>,plasma_eastl::allocator> mDisplayNames;
    Xb360AchievementGrantRequestManager mXb360AchievementGrantRequestManager;

    // The award, group and level sequence implementations read and update the definitions; level history
    // events read a level's definition; the grant request manager reads the source info.
    friend class Xb360AchievementGrantRequestManager;
    friend class AchievementAwardImpl;
    friend class AchievementAwardGroupImpl;
    friend class AchievementLevelSequenceImpl;
    friend class LevelHistoryEvent;

public:
    AchievementManagerImpl(ServiceHubImpl *shi);

    virtual ~AchievementManagerImpl();

    static void *operator new(unsigned int, void *);

    // 0x832F3938
    static void *operator new(unsigned int size)
    {
        return HeapStore::newObject(size, "AchievementManagerImpl");
    }

    static void *operator new[](unsigned int);

    // 0x832F3370
    virtual void AddListener(AchievementManagerListener *aml)
    {
        mDispatcher.AddListener(aml);
    }

    // 0x832F33A8
    virtual void RemoveListener(AchievementManagerListener *aml)
    {
        mDispatcher.RemoveListener(aml);
    }

    // 0x832F33E0
    virtual int GetLastInternalError() const
    {
        return mLastInternalError;
    }

    // 0x832F3410
    virtual void ClearLocalAchievementData()
    {
        ClearLocalAchievementDataInternal(false);
    }

    void ClearLocalAchievementDataInternal(bool clearXbox360Data);

    virtual int ImportLocalAchievementData(void *localData, unsigned int localDataSize);

    virtual void ExportLocalAchievementData(void *buffer, unsigned int bufSize);

    virtual unsigned int GetLocalAchievementDataSize() const;

    virtual unsigned int GetMaxLocalAchievementDataSize() const;

    virtual AchievementAwardGroupList *GetMyGroups();

    virtual AchievementAwardGroup *GetMyGroupById(const char *groupId);

    virtual AchievementAward *GetMyAwardById(const char *awardId);

    virtual AchievementLevelSequenceList *GetMySequences();

    virtual AchievementLevelSequence *GetMySequenceById(const char *sequenceId);

    virtual void LookUpAwardsByGroupId(Owner owners[], unsigned int numOwners, const char *groupIds[], unsigned int numGroupIds);

    virtual void LookUpAwardsByAwardId(Owner owners[], unsigned int numOwners, const char *awardIds[], unsigned int numAwardIds);

    // 0x832F3440
    virtual AchievementAwardList *GetAwardList()
    {
        return &mLookupAwardList;
    }

    // 0x832F3470
    virtual void DropAwardList()
    {
        mLookupAwardList.Clear();
    }

    virtual void LookUpSequencesById(Owner owners[], unsigned int numOwners, const char *seqIds[], unsigned int numSeqIds);

    // 0x832F34A0
    virtual AchievementLevelSequenceList *GetSequenceList()
    {
        return &mLookupSeuqenceList;
    }

    // 0x832F34D0
    virtual void DropSequenceList()
    {
        mLookupSeuqenceList.Clear();
    }

    virtual void GrantAwards(const Owner *owner, const char *awardIds[], unsigned int numAwardIds);

    virtual void RemoveAwards(const Owner *owner, const char *awardIds[], unsigned int numAwardIds);

    virtual void EvaluateAwards(const Owner *owner, const char *awardIds[], unsigned int numAwardIds) const;

    virtual void EvaluateAwardsByGroup(const Owner *owner, const char *groupIds[], unsigned int numGroupIds) const;

    virtual void EvaluateSequence(const Owner *owner, const char *seqIds[], unsigned int numSeqIds) const;

    void Initialize(void *localData, unsigned int localDataSize, const OfflineAwardIdTuple *tuples, unsigned int numTuples);

    // 0x832F3530
    virtual const AchievementSourceInfo *GetAchievementSourceInfo()
    {
        return &mSourceInfo;
    }

    int TranslateErrorCode(int code);

    // 0x832F30F0
    Dispatcher<AchievementManagerListener,8> *GetDispatcher()
    {
        return &mDispatcher;
    }

    virtual void OnSubSystemInit();

    virtual void OnSubSystemSwitchActiveUserIndex(int index);

    virtual void OnSubSystemXb360SigninChanged();

    virtual void OnSubSystemConnect();

    // 0x832F3560
    virtual void OnSubSystemLANConnect()
    {
    }

    virtual void OnSubSystemDisconnect();

    // 0x832F3580
    virtual void OnSubSystemDestroy()
    {
    }

    // 0x832F35A0
    virtual void OnSubSystemConnIdle(unsigned long curMillis)
    {
    }

    // 0x832F35C8
    virtual ConnSubSystemState GetSubSystemState()
    {
        return mSubSystemState;
    }

    // 0x832F35F8
    virtual int GetSubSystemError()
    {
        return mSubSystemConnectError;
    }

    // 0x832F3628
    virtual ConnSubSystemState GetLANSubSystemState()
    {
        return SUBSYSTEM_STATE_NULL;
    }

    // 0x832F3658
    virtual int GetLANSubSystemError()
    {
        return 0;
    }

    void DropOnlineOnlyAchievements();

    virtual void Idle(unsigned long curMillis);

    Xb360AchievementGrantRequestManager *GetXb360AchievementGrantRequestManager();

private:
    void AddAchievementDefinition(const LocalUserAchievementData *achievement);

    void UpdateAchievementDefinition(const LocalUserAchievementData *achievement);

    void SyncMyGroupView();

    void SyncMyAwardView();

    void SyncMySequenceView();

    const LocalUserAchievementData *GetAchievementDefinition(const char *achievementId) const;

    const LocalUserAchievementData *GetAchievementDefinition(const char *achievementId, const char *groupId) const;

    void AddGroupDefinition(const GroupDefinition *group);

    void UpdateGroupDefinition(const GroupDefinition *group);

    const GroupDefinition *GetGroupDefinition(const char *groupId) const;

    int ReadInOfflineAchievements(const OfflineAwardIdTuple tuples[], unsigned int numTuples);

    void SyncTo360Achievements(int currentUserIndex);

    bool Find360AchievementBy360Id(int xb360id, LocalUserAchievementData *def) const;

    void AllocateGrantedAchievementsArray(char **&achievementsNames, unsigned int &numAchievements);

    void AllocateKnownGroupsArray(char **&groupNames, unsigned int &numGroups);

    void BuildTree();

    void SyncToBackEndCallback(Transaction *res, void *userData);

    void GetAchievementGroupDefinitionsCallback(Transaction *res, void *userData);

    void GetAchievementDefinitionsByGroupCallback(Transaction *res, void *userData);

    void GetOwnerAchievementsByGroupInitialCallback(Transaction *res, void *userData);

    void LookUpAwardsByGroupCallback(Transaction *res, void *userData);

    void LookUpAwardsCallback(Transaction *res, void *userData);

    void GrantAwardsCallback(Transaction *res, void *userData);

    void RemoveAwardsCallback(Transaction *res, void *userData);

    void LookUpSequencesCallback(Transaction *res, void *userData);

    void AsyncCallback(Transaction *res, void *userData);
};

} // namespace Fesl

#endif // FESL_INTERNAL_ACHIEVEMENTMANAGER_ACHIEVEMENTMANAGERIMPL_H
