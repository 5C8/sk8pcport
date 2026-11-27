// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::AchievementManagerImpl, the Plasma achievement manager, its achievement and group definitions and
/// the pending Xbox 360 achievement writes (Xb360AchievementGrantRequest and its manager).

#include "fesl/achievementmanager/achievementmanager.h"
#include "fesl/internal/achievementmanager/achievementmanagerimpl.h"
#include "fesl/communicator/plasmauser.h"
#include "fesl/communicator/plasmausermanager.h"
#include "fesl/internal/transactorimpl.h"
#include "fesl/telemetrymanager.h"

#include <exception>
#include <stdio.h>
#include <string.h>
#include <xbox.h>
#include <xtl.h>

namespace Fesl {

/// The attribute that holds the display name of an achievement or group definition.
const char *ACHIEVEMENT_DISPLAY_NAME_KEY = "display_name";

/// Offline achievement data (Import/ExportLocalAchievementData): its version, the size of its
/// "<version>;<checksum>" header and the most one ToString entry takes.
enum { ACHIEVEMENT_DATA_VERSION = 3, ACHIEVEMENT_HEADER_SIZE = 128, ACHIEVEMENT_ENTRY_MAX_SIZE = 96 };

// Entries of GroupDefinition::mAchievements and AchievementManagerImpl::mGroupDefinitions (vector_map iterators).
typedef plasma_eastl::pair<plasma_eastl::basic_string<char,plasma_eastl::allocator>,LocalUserAchievementData> AchievementDefinitionEntry;
typedef plasma_eastl::pair<plasma_eastl::basic_string<char,plasma_eastl::allocator>,GroupDefinition> GroupDefinitionEntry;

/// Sets the offline award's achievement id.
// 0x832E9930
void OfflineAwardIdTuple::SetAchievementId(const char *achievementId)
{
    Utilities::StringCopy(mAchievementId, sizeof(mAchievementId), achievementId);
}

/// Sets the offline award's group id.
// 0x832E9968
void OfflineAwardIdTuple::SetGroupId(const char *groupId)
{
    Utilities::StringCopy(mGroupId, sizeof(mGroupId), groupId);
}

/// Returns the achievement manager of the service hub.
// 0x832E99A0
AchievementManagerImpl *GetAM()
{
    return static_cast<AchievementManagerImpl *>(ServiceHubImpl::Instance()->GetAchievementManager());
}

/// Returns the achievement manager's listener dispatcher.
// 0x832E99F0
Dispatcher<AchievementManagerListener,8> *GetAMDispatcher()
{
    return GetAM()->GetDispatcher();
}

/// Translates a service error code into an achievement manager error code.
// 0x832E9A20
int TranslateAMErrorCode(int err)
{
    return GetAM()->TranslateErrorCode(err);
}

/// Creates a description without attributes, group id or display name.
// 0x832E9A60
GenericDescription::GenericDescription()
{
    mGroupId[0] = 0;
    mDisplayName = NULL;
}

/// Destroys the description.
// 0x832E9AC0
GenericDescription::~GenericDescription()
{
}

/// Copies a description (the display name string is shared).
// 0x832E9B00
GenericDescription::GenericDescription(const GenericDescription &rhs)
: mDisplayName(rhs.mDisplayName)
{
    mAttributeMap.reserve(rhs.mAttributeMap.size());
    mAttributeMap.assign(rhs.mAttributeMap.begin(), rhs.mAttributeMap.end());
    strcpy(mGroupId, rhs.mGroupId);
}

/// Copies a description (the display name string is shared).
// 0x832E9BC8
const GenericDescription &GenericDescription::operator=(const GenericDescription &rhs)
{
    mAttributeMap.reserve(rhs.mAttributeMap.size());
    mAttributeMap.assign(rhs.mAttributeMap.begin(), rhs.mAttributeMap.end());
    strcpy(mGroupId, rhs.mGroupId);
    mDisplayName = rhs.mDisplayName;
    return *this;
}

/// Reads an attribute into value (empty when missing); copies at most sizeof(value) bytes, not valueSize.
// 0x832E9C70
bool GenericDescription::GetAttributeValue(const char *name, char *value, unsigned int valueSize) const
{
    plasma_eastl::basic_string<char,plasma_eastl::allocator> key(name);
    AttributesContainer::const_iterator result = mAttributeMap.find(key);
    if (result == mAttributeMap.end())
    {
        Utilities::StringCopy(value, sizeof(value), "");
        return false;
    }

    Utilities::StringCopy(value, sizeof(value), result->second.c_str());
    return true;
}

/// Adds an attribute (an existing attribute of that name keeps its value).
// 0x832E9D80
void GenericDescription::SetAttributeValue(const char *name, const char *value)
{
    plasma_eastl::basic_string<char,plasma_eastl::allocator> sName(name);
    plasma_eastl::basic_string<char,plasma_eastl::allocator> sValue(value);

    mAttributeMap.insert(AttributesContainer::value_type(sName, sValue));
}

/// Destroys the group definition.
// 0x832E9E50
GroupDefinition::~GroupDefinition()
{
}

/// Creates an award group definition without achievements.
// 0x832E9E98
GroupDefinition::GroupDefinition()
{
    mType = ACHIEVEMENT_MANAGER_GROUP_TYPE_AWARD;
}
/// Copies a group definition and its achievement definitions.
// 0x832E9EF8
GroupDefinition::GroupDefinition(const GroupDefinition &rhs)
: GenericDescription(rhs)
{
    mType = rhs.mType;
    mAchievements = rhs.mAchievements;
}
/// Copies a group definition and its achievement definitions.
// 0x832E9F78
const GroupDefinition &GroupDefinition::operator=(const GroupDefinition &rhs)
{
    GenericDescription::operator=(rhs);
    mType = rhs.mType;
    mAchievements = rhs.mAchievements;
    return *this;
}
/// Returns the display name of a level (the achievement at that sequence position), or NULL.
// 0x832E9FD8
const char *GroupDefinition::GetDisplayNameAtLevel(int level) const
{
    const AchievementDefinitionEntry *it = mAchievements.begin();
    const AchievementDefinitionEntry *itEnd = mAchievements.end();

    for (; it != itEnd; ++it)
    {
        const LocalUserAchievementData &def = it->second;
        if (def.GetSequencePosition() == level)
        {
            return def.GetDisplayName();
        }
    }

    return NULL;
}
/// Reads an attribute of a level (the achievement at that sequence position).
// 0x832EA090
bool GroupDefinition::GetAttributeValueAtLevel(int level, const char *key, char *value, unsigned int valueSize) const
{
    const AchievementDefinitionEntry *it = mAchievements.begin();
    const AchievementDefinitionEntry *itEnd = mAchievements.end();

    for (; it != itEnd; ++it)
    {
        const LocalUserAchievementData &def = it->second;
        if (def.GetSequencePosition() == level)
        {
            return def.GetAttributeValue(key, value, valueSize);
        }
    }

    return false;
}
/// Returns the achievement definition of a level (the achievement at that sequence position), or NULL.
// 0x832EA160
const LocalUserAchievementData *GroupDefinition::GetAchievementDefinitionAtLevel(int level) const
{
    const AchievementDefinitionEntry *it = mAchievements.begin();
    const AchievementDefinitionEntry *itEnd = mAchievements.end();

    for (; it != itEnd; ++it)
    {
        const LocalUserAchievementData &def = it->second;
        if (def.GetSequencePosition() == level)
        {
            return &def;
        }
    }

    return NULL;
}
/// Returns the group's definition of an achievement, or NULL.
// 0x832EA210
const LocalUserAchievementData *GroupDefinition::GetAchievementDef(const char *achievementId) const
{
    plasma_eastl::basic_string<char,plasma_eastl::allocator> key(achievementId);
    const AchievementDefinitionEntry *result = mAchievements.find(key);
    if (result == mAchievements.end())
    {
        return NULL;
    }

    return &result->second;
}
/// Adds an achievement definition to the group (reported when the group already has the achievement).
// 0x832EA2F0
void GroupDefinition::AddAchievementDefinition(const LocalUserAchievementData *def)
{
    plasma_eastl::basic_string<char,plasma_eastl::allocator> sId(def->GetAchievementId());

    if (!mAchievements.insert(AchievementDefinitionEntry(sId, *def)).second)
    {
        FESL_VERIFY(false && "Cannot add achievement definition: achievement already exists!");
    }
}
/// Updates one of the group's achievement definitions from def (LocalUserAchievementData::Update).
// 0x832EA410
void GroupDefinition::UpdateAchievementDefinition(const LocalUserAchievementData *def)
{
    plasma_eastl::basic_string<char,plasma_eastl::allocator> sId(def->GetAchievementId());
    AchievementDefinitionEntry *itr = mAchievements.find(sId);
    if (itr != mAchievements.end())
    {
        itr->second.Update(*def);
    }
    else
    {
        FESL_VERIFY(false && "Cannot update achievement definition: achievement does not exist!");
    }
}

/// Clears the user data of the group's Xbox 360 achievements (clearXbox360Data) or of the others.
// 0x832EA528
void GroupDefinition::ClearUserData(bool clearXbox360Data)
{
    AchievementDefinitionEntry *it = mAchievements.begin();
    AchievementDefinitionEntry *itEnd = mAchievements.end();

    for (; it != itEnd; ++it)
    {
        bool is360 = it->second.GetXbox360Id() != -1;
        if (is360 == clearXbox360Data)
        {
            it->second.ClearUserData();
        }
    }
}

/// Removes the group's achievements that are not offline achievements.
// 0x832EA5E8
void GroupDefinition::DropOnlineOnlyAchievements()
{
    AchievementDefinitionEntry *it = mAchievements.begin();

    while (it != mAchievements.end())
    {
        if (!it->second.IsOfflineAchievement())
            it = mAchievements.erase(it);
        else
            ++it;
    }
}

/// Destroys the achievement definition.
// 0x832EA680
LocalUserAchievementData::~LocalUserAchievementData()
{
}

/// Creates an achievement definition without id, Xbox 360 achievement, sequence position or grants.
// 0x832EA6C8
LocalUserAchievementData::LocalUserAchievementData()
{
    mAchievementId[0] = 0;
    mXbox360Id = -1;
    mPosition = -1;
    mLocalUserGrantCount = 0;
    mOfflineAchievement = false;
}








/// Copies an achievement definition (reported when it has no achievement id).
// 0x832EA758
LocalUserAchievementData::LocalUserAchievementData(const LocalUserAchievementData &rhs)
: GenericDescription(rhs), mXbox360Id(rhs.mXbox360Id), mPosition(rhs.mPosition),
  mLocalUserGrantCount(rhs.mLocalUserGrantCount), mMostRecentDate(rhs.mMostRecentDate),
  mOfflineAchievement(rhs.mOfflineAchievement)
{
    if (rhs.mAchievementId[0] == 0)
        FESL_VERIFY(false && "Bad achievment data.");

    strcpy(mAchievementId, rhs.mAchievementId);
}

/// Copies an achievement definition (reported when it has no achievement id).
// 0x832EA878
const LocalUserAchievementData &LocalUserAchievementData::operator=(const LocalUserAchievementData &rhs)
{
    GenericDescription::operator=(rhs);
    if (rhs.mAchievementId[0] == 0)
        FESL_VERIFY(false && "Bad achievment data.");
    strcpy(mAchievementId, rhs.mAchievementId);
    mXbox360Id = rhs.mXbox360Id;
    mPosition = rhs.mPosition;
    mLocalUserGrantCount = rhs.mLocalUserGrantCount;
    mMostRecentDate = rhs.mMostRecentDate;
    mOfflineAchievement = rhs.mOfflineAchievement;
    return *this;
}

/// Clears the local user's data: sequence position and grant count.
// 0x832EA988
void LocalUserAchievementData::ClearUserData()
{
    mPosition = -1;
    mLocalUserGrantCount = 0;
}
/// Updates the description, sequence position, grant count and last grant date from rhs.
// 0x832EA9C0
const LocalUserAchievementData &LocalUserAchievementData::Update(const LocalUserAchievementData &rhs)
{
    GenericDescription::operator=(rhs);
    if (rhs.mAchievementId[0] == 0)
        FESL_VERIFY(false && "Bad achievment data.");


    mPosition = rhs.mPosition;
    mLocalUserGrantCount = rhs.mLocalUserGrantCount;
    mMostRecentDate = rhs.mMostRecentDate;

    return *this;
}


/// Writes the offline achievement's local data as "<achievement id>;<group id>;<grant count>@".
// 0x832EAA98
void LocalUserAchievementData::ToString(char *buf) const
{
    FESL_VERIFY(mOfflineAchievement == true);
    sprintf(buf, "%s;%s;%d@", mAchievementId, mGroupId, mLocalUserGrantCount);
}

/// Reads offline achievement data that ToString wrote (version 2 or 3; the ';' separators are overwritten).
// 0x832EAB48
void LocalUserAchievementData::FromString(int version, char *str)
{
    if (version == 2 || version == 3)
    {
        char *currStr = NULL;
        currStr = strstr(str, ";");

        *currStr = 0;
        sscanf(str, "%32s", mAchievementId);

        str = currStr + 1;
        currStr = strstr(str, ";");
        *currStr = 0;
        sscanf(str, "%32s", mGroupId);

        str = currStr + 1;
        sscanf(str, "%d", &mLocalUserGrantCount);


        mOfflineAchievement = true;
    }
    else
    {
        FESL_VERIFY(false && "unknown version");
    }
}

/// Destroys the achievement manager interface.
// 0x832EACA0
AchievementManager::~AchievementManager()
{
}

/// Creates the achievement manager and registers it as a connection subsystem and an idler.
// 0x832EACD8
AchievementManagerImpl::AchievementManagerImpl(ServiceHubImpl *shi)
{
    mLastInternalError = 0;
    mServiceHubImpl = shi;
    mXB360AchievementCount = 0;
    mNumOfflineAchievements = 0;

    mSubSystemConnectError = 0;
    mSubSystemState = SUBSYSTEM_STATE_PREINIT;

    ConnectionImpl::Instance()->AddSubSystemListener(this);
    ServiceHubImpl::Instance()->AddIdler(this);
}

/// Unregisters and destroys the achievement manager.
// 0x832EAED8
AchievementManagerImpl::~AchievementManagerImpl()
{
    ServiceHubImpl::Instance()->RemoveIdler(this);
    ConnectionImpl::Instance()->RemoveSubSystemListener(this);

    mLastInternalError = 0;
    mServiceHubImpl = NULL;
    mXB360AchievementCount = 0;
}

/// Creates the service hub's achievement manager.
// 0x832EB0B0
Manager *CreateAchievementManager(ServiceHubImpl *shi)
{
    return new AchievementManagerImpl(shi);
}

/// Idler callback: checks the pending Xbox 360 achievement writes.
// 0x832EB128
void AchievementManagerImpl::Idle(unsigned long curMillis)
{
    GetAM()->GetXb360AchievementGrantRequestManager()->Idle();
}

/// Subsystem start: reads the title's offline awards and the local user's Xbox 360 achievements.
// 0x832EB158
void AchievementManagerImpl::OnSubSystemInit()
{
    TitleParametersImpl *titleParams = ServiceHubImpl::Instance()->GetTitleParameters();
    AchievementManagerParameters *achievementParams = titleParams->GetAchievementManagerParams();

    const OfflineAwardIdTuple *tuples = achievementParams->GetOfflineAwardIdTuples();
    unsigned int numTuples = achievementParams->GetOfflineAwaredIdTupleCount();

    strcpy(mSourceInfo.sourceType, ACHIEVEMENT_SOURCE_GAME);

    if (ReadInOfflineAchievements(tuples, numTuples) != 0)
        return;

    SyncTo360Achievements(ConnectionImpl::Instance()->GetActiveUserIndex());

    mSubSystemState = SUBSYSTEM_STATE_INIT;
}
















/// Adds the title's offline awards to the definitions and counts the Xbox 360 ones; returns 0, or
/// kAchievementErrorBadOfflineTuple for a tuple without achievement or group id (the subsystem fails).
// 0x832EB270
int AchievementManagerImpl::ReadInOfflineAchievements(const OfflineAwardIdTuple tuples[], unsigned int numTuples)
{
    mXB360AchievementCount = 0;
    mNumOfflineAchievements = numTuples;
    for (unsigned int i = 0; i < numTuples; ++i)
    {
        LocalUserAchievementData achievement;
        if (tuples[i].GetAchievementId()[0] == 0)
        {
            FESL_ASSERT(false && "A passed in offline tuple is missing an achievement.");
            mSubSystemConnectError = TranslateErrorCode(kAchievementErrorBadOfflineTuple);
            mSubSystemState = SUBSYSTEM_STATE_ERROR;
            return kAchievementErrorBadOfflineTuple;
        }
        achievement.SetAchievementId(tuples[i].GetAchievementId());
        achievement.SetOfflineAchievementStatus(true);

        if (tuples[i].GetGroupId()[0] == 0)
        {
            FESL_ASSERT(false && "A passed in offline tuple is missing a group id.");
            mSubSystemConnectError = TranslateErrorCode(kAchievementErrorBadOfflineTuple);
            mSubSystemState = SUBSYSTEM_STATE_ERROR;
            return kAchievementErrorBadOfflineTuple;
        }

        achievement.SetGroupId(tuples[i].GetGroupId());

        achievement.SetXbox360Id(tuples[i].GetXbox360Id());
        if (tuples[i].GetXbox360Id() > 0)
        {
            ++mXB360AchievementCount;
        }

        AddAchievementDefinition(&achievement);
    }

    return 0;
}

/// Subsystem callback: the active user changed; reads the new user's Xbox 360 achievements.
// 0x832EB518
void AchievementManagerImpl::OnSubSystemSwitchActiveUserIndex(int index)
{
    SyncTo360Achievements(index);
}

/// Subsystem callback: the Xbox 360 sign-in changed; reads the active user's Xbox 360 achievements.
// 0x832EB550
void AchievementManagerImpl::OnSubSystemXb360SigninChanged()
{
    SyncTo360Achievements(ConnectionImpl::Instance()->GetActiveUserIndex());
}

















/**
  \brief Takes the local user's grants of the Xbox 360 achievements from the user's Xbox 360 profile
         (XUserCreateAchievementEnumerator, up to 50 achievements); the Xbox 360 achievements' local data is
         cleared first. Without an enumerator the subsystem goes back to SUBSYSTEM_STATE_PREINIT.
  \param currentUserIndex  The user's controller index.
*/
// 0x832EB5B0
void AchievementManagerImpl::SyncTo360Achievements(int currentUserIndex)
{
    AllocNamePusher tempMemPusher("AchievementManagerImpl::SyncTo360Achievements");

    HANDLE hEnum;
    DWORD cbBuffer;
    DWORD dwStatus = XUserCreateAchievementEnumerator(0, currentUserIndex, INVALID_XUID, XACHIEVEMENT_DETAILS_ALL, 0, 50, &cbBuffer, &hEnum);

    if (dwStatus != ERROR_SUCCESS)
    {
        mSubSystemState = SUBSYSTEM_STATE_PREINIT;
    }

    ClearLocalAchievementDataInternal(true);

    if (dwStatus != ERROR_SUCCESS)
        return;

    DWORD dwItems;








    XACHIEVEMENT_DETAILS *achievementBuffer = (XACHIEVEMENT_DETAILS *)AllocatorImpl::InternalInstance()->Alloc(cbBuffer, ALLOCATION_TYPE_TEMPORARY_USE);
    DWORD result = XEnumerate(hEnum, achievementBuffer, cbBuffer, &dwItems, NULL);

    FESL_VERIFY(result == ERROR_SUCCESS);

    for (DWORD i = 0; i < dwItems; ++i)
    {
        LocalUserAchievementData def;
        if (Find360AchievementBy360Id(achievementBuffer[i].dwId, &def))
        {
            def.SetLocalUserGrantCount(AchievementEarned(achievementBuffer[i].dwFlags) ? 1 : 0);
            UpdateAchievementDefinition(&def);
        }
        else
        {
            FESL_VERIFY(false && "Unable to find 360 award in local tree.");
        }
    }

    AllocatorImpl::InternalInstance()->Free(achievementBuffer, ALLOCATION_TYPE_TEMPORARY_USE);

    CloseHandle(hEnum);
}

/// Copies the definition of the achievement with an Xbox 360 id into def; false when there is none.
// 0x832EB838
bool AchievementManagerImpl::Find360AchievementBy360Id(int xb360id, LocalUserAchievementData *def) const
{
    const GroupDefinitionEntry *iter = mGroupDefinitions.begin();
    while (iter != mGroupDefinitions.end())
    {
        const AchievementDefinitionEntry *innerIter = iter->second.GetAchievementsStartIterator();
        while (innerIter != iter->second.GetAchievementsEndIterator())
        {
            if (innerIter->second.GetXbox360Id() == xb360id)
            {
                *def = innerIter->second;
                return true;
            }
            ++innerIter;
        }
        ++iter;
    }
    return false;
}





/// Clears the user data of the Xbox 360 achievements (clearXbox360Data) or of the others; not while online.
// 0x832EB920
void AchievementManagerImpl::ClearLocalAchievementDataInternal(bool clearXbox360Data)
{
    if (mSubSystemState == SUBSYSTEM_STATE_CONNECTED)
    {
        FESL_ASSERT(false && "Cannot clear achievement data while online!");
        return;
    }
    GroupDefinitionEntry *groupIter = mGroupDefinitions.begin();
    GroupDefinitionEntry *groupIterEnd = mGroupDefinitions.end();
    for (; groupIter != groupIterEnd; ++groupIter)
        groupIter->second.ClearUserData(clearXbox360Data);
}


/// Loads offline achievement data that ExportLocalAchievementData wrote; not while online (-105).
// 0x832EBA10
int AchievementManagerImpl::ImportLocalAchievementData(void *localData, unsigned int localDataSize)
{
    if (mSubSystemState == SUBSYSTEM_STATE_CONNECTED)
    {
        FESL_ASSERT(false && "Cannot load achievement data while online!");
        return -105;
    }

    ClearLocalAchievementData();

    if (localData == NULL)
    {
        return 0;
    }

    char *buffer = (char *)localData;
    __int64 passedInCheckSum;
    int version;
    sscanf(buffer, "%d;%I64d", &version, &passedInCheckSum);

    if (version != ACHIEVEMENT_DATA_VERSION || version < 1)
        return kAchievementErrorDataVersion;

    buffer += ACHIEVEMENT_HEADER_SIZE;

    __int64 currCheckSum = Utilities::GenerateCheckSum(buffer, strlen(buffer));

    if (currCheckSum != passedInCheckSum && version == ACHIEVEMENT_DATA_VERSION)
        return kAchievementErrorChecksum;

    ((char *)localData)[localDataSize - 1] = 0;
    char *currStr = NULL;

    currStr = strstr(buffer, "@");
    while (currStr != NULL)
    {
        *currStr = 0;
        LocalUserAchievementData def;

        def.FromString(version, buffer);

        UpdateAchievementDefinition(&def);
        buffer = currStr + 1;
        currStr = strstr(buffer, "@");
    }

    return 0;
}

/// Returns a group definition, or NULL.
// 0x832EBC28
const GroupDefinition *AchievementManagerImpl::GetGroupDefinition(const char *groupId) const
{
    plasma_eastl::basic_string<char,plasma_eastl::allocator> key(groupId);
    const GroupDefinitionEntry *result = mGroupDefinitions.find(key);
    if (result == mGroupDefinitions.end())
    {
        return NULL;
    }
    return &result->second;
}

/// Returns the definition of an achievement in any group, or NULL.
// 0x832EBD08
const LocalUserAchievementData *AchievementManagerImpl::GetAchievementDefinition(const char *achievementId) const
{
    const GroupDefinitionEntry *iter = mGroupDefinitions.begin();
    const GroupDefinitionEntry *iterEnd = mGroupDefinitions.end();

    for (; iter != iterEnd; ++iter)
    {
        const GroupDefinition *groupDef = &iter->second;
        const LocalUserAchievementData *def = groupDef->GetAchievementDef(achievementId);
        if (def != NULL)
        {
            return def;
        }
    }

    return NULL;
}

/// Returns the definition of an achievement of a group, or NULL.
// 0x832EBDC8
const LocalUserAchievementData *AchievementManagerImpl::GetAchievementDefinition(const char *achievementId, const char *groupId) const
{
    const GroupDefinition *def = GetGroupDefinition(groupId);
    if (def == NULL)
    {
        return NULL;
    }
    return def->GetAchievementDef(achievementId);
}

/// Adds an achievement definition to its group, creating the group when needed; an achievement with a
/// sequence position makes the group a level sequence.
// 0x832EBE38
void AchievementManagerImpl::AddAchievementDefinition(const LocalUserAchievementData *achievement)
{
    plasma_eastl::basic_string<char,plasma_eastl::allocator> key(achievement->GetGroupId());
    GroupDefinitionEntry *result = mGroupDefinitions.find(key);
    GroupDefinition *group;
    if (result == mGroupDefinitions.end())
    {
        group = &mGroupDefinitions[key];
        group->SetGroupId(achievement->GetGroupId());
    }
    else
    {
        group = &result->second;
    }

    if (achievement->GetSequencePosition() >= 0)
    {
        group->SetGroupType(ACHIEVEMENT_MANAGER_GROUP_TYPE_SEQUENCE);
    }
    else
    {
        group->SetGroupType(ACHIEVEMENT_MANAGER_GROUP_TYPE_AWARD);
    }

    group->AddAchievementDefinition(achievement);
}



























/// Updates an achievement definition in its group (reported when the group does not exist).
// 0x832EBF60
void AchievementManagerImpl::UpdateAchievementDefinition(const LocalUserAchievementData *achievement)
{
    if (strcmp(achievement->GetAchievementId(), "Online_grant_01") == 0)
    {
        int x = 0; // a place for a debugger breakpoint on one achievement
    }
    plasma_eastl::basic_string<char,plasma_eastl::allocator> key(achievement->GetGroupId());
    GroupDefinitionEntry *result = mGroupDefinitions.find(key);

    if (result != mGroupDefinitions.end())
    {
        result->second.UpdateAchievementDefinition(achievement);
    }
    else
        // The achievement's group must exist.
        FESL_VERIFY(false && "Cannot update achievement: group not found!");
}
/// Writes the local user's offline achievement data (see ImportLocalAchievementData) into buffer.
// 0x832EC0A0
void AchievementManagerImpl::ExportLocalAchievementData(void *buffer, unsigned int bufSize)
{
    FESL_VERIFY(bufSize > ACHIEVEMENT_HEADER_SIZE);
    FESL_VERIFY(buffer != NULL);

    if (buffer == NULL || bufSize <= ACHIEVEMENT_HEADER_SIZE)
    {
        return;
    }

    char *bufferAsChar = (char *)buffer;
    bufferAsChar += ACHIEVEMENT_HEADER_SIZE;
    *bufferAsChar = 0;
    bufSize -= ACHIEVEMENT_HEADER_SIZE;

    GroupDefinitionEntry *groupIter = mGroupDefinitions.begin();
    GroupDefinitionEntry *groupIterEnd = mGroupDefinitions.end();
    for (; groupIter != groupIterEnd; ++groupIter)
    {



        FESL_VERIFY(bufSize > 0);

        const GroupDefinition *groupDef = &groupIter->second;

        const AchievementDefinitionEntry *achIter = groupDef->GetAchievementsStartIterator();
        const AchievementDefinitionEntry *achIterEnd = groupDef->GetAchievementsEndIterator();

        for (; achIter != achIterEnd; ++achIter)
        {
            char buf[ACHIEVEMENT_ENTRY_MAX_SIZE];

            const LocalUserAchievementData *achData = &achIter->second;

            // Only offline awards without an Xbox 360 achievement are kept here (Xbox 360 achievements
            // live in the user's profile).
            if (achData->IsOfflineAchievement() && achData->GetXbox360Id() == kNoXbox360Id)
            {
                achData->ToString(buf);
                strcat(bufferAsChar, buf);
                unsigned int len = strlen(buf);
                bufSize -= len;
            }
        }
    }

    __int64 checksum = Utilities::GenerateCheckSum(bufferAsChar, strlen(bufferAsChar));
    sprintf((char *)buffer, "%d;%I64d", ACHIEVEMENT_DATA_VERSION, checksum);
}

/// Returns the largest size the local achievement data can have (all offline awards), or 0 without any.
// 0x832EC350
unsigned int AchievementManagerImpl::GetMaxLocalAchievementDataSize() const
{
    unsigned int size = 0;
    size += mNumOfflineAchievements * ACHIEVEMENT_ENTRY_MAX_SIZE;
    if (size > 0)
        return size + ACHIEVEMENT_HEADER_SIZE;
    else
        return 0;
}

/// Returns the size ExportLocalAchievementData needs (room for every offline award without an Xbox 360
/// achievement), or 0 without any.
// 0x832EC3C8
unsigned int AchievementManagerImpl::GetLocalAchievementDataSize() const
{
    const GroupDefinitionEntry *iter = mGroupDefinitions.begin();
    unsigned int size = 0;
    int offlineAchievements = 0;

    const GroupDefinitionEntry *groupIter = mGroupDefinitions.begin();
    const GroupDefinitionEntry *groupIterEnd = mGroupDefinitions.end();
    for (; groupIter != groupIterEnd; ++groupIter)
    {
        const GroupDefinition *groupDef = &groupIter->second;
        const AchievementDefinitionEntry *achIter = groupDef->GetAchievementsStartIterator();
        const AchievementDefinitionEntry *achIterEnd = groupDef->GetAchievementsEndIterator();
        for (; achIter != achIterEnd; ++achIter)
        {
            const LocalUserAchievementData *achData = &achIter->second;
            if (achData->IsOfflineAchievement() && achData->GetXbox360Id() == kNoXbox360Id)
            {
                ++offlineAchievements;
            }
        }
    }

    size = offlineAchievements * ACHIEVEMENT_ENTRY_MAX_SIZE;
    if (size > 0)
        return size + ACHIEVEMENT_HEADER_SIZE;
    else
        return 0;
}




























/// Adds a group definition (reported when the group already exists).
// 0x832EC520
void AchievementManagerImpl::AddGroupDefinition(const GroupDefinition *group)
{
    plasma_eastl::basic_string<char,plasma_eastl::allocator> sId(group->GetGroupId());
    bool addedToGroup = mGroupDefinitions.insert(GroupDefinitionEntry(sId, *group)).second;
    FESL_VERIFY(addedToGroup == true);
}

/// Replaces (or adds) a group definition.
// 0x832EC630
void AchievementManagerImpl::UpdateGroupDefinition(const GroupDefinition *group)
{
    plasma_eastl::basic_string<char,plasma_eastl::allocator> sId(group->GetGroupId());
    mGroupDefinitions[sId] = *group;
}

/// Translates a service or Fesl error code into an achievement manager error code and keeps the original
/// code as the last internal error. The raw codes have no names in the binary.
// 0x832EC6D8
int AchievementManagerImpl::TranslateErrorCode(int code)
{
    int result = code;
    switch (code)
    {
        case ERR_OK:
            result = ERR_OK;
            break;
        case -102:
            result = -102;
            break;
        case 99:
            result = -701;
            break;
        case 20:
        case -100:
        case -103:
        case -104:
        case -105:
        case -109:
            result = -702;
            break;
        case 19052:
            result = -722;
            break;
        case 19042:
            result = -709;
            break;
        case 19001:
            result = -721;
            break;
        case 19023:
            result = kAchievementErrorNotGranted;
            break;
        case kServiceErrorSetAchievement:
        case kServiceErrorUnsetAchievement:
            result = kAchievementErrorNotGranted;
            break;
        default:
            result = code;
            break;
    }

    mLastInternalError = code;
    return result;
}

/// Subsystem connect: registers for status changes, reads the Xbox 360 achievements, then syncs the local
/// user's offline grants to the service (SyncToBackEndCallback) before building the definition tree.
// 0x832ECB00
void AchievementManagerImpl::OnSubSystemConnect()
{
    AllocNamePusher tempMemPusher("AchievementManagerImpl::Connect");

    // Status changes of the local user's achievements arrive unsolicited.
    mServiceHubImpl->GetAchievementService()->GetTransactor()->SetAsyncCallback(ACHIEVEMENT_TXN_ACHIEVEMENTS_STATUS_CHANGE, this, &AchievementManagerImpl::AsyncCallback, NULL);

    SyncTo360Achievements(ConnectionImpl::Instance()->GetActiveUserIndex());

    char **achievementsNames;
    unsigned int numAchievements = 0;
    AllocateGrantedAchievementsArray(achievementsNames, numAchievements);
    if (numAchievements > 0)
    {
        Transaction ft;
        Owner owner;
        owner.SetId(ServiceHubImpl::Instance()->GetPlasmaUserManager()->GetLocalUser()->GetUserId());
        owner.SetType(kOwnerTypeUser);
        ServiceHubImpl::Instance()->GetAchievementService()->SyncAchievements(&ft, &owner, (const char **)achievementsNames, numAchievements);
        ServiceHubImpl::Instance()->GetAchievementService()->GetTransactor()->Nonblock(&ft, this, &AchievementManagerImpl::SyncToBackEndCallback, NULL, kAchievementTxnTimeoutMillis);
        AllocatorImpl::InternalInstance()->Free(achievementsNames, ALLOCATION_TYPE_TEMPORARY_USE);
    }
    else
    {
        BuildTree();
    }
}

/// Allocates (temporary memory) the ids of the local user's award groups and level sequences.
/// \param groupNames  Receives the array (the ids belong to the views).
/// \param numGroups   Receives the number of groups (the array has that many entries).
// 0x832ECDC8
void AchievementManagerImpl::AllocateKnownGroupsArray(char **&groupNames, unsigned int &numGroups)
{
    AllocNamePusher tempMemPusher("AchievementManagerImpl::AllocateKnownGroupsArray");

    SyncMyGroupView();
    SyncMySequenceView();

    numGroups = mGroupDefinitions.size();
    char **array = (char **)AllocatorImpl::InternalInstance()->Alloc(numGroups * sizeof(char *), ALLOCATION_TYPE_TEMPORARY_USE);

    int i;
    for (i = 0; i < mCurrentAwardGroupView.GetCount(); ++i)
        array[i] = (char *)mCurrentAwardGroupView.GetByIndex(i)->GetId();

    for (int j = 0; j < mCurrentSequenceView.GetCount(); ++j)
        array[i + j] = (char *)mCurrentSequenceView.GetByIndex(j)->GetId();

    groupNames = array;
}

/// Allocates (temporary memory) the ids of the offline awards the local user has been granted.
/// \param achievementsNames  Receives the array (the ids belong to the award view); untouched without awards.
/// \param numAchievements    Receives the number of awards.
// 0x832ECFC0
void AchievementManagerImpl::AllocateGrantedAchievementsArray(char **&achievementsNames, unsigned int &numAchievements)
{
    AllocNamePusher tempMemPusher("AchievementManagerImpl::AllocateGrantedAchievementsArray");
    plasma_eastl::vector<plasma_eastl::basic_string<char,plasma_eastl::allocator>,plasma_eastl::allocator> names;

    GroupDefinitionEntry *iter = mGroupDefinitions.begin();
    while (iter != mGroupDefinitions.end())
    {
        const AchievementDefinitionEntry *innerIter = iter->second.GetAchievementsStartIterator();
        while (innerIter != iter->second.GetAchievementsEndIterator())
        {
            if (innerIter->second.GetLocalUserGrantCount() > 0 && innerIter->second.IsOfflineAchievement())
            {
                names.push_back(plasma_eastl::basic_string<char,plasma_eastl::allocator>(innerIter->second.GetAchievementId()));
            }
            ++innerIter;
        }
        ++iter;
    }

    numAchievements = names.size();
    if (numAchievements > 0)
    {
        char **array = (char **)AllocatorImpl::InternalInstance()->Alloc(names.size() * sizeof(char *), ALLOCATION_TYPE_TEMPORARY_USE);
        const plasma_eastl::basic_string<char,plasma_eastl::allocator> *array_iter = names.begin();
        int i = 0;

        // The array points at the award view's ids: the vector's strings go away on return.
        SyncMyAwardView();
        while (array_iter != names.end())
        {
            array[i] = (char *)mCurrentAwardView.GetById(array_iter->c_str())->GetAwardId();
            ++array_iter;
            ++i;
        }
        achievementsNames = array;
    }
}

/// Handles the service's answer to the sync of OnSubSystemConnect: builds the definition tree, or fails the
/// subsystem.
// 0x832ED238
void AchievementManagerImpl::SyncToBackEndCallback(Transaction *res, void *userData)
{
    if (!res->IsInError())
    {
        BuildTree();
    }
    else
    {
        mSubSystemState = SUBSYSTEM_STATE_ERROR;
        mSubSystemConnectError = TranslateAMErrorCode(res->GetErrorCode());
    }
}

/// Starts building the definition tree from the service: group definitions
/// (GetAchievementGroupDefinitionsCallback), then their achievement definitions, then the local user's
/// achievements.
// 0x832ED2A0
void AchievementManagerImpl::BuildTree()
{
    char buf[128];
    Transaction ft(buf, sizeof(buf));
    ServiceHubImpl::Instance()->GetAchievementService()->GetAchievementGroupDefinitions(&ft, NULL, 0, 0);
    ServiceHubImpl::Instance()->GetAchievementService()->GetTransactor()->Nonblock(&ft, this, &AchievementManagerImpl::GetAchievementGroupDefinitionsCallback, NULL, kAchievementTxnTimeoutMillis);
}

/// Handles the group definitions of BuildTree: adds each group with its attributes and display name, then
/// asks for the groups' achievement definitions (GetAchievementDefinitionsByGroupCallback).
// 0x832ED3D0
void AchievementManagerImpl::GetAchievementGroupDefinitionsCallback(Transaction *res, void *userData)
{
    AllocNamePusher tempMemPusher("AchievementManagerImpl::GetAchievementGroupDefinitionsCallback");

    if (!res->IsInError())
    {
        AchievementGetAchievementGroupDefinitionsResult flr(res);
        GetAchievementGroupDefinitionsItem item;

        while (flr.GetNextItem(&item))
        {
            GroupDefinition *def = &mGroupDefinitions[item.GetAchievementGroupName()];
            def->SetGroupId(item.GetAchievementGroupName());

            void *iter = item.GetAchievementGroupAttributeMap()->GetFirstKeyPos();
            char key[32];
            char value[32];
            while (item.GetAchievementGroupAttributeMap()->GetNextKey(iter, key, sizeof(key)))
            {
                // As shipped: the attribute's value is never read (no GetString), so value is what the
                // buffer held.
                def->SetAttributeValue(key, value);
            }

            def->GetAttributeValue(ACHIEVEMENT_DISPLAY_NAME_KEY, value, sizeof(value));
            plasma_eastl::basic_string<char,plasma_eastl::allocator> str(value); mDisplayNames.push_front(str);
            def->SetDisplayName(&mDisplayNames.front());
        }

        unsigned int numGroups = 0;
        char **groupsNames = NULL;
        AllocateKnownGroupsArray(groupsNames, numGroups);

        Transaction ft;
        ServiceHubImpl::Instance()->GetAchievementService()->GetAchievementDefinitionsByGroup(&ft, (const char **)groupsNames, numGroups, 0);
        ServiceHubImpl::Instance()->GetAchievementService()->GetTransactor()->Nonblock(&ft, this, &AchievementManagerImpl::GetAchievementDefinitionsByGroupCallback, NULL, kAchievementTxnTimeoutMillis);

        AllocatorImpl::InternalInstance()->Free(groupsNames, ALLOCATION_TYPE_TEMPORARY_USE);
    }
    else
    {
        mSubSystemState = SUBSYSTEM_STATE_ERROR;
        mSubSystemConnectError = TranslateAMErrorCode(res->GetErrorCode());
    }
}





































































/// Handles the achievement definitions of the groups: adds or updates each definition with its attributes,
/// display name and sequence position, then asks for the local user's achievements
/// (GetOwnerAchievementsByGroupInitialCallback).
// 0x832ED710
void AchievementManagerImpl::GetAchievementDefinitionsByGroupCallback(Transaction *res, void *userData)
{
    AllocNamePusher tempMemPusher("AchievementManagerImpl::GetAchievementDefinitionsByGroupCallback");

    if (!res->IsInError())
    {
        AchievementGetAchievementDefinitionsByGroupResult flr(res);
        GetAchievementDefinitionsByGroupItem item;

        while (flr.GetNextItem(&item))
        {
            bool addAchievement = false;
            LocalUserAchievementData def;

            const LocalUserAchievementData *search = GetAchievementDefinition(item.GetAchievementName(), item.GetAchievementGroupName());
            if (search == NULL)
            {
                addAchievement = true;
                def.SetGroupId(item.GetAchievementGroupName());
                def.SetAchievementId(item.GetAchievementName());
            }
            else
            {
                // An offline award the title declared: keep its local data.
                def = *search;
                int com = stricmp(item.GetAchievementGroupName(), def.GetGroupId());
                FESL_VERIFY(com == 0);
            }

            void *iter = item.GetAchievementDefinitionAttributeMap()->GetFirstKeyPos();
            char key[32];
            char value[32];
            while (item.GetAchievementDefinitionAttributeMap()->GetNextKey(iter, key, sizeof(key)))
            {
                item.GetAchievementDefinitionAttributeMap()->GetString(key, value, sizeof(value));
                def.SetAttributeValue(key, value);
            }

            def.GetAttributeValue(ACHIEVEMENT_DISPLAY_NAME_KEY, value, sizeof(value));
            plasma_eastl::basic_string<char,plasma_eastl::allocator> str(value); mDisplayNames.push_front(str);
            def.SetDisplayName(&mDisplayNames.front());
            def.SetSequencePosition(item.GetOrdinalPosition());

            if (addAchievement)
                AddAchievementDefinition(&def);
            else
                UpdateAchievementDefinition(&def);
        }

        unsigned int numGroups = 0;
        char **groupsNames = NULL;
        AllocateKnownGroupsArray(groupsNames, numGroups);

        Transaction ft;
        Owner owner;
        owner.SetId(ServiceHubImpl::Instance()->GetPlasmaUserManager()->GetLocalUser()->GetUserId());
        owner.SetType(kOwnerTypeUser);
        ServiceHubImpl::Instance()->GetAchievementService()->GetOwnerAchievementsByGroup(&ft, &owner, 1, (const char **)groupsNames, numGroups, 0);
        ServiceHubImpl::Instance()->GetAchievementService()->GetTransactor()->Nonblock(&ft, this, &AchievementManagerImpl::GetOwnerAchievementsByGroupInitialCallback, NULL, kAchievementTxnTimeoutMillis);

        AllocatorImpl::InternalInstance()->Free(groupsNames, ALLOCATION_TYPE_TEMPORARY_USE);
    }
    else
    {
        mSubSystemState = SUBSYSTEM_STATE_ERROR;
        mSubSystemConnectError = TranslateAMErrorCode(res->GetErrorCode());
    }
}






















/// Handles the local user's achievements: takes each one's grant count and last grant date into the
/// definitions; the subsystem is then connected.
// 0x832EDBD8
void AchievementManagerImpl::GetOwnerAchievementsByGroupInitialCallback(Transaction *res, void *userData)
{
    if (!res->IsInError())
    {
        AchievementGetOwnerAchievementsByGroupResult flr(res);
        GetOwnerAchievementsByGroupItem item;

        while (flr.GetNextItem(&item))
        {
            LocalUserAchievementData def;
            const LocalUserAchievementData *search = GetAchievementDefinition(item.GetAchievementName());
            if (search != NULL)
            {
                def = *search;
            }
            else
            {
                FESL_VERIFY(false && "achievement definition not found");
                continue;
            }

            def.SetLocalUserGrantCount(item.GetNumTimesAwarded());
            // The definitions point at the dates, which live in mDates.
            mDates.push_front(*item.GetMostRecentTimeAwarded());
            def.SetMostRecentDate(&mDates.front());

            UpdateAchievementDefinition(&def);
        }
        mSubSystemState = SUBSYSTEM_STATE_CONNECTED;
    }
    else
    {
        mSubSystemState = SUBSYSTEM_STATE_ERROR;
        mSubSystemConnectError = TranslateAMErrorCode(res->GetErrorCode());
    }
}

/// Subsystem disconnect: drops the lookups, cancels the pending transactions and the online-only
/// achievements; the subsystem goes back to SUBSYSTEM_STATE_INIT.
// 0x832EDD90
void AchievementManagerImpl::OnSubSystemDisconnect()
{
    mLookupAwardList.Clear();
    mLookupSeuqenceList.Clear();

    TransactorImpl *tr = static_cast<TransactorImpl *>(ServiceHubImpl::Instance()->GetAchievementService()->GetTransactor());
    if (tr != NULL)
    {
        tr->CancelByTransactorObject(this);
    }

    DropOnlineOnlyAchievements();
    mSubSystemState = SUBSYSTEM_STATE_INIT;
}

/// Removes the achievements that are not offline ones, and the groups left empty.
// 0x832EDE58
void AchievementManagerImpl::DropOnlineOnlyAchievements()
{
    GroupDefinitionEntry *groupIter = mGroupDefinitions.begin();
    GroupDefinitionEntry *groupIterEnd = mGroupDefinitions.end();
    for (; groupIter != groupIterEnd; ++groupIter)
    {
        groupIter->second.DropOnlineOnlyAchievements();
    }

    groupIter = mGroupDefinitions.begin();
    while (groupIter != mGroupDefinitions.end())
    {
        if (groupIter->second.GetAchievementCount() == 0)
            groupIter = mGroupDefinitions.erase(groupIter);
        else
            ++groupIter;
    }
}

/// Rebuilds the view of the local user's award groups.
// 0x832EDF40
void AchievementManagerImpl::SyncMyGroupView()
{
    mCurrentAwardGroupView.Clear();

    GroupDefinitionEntry *iter = mGroupDefinitions.begin();
    while (iter != mGroupDefinitions.end())
    {
        if (!iter->second.IsSequence())
        {
            AchievementAwardGroupImpl group;
            group.SetGroupId(iter->second.GetGroupId());
            mCurrentAwardGroupView.Insert(group);
        }
        ++iter;
    }
}

/// Returns the local user's award groups (the view is rebuilt).
// 0x832EE020
AchievementAwardGroupList *AchievementManagerImpl::GetMyGroups()
{
    SyncMyGroupView();
    return &mCurrentAwardGroupView;
}

/// Returns one of the local user's award groups, or NULL.
// 0x832EE058
AchievementAwardGroup *AchievementManagerImpl::GetMyGroupById(const char *groupId)
{
    if (groupId == NULL || *groupId == 0)
        return NULL;

    if (mCurrentAwardGroupView.GetCount() <= 0)
        SyncMyGroupView();
    return mCurrentAwardGroupView.GetById(groupId);
}

/// Rebuilds the view of the local user's awards (the awards of the award groups).
// 0x832EE0F8
void AchievementManagerImpl::SyncMyAwardView()
{
    mCurrentAwardView.Clear();

    GroupDefinitionEntry *iter = mGroupDefinitions.begin();
    while (iter != mGroupDefinitions.end())
    {
        if (!iter->second.IsSequence())
        {
            const AchievementDefinitionEntry *innerIter = iter->second.GetAchievementsStartIterator();
            while (innerIter != iter->second.GetAchievementsEndIterator())
            {
                AchievementAwardImpl award;
                award.SetGroupId(innerIter->second.GetGroupId());
                award.SetAwardId(innerIter->second.GetAchievementId());
                award.SetGrantCount(innerIter->second.GetLocalUserGrantCount());
                if (IsConnectedtoEA())
                {
                    Owner owner;
                    owner.SetId(ServiceHubImpl::Instance()->GetPlasmaUserManager()->GetLocalUser()->GetUserId());
                    owner.SetType(kOwnerTypeUser);
                    award.SetOwner(&owner);
                }
                award.SetLastGrantTime(innerIter->second.GetMostRecentDate());
                mCurrentAwardView.Insert(award);
                ++innerIter;
            }
        }
        ++iter;
    }
}
















/// Returns one of the local user's awards (owned by the local user when connected), or NULL.
// 0x832EE2F0
AchievementAward *AchievementManagerImpl::GetMyAwardById(const char *awardId)
{
    if (awardId == NULL || *awardId == 0)
        return NULL;

    if (mCurrentAwardView.GetCount() <= 0)
    {
        SyncMyAwardView();
        return mCurrentAwardView.GetById(awardId);
    }
    else
    {
        AchievementAwardImpl *award = static_cast<AchievementAwardImpl *>(mCurrentAwardView.GetById(awardId));
        if (award == NULL)
        {
            // The view is older than the award: rebuild it.
            SyncMyAwardView();
            award = static_cast<AchievementAwardImpl *>(mCurrentAwardView.GetById(awardId));
        }

        FESL_VERIFY(award != NULL);
        if (IsConnectedtoEA())
        {
            Owner owner;
            owner.SetId(ServiceHubImpl::Instance()->GetPlasmaUserManager()->GetLocalUser()->GetUserId());
            owner.SetType(kOwnerTypeUser);
            award->SetOwner(&owner);
        }
        return award;
    }
}

/// Rebuilds the view of the local user's level sequences (needs the connection).
// 0x832EE510
void AchievementManagerImpl::SyncMySequenceView()
{
    FESL_VERIFY(IsConnectedtoEA());
    if (!IsConnectedtoEA())
        return;

    mCurrentSequenceView.Clear();

    GroupDefinitionEntry *iter = mGroupDefinitions.begin();
    while (iter != mGroupDefinitions.end())
    {
        if (iter->second.IsSequence())
        {
            AchievementLevelSequenceImpl sequence;
            sequence.SetGroupId(iter->second.GetGroupId());
            Owner owner;
            owner.SetId(ServiceHubImpl::Instance()->GetPlasmaUserManager()->GetLocalUser()->GetUserId());
            owner.SetType(kOwnerTypeUser);
            sequence.SetOwner(&owner);
            sequence.SetCurrentLevel(sequence.GetCurrentLevel());
            mCurrentSequenceView.Insert(sequence);
        }
        ++iter;
    }
}

/// Returns the local user's level sequences, or NULL without the connection.
// 0x832EE6F0
AchievementLevelSequenceList *AchievementManagerImpl::GetMySequences()
{
    if (!IsConnectedtoEA())
        return NULL;

    if (mCurrentSequenceView.GetCount() <= 0)
        SyncMySequenceView();
    return &mCurrentSequenceView;
}

/// Returns one of the local user's level sequences, or NULL (also without the connection).
// 0x832EE768
AchievementLevelSequence *AchievementManagerImpl::GetMySequenceById(const char *sequenceId)
{
    if (sequenceId == NULL || *sequenceId == 0)
        return NULL;

    if (!IsConnectedtoEA())
        return NULL;

    if (mCurrentSequenceView.GetCount() <= 0)
        SyncMySequenceView();
    return mCurrentSequenceView.GetById(sequenceId);
}

/// Looks up owners' awards of award groups (GetOwnerAchievementsByGroup, LookUpAwardsByGroupCallback); the
/// result is reported with OnLookUpAwardsComplete and the awards are in the lookup award list.
// 0x832EE820
void AchievementManagerImpl::LookUpAwardsByGroupId(Owner owners[], unsigned int numOwners, const char *groupIds[], unsigned int numGroupIds)
{
    AllocNamePusher tempMemPusher("AchievementManagerImpl::LookUpAwardsByGroupId");

    mLookupAwardList.Clear();
    if (!IsConnectedtoEA())
    {
        GetDispatcher()->Dispatch(&AchievementManagerListener::OnLookUpAwardsComplete, TranslateAMErrorCode(kAchievementErrorNotConnected));
        return;
    }

    Transaction ft;
    ServiceHubImpl::Instance()->GetAchievementService()->GetOwnerAchievementsByGroup(&ft, owners, numOwners, groupIds, numGroupIds, 0);
    ServiceHubImpl::Instance()->GetAchievementService()->GetTransactor()->Nonblock(&ft, this, &AchievementManagerImpl::LookUpAwardsByGroupCallback, NULL, kAchievementTxnTimeoutMillis);
}

/// Handles the answer to LookUpAwardsByGroupId: fills the lookup award list and reports
/// OnLookUpAwardsComplete.
// 0x832EE9C8
void AchievementManagerImpl::LookUpAwardsByGroupCallback(Transaction *res, void *userData)
{
    if (!res->IsInError())
    {
        AchievementGetOwnerAchievementsByGroupResult flr(res);
        GetOwnerAchievementsByGroupItem item;

        while (flr.GetNextItem(&item))
        {
            AchievementAwardImpl award;
            award.SetGroupId(item.GetAchievementGroupName());
            award.SetAwardId(item.GetAchievementName());
            award.SetGrantCount(item.GetNumTimesAwarded());
            award.SetOwner(item.GetOwner());
            award.SetLastGrantTime(item.GetMostRecentTimeAwarded());
            mLookupAwardList.Insert(award);
        }

        if (mLookupAwardList.GetCount() == 0)
            TelemetryHelperLogEvent('ACHI', 'ENVZ', NULL);

        GetDispatcher()->Dispatch(&AchievementManagerListener::OnLookUpAwardsComplete, TranslateAMErrorCode(ERR_OK));
    }
    else
    {
        GetDispatcher()->Dispatch(&AchievementManagerListener::OnLookUpAwardsComplete, TranslateAMErrorCode(res->GetErrorCode()));
    }
}

/// Looks up owners' awards by award id (GetOwnerAchievements, LookUpAwardsCallback); the result is reported
/// with OnLookUpAwardsComplete and the awards are in the lookup award list.
// 0x832EEB90
void AchievementManagerImpl::LookUpAwardsByAwardId(Owner owners[], unsigned int numOwners, const char *awardIds[], unsigned int numAwardIds)
{
    AllocNamePusher tempMemPusher("AchievementManagerImpl::LookUpAwardsByAwardId");

    mLookupAwardList.Clear();
    if (!IsConnectedtoEA())
    {
        GetDispatcher()->Dispatch(&AchievementManagerListener::OnLookUpAwardsComplete, TranslateAMErrorCode(kAchievementErrorNotConnected));
        return;
    }

    Transaction ft;
    ServiceHubImpl::Instance()->GetAchievementService()->GetOwnerAchievements(&ft, owners, numOwners, awardIds, numAwardIds, 0);
    ServiceHubImpl::Instance()->GetAchievementService()->GetTransactor()->Nonblock(&ft, this, &AchievementManagerImpl::LookUpAwardsCallback, NULL, kAchievementTxnTimeoutMillis);
}

/// Handles the answer to LookUpAwardsByAwardId: fills the lookup award list with the awards this title
/// defines and reports OnLookUpAwardsComplete.
// 0x832EED38
void AchievementManagerImpl::LookUpAwardsCallback(Transaction *res, void *userData)
{
    if (!res->IsInError())
    {
        AchievementGetOwnerAchievementsResult flr(res);
        GetOwnerAchievementsItem item;

        while (flr.GetNextItem(&item))
        {
            AchievementAwardImpl award;
            award.SetAwardId(item.GetAchievementName());
            const LocalUserAchievementData *def = GetAchievementDefinition(item.GetAchievementName());
            if (def != NULL)
            {
                award.SetGroupId(def->GetGroupId());
                award.SetGrantCount(item.GetNumTimesAwarded());
                award.SetOwner(item.GetOwner());
                award.SetLastGrantTime(item.GetMostRecentTimeAwarded());
                mLookupAwardList.Insert(award);
            }
        }

        if (mLookupAwardList.GetCount() == 0)
            TelemetryHelperLogEvent('ACHI', 'ENVZ', NULL);

        GetDispatcher()->Dispatch(&AchievementManagerListener::OnLookUpAwardsComplete, TranslateAMErrorCode(ERR_OK));
    }
    else
    {
        GetDispatcher()->Dispatch(&AchievementManagerListener::OnLookUpAwardsComplete, TranslateAMErrorCode(res->GetErrorCode()));
    }
}




























































/**
  \brief Grants awards to an owner (OnAwardsGranted reports the result with the list of the awards and an
         error map): offline awards are granted locally first; when some of them are Xbox 360
         achievements the grant is one Xbox 360 achievement write (the grant request manager reports it),
         otherwise the awards go to the service (SetAchievements, GrantAwardsCallback) when connected.
  \param owner        The owner (the local user).
  \param awardIds     The award ids.
  \param numAwardIds  The number of award ids.
*/
// 0x832EEF28
void AchievementManagerImpl::GrantAwards(const Owner *owner, const char *awardIds[], unsigned int numAwardIds)
{
    AllocNamePusher tempMemPusher("AchievementManagerImpl::GrantAwards");

    // The list goes to the listener; GrantAwardsCallback or the grant request manager frees it.
    AchievementAwardListImpl *callbackList = (AchievementAwardListImpl *)AllocatorImpl::InternalInstance()->Alloc(sizeof(AchievementAwardListImpl), ALLOCATION_TYPE_TEMPORARY_USE);
    new (callbackList) AchievementAwardListImpl();

    for (unsigned int i = 0; i < numAwardIds; ++i)
    {
        AchievementAwardImpl award;
        const LocalUserAchievementData *def = GetAchievementDefinition(awardIds[i]);
        if (def != NULL)
        {
            award.SetAwardId(def->GetAchievementId());
            award.SetGroupId(def->GetGroupId());
            award.SetOwner(owner);
            callbackList->Insert(award);
        }
    }

    AwardErrorMapImpl errorMap;
    int num360Achievements = 0;
    for (int i = 0; i < callbackList->GetCount(); ++i)
    {
        AchievementAwardImpl *a = static_cast<AchievementAwardImpl *>(callbackList->GetByIndex(i));
        const LocalUserAchievementData *def = GetAchievementDefinition(a->GetAwardId());
        LocalUserAchievementData nonConstDef(*def);
        if (nonConstDef.IsOfflineAchievement())
        {
            int result = a->GrantOfflineAchievement(nonConstDef);
            if (result != 0)
                errorMap.AddAchievementErrorPair(a, result);
            if (nonConstDef.IsXbox360Achievement())
                ++num360Achievements;
        }
    }

    if (num360Achievements > 0)
    {
        // One Xbox 360 achievement write for all the Xbox 360 awards.
        int j = 0;
        Xb360AchievementGrantRequest *req = GetAM()->GetXb360AchievementGrantRequestManager()->GetFreeGrantObject();
        req->SetOwner(*const_cast<Owner *>(owner));
        req->SetAchievementAwardList(callbackList);
        req->AllocateUserAchievements(callbackList->GetCount());
        AchievementAward *first360Award = NULL;
        for (int i = 0; i < callbackList->GetCount(); ++i)
        {
            AchievementAward *a = callbackList->GetByIndex(i);
            const LocalUserAchievementData *def = GetAchievementDefinition(a->GetAwardId());
            LocalUserAchievementData nonConstDef(*def);
            if (nonConstDef.IsXbox360Achievement())
            {
                if (first360Award == NULL)
                    first360Award = a;
                req->GetUserAchievements()[j].dwAchievementId = nonConstDef.GetXbox360Id();
                req->GetUserAchievements()[j].dwUserIndex = ConnectionImpl::Instance()->GetActiveUserIndex();
                ++j;
            }
        }

        if (IsConnectedtoEA())
            req->SetContext(BULK_GRANT_OWNER_CONNECTED_TO_EA);
        else
            req->SetContext(BULK_GRANT_OWNER_NOT_CONNECTED_TO_EA);

        req->SetAchievement(first360Award);
        XUserWriteAchievements(j, req->GetUserAchievements(), req->GetOverlapped());
        return;
    }

    if (!IsConnectedtoEA())
    {
        // Offline: the local grants are the result.
        TelemetryHelperLogEvent('ACHI', 'EVNG', NULL);
        GetDispatcher()->Dispatch(&AchievementManagerListener::OnAwardsGranted, static_cast<AchievementAwardList *>(callbackList), TranslateAMErrorCode(ERR_OK), static_cast<AwardErrorMap *>(&errorMap));
        AllocatorImpl::InternalInstance()->Free(callbackList, ALLOCATION_TYPE_TEMPORARY_USE);
        return;
    }
    else
    {
        FESL_VERIFY(owner != NULL && "Null owner passed into GrantAwards while connected to EA backend");
        Transaction ft;
        ServiceHubImpl::Instance()->GetAchievementService()->SetAchievements(&ft, owner, awardIds, numAwardIds, &mSourceInfo);
        ServiceHubImpl::Instance()->GetAchievementService()->GetTransactor()->Nonblock(&ft, this, &AchievementManagerImpl::GrantAwardsCallback, callbackList, kAchievementTxnTimeoutMillis);
    }
}

/// Handles the service's answer to GrantAwards: takes the field validation errors into the error map and
/// the grant counts and times into the awards, reports OnAwardsGranted and frees the award list.
// 0x832EF598
void AchievementManagerImpl::GrantAwardsCallback(Transaction *res, void *userData)
{
    AchievementAwardList *awardList = static_cast<AchievementAwardList *>(userData);
    AwardErrorMapImpl errorMap;

    if (!res->IsInError())
    {
        AchievementValidationErrorResponse eRes(res);
        char name[32];
        name[0] = 0;
        int error = 0;
        while (eRes.GetNextFieldValidationError(name, sizeof(name), error))
        {
            AchievementAwardImpl *a = static_cast<AchievementAwardImpl *>(awardList->GetById(name));
            errorMap.AddAchievementErrorPair(a, error);
            name[0] = 0;
            error = 0;
        }

        AchievementSetAchievementResult flr(res);
        SetAchievementItem item;
        while (flr.GetNextItem(&item))
        {
            AchievementAwardImpl *a = static_cast<AchievementAwardImpl *>(awardList->GetById(item.GetAchievementName()));
            a->SetGrantCount(item.GetNumTimesAwarded());
            a->SetLastGrantTime(item.GetMostRecentTimeAwarded());
        }

        TelemetryHelperLogEvent('ACHI', 'EVNG', NULL);
        GetDispatcher()->Dispatch(&AchievementManagerListener::OnAwardsGranted, awardList, TranslateAMErrorCode(ERR_OK), static_cast<AwardErrorMap *>(&errorMap));
    }
    else
    {
        if (res->GetErrorCode() == kServiceErrorSetAchievement)
            GetDispatcher()->Dispatch(&AchievementManagerListener::OnAwardsGranted, awardList, TranslateAMErrorCode(kAchievementErrorGrantFailed), static_cast<AwardErrorMap *>(&errorMap));
        else
            GetDispatcher()->Dispatch(&AchievementManagerListener::OnAwardsGranted, awardList, TranslateAMErrorCode(res->GetErrorCode()), static_cast<AwardErrorMap *>(&errorMap));
    }

    AllocatorImpl::InternalInstance()->Free(awardList, ALLOCATION_TYPE_TEMPORARY_USE);
}

/// Removes awards from an owner through the service (UnsetAchievements, RemoveAwardsCallback); the result
/// is reported with OnAwardsRemoved. Without the connection the award list is not freed (as shipped).
// 0x832EF820
void AchievementManagerImpl::RemoveAwards(const Owner *owner, const char *awardIds[], unsigned int numAwardIds)
{
    AllocNamePusher tempMemPusher("AchievementManagerImpl::RemoveAwards");

    AchievementAwardListImpl *callbackList = (AchievementAwardListImpl *)AllocatorImpl::InternalInstance()->Alloc(sizeof(AchievementAwardListImpl), ALLOCATION_TYPE_TEMPORARY_USE);
    new (callbackList) AchievementAwardListImpl();

    for (unsigned int i = 0; i < numAwardIds; ++i)
    {
        AchievementAwardImpl award;
        const LocalUserAchievementData *def = GetAchievementDefinition(awardIds[i]);
        if (def != NULL)
        {
            award.SetAwardId(def->GetAchievementId());
            award.SetGroupId(def->GetGroupId());
            award.SetOwner(owner);
            callbackList->Insert(award);
        }
    }

    AwardErrorMapImpl errorMap;
    if (!IsConnectedtoEA())
    {
        GetDispatcher()->Dispatch(&AchievementManagerListener::OnAwardsRemoved, static_cast<AchievementAwardList *>(callbackList), TranslateAMErrorCode(kAchievementErrorNotConnected), static_cast<AwardErrorMap *>(&errorMap));
        return;
    }

    Transaction ft;
    ServiceHubImpl::Instance()->GetAchievementService()->UnsetAchievements(&ft, owner, awardIds, numAwardIds, &mSourceInfo);
    ServiceHubImpl::Instance()->GetAchievementService()->GetTransactor()->Nonblock(&ft, this, &AchievementManagerImpl::RemoveAwardsCallback, callbackList, kAchievementTxnTimeoutMillis);
}

/// Handles the service's answer to RemoveAwards: takes the field validation errors into the error map and
/// the grant counts into the awards, reports OnAwardsRemoved and frees the award list.
// 0x832EFAE0
void AchievementManagerImpl::RemoveAwardsCallback(Transaction *res, void *userData)
{
    AchievementAwardList *awardList = static_cast<AchievementAwardList *>(userData);
    AwardErrorMapImpl errorMap;

    if (!res->IsInError())
    {
        AchievementValidationErrorResponse eRes(res);
        char name[32];
        name[0] = 0;
        int error = 0;
        while (eRes.GetNextFieldValidationError(name, sizeof(name), error))
        {
            AchievementAwardImpl *a = static_cast<AchievementAwardImpl *>(awardList->GetById(name));
            errorMap.AddAchievementErrorPair(a, error);
            name[0] = 0;
            error = 0;
        }

        AchievementUnsetAchievementResult flr(res);
        UnsetAchievementItem item;
        while (flr.GetNextItem(&item))
        {
            AchievementAwardImpl *a = static_cast<AchievementAwardImpl *>(awardList->GetById(item.GetAchievementName()));
            a->SetGrantCount(item.GetNumTimesAwarded());
        }

        TelemetryHelperLogEvent('ACHI', 'EVNR', NULL);
        // As shipped: the transaction's error code (0 here), not ERR_OK.
        GetDispatcher()->Dispatch(&AchievementManagerListener::OnAwardsRemoved, awardList, TranslateAMErrorCode(res->GetErrorCode()), static_cast<AwardErrorMap *>(&errorMap));
    }
    else
    {
        if (res->GetErrorCode() == kServiceErrorUnsetAchievement)
            GetDispatcher()->Dispatch(&AchievementManagerListener::OnAwardsRemoved, awardList, TranslateAMErrorCode(kAchievementErrorRemoveFailed), static_cast<AwardErrorMap *>(&errorMap));
        else
            GetDispatcher()->Dispatch(&AchievementManagerListener::OnAwardsRemoved, awardList, TranslateAMErrorCode(res->GetErrorCode()), static_cast<AwardErrorMap *>(&errorMap));
    }

    AllocatorImpl::InternalInstance()->Free(awardList, ALLOCATION_TYPE_TEMPORARY_USE);
}

/// Asks the service to evaluate an owner's awards (EvalAchievements); nothing handles the answer.
// 0x832EFD58
void AchievementManagerImpl::EvaluateAwards(const Owner *owner, const char *awardIds[], unsigned int numAwardIds) const
{
    AllocNamePusher tempMemPusher("AchievementManagerImpl::EvaluateAwards");

    if (!IsConnectedtoEA())
        return;

    Transaction ft;
    ServiceHubImpl::Instance()->GetAchievementService()->EvalAchievements(&ft, owner, awardIds, numAwardIds);
    ServiceHubImpl::Instance()->GetAchievementService()->GetTransactor()->Nonblock(&ft);
}

/// Asks the service to evaluate an owner's awards of award groups (EvalAchievementsByGroup); nothing handles
/// the answer.
// 0x832EFEA0
void AchievementManagerImpl::EvaluateAwardsByGroup(const Owner *owner, const char *groupIds[], unsigned int numGroupIds) const
{
    AllocNamePusher tempMemPusher("AchievementManagerImpl::EvaluateAwardsByGroup");

    if (!IsConnectedtoEA())
        return;

    Transaction ft;
    ServiceHubImpl::Instance()->GetAchievementService()->EvalAchievementsByGroup(&ft, owner, groupIds, numGroupIds);
    ServiceHubImpl::Instance()->GetAchievementService()->GetTransactor()->Nonblock(&ft);
}

/// Asks the service to evaluate an owner's level sequences (as award groups).
// 0x832EFFE8
void AchievementManagerImpl::EvaluateSequence(const Owner *owner, const char *seqIds[], unsigned int numSeqIds) const
{
    EvaluateAwardsByGroup(owner, seqIds, numSeqIds);
}

/// Looks up owners' level sequences (GetOwnerAchievementsByGroup, LookUpSequencesCallback); the result is
/// reported with OnLookUpSequencesComplete and the sequences are in the lookup sequence list.
// 0x832F0038
void AchievementManagerImpl::LookUpSequencesById(Owner owners[], unsigned int numOwners, const char *seqIds[], unsigned int numSeqIds)
{
    AllocNamePusher tempMemPusher("AchievementManagerImpl::LookUpSequencesById");

    mLookupSeuqenceList.Clear();
    if (!IsConnectedtoEA())
    {
        GetDispatcher()->Dispatch(&AchievementManagerListener::OnLookUpSequencesComplete, TranslateAMErrorCode(kAchievementErrorNotConnected));
        return;
    }

    Transaction ft;
    ServiceHubImpl::Instance()->GetAchievementService()->GetOwnerAchievementsByGroup(&ft, owners, numOwners, seqIds, numSeqIds, 0);
    ServiceHubImpl::Instance()->GetAchievementService()->GetTransactor()->Nonblock(&ft, this, &AchievementManagerImpl::LookUpSequencesCallback, NULL, kAchievementTxnTimeoutMillis);
}

/// Handles the answer to LookUpSequencesById: each owner's sequence gets the highest level the owner has
/// been granted; reports OnLookUpSequencesComplete.
// 0x832F01E0
void AchievementManagerImpl::LookUpSequencesCallback(Transaction *res, void *userData)
{
    if (!res->IsInError())
    {
        AchievementGetOwnerAchievementsByGroupResult flr(res);
        GetOwnerAchievementsByGroupItem item;

        while (flr.GetNextItem(&item))
        {
            AchievementLevelSequenceImpl *pSeq = NULL;
            pSeq = static_cast<AchievementLevelSequenceImpl *>(mLookupSeuqenceList.GetById(item.GetAchievementGroupName(), item.GetOwner()->GetId()));
            if (pSeq != NULL)
            {
                const LocalUserAchievementData *def = GetAchievementDefinition(item.GetAchievementName(), item.GetAchievementGroupName());
                if (def != NULL)
                {
                    if (pSeq->GetCurrentLevel() < def->GetSequencePosition())
                    {
                        pSeq->SetCurrentLevel(def->GetSequencePosition());
                    }
                }
            }
            else
            {
                AchievementLevelSequenceImpl seq;
                const LocalUserAchievementData *def = GetAchievementDefinition(item.GetAchievementName(), item.GetAchievementGroupName());
                if (def != NULL)
                {
                    seq.SetGroupId(item.GetAchievementGroupName());
                    seq.SetCurrentLevel(def->GetSequencePosition());
                    seq.SetOwner(item.GetOwner());
                    mLookupSeuqenceList.Insert(seq);
                }
            }
        }

        GetDispatcher()->Dispatch(&AchievementManagerListener::OnLookUpSequencesComplete, TranslateAMErrorCode(ERR_OK));
    }
    else
    {
        GetDispatcher()->Dispatch(&AchievementManagerListener::OnLookUpSequencesComplete, TranslateAMErrorCode(res->GetErrorCode()));
    }
}




































































/**
  \brief Handles the service's unsolicited status changes of the local user's achievements (registered in
         OnSubSystemConnect): grants and removals of awards, promotions and demotions of level sequences go
         into the local data and the views, and each kind is reported to the listeners in one batch
         (OnAwardsGranted, OnAwardsRemoved, OnPromoteInSequenceComplete, OnDemoteInSequenceComplete).
  \param res       The status change transaction.
  \param userData  Unused.
*/
// 0x832F0448
void AchievementManagerImpl::AsyncCallback(Transaction *res, void *userData)
{
    if (res->IsInError())
    {
        FESL_VERIFY(false && "AchievementManagerImpl::AsyncCallback somehow has an error!");
        return;
    }

    AchievementStatusChangeResult flr(res);
    AchievementStatusChangeResultItem item;
    AchievementAwardListImpl grantedAwards;
    AchievementAwardListImpl removedAwards;
    AchievementLevelSequenceListImpl promotedSequences;
    AchievementLevelSequenceListImpl demotedSequences;
    AwardErrorMapImpl errorMap;
    SequenceErrorMapImpl seqErrorMap;

    while (flr.GetNextItem(&item))
    {
        bool grantedOrPromoted = item.GetEventHistoryType() == ACHIEVEMENT_HISTORY_EVENT_GRANTED;
        bool removedOrDemoted = item.GetEventHistoryType() == ACHIEVEMENT_HISTORY_EVENT_REMOVED || item.GetEventHistoryType() == ACHIEVEMENT_HISTORY_EVENT_EXPIRED;

        const LocalUserAchievementData *data = NULL;
        data = GetAchievementDefinition(item.GetAchievementName());

        // As shipped, the copy is made before the NULL check.
        LocalUserAchievementData updateData(*data);
        if (data == NULL)
        {




            FESL_VERIFY(false && "AchievementManagerImpl::AsyncCallback received an achievement it knew nothing about.");
            continue;
        }

        if (data->GetSequencePosition() >= 0)
        {
            // A level of a sequence: the sequence moves up or down one level.
            const GroupDefinition *gDef = GetGroupDefinition(data->GetGroupId());
            AchievementLevelSequenceImpl *seq = static_cast<AchievementLevelSequenceImpl *>(GetMySequenceById(gDef->GetGroupId()));
            if (grantedOrPromoted)
            {
                seq->SetCurrentLevel(seq->GetCurrentLevel() + 1);
                promotedSequences.Insert(*seq);
                updateData.SetMostRecentDate(item.GetMostRecentTimeAwarded());
                updateData.SetLocalUserGrantCount(1);
                UpdateAchievementDefinition(&updateData);
            }
            else if (removedOrDemoted)
            {
                seq->SetCurrentLevel(seq->GetCurrentLevel() - 1);
                demotedSequences.Insert(*seq);
                updateData.SetLocalUserGrantCount(0);
                UpdateAchievementDefinition(&updateData);
            }
        }
        else
        {
            bool isOfflineAward = data->IsOfflineAchievement();
            AchievementAwardImpl *award = static_cast<AchievementAwardImpl *>(GetMyAwardById(data->GetAchievementId()));
            if (grantedOrPromoted)
            {
                // An offline award is granted at most once.
                int grantCount = 0;
                if (isOfflineAward)
                    grantCount = 1;
                else
                    grantCount = award->GetGrantCount() + 1;

                grantedAwards.Insert(*award);
                updateData.SetLocalUserGrantCount(grantCount);
                updateData.SetMostRecentDate(item.GetMostRecentTimeAwarded());
                UpdateAchievementDefinition(&updateData);
                award->SetGrantCount(grantCount);
            }
            else if (removedOrDemoted)
            {
                int grantCount = award->GetGrantCount();
                if (isOfflineAward)





                    FESL_ASSERT(false && "Cannot demote offline award");
                else
                    award->SetGrantCount(--grantCount);

                updateData.SetLocalUserGrantCount(grantCount);
                UpdateAchievementDefinition(&updateData);
                removedAwards.Insert(*award);
            }
        }
    }

    if (grantedAwards.GetCount() > 0)
    {
        TelemetryHelperLogEvent('ACHI', 'EVNG', NULL);
        GetDispatcher()->Dispatch(&AchievementManagerListener::OnAwardsGranted, static_cast<AchievementAwardList *>(&grantedAwards), TranslateAMErrorCode(ERR_OK), static_cast<AwardErrorMap *>(&errorMap));
    }

    if (removedAwards.GetCount() > 0)
    {
        TelemetryHelperLogEvent('ACHI', 'EVNR', NULL);
        GetDispatcher()->Dispatch(&AchievementManagerListener::OnAwardsRemoved, static_cast<AchievementAwardList *>(&removedAwards), TranslateAMErrorCode(ERR_OK), static_cast<AwardErrorMap *>(&errorMap));
    }

    if (promotedSequences.GetCount() > 0)
    {
        TelemetryHelperLogEvent('ACHI', 'EVNP', NULL);
        GetDispatcher()->Dispatch(&AchievementManagerListener::OnPromoteInSequenceComplete, static_cast<AchievementLevelSequenceList *>(&promotedSequences), TranslateAMErrorCode(ERR_OK), static_cast<SequenceErrorMap *>(&seqErrorMap));
    }

    if (demotedSequences.GetCount() > 0)
    {
        TelemetryHelperLogEvent('ACHI', 'EVND', NULL);
        GetDispatcher()->Dispatch(&AchievementManagerListener::OnDemoteInSequenceComplete, static_cast<AchievementLevelSequenceList *>(&demotedSequences), TranslateAMErrorCode(ERR_OK), static_cast<SequenceErrorMap *>(&seqErrorMap));
    }
}

/// Returns the pool of pending Xbox 360 achievement writes.
// 0x832F0A98
Xb360AchievementGrantRequestManager *AchievementManagerImpl::GetXb360AchievementGrantRequestManager()
{
    return &mXb360AchievementGrantRequestManager;
}

/// Creates an unused request.
// 0x832F0AC8
Xb360AchievementGrantRequest::Xb360AchievementGrantRequest()
{
    mUserAchievements = NULL;
    Clear();
}

/// Destroys the request and its XUSER_ACHIEVEMENT array.
// 0x832F0B20
Xb360AchievementGrantRequest::~Xb360AchievementGrantRequest()
{
    Clear();
}

/// Makes the request unused again (owner id 0) and frees its XUSER_ACHIEVEMENT array.
// 0x832F0B58
void Xb360AchievementGrantRequest::Clear()
{
    memset(&mOverlapped, 0, sizeof(mOverlapped));
    mOwner.SetId(0);
    mOwner.SetType(kOwnerTypeUser);
    mGrantContext = SINGLE_GRANT_OWNER_NOT_CONNECTED_TO_EA;
    mAward = NULL;
    mList = NULL;
    if (mUserAchievements != NULL)
    {
        AllocatorImpl::InternalInstance()->Free(mUserAchievements, ALLOCATION_TYPE_TEMPORARY_USE);
    }
    mUserAchievements = NULL;
}

/// Returns the XUSER_ACHIEVEMENT array of the write.
// 0x832F0C20
XUSER_ACHIEVEMENT *Xb360AchievementGrantRequest::GetUserAchievements()
{
    return mUserAchievements;
}

/// Allocates (temporary memory) the XUSER_ACHIEVEMENT array of the write, replacing an earlier one.
/// \param num  The number of achievements.
// 0x832F0C50
void Xb360AchievementGrantRequest::AllocateUserAchievements(unsigned int num)
{
    if (mUserAchievements != NULL)
    {
        AllocatorImpl::InternalInstance()->Free(mUserAchievements, ALLOCATION_TYPE_TEMPORARY_USE);
        mUserAchievements = NULL;
    }

    mUserAchievements = (XUSER_ACHIEVEMENT *)AllocatorImpl::InternalInstance()->Alloc(num * sizeof(XUSER_ACHIEVEMENT), ALLOCATION_TYPE_TEMPORARY_USE);
}

/// Returns the XOVERLAPPED of the write.
// 0x832F0D08
_XOVERLAPPED *Xb360AchievementGrantRequest::GetOverlapped()
{
    return &mOverlapped;
}

/// Returns the owner the achievements are written for.
// 0x832F0D38
Owner *Xb360AchievementGrantRequest::GetOwner()
{
    return &mOwner;
}

/// Sets the owner the achievements are written for.
// 0x832F0D68
void Xb360AchievementGrantRequest::SetOwner(Owner &owner)
{
    mOwner = owner;
}

/// Returns how the write was started (single or bulk grant, connected or not).
// 0x832F0DD0
Xb360GrantContext Xb360AchievementGrantRequest::GetContext()
{
    return mGrantContext;
}

/// Sets how the write was started.
// 0x832F0E00
void Xb360AchievementGrantRequest::SetContext(Xb360GrantContext context)
{
    mGrantContext = context;
}

/// Sets the award of a single grant (of a bulk grant: its first Xbox 360 award).
// 0x832F0E30
void Xb360AchievementGrantRequest::SetAchievement(AchievementAward *award)
{
    mAward = award;
}

/// Returns the award of a single grant.
// 0x832F0E60
AchievementAward *Xb360AchievementGrantRequest::GetAchievement()
{
    return mAward;
}

/// Sets the award list of a bulk grant.
// 0x832F0E90
void Xb360AchievementGrantRequest::SetAchievementAwardList(AchievementAwardList *list)
{
    mList = static_cast<AchievementAwardListImpl *>(list);
}

/// Returns the award list of a bulk grant.
// 0x832F0EC0
AchievementAwardList *Xb360AchievementGrantRequest::GetAchievementAwardList()
{
    return mList;
}

/// Returns the error map of a bulk grant.
// 0x832F0EF0
AwardErrorMapImpl *Xb360AchievementGrantRequest::GetErrorMap()
{
    return &mErrorMap;
}

/// Sets the error map of a bulk grant.
// 0x832F0F20
void Xb360AchievementGrantRequest::SetErrorMap(AwardErrorMapImpl &errorMap)
{
    mErrorMap = errorMap;
}

/// Records an error for the request's award in the error map.
// 0x832F0F58
void Xb360AchievementGrantRequest::AddAwardToErrorList(int err)
{
    mErrorMap.AddAchievementErrorPair(static_cast<AchievementAwardImpl *>(mAward), err);
}

/// Creates the pool of 50 unused requests.
// 0x832F0F98
Xb360AchievementGrantRequestManager::Xb360AchievementGrantRequestManager()
{
}

/// Hands out an unused request (owner id 0), marked as taken with the placeholder owner id 1 until the
/// caller sets its owner.
/// \return The request, or NULL when all 50 are in use.
// 0x832F0FE0
Xb360AchievementGrantRequest *Xb360AchievementGrantRequestManager::GetFreeGrantObject()
{
    for (int i = 0; i < 50; ++i)
    {
        if (mRequests[i].GetOwner()->GetId() == 0)
        {
            mRequests[i].GetOwner()->SetId(1);
            return &mRequests[i];
        }
    }

    return NULL;
}

/**
  \brief Checks the pending Xbox 360 achievement writes (AchievementManagerImpl::Idle). A finished single
         grant is reported with OnGrant, or, when the owner is connected, also granted through the service
         (SetAchievements, AchievementAwardImpl::GrantCallback); a finished bulk grant is reported with
         OnAwardsGranted, or granted through the service (AchievementManagerImpl::GrantAwardsCallback). A
         failed write is reported with kAchievementErrorXbox360Write. Finished requests are cleared.
*/
// 0x832F1090
void Xb360AchievementGrantRequestManager::Idle()
{
    for (int i = 0; i < 50; ++i)
    {
        if (mRequests[i].GetOwner()->GetId() != 0)
        {
            DWORD result = XGetOverlappedExtendedError(mRequests[i].GetOverlapped());
            if (result == ERROR_IO_PENDING || result == ERROR_IO_INCOMPLETE)
                continue;

            if (result == ERROR_SUCCESS)
            {
                switch (mRequests[i].GetContext())
                {
                    case SINGLE_GRANT_OWNER_NOT_CONNECTED_TO_EA:
                        TelemetryHelperLogEvent('ACHI', 'EVNG', NULL);
                        GetAMDispatcher()->Dispatch(&AchievementManagerListener::OnGrant, mRequests[i].GetAchievement(), TranslateAMErrorCode(ERR_OK));
                        mRequests[i].Clear();
                        break;

                    case SINGLE_GRANT_OWNER_CONNECTED_TO_EA:
                    {
                        // Written to the Xbox 360 profile; now grant the award through the service.
                        char buf[256];
                        Transaction ft(buf, sizeof(buf));
                        const char *ids[] = { mRequests[i].GetAchievement()->GetAwardId() };

                        ServiceHubImpl::Instance()->GetAchievementService()->SetAchievements(&ft, mRequests[i].GetOwner(), ids, 1, GetAM()->GetAchievementSourceInfo());
                        ServiceHubImpl::Instance()->GetAchievementService()->GetTransactor()->Nonblock(&ft, static_cast<AchievementAwardImpl *>(mRequests[i].GetAchievement()), &AchievementAwardImpl::GrantCallback, NULL, kAchievementTxnTimeoutMillis);
                        mRequests[i].Clear();
                        break;
                    }

                    case BULK_GRANT_OWNER_NOT_CONNECTED_TO_EA:
                        TelemetryHelperLogEvent('ACHI', 'EVNG', NULL);
                        GetAM()->GetDispatcher()->Dispatch(&AchievementManagerListener::OnAwardsGranted, mRequests[i].GetAchievementAwardList(), TranslateAMErrorCode(ERR_OK), static_cast<AwardErrorMap *>(mRequests[i].GetErrorMap()));
                        AllocatorImpl::InternalInstance()->Free(mRequests[i].GetAchievementAwardList(), ALLOCATION_TYPE_TEMPORARY_USE);
                        mRequests[i].Clear();
                        break;

                    case BULK_GRANT_OWNER_CONNECTED_TO_EA:
                    {
                        // Written to the Xbox 360 profile; now grant the awards through the service.
                        const char *awardIds[50];
                        for (int j = 0; j < mRequests[i].GetAchievementAwardList()->GetCount(); ++j)
                        {
                            awardIds[j] = mRequests[i].GetAchievementAwardList()->GetByIndex(j)->GetAwardId();
                        }

                        Transaction ft;
                        ServiceHubImpl::Instance()->GetAchievementService()->SetAchievements(&ft, mRequests[i].GetOwner(), awardIds, mRequests[i].GetAchievementAwardList()->GetCount(), &GetAM()->mSourceInfo);
                        ServiceHubImpl::Instance()->GetAchievementService()->GetTransactor()->Nonblock(&ft, GetAM(), &AchievementManagerImpl::GrantAwardsCallback, mRequests[i].GetAchievementAwardList(), kAchievementTxnTimeoutMillis);
                        mRequests[i].Clear();
                        break;
                    }
                }
            }
            else
            {
                switch (mRequests[i].GetContext())
                {
                    case SINGLE_GRANT_OWNER_NOT_CONNECTED_TO_EA:
                        GetAMDispatcher()->Dispatch(&AchievementManagerListener::OnGrant, mRequests[i].GetAchievement(), TranslateAMErrorCode(kAchievementErrorXbox360Write));
                        mRequests[i].Clear();
                        break;

                    case SINGLE_GRANT_OWNER_CONNECTED_TO_EA:
                        GetAMDispatcher()->Dispatch(&AchievementManagerListener::OnGrant, mRequests[i].GetAchievement(), TranslateAMErrorCode(kAchievementErrorXbox360Write));
                        mRequests[i].Clear();
                        break;

                    case BULK_GRANT_OWNER_NOT_CONNECTED_TO_EA:
                    case BULK_GRANT_OWNER_CONNECTED_TO_EA:
                        mRequests[i].AddAwardToErrorList(TranslateAMErrorCode(kAchievementErrorXbox360Write));
                        GetAM()->GetDispatcher()->Dispatch(&AchievementManagerListener::OnAwardsGranted, mRequests[i].GetAchievementAwardList(), TranslateAMErrorCode(kAchievementErrorXbox360Write), static_cast<AwardErrorMap *>(mRequests[i].GetErrorMap()));
                        AllocatorImpl::InternalInstance()->Free(mRequests[i].GetAchievementAwardList(), ALLOCATION_TYPE_TEMPORARY_USE);
                        mRequests[i].Clear();
                        break;
                }
            }
        }
    }
}

} // namespace Fesl
