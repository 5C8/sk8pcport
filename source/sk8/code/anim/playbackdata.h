// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PlaybackData, a named set of animation databases with its command system, fetch system and skeleton,
/// and PlaybackDataManager, the registry of those sets.

#ifndef ANIM_PLAYBACKDATA_H
#define ANIM_PLAYBACKDATA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "anim/animtree/animation.h"
#include "EASTL/list.h"
#include "EASTL/vector_map.h"
#include "xcore/impl/print.h"

namespace xcore {
// Defined in xcore/containers/xfixed_map.h (GetAnimTree only takes a pointer to one).
template <typename Key, typename T, int categoryID, int variant, int nodeCount, int bEnableOverflow, typename Compare>
class xfixed_map;
} // namespace xcore

namespace Anim {
namespace AnimCmd {

class FetchSys;

} // namespace AnimCmd

class DataBase;
struct DataHeaderSt;
struct HierarchyData;
struct PhysicsParamData_;
class PlaybackDataManager;

} // namespace Anim

namespace AnimCmdSys {

class AnimCommandSystem;

} // namespace AnimCmdSys

namespace Anim {

/// The animation data an animatable plays from, registered with a PlaybackDataManager under its name and an
/// index: the list of animation databases searched for trees, poses and physics parameters, the animation
/// command system and fetch system that evaluate them, and the skeleton (hierarchy).
class PlaybackData
{
    typedef eastl::list<DataBase const *,eastl::allocator> DBList;
    typedef eastl::ListIterator<DataBase const *,DataBase const * *,DataBase const * &> DBListIterator;
    typedef eastl::ListIterator<DataBase const *,DataBase const * const *,DataBase const * const &> DBListConstIterator;
    Util::FastString<36> mName;
    PlaybackDataManager *mPBDM;
    eastl::list<DataBase const *,eastl::allocator> mDBList;
    AnimCmdSys::AnimCommandSystem *mACS;
    AnimCmd::FetchSys *mFetchSys;
    const HierarchyData *mHir;

public:
    PlaybackData(PlaybackDataManager &pbdm, const Util::FastString<36> &name, int index);

    ~PlaybackData();

    // 0x82AC7298
    eastl::list<DataBase const *,eastl::allocator> &GetDBList()
    {
        return mDBList;
    }

    const eastl::list<DataBase const *,eastl::allocator> &GetDBList() const;

    // 0x8283D260
    AnimCmdSys::AnimCommandSystem *GetAnimCommandSystem() const
    {
        return mACS;
    }

    // 0x8283D270
    const HierarchyData *GetSkeleton() const
    {
        return mHir;
    }

    // 0x8283D280
    AnimCmd::FetchSys *GetFetchSys() const
    {
        return mFetchSys;
    }

    // 0x8283D290
    const Util::FastString<36> &GetName() const
    {
        return mName;
    }

    // 0x82AC72A8
    void SetAnimCommandSystem(AnimCmdSys::AnimCommandSystem *acs)
    {
        mACS = acs;
    }

    // 0x82AC72B8
    void SetSkeleton(const HierarchyData *hir)
    {
        mHir = hir;
    }

    // 0x82AC72C8
    void SetFetchSys(AnimCmd::FetchSys *fSys)
    {
        mFetchSys = fSys;
    }

    AnimTree::Animation *GetAnimTree(PoolStack<AnimTree::Animation> &tree, const Util::FastString<36> &animName, const xcore::xfixed_map<Util::FastString<30>,Util::FastString<30>,2,0,6,0,eastl::less<Util::FastString<30> > > *constructionMap) const;

    const DataHeaderSt *GetPose(const Util::FastString<36> &name) const;

    const PhysicsParamData_ *GetPhysicsParam(const Util::FastString<36> &name) const;

private:
    // PlaybackDataManager::DeleteAll detaches the sets it deletes (ResetPBDM).
    friend class PlaybackDataManager;

    // 0x8283D298
    void ResetPBDM()
    {
        mPBDM = NULL;
    }
};

/// Registry of the PlaybackData sets, keyed by (name, index).
class PlaybackDataManager
{
    typedef eastl::vector_map<eastl::pair<Util::FastString<36>,int>,PlaybackData *,eastl::less<eastl::pair<Util::FastString<36>,int> >,eastl::allocator,eastl::vector<eastl::pair<eastl::pair<Util::FastString<36>,int>,PlaybackData *>,eastl::allocator> > PlaybackDatas;
    typedef eastl::pair<eastl::pair<Util::FastString<36>,int>,PlaybackData *> *PlaybackDatasIterator;
    typedef const eastl::pair<eastl::pair<Util::FastString<36>,int>,PlaybackData *> *PlaybackDatasConstIterator;
    eastl::vector_map<eastl::pair<Util::FastString<36>,int>,PlaybackData *,eastl::less<eastl::pair<Util::FastString<36>,int> >,eastl::allocator,eastl::vector<eastl::pair<eastl::pair<Util::FastString<36>,int>,PlaybackData *>,eastl::allocator> > mPlaybackDatas;

public:
    // 0x82E548B0 (#line: the print reports line 79, as in the binary)
    // The PlaybackDatas must have been removed before; the vector_map frees only its own array.
    ~PlaybackDataManager()
    {
        if (mPlaybackDatas.size() != 0)
        {
#line 79
            XCORE_PRINT("Anim", "Deleting a Playback data manager that is not empty, please check the cleaning of PlaybackDatas\n");
        }
    }

    void AddPlayBackData(PlaybackData *pbd, int index);

    void RemovePlayBackData(PlaybackData *pbd, int index);

    PlaybackData *GetPlaybackData(const Util::FastString<36> &name, int index);

    const PlaybackData *GetPlaybackData(const Util::FastString<36> &name, int index) const;

    void DeleteAll();
};

} // namespace Anim

#endif // ANIM_PLAYBACKDATA_H
