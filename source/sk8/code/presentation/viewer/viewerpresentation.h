// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::ViewerPresentation: the model viewer (previews character recipes and the marquee skaters with a
/// looping animation), and the asset callback of its marquee preview.

#ifndef PRESENTATION_VIEWER_VIEWERPRESENTATION_H
#define PRESENTATION_VIEWER_VIEWERPRESENTATION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "assman/assetloader.h"
#include "presentation/renderpresentation.h"
#include "rw/core/filesys/directory.h"
#include "xcore/impl/xvectorallocator.h"
#include "presentation/viewer/viewerpresentity.h"
namespace AnimCmdSys {

struct SQTExt;

} // namespace AnimCmdSys

namespace Anim {

struct HierarchyData;
class PlaybackData;
class cCACAnim;

} // namespace Anim

namespace Schema {

class CharacterSchema;

} // namespace Schema

namespace Sk8 {

class ViewerPresEntity;

} // namespace Sk8

/// Counts the completed asset requests of the marquee preview; AllLoaded once all are in.
class PreviewMarqueeAssetsLoaded : public assman::cAssetRequestCallback
{
public:
    bool mIsMarquee;
    int mOccurenceCount;
    int mNumRequests;
    bool mAllLoaded;

    PreviewMarqueeAssetsLoaded();

    bool AllLoaded();

private:
    virtual void OnComplete(assman::cAssetID assetID);
};

namespace Sk8 {

/// The model viewer: the recipes previewed (one ViewerPresEntity each, updated from other threads
/// through PendingUpdates), the files' modification times for reloading, and the pedestrian and
/// marquee skater animations played on them.
class ViewerPresentation : public RenderPresentation
{
    typedef eastl::vector<ViewerPresEntity *,eastl::allocator> ViewerPresEntities;
    typedef eastl::map<eastl::basic_string<char,eastl::allocator>,unsigned __int64,eastl::less<eastl::basic_string<char,eastl::allocator> >,eastl::allocator> ViewerPresEntitiesModifTimes;
public:
    enum
    {
        maxModelParts = 20,
        numBones = 74,
    };

    /// A queued recipe update: recipe and type, transform, command.
    struct PendingUpdates
    {
        Schema::CharacterSchema *mRecipe;
        int mRecipeType;
        rw::math::vpu::Matrix44 mTransformation;
        int mCommand;
    };

    /// An entity at the origin that ignores moves: what the viewer's animations are played for.
    class DummyEntity : public Entity
    {
    public:
        virtual rw::math::vpu::Vector3 GetPosition() const { return rw::math::vpu::GetVector3_Zero(); }                   // 0x82DF2CA8
        virtual rw::math::vpu::Matrix44Affine GetTransform() const { return rw::math::vpu::GetMatrix44Affine_Identity(); } // 0x82DF2CB8
        virtual void SetPosition(const rw::math::vpu::Vector3 &pos) {}                                                     // 0x82DF2D18
        virtual void SetTransform(const rw::math::vpu::Matrix44Affine &transform) {}                                       // 0x82DF2D20
        virtual void Reload() {}                                                                                            // 0x82DF2D28

        int GetPlayerID();
    };

    /// An animation of the viewer: the animation, its hierarchy, playback data, bind pose and the
    /// dummy entity it plays on.
    class ViewerAnim
    {
    public:
        Anim::cCACAnim *mAnim;
        const Anim::HierarchyData *mAnimHierarchy;
        Anim::PlaybackData *mPlaybackData;
        xcore::XVectorPtr<AnimCmdSys::SQTExt> mBindPoseSQTs;
        ViewerPresentation::DummyEntity mHmmm;
    };

private:
    eastl::vector<ViewerPresEntity *,eastl::allocator> mPresEntities;
    eastl::map<eastl::basic_string<char,eastl::allocator>,unsigned __int64,eastl::less<eastl::basic_string<char,eastl::allocator> >,eastl::allocator> mModifTimes;
    EA::Thread::Mutex mPendingUpdateMutex;
    eastl::vector<ViewerPresentation::PendingUpdates,eastl::allocator> mPendingUpdates;
    rw::core::filesys::DirectoryEntry m_directory_entry;
    rw::math::vpu::Matrix44 *mPoseBuffer[1];
    ViewerPresentation::ViewerAnim mMarqueeAnim;
    ViewerPresentation::ViewerAnim mLwAnim;
    ViewerPresentation::ViewerAnim *mCurrentAnim;

public:
    ViewerPresentation();

    virtual ~ViewerPresentation();

    void Update();

    void UpdateRecipe(Schema::CharacterSchema *recipe, int type, rw::math::vpu::Matrix44 trans, int command);

    void Flush();

    void Load();

private:
    void UnloadCurrentBatch();

    void LoadNextBatch();

    void FirstTimePreviewerAnimInit(ViewerPresentation::ViewerAnim &anim, const char *db_name, const char *db_filename, const char *rig_name, const char *playback_data_name, const char *anim_name);

    void PreviewerUpdate();
};

} // namespace Sk8

void CatUpdate();

extern bool first_time;
extern PreviewMarqueeAssetsLoaded assestsLoaded;

#endif // PRESENTATION_VIEWER_VIEWERPRESENTATION_H
