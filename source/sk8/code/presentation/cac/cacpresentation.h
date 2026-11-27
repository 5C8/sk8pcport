// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::CACPresentation: the presentation of the create-a-character skaters (their entities,
/// recipe updates, morphs and the pose data recorded for replays).

#ifndef PRESENTATION_CAC_CACPRESENTATION_H
#define PRESENTATION_CAC_CACPRESENTATION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "dataman/irestoreable.h"
#include "fe/cac/cacmanager.h"
#include "presentation/renderpresentation.h"

namespace DataSystem {

class DataProvider;

} // namespace DataSystem

namespace Sk8 {

class SimplePresEntity;
template <typename T>
class PresentationObj;

/// Presentation of the create-a-character (CaC) skaters: one SimplePresEntity per character recipe,
/// the recipe updates, deletions and model changes queued from other threads (each under its
/// mutex), the head/body morph jobs, and the poses submitted to the data system.
class CACPresentation : public RenderPresentation, public Schema::ISchemaDeletedListener, public Schema::ISchemaModelsChangingListener
{
    friend class PresentationObj<CACPresentation>;

    typedef FE::CaCManager SourceObject;
    typedef eastl::map<assman::cAssetID,SimplePresEntity *,eastl::less<assman::cAssetID>,eastl::allocator> CACPresEntities;
public:
    enum
    {
        maxModelParts = 20,
    };

    /// A queued recipe update: the recipe and its type, the transform, the command and the head and
    /// body morphs.
    struct PendingUpdates
    {
        Schema::CharacterSchema *mRecipe;
        int mRecipeType;
        rw::math::vpu::Matrix44 mTransformation;
        int mCommand;
        tMorphInfo vHeadMorphInfo;
        tMorphInfo vBodyMorphInfo;
    };

    /// The data submitted per character: its index and its bone poses.
    struct CACData
    {
        int characterIndex;
        rw::math::vpu::Matrix44Affine pose[155];
    };

private:
    eastl::map<assman::cAssetID,SimplePresEntity *,eastl::less<assman::cAssetID>,eastl::allocator> mPresEntities;
    EA::Thread::Mutex mPendingUpdateMutex;
    EA::Thread::Mutex mPendingDeleteMutex;
    EA::Thread::Mutex mPendingModelsChangingMutex;
    eastl::vector<CACPresentation::PendingUpdates,eastl::allocator> mPendingUpdates;
    eastl::vector<assman::cAssetID,eastl::allocator> mPendingDeletes;
    assman::cAssetID m_ModelChangingRecipeID;
    xcore::xvector<eastl::pair<pegasus::tInstance *,unsigned char>,38,0> m_addedTInstances;
    xcore::xvector<eastl::pair<pegasus::tInstance *,unsigned char>,38,0> m_toBeRemovedTInstances;
    rw::math::vpu::Matrix44 *mPoseBuffer[1];
    bool mTakeSnapshot;

    // 0x82E48130
    unsigned int GetMaxBufferSize() const
    {
        return 19872;
    }

    void DoSubmit(DataSystem::DataProvider *provider, const FE::CaCManager *obj_) const;

    void DoRestore(const DataSystem::IRestoreable::RestoreData &restoredata, float percent);

public:
    CACPresentation();

    virtual ~CACPresentation();

    void DebugDrawCAC();

    void Update();

    void UpdateRecipe(Schema::CharacterSchema *recipe, int type, rw::math::vpu::Matrix44 trans, int command);

    void AddRecipeAndMorph(Schema::CharacterSchema *recipe, tMorphInfo fvMorphInfoHead, tMorphInfo fvMorphInfoBody, rw::math::vpu::Matrix44 fTransformation, int command);

    virtual void SchemaDeleted(assman::cAssetID schemaID);

    virtual void SchemaModelsChanging(assman::cAssetID schemaID, xcore::xvector<eastl::pair<pegasus::tInstance *,unsigned char>,38,0> &addedTInstances, xcore::xvector<eastl::pair<pegasus::tInstance *,unsigned char>,38,0> &toBeRemovedTInstances);

    void MorphAssets(const assman::cAssetID assetID, const tMorphInfo &vMorphInfo);

    void FinalizeCAC(const assman::cAssetID schemaID);

    void Render();

    void DebugRender();

    void StartMorphJobs();

    void Flush();
};

} // namespace Sk8

#endif // PRESENTATION_CAC_CACPRESENTATION_H
