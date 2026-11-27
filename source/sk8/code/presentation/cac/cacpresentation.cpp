// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::CACPresentation: the create-a-character presentation entities, their queued recipe updates,
/// deletions, model changes and morphs, the snapshot render and the recorded CaC skater poses.

#include "cacpresentation.h"

#include "cacpresentity.h"
#include "cacringpresentity.h"
#include "anim/animtree/animproperty.h"
#include "anim/skaternames.h"
#include "assets/gameassetmanager.h"
#include "assman/asset.h"
#include "fe/fe.h"
#include "generated/eventsys/messages/cmsgsnapshotcomplete.h"
#include "interfaces/ianimatable.h"
#include "presentation/presentation.h"
#include "util/ptrutil.h"

#include <string.h>

static cVarBoolRef kbDrawDebugCaCSnapshot("Render_CAC", "kbDrawDebugCaCSnapshot", "Draw Debug CAC Snapshot", false, NULL);
static cVarBoolRef cv_DrawCACSkeleton("Animation", "cv_DrawCACSkeleton", "Draw CAC skeleton", false, NULL);

// Size of the vertex buffer DebugDrawCAC draws the bone lines from (two vertices per bone).
#define kMaxDrawVerts 1000
// Bones of a create-a-character skater: the size of a pose buffer and of a CACData pose.
#define NUM_CAC_BONES 155

namespace Sk8 {

/**
  \brief Adds the presentation to the front end scene view and allocates the pose buffer the CaC
         entities are drawn with.
*/
// 0x82E0E2C0
CACPresentation::CACPresentation()
: mPendingUpdateMutex(NULL, true),
  mPendingDeleteMutex(NULL, true),
  mPendingModelsChangingMutex(NULL, true),
  mTakeSnapshot(false)
{
    AddRenderView(&Render::RenderMan::Get()->GetRenderView(Render::eFESceneView));
    mPoseBuffer[0] = new (kMemCategory_CAC, "CAC posebuffer...", EA::Allocator::MEM_PERM) rw::math::vpu::Matrix44[NUM_CAC_BONES];
    m_ModelChangingRecipeID = 0ULL;
}

// 0x82E066B0
CACPresentation::~CACPresentation()
{
    delete[] mPoseBuffer[0];
}

/**
  \brief A recipe this presentation listens to is being deleted: queues the removal of its entity
         for Update (called from the thread that deletes it).
  \param schemaID  The recipe.
*/
// 0x82E28658
void CACPresentation::SchemaDeleted(assman::cAssetID schemaID)
{
    mPendingDeleteMutex.Lock();
    mPendingDeletes.push_back(schemaID);
    mPendingDeleteMutex.Unlock();
}

/**
  \brief The models of a recipe are changing: keeps the recipe and the instances added and removed
         for Update, which rebuilds the entity's blend jobs.
  \param schemaID               The recipe.
  \param addedTInstances        The instances added (second: nonzero for an instance to skip).
  \param toBeRemovedTInstances  The instances removed (likewise).
*/
// 0x82E2D9B8
void CACPresentation::SchemaModelsChanging(assman::cAssetID schemaID, xcore::xvector<eastl::pair<pegasus::tInstance *,unsigned char>,38,0> &addedTInstances, xcore::xvector<eastl::pair<pegasus::tInstance *,unsigned char>,38,0> &toBeRemovedTInstances)
{
    mPendingModelsChangingMutex.Lock();
    m_addedTInstances = addedTInstances;
    m_toBeRemovedTInstances = toBeRemovedTInstances;
    m_ModelChangingRecipeID = schemaID;
    mPendingModelsChangingMutex.Unlock();
}

/**
  \brief Applies what other threads queued, under all three mutexes: deletes the entities of
         deleted recipes (and stops listening to them), passes a recipe's model changes to its
         entity, then creates, re-initializes, places, snapshots and morphs the entities of the
         queued recipe updates.
*/
// 0x82E3AB98
void CACPresentation::Update()
{
    mPendingDeleteMutex.Lock();
    mPendingUpdateMutex.Lock();
    mPendingModelsChangingMutex.Lock();

    if (mPendingDeletes.size() != 0)
    {
        for (eastl::vector<assman::cAssetID,eastl::allocator>::iterator itDelete = mPendingDeletes.begin(); itDelete != mPendingDeletes.end(); ++itDelete)
        {
            CACPresEntities::iterator it = mPresEntities.find(*itDelete);
            if (it != mPresEntities.end())
            {
                SimplePresEntity *presEntity = it->second;
                RmvEntityFrmRenderViews(presEntity, Render::eRenderViewAll);
                delete presEntity;
                mPresEntities.erase(it);
            }

            Schema::CharacterSchema *recipe = SingletonHolder<cGameAssetManager,DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().GetRegistryObject<Schema::CharacterSchema>(*itDelete);
#line 82
            XCORE_ASSERT(recipe != 0);

#line 84
            recipe->Lock(__FILE__, __LINE__);
            recipe->RemoveDeletedListener(this);
            recipe->RemoveModelsChangingListener(this);
            recipe->ListenerDeletedCompleted();
            recipe->Unlock();
        }

        mPendingDeletes.clear();
    }

    if (m_ModelChangingRecipeID != 0 && (m_addedTInstances.size() != 0 || m_toBeRemovedTInstances.size() != 0))
    {
        CACPresEntities::iterator it = mPresEntities.find(m_ModelChangingRecipeID);
        if (it != mPresEntities.end())
        {
            // Only the instances whose flag is clear go to the entity.
            xcore::xvector<pegasus::tInstance *,38,0> addedInstanceList;
            xcore::xvector<pegasus::tInstance *,38,0> removedInstanceList;

            for (unsigned int i = 0; i < m_addedTInstances.size(); ++i)
            {
                if (m_addedTInstances[i].second == 0)
                    addedInstanceList.push_back(m_addedTInstances[i].first);
            }

            for (unsigned int i = 0; i < m_toBeRemovedTInstances.size(); ++i)
            {
                if (m_toBeRemovedTInstances[i].second == 0)
                    removedInstanceList.push_back(m_toBeRemovedTInstances[i].first);
            }

            static_cast<CACPresEntity *>(it->second)->UpdateRecipe(removedInstanceList, addedInstanceList);
        }

        m_ModelChangingRecipeID = 0ULL;
        m_addedTInstances.clear();
        m_toBeRemovedTInstances.clear();

        // Shipped as is: this also runs when the recipe has no entity, through the end node.
        it->second->GetRecipe()->ListenerModelsChangingCompleted();
    }

    if (mPendingUpdates.size() != 0)
    {
        for (eastl::vector<PendingUpdates,eastl::allocator>::iterator it = mPendingUpdates.begin(); it != mPendingUpdates.end(); ++it)
        {
            SimplePresEntity *presEntity;

            CACPresEntities::iterator itCACPresEntities = mPresEntities.find(it->mRecipe->GetAssetID());
            if (itCACPresEntities == mPresEntities.end())
            {
                if (it->mRecipeType == morphRecipe)
                    presEntity = new CACPresEntity();
                else
                    presEntity = new CACRingPresEntity();

                mPresEntities[it->mRecipe->GetAssetID()] = presEntity;

                if ((it->mCommand & updateWithoutRender) == 0)
                    AddEntityToRenderViews(presEntity, Render::eRenderViewAll);

#line 160
                it->mRecipe->Lock(__FILE__, __LINE__);
                if (it->mRecipe != NULL)
                {
                    it->mRecipe->AddDeletedListener(this);
                    it->mRecipe->AddModelsChangingListener(this);
                }
                it->mRecipe->Unlock();
            }
            else
            {
                presEntity = itCACPresEntities->second;
            }

            if ((it->mCommand & updateRecipe) != 0 || (it->mCommand & updateWithoutRender) != 0)
            {
                presEntity->Clear();
                presEntity->Init(it->mRecipe);
                presEntity->BindConstants();
            }

            if ((it->mCommand & updateTrans) != 0 || (it->mCommand & updateRecipe) != 0)
                presEntity->SetLocalToWorldMatrix(it->mTransformation);

            if ((it->mCommand & updateScreenshot) != 0)
            {
#line 186
                XCORE_ASSERT(!mTakeSnapshot);
                mTakeSnapshot = true;
            }

            if ((it->mCommand & updateMorphs) != 0)
            {
                MorphAssets(it->mRecipe->GetAssetID(), it->vBodyMorphInfo);
                MorphAssets(it->mRecipe->GetAssetID(), it->vHeadMorphInfo);
                StartMorphJobs();
            }
        }

        mPendingUpdates.clear();
    }

    mPendingModelsChangingMutex.Unlock();
    mPendingUpdateMutex.Unlock();
    mPendingDeleteMutex.Unlock();
}

/**
  \brief Queues a recipe update for Update (called from other threads).
  \param recipe   The recipe.
  \param type     Its eRecipeType.
  \param trans    Where to show it.
  \param command  Its eCommand update flags.
*/
// 0x82E28738
void CACPresentation::UpdateRecipe(Schema::CharacterSchema *recipe, int type, rw::math::vpu::Matrix44 trans, int command)
{
    mPendingUpdateMutex.Lock();

    PendingUpdates req;
    req.mRecipe = recipe;
    req.mRecipeType = type;
    req.mTransformation = trans;
    req.mCommand = command;
    mPendingUpdates.push_back(req);

    mPendingUpdateMutex.Unlock();
}

/**
  \brief Queues the update of a morph recipe together with its head and body morphs.
  \param recipe           The recipe.
  \param fvMorphInfoHead  The head morph.
  \param fvMorphInfoBody  The body morph.
  \param fTransformation  Where to show it.
  \param command          Its eCommand update flags.
*/
// 0x82E28848
void CACPresentation::AddRecipeAndMorph(Schema::CharacterSchema *recipe, tMorphInfo fvMorphInfoHead, tMorphInfo fvMorphInfoBody, rw::math::vpu::Matrix44 fTransformation, int command)
{
    mPendingUpdateMutex.Lock();

    PendingUpdates req;
    req.mRecipe = recipe;
    req.mRecipeType = morphRecipe;
    req.mTransformation = fTransformation;
    req.mCommand = command;
    req.vBodyMorphInfo = fvMorphInfoBody;
    req.vHeadMorphInfo = fvMorphInfoHead;
    mPendingUpdates.push_back(req);

    mPendingUpdateMutex.Unlock();
}

/**
  \brief Sets the morph of one part slot of a recipe's CaC entity (applied by StartMorphJobs).
  \param assetID     The recipe.
  \param vMorphInfo  The slot and its morph values.
*/
// 0x82E02078
void CACPresentation::MorphAssets(const assman::cAssetID assetID, const tMorphInfo &vMorphInfo)
{
    CACPresEntities::iterator it = mPresEntities.find(assetID);
    if (it != mPresEntities.end())
    {
#line 241
        XCORE_ASSERT(it->second->GetEntityType() == Sk8::eEntTypCAC);
        static_cast<CACPresEntity *>(it->second)->Morph(vMorphInfo);
    }
}

/**
  \brief Starts the head and body morph jobs of every CaC entity that has a morph set.
*/
// 0x82E0E4D8
void CACPresentation::StartMorphJobs()
{
    for (CACPresEntities::iterator it = mPresEntities.begin(); it != mPresEntities.end(); ++it)
    {
        if (it->second->GetEntityType() == eEntTypCAC)
            static_cast<CACPresEntity *>(it->second)->StartMorphJobs();
    }
}

/**
  \brief Finalizes a recipe's CaC entity once its morphs are done.
  \param schemaID  The recipe.
*/
// 0x82E3A3A0
void CACPresentation::FinalizeCAC(const assman::cAssetID schemaID)
{
    CACPresEntities::iterator it = mPresEntities.find(schemaID);
    if (it != mPresEntities.end())
    {
#line 293
        XCORE_ASSERT(it->second->GetEntityType() == Sk8::eEntTypCAC);
        static_cast<CACPresEntity *>(it->second)->Finalize();
    }
}

/**
  \brief Removes every entity from the render views and deletes it.
*/
// 0x82E02128
void CACPresentation::Flush()
{
    for (CACPresEntities::iterator it = mPresEntities.begin(); it != mPresEntities.end(); ++it)
    {
        RmvEntityFrmRenderViews(it->second, Render::eRenderViewAll);
        delete it->second;
    }

    mPresEntities.clear();
}

/**
  \brief Debug draw (cv_DrawCACSkeleton): for each CaC entity, the axes of every bone below the
         root (red x, green y, blue z, 0.05 long) and a light green line from each bone to its
         parent, the bone matrices taken from the entity's pose buffer and inverse bind poses
         with the full skater skeleton.
*/
// 0x82E0E578
void CACPresentation::DebugDrawCAC()
{
    if (cv_DrawCACSkeleton && Presentation::Get() != NULL)
    {
        Anim::PlaybackData *playbackData = Presentation::Get()->GetPlaybackDataManager().GetPlaybackData(Skater::Names::szSkaterFullPlaybackData, 0);
        if (playbackData != NULL)
        {
            const Anim::HierarchyData *hir = playbackData->GetSkeleton();
#line 330
            XCORE_ASSERT(( ( hir->GetNbBones() + 1 ) * 2 ) < kMaxDrawVerts);

            // One pose buffer per CaC entity, in map order.
            rw::math::vpu::Matrix44 **poseBuffer = mPoseBuffer;

            for (CACPresEntities::iterator it = mPresEntities.begin(); it != mPresEntities.end(); ++it)
            {
                if (it->second->GetEntityType() != eEntTypCAC)
                    continue;

                CACPresEntity *cacEntity = static_cast<CACPresEntity *>(it->second);
                const rw::math::vpu::Vector4 vo(0.0f, 0.0f, 0.0f, 1.0f);
                const rw::math::vpu::Vector4 vx(0.05f, 0.0f, 0.0f, 1.0f);
                const rw::math::vpu::Vector4 vy(0.0f, 0.05f, 0.0f, 1.0f);
                const rw::math::vpu::Vector4 vz(0.0f, 0.0f, 0.05f, 1.0f);
                rw::math::vpu::Matrix44 *invBindPose = cacEntity->GetInvBPBuffer();

                if (invBindPose != NULL)
                {
                    rw::math::vpu::Vector4 DrawVerts[kMaxDrawVerts];
                    int vertCount = 0;

                    for (unsigned int bone = 0; bone < hir->GetNbBones(); ++bone)
                    {
                        const int parent = hir->GetParent(bone);
                        if (parent == -1 || parent == 0)
                            continue;

                        rw::math::vpu::Matrix44 boneWorld;
                        rw::math::vpu::Matrix44 parentWorld;
                        boneWorld = rw::math::vpu::Mult(rw::math::vpu::Inverse(invBindPose[bone]), (*poseBuffer)[bone]);
                        parentWorld = rw::math::vpu::Mult(rw::math::vpu::Inverse(invBindPose[parent]), (*poseBuffer)[parent]);

                        DrawVerts[vertCount++] = rw::math::vpu::Vector4(boneWorld.wAxis.mV.x, boneWorld.wAxis.mV.y, boneWorld.wAxis.mV.z, 1.0f);
                        DrawVerts[vertCount++] = rw::math::vpu::Vector4(parentWorld.wAxis.mV.x, parentWorld.wAxis.mV.y, parentWorld.wAxis.mV.z, 1.0f);

                        Render::SimpleDraw::Line(vo, vx, xcore::tRGBA(1.0f, 0.0f, 0.0f, 1.0f), boneWorld).Draw();
                        Render::SimpleDraw::Line(vo, vy, xcore::tRGBA(0.0f, 1.0f, 0.0f, 1.0f), boneWorld).Draw();
                        Render::SimpleDraw::Line(vo, vz, xcore::tRGBA(0.0f, 0.0f, 1.0f, 1.0f), boneWorld).Draw();
                    }

#line 371
                    XCORE_ASSERT(( vertCount % 2 ) == 0);
                    if (vertCount > 0)
                        Render::SimpleDraw::Draw_LineList(vertCount, DrawVerts, xcore::tRGBA(0.7f, 1.0f, 0.7f, 1.0f));
                }

                ++poseBuffer;
            }
        }
    }
}

/**
  \brief Takes the snapshot of the first CaC entity when one was asked for (updateScreenshot) or
         kbDrawDebugCaCSnapshot is on; for an asked snapshot also encodes it as a JPEG and tells
         the front end (cMsgSnapshotComplete). Asserts when there is no CaC entity to take it of,
         unless only the debug draw is on.
*/
// 0x82E176D8
void CACPresentation::Render()
{
    if (mTakeSnapshot || kbDrawDebugCaCSnapshot)
    {
        for (CACPresEntities::iterator it = mPresEntities.begin(); it != mPresEntities.end(); ++it)
        {
            CACPresEntity *cacEntity = static_cast<CACPresEntity *>(it->second);
            if (cacEntity->IsCACPresEntity())
            {
                cacEntity->TakeSnapShot();

                if (mTakeSnapshot)
                {
                    const assman::cAssetID snapshotAssetID = cacEntity->GenerateSnapShotJPEG();
                    cMsgSnapshotComplete msgSnapshotComplete(snapshotAssetID);
                    SingletonHolder<FE::FrontEndManager,DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().GetBroadcaster().SendMsg(msgSnapshotComplete);
                    mTakeSnapshot = false;
                }

                return;
            }
        }

        if (!kbDrawDebugCaCSnapshot)
        {
#line 414
            XCORE_ASSERT(0);
        }
    }
}

/**
  \brief Debug render (kbDrawDebugCaCSnapshot): draws the snapshot of the first CaC entity.
*/
// 0x82E0EAF8
void CACPresentation::DebugRender()
{
    if (kbDrawDebugCaCSnapshot)
    {
        for (CACPresEntities::iterator it = mPresEntities.begin(); it != mPresEntities.end(); ++it)
        {
            CACPresEntity *cacEntity = static_cast<CACPresEntity *>(it->second);
            if (cacEntity->IsCACPresEntity())
            {
                cacEntity->DebugRenderSnapShot();
                return;
            }
        }
    }
}

/**
  \brief Records the CaC skaters for replays: the character count, then per character its player
         ID and the NUM_CAC_BONES bone matrices of its pose buffer (identity bones while its
         animation is not playing). Nothing is recorded while CaC animation is off.
  \param provider  The data provider the frame goes to.
  \param obj_      The CaC manager.
*/
// 0x82E0EBA0
void CACPresentation::DoSubmit(DataSystem::DataProvider *provider, const FE::CaCManager *obj_) const
{
#line 441
    PROFILE_FUNCTION();
    XCORE_ASSERT(obj_);

    if (obj_->AnimationEnabled())
    {
        CACData CACCharacterData[1];
        unsigned int count = obj_->GetCount();

        for (unsigned int i = 0; i < count; ++i)
        {
            const Sk8::Entity *entity = obj_->GetEntity(i);
            const Anim::IAnimatable *animatable = UCOM::QueryInterface<Anim::IAnimatable>(entity);
#line 455
            XCORE_ASSERT(animatable);

            CACCharacterData[i].characterIndex = entity->GetPlayerID();

            const unsigned int boneCount = animatable->GetNbBones();
#line 462
            XCORE_ASSERT(boneCount == NUM_CAC_BONES);

            const rw::math::vpu::Matrix44Affine *bones = animatable->GetPoseBuffer().GetBuffer();
            if (animatable->GetAnimProp()->mIsPlaying)
            {
#line 482
                PROFILE_SCOPE(QuatCompress);
                for (unsigned int bone = 0; bone < boneCount; ++bone)
                    CACCharacterData[i].pose[bone] = bones[bone];
            }
            else
            {
                for (unsigned int bone = 0; bone < boneCount; ++bone)
                    CACCharacterData[i].pose[bone].SetIdentity();
            }
        }

        provider->SubmitValue(count);
        provider->SubmitArray(CACCharacterData, count);
    }
}

/**
  \brief Restores the recorded CaC skater poses into the pose buffers and points every CaC
         entity at them.
  \param restoredata  The recorded frames (the first one is used).
  \param percent      The position between the frames (unused).
*/
// 0x82E021E8
void CACPresentation::DoRestore(const DataSystem::IRestoreable::RestoreData &restoredata, float percent)
{
    const void *data = restoredata.mRestoreDataContainer[0].pdata;
    const unsigned int count = *PtrUtil::GetPtr<unsigned int>(data, 1);
#line 532
    XCORE_ASSERT(count);
    if (count == 0)
        return;

    const CACData *CACCharacterData = PtrUtil::GetPtr<CACData>(data, count);

    if (CACCharacterData != NULL)
    {
        for (unsigned int i = 0; i < count; ++i)
        {
            // The recorded affine bones are copied as they are into the 4x4 pose buffer.
            rw::math::vpu::Matrix44 *dst = mPoseBuffer[i];
            const rw::math::vpu::Matrix44Affine *src = CACCharacterData[i].pose;
            for (unsigned int bone = NUM_CAC_BONES; bone != 0; --bone)
                *dst++ = reinterpret_cast<const rw::math::vpu::Matrix44 &>(*src++);
        }

        for (CACPresEntities::iterator it = mPresEntities.begin(); it != mPresEntities.end(); ++it)
        {
            if (it->second->GetEntityType() == eEntTypCAC)
                it->second->poseBuffer = mPoseBuffer[0];
        }
    }
}

} // namespace Sk8
