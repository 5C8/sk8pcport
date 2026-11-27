// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The shot database: the game camera's shot definitions (created by the shot file, run as a Lua script) and the tree
/// of shot groups they are filed in, which mirrors the camera state graph.

#include "shotdatabase.h"

#include "cameragraph.h"
#include "gamecameracontroller.h"
#include "shotdefinition.h"
#include "camera/cameraluabinding.h"
#include "script/luamanager.h"
#include "sim/sim.h"
#include "state/StateState.h"

#include <stdio.h>
#include <string.h>

namespace Sk8 {
namespace Camera {

/**
  \brief An empty database: the root group (also the open group), the default shot and the snapshot proxy.
*/
// 0x829A9390
ShotDatabase::ShotDatabase()
: mShotList(NULL)
, mNumShots(0)
{
    mShotList = new (kMemCategory_Camera, "ShotDefinitionList", EA::Allocator::MEM_PERM) eastl::vector<ShotDefinition *, eastl::allocator>;
    mRootGroup = new (kMemCategory_Camera, "ShotGroup", EA::Allocator::MEM_PERM) ShotGroup("_root");
    mDefaultShot = new (kMemCategory_Camera, "ShotDefinition", EA::Allocator::MEM_PERM) ShotDefinition(this, false);
    mSnapshotProxy = new (kMemCategory_Camera, "ShotDefinition", EA::Allocator::MEM_PERM) ShotDefinition(this, true);
    mSnapshotProxy->SetName("**SNAPSHOT**");
    mGroupStack.push_back(mRootGroup);
}

/**
  \brief Frees the shots, the shot list, the group tree, the default shot and the snapshot proxy.
*/
// 0x829A95B0
ShotDatabase::~ShotDatabase()
{
    DeleteAllShots();
    delete mShotList;
    delete mRootGroup;
    delete mDefaultShot;
    delete mSnapshotProxy;
}

/**
  \brief Loads the shot file (only into an empty database): runs it as a Lua script, whose binding creates the
         shots in this database.
  \param filename  The shot file.
*/
// 0x829A96B8
void ShotDatabase::Load(const char *filename)
{
    if (mNumShots <= 0)
    {
#line 45
        XCORE_ASSERT(strlen( filename ) < mMaxFilenameSize);
        strcpy(mFilename, filename);
        DeleteAllShots();
        Lua::Binding::gShotDatabase = this;
        TheSimulation::Get().GetLuaManager().Launch(filename, Lua::Launch_NonTask);
        SK8_MOD_highcam(::Mods::HighCam::LoadShots();)  // MOD(highcam) HC2: the high shots into the same database
    }
}

/**
  \brief Deletes every shot and the groups under the root.
*/
// 0x829A7C60
void ShotDatabase::DeleteAllShots()
{
    for (eastl::vector<ShotDefinition *, eastl::allocator>::iterator it = mShotList->begin(); it != mShotList->end(); ++it)
    {
        delete *it;
    }
    mShotList->clear();

    // Binary behavior, kept: a group's destructor erases it from the root's list, so the next group moves into its
    // slot and the index steps over it (only every other group is deleted; the rest are dropped by the clear).
    for (int i = 0; i < mRootGroup->GetChildGroupCount(); ++i)
    {
        delete mRootGroup->GetChildGroup(i);
    }
    mRootGroup->mChildGroups->clear();
}

/**
  \brief A shot name not in use yet: prefix, else prefix followed by a two-digit number.
  \param prefix  The name to start from.
  \param name    Receives the name.
*/
// 0x829925A0
void ShotDatabase::GetUniqueName(const char *prefix, char *name) const
{
    int number = 0;
    do
    {
        if (number == 0)
        {
            sprintf(name, "%s", prefix);
        }
        else
        {
            sprintf(name, "%s%02d", prefix, number);
        }
        ++number;
    }
    while (FindShot(name) != NULL);
}

/**
  \brief Creates a shot with a unique name and files it in a group.
  \param name   The name to start from ("NewShot" when NULL).
  \param group  The group (the open group when NULL).
  \return       The shot.
*/
// 0x829AC2A8
ShotDefinition *ShotDatabase::CreateShot(const char *name, ShotGroup *group)
{
    char uniqueName[96];
    if (name == NULL)
    {
        name = "NewShot";
    }
    GetUniqueName(name, uniqueName);

    ShotDefinition *shot = new (kMemCategory_Camera, "ShotDefinition", EA::Allocator::MEM_PERM) ShotDefinition(this, false);
    shot->SetName(uniqueName);
    mShotList->push_back(shot);

    if (group == NULL)
    {
        group = mGroupStack.back();
    }
    group->AddShot(shot);
    ++mNumShots;
    return shot;
}

/**
  \brief Removes a shot from the shot list and deletes it.
  \param shot  The shot.
*/
// 0x829A5118
void ShotDatabase::DestroyShot(ShotDefinition *shot)
{
    const eastl::vector<ShotDefinition *, eastl::allocator>::iterator end = mShotList->end();
    eastl::vector<ShotDefinition *, eastl::allocator>::iterator it = mShotList->begin();
    while (it != end && shot != *it)
    {
        ++it;
    }
#line 135
    XCORE_ASSERT_MSG(it != end, "Error: trying to delete a shot which doesn't exist");
    mShotList->erase(it);
    delete shot;
}

/**
  \brief The position of a shot in the shot list.
  \param shot  The shot.
  \return      The position.
*/
// 0x829799B8
ShotDefinition **ShotDatabase::GetIterator(ShotDefinition *shot)
{
    const eastl::vector<ShotDefinition *, eastl::allocator>::iterator end = mShotList->end();
    eastl::vector<ShotDefinition *, eastl::allocator>::iterator it = eastl::find(mShotList->begin(), end, shot);
#line 155
    XCORE_ASSERT_MSG(it != end, "Error: current shot is not in shot list");
    return it;
}

/**
  \brief The shot of a name (case-insensitive); "**SNAPSHOT**" is the snapshot proxy.
  \param name  The name.
  \return      The shot, or NULL.
*/
// 0x82979A60
ShotDefinition *ShotDatabase::FindShot(const char *name) const
{
    if (strcmp(name, "**SNAPSHOT**") == 0)
    {
        return mSnapshotProxy;
    }

    for (eastl::vector<ShotDefinition *, eastl::allocator>::iterator it = mShotList->begin(); it != mShotList->end(); ++it)
    {
        ShotDefinition *shot = *it;
        if (stricmp(shot->GetName(), name) == 0)
        {
            return shot;
        }
    }
    return NULL;
}

/**
  \brief The index-th shot of a type.
  \param index     The index among the shots of the type.
  \param shotType  The type.
  \return          The shot, or NULL.
*/
// 0x8299CDC8
ShotDefinition *ShotDatabase::GetShot(int index, ShotTypeID shotType)
{
    for (eastl::vector<ShotDefinition *, eastl::allocator>::iterator it = mShotList->begin(); it != mShotList->end(); ++it)
    {
        ShotDefinition *shot = *it;
        if (shot->GetType() == shotType)
        {
            if (index == 0)
            {
                return shot;
            }
            --index;
        }
    }
    return NULL;
}

/**
  \brief The shot after a shot in the list order (the snapshot proxy comes last).
  \param shot  The shot (NULL for the first).
  \return      The next shot, or NULL after the snapshot proxy.
*/
// 0x82979B50
ShotDefinition *ShotDatabase::GetNextShotInList(ShotDefinition *shot)
{
    if (shot == NULL)
    {
        return *mShotList->begin();
    }
    if (shot == mSnapshotProxy)
    {
        return NULL;
    }

    ShotDefinition **it = GetIterator(shot) + 1;
    if (it != mShotList->end())
    {
        return *it;
    }
    return mSnapshotProxy;
}

/**
  \brief The shot before a shot in the list order (the snapshot proxy comes last; the order wraps around).
  \param shot  The shot (NULL for the snapshot proxy).
  \return      The previous shot, or NULL before the first.
*/
// 0x82979C10
ShotDefinition *ShotDatabase::GetPrevShotInList(ShotDefinition *shot)
{
    if (shot == NULL)
    {
        return mSnapshotProxy;
    }
    if (shot == *mShotList->begin())
    {
        return NULL;
    }
    if (shot == mSnapshotProxy)
    {
        return *(mShotList->end() - 1);
    }

    ShotDefinition **it = GetIterator(shot);
    if (it == mShotList->begin())
    {
        it = mShotList->end() - 1;
    }
    else
    {
        --it;
    }
    return *it;
}

/**
  \brief Opens a group (created in the open group when it does not exist): the shots created next go into it.
  \param name  The group name.
*/
// 0x829AC408
void ShotDatabase::PushGroup(const char *name)
{
    ShotGroup *parent = mGroupStack.back();
    ShotGroup *group;
    if (parent != NULL)
    {
        group = parent->CreateChildGroup(name);
    }
    else
    {
        group = new (kMemCategory_Camera, "ShotGroup", EA::Allocator::MEM_PERM) ShotGroup(name);
    }
    mGroupStack.push_back(group);
}

/**
  \brief Closes the open group.
*/
// 0x82979D10
void ShotDatabase::PopGroup()
{
    mGroupStack.pop_back();
}

/**
  \brief Matches the group tree to the camera state graph: the shots of groups with no state are moved to the
         "*unsorted*" group (created under the root when missing) and those groups are deleted.
  \param controller  The game camera controller (its transition resolver is the camera graph).
*/
// 0x829AEEF8
void ShotDatabase::MapGroupsToCameraGraph(GameCameraController *controller)
{
    static const char orphanGroupName[] = "*unsorted*";

    ShotGroup *orphanGroup = NULL;
    ShotGroup *rootGroup = mRootGroup;
    if (rootGroup == NULL)
    {
        return;
    }

    const int numChildGroups = rootGroup->GetChildGroupCount();
    for (int i = 0; i < numChildGroups; ++i)
    {
        ShotGroup *group = rootGroup->GetChildGroup(i);
        if (strcmp(group->GetName(), orphanGroupName) == 0)
        {
            orphanGroup = group;
            break;
        }
    }

    bool createdOrphanGroup = false;
    if (orphanGroup == NULL)
    {
        createdOrphanGroup = true;
        orphanGroup = new (kMemCategory_Camera, "ShotGroup", EA::Allocator::MEM_PERM) ShotGroup(orphanGroupName);
    }

    eastl::fixed_vector<ShotGroup *,32,1,eastl::allocator> groupDeleteList;
    MapGroupsToCameraGraphRecursive(controller, rootGroup, orphanGroup, &groupDeleteList);

    if (createdOrphanGroup)
    {
        rootGroup->AddChildGroup(orphanGroup);
    }

    for (ShotGroup **group = groupDeleteList.begin(); group < groupDeleteList.end(); ++group)
    {
        delete *group;
    }
}

/**
  \brief Checks a group and its children against the camera state graph: a group with no state at its path moves
         its shots (and its children's) to the orphan group and is listed for deletion.
  \param controller       The game camera controller (its transition resolver is the camera graph).
  \param group            The group.
  \param orphanGroup      The group that takes the shots of unmatched groups (never checked itself).
  \param groupDeleteList  Receives the unmatched groups.
*/
// 0x829ADA58
void ShotDatabase::MapGroupsToCameraGraphRecursive(GameCameraController *controller, ShotGroup *group, ShotGroup *orphanGroup, eastl::fixed_vector<ShotGroup *,32,1,eastl::allocator> *groupDeleteList)
{
    if (group == orphanGroup)
    {
        return;
    }

    char groupPathName[512];
    group->GetPathName(groupPathName, sizeof(groupPathName));
    if (!static_cast<CameraGraph *>(controller->GetTransitionResolver())->GetPathExists(groupPathName))
    {
        group->MoveShotsRecursive(orphanGroup);
        groupDeleteList->push_back(group);
    }
    else
    {
        for (int i = 0; i < group->GetChildGroupCount(); ++i)
        {
            MapGroupsToCameraGraphRecursive(controller, group->GetChildGroup(i), orphanGroup, groupDeleteList);
        }
    }
}

/**
  \brief Adds a child group.
  \param group  The group.
*/
// 0x829A97F8
void ShotGroup::AddChildGroup(ShotGroup *group)
{
    mChildGroups->push_back(group);
    group->SetParent(this);
}

/**
  \brief The child group of a name, created when it does not exist.
  \param name  The name.
  \return      The group.
*/
// 0x829A9898
ShotGroup *ShotGroup::CreateChildGroup(const char *name)
{
    ShotGroup *group = FindChildGroup(name);
    if (group == NULL)
    {
        group = new (kMemCategory_Camera, "ShotGroup", EA::Allocator::MEM_PERM) ShotGroup(name);
        AddChildGroup(group);
    }
    return group;
}

/**
  \brief The child group of a name.
  \param name  The name.
  \return      The group, or NULL.
*/
// 0x82979D78
ShotGroup *ShotGroup::FindChildGroup(const char *name)
{
    for (ShotGroup **group = mChildGroups->begin(); group < mChildGroups->end(); ++group)
    {
        if (strcmp((*group)->mName, name) == 0)
        {
            return *group;
        }
    }
    return NULL;
}

/**
  \brief Moves the shots of this group and its children into another group.
  \param destGroup  The group.
*/
// 0x829AC518
void ShotGroup::MoveShotsRecursive(ShotGroup *destGroup)
{
    for (eastl::vector<ShotDefinition *, eastl::allocator>::iterator it = mShots.begin(); it != mShots.end(); ++it)
    {
        destGroup->AddShot(*it);
    }
    mShots.clear();

    for (ShotGroup **group = mChildGroups->begin(); group != mChildGroups->end(); ++group)
    {
        (*group)->MoveShotsRecursive(destGroup);
    }
}

/**
  \brief The group's path in the camera state graph: the group names from the root (whose name is "Camera")
         separated by '.'.
  \param buffer   Receives the path.
  \param bufSize  The size of the buffer.
*/
// 0x8296A448
void ShotGroup::GetPathName(char *buffer, unsigned int bufSize) const
{
    if (mParent != NULL)
    {
        mParent->GetPathName(buffer, bufSize);
#line 408
        XCORE_ASSERT(strlen( buffer ) + strlen( mName ) + 1 < bufSize);
        if (buffer[0] != 0)
        {
            strcat(buffer, ".");
        }
        strcat(buffer, mName);
    }
    else
    {
#line 419
        XCORE_ASSERT(bufSize > 6);
        strcpy(buffer, "Camera");
    }
}

/**
  \brief Adds a shot, keeping the shots sorted by name (case-insensitive).
  \param shot  The shot.
*/
// 0x829A9948
void ShotGroup::AddShot(ShotDefinition *shot)
{
    for (eastl::vector<ShotDefinition *, eastl::allocator>::iterator it = mShots.begin(); it != mShots.end(); ++it)
    {
        if (stricmp(shot->GetName(), (*it)->GetName()) <= 0)
        {
            mShots.insert(it, shot);
            return;
        }
    }
    mShots.push_back(shot);
}

/**
  \brief Removes a child group from the list (it is not deleted).
  \param group  The group.
*/
// 0x829A5230
void ShotGroup::RemoveChildGroup(ShotGroup *group)
{
    for (ShotGroup **childGroup = mChildGroups->begin(); childGroup != mChildGroups->end(); ++childGroup)
    {
        if (group == *childGroup)
        {
            mChildGroups->erase(childGroup);
            return;
        }
    }
}

/**
  \brief Builds the group tree from the camera state graph: one group per state under the root group.
  \param state  The root state.
*/
// 0x829AC5C0
void ShotDatabase::CreateShotGroups(StateGraph::State *state)
{
    mRootGroup->CreateShotGroupsRecursive(state);
}

/**
  \brief Adds a child group for each child of a state, and their children in turn.
  \param state  The state this group stands for.
*/
// 0x829A9A50
void ShotGroup::CreateShotGroupsRecursive(StateGraph::State *state)
{
    const int numChildren = state->GetChildCount();
    for (int i = 0; i < numChildren; ++i)
    {
        StateGraph::State *childState = state->GetChild(i).get();
        ShotGroup *childGroup = new (kMemCategory_Camera, "ShotGroup", EA::Allocator::MEM_PERM) ShotGroup(childState->GetName());
        AddChildGroup(childGroup);
        childGroup->CreateShotGroupsRecursive(childState);
    }
}

} // namespace Camera
} // namespace Sk8
