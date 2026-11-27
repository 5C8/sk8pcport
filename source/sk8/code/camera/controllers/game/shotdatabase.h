// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Camera::ShotDatabase: the game camera's shot definitions, created by running the shot file
/// as a Lua script, and the tree of shot groups they are filed in.

#ifndef CAMERA_CONTROLLERS_GAME_SHOTDATABASE_H
#define CAMERA_CONTROLLERS_GAME_SHOTDATABASE_H

#if defined _MSC_VER
    #pragma once
#endif

#include <string.h>
#include "shotparameter.h"
#include "EASTL/fixed_vector.h"
#include "scaffold/core/memory/memcategories.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/memory.h"
#include "camera/controllers/game/playerdata.h"
#include "util/integrators/rk4integrator.h"
#line 21
namespace Sk8 {
namespace Camera {

class GameCameraController;
class ShotDefinition;
class ShotGroup;

} // namespace Camera
} // namespace Sk8

namespace StateGraph {

class State;

} // namespace StateGraph

namespace Sk8 {
namespace Camera {

/// The game camera's shot database: every shot definition (mShotList, plus the default shot and the
/// snapshot proxy), filed in a tree of shot groups under mRootGroup that mirrors the camera state
/// graph. Load runs the shot file as a Lua script, whose binding creates the shots (CreateShot)
/// inside the groups it opens and closes (PushGroup/PopGroup on mGroupStack).
class ShotDatabase
{
    static const unsigned int mMaxFilenameSize = 64;
    char mFilename[64];
    ShotGroup *mRootGroup;
    eastl::vector<ShotDefinition *,eastl::allocator> *mShotList;
    ShotDefinition *mDefaultShot;
    ShotDefinition *mSnapshotProxy;
    eastl::fixed_vector<ShotGroup *,32,1,eastl::allocator> mGroupStack;
    int mNumShots;

public:
    ShotDatabase();

    ~ShotDatabase();

    void Load(const char *filename);

    // 0x82963DB8
    const char *GetFilename() const
    {
        return mFilename;
    }

    ShotDefinition *CreateShot(const char *name, ShotGroup *group);

    void DestroyShot(ShotDefinition *shot);

    ShotDefinition *FindShot(const char *name) const;

    ShotDefinition *GetShot(int index, ShotTypeID shotType);

    ShotDefinition *GetShot(int);

    ShotDefinition *GetNextShotInList(ShotDefinition *shot);

    ShotDefinition *GetPrevShotInList(ShotDefinition *shot);

    int GetShotCount();

    ShotDefinition *GetDefaultShot();

    void GetUniqueName(const char *prefix, char *name) const;

    void DeleteAllShots();

    void PushGroup(const char *name);

    void PopGroup();

    // 0x82963DC0
    ShotGroup *GetRootGroup()
    {
        return mRootGroup;
    }

    void CreateShotGroups(StateGraph::State *state);

    void MapGroupsToCameraGraph(GameCameraController *controller);

    static void GetDefinitionsFilename(char *);

private:
    ShotDefinition **GetIterator(ShotDefinition *shot);

    void MapGroupsToCameraGraphRecursive(GameCameraController *controller, ShotGroup *group, ShotGroup *orphanGroup, eastl::fixed_vector<ShotGroup *,32,1,eastl::allocator> *groupDeleteList);
};

/// A named group of shot definitions in the shot database: a node of the group tree (parent and
/// child groups, which it owns), mirroring a state of the camera state graph
/// (CreateShotGroupsRecursive).
class ShotGroup
{
    ShotGroup *mParent;
    eastl::fixed_vector<ShotGroup *,32,1,eastl::allocator> *mChildGroups;
    eastl::vector<ShotDefinition *,eastl::allocator> mShots;
    char mName[50];

public:
    /**
      \brief Creates an empty group with no parent.
      \param name  Name of the group (shorter than ShotParameter::mMaxNameLength).
    */
    // 0x829A0D60
    ShotGroup(const char *name)
        : mParent(NULL)
#line 25
    {
        XCORE_ASSERT(strlen( name ) < (unsigned int) ShotParameter::mMaxNameLength);
        strcpy(mName, name);
        mChildGroups = new (kMemCategory_Camera, "ShotGroupList", EA::Allocator::MEM_PERM) eastl::fixed_vector<ShotGroup *,32,1,eastl::allocator>;
    }

    /**
      \brief Destroys the child groups, removes the group from its parent and frees the child list.
    */
    // 0x829A6D98
    ~ShotGroup()
    {
        // A child's destructor erases it from this group's list (mParent->RemoveChildGroup), so
        // the next child moves into its slot and the increment steps over that one.
        for (ShotGroup **childGroup = mChildGroups->begin(); childGroup < mChildGroups->end(); ++childGroup)
            delete *childGroup;

        if (mParent != NULL)
            mParent->RemoveChildGroup(this);

        delete mChildGroups;
    }

    void AddChildGroup(ShotGroup *group);

    ShotGroup *CreateChildGroup(const char *name);

    void RemoveChildGroup(ShotGroup *group);

    void AddShot(ShotDefinition *shot);

    ShotGroup *FindChildGroup(const char *name);

    // 0x829744F0
    int GetChildGroupCount()
    {
        return mChildGroups->size();
    }

    // 0x82974510
    ShotGroup *GetChildGroup(int index)
    {
        return (*mChildGroups)[index];
    }

    // 0x82974590
    int GetShotCount()
    {
        return mShots.size();
    }

    // 0x829745B0
    ShotDefinition *GetShot(int index)
    {
        return mShots[index];
    }

    // 0x82963D98
    const char *GetName() const
    {
        return mName;
    }

    void GetPathName(char *buffer, unsigned int bufSize) const;

    void MoveShotsRecursive(ShotGroup *destGroup);

    // 0x82963DA8
    void SetParent(ShotGroup *shotGroup)
    {
        mParent = shotGroup;
    }

    void CreateShotGroupsRecursive(StateGraph::State *state);

    // Not in the PDB (no friend record there), but ShotDatabase::DeleteAllShots clears the root group's child list
    // directly in the binary and ShotGroup has no accessor for it.
    friend class ShotDatabase;
};

} // namespace Camera
} // namespace Sk8

#endif // CAMERA_CONTROLLERS_GAME_SHOTDATABASE_H
