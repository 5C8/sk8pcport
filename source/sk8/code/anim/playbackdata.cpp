// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PlaybackData (a named set of animation databases searched for trees, poses and physics
/// parameters) and PlaybackDataManager, the registry of those sets by name and index.

#include "playbackdata.h"

#include "database.h"
#include "anim/shared/animformats.h"

namespace Anim {

/**
  \brief Creates an empty set and registers it with the manager.
  \param pbdm   The manager to register with.
  \param name   The set's name.
  \param index  The index registered with the name.
*/
// 0x8287EF70
PlaybackData::PlaybackData(PlaybackDataManager &pbdm, const Util::FastString<36> &name, int index)
{
    mName = name;
    mPBDM = &pbdm;
    pbdm.AddPlayBackData(this, index);
}

/**
  \brief Unregisters the set (when the manager has not dropped it already) and empties its list.
*/
// 0x8287ED18
PlaybackData::~PlaybackData()
{
    if (mPBDM != NULL)
    {
        // The set is removed under index 0, whatever index it was registered with.
        mPBDM->RemovePlayBackData(this, 0);
    }
}

/**
  \brief Builds an animation tree from the first database that has the animation.
  \param tree             Pool the tree's nodes are allocated from.
  \param animName         The animation's name.
  \param constructionMap  Construction attributes, or NULL.
  \return                 The tree's root, or NULL when no database has the animation.
*/
// 0x8286C190
AnimTree::Animation *PlaybackData::GetAnimTree(PoolStack<AnimTree::Animation> &tree, const Util::FastString<36> &animName, const xcore::xfixed_map<Util::FastString<30>,Util::FastString<30>,2,0,6,0,eastl::less<Util::FastString<30> > > *constructionMap) const
{
    for (DBListConstIterator it = mDBList.begin(); it != mDBList.end(); ++it)
    {
        AnimTree::Animation *anim = (*it)->GetAnimTree(tree, animName, constructionMap);
        if (anim != NULL)
            return anim;
    }

    return NULL;
}

/**
  \brief Finds a pose in the set's databases.
  \param name  The pose's name.
  \return      The pose's header in the first database that has it, or NULL.
*/
// 0x8286C208
const DataHeaderSt *PlaybackData::GetPose(const Util::FastString<36> &name) const
{
    for (DBListConstIterator it = mDBList.begin(); it != mDBList.end(); ++it)
    {
        const DataHeaderSt *pose = (*it)->GetPose(name);
        if (pose != NULL)
            return pose;
    }

    return NULL;
}

/**
  \brief Finds physics parameters in the set's databases.
  \param name  The parameters' name.
  \return      The parameters in the first database that has them, or NULL.
*/
// 0x8286C2E0
const PhysicsParamData_ *PlaybackData::GetPhysicsParam(const Util::FastString<36> &name) const
{
    for (DBListConstIterator it = mDBList.begin(); it != mDBList.end(); ++it)
    {
        const PhysicsParamData_ *param = (*it)->GetPhysicsParam(name);
        if (param != NULL)
            return param;
    }

    return NULL;
}

/**
  \brief Registers a set under its name and an index (asserts when that key is taken).
  \param pbd    The set.
  \param index  The index.
*/
// 0x8287EDC8 (#line: the assert reports line 73, as in the binary)
void PlaybackDataManager::AddPlayBackData(PlaybackData *pbd, int index)
{
#line 73
    XCORE_ASSERT_MSG(mPlaybackDatas.find(eastl::pair<Util::FastString<36>,int>(pbd->GetName(), index)) == mPlaybackDatas.end(), "Anim::PlaybackDataManager: adding a playbackData that already exists\n");
    mPlaybackDatas[eastl::pair<Util::FastString<36>,int>(pbd->GetName(), index)] = pbd;
}

/**
  \brief Unregisters a set.
  \param pbd    The set.
  \param index  The index it was registered with.
*/
// 0x8287E748
void PlaybackDataManager::RemovePlayBackData(PlaybackData *pbd, int index)
{
    mPlaybackDatas.erase(eastl::pair<Util::FastString<36>,int>(pbd->GetName(), index));
}

/**
  \brief Finds a registered set.
  \param name   The set's name.
  \param index  Its index.
  \return       The set, or NULL.
*/
// 0x8286C3C8
PlaybackData *PlaybackDataManager::GetPlaybackData(const Util::FastString<36> &name, int index)
{
    PlaybackDatasIterator it = mPlaybackDatas.find(eastl::pair<Util::FastString<36>,int>(name, index));
    PlaybackData *playbackData = NULL;
    if (it != mPlaybackDatas.end())
        playbackData = it->second;
    return playbackData;
}

/**
  \brief Finds a registered set.
  \param name   The set's name.
  \param index  Its index.
  \return       The set, or NULL.
*/
// 0x8286C498
const PlaybackData *PlaybackDataManager::GetPlaybackData(const Util::FastString<36> &name, int index) const
{
    PlaybackDatasConstIterator it = mPlaybackDatas.find(eastl::pair<Util::FastString<36>,int>(name, index));
    const PlaybackData *playbackData = NULL;
    if (it != mPlaybackDatas.end())
        playbackData = it->second;
    return playbackData;
}

/**
  \brief Deletes every registered set and empties the registry.
*/
// 0x8287F088
void PlaybackDataManager::DeleteAll()
{
    for (PlaybackDatasIterator it = mPlaybackDatas.begin(), itEnd = mPlaybackDatas.end(); it != itEnd; ++it)
    {
        // Detach the set first, so that its destructor does not erase it from the map being walked.
        it->second->ResetPBDM();
        delete it->second;
    }

    mPlaybackDatas.clear();
}

} // namespace Anim
