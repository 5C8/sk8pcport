// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::ViewerPresentation: the model viewer, which loads the recipes of a character category in
/// batches of ten and plays the pedestrian or the marquee skater animation on them.

#include "viewerpresentation.h"

#include "viewerpresentity.h"
#include "presentation/livingworld/livingworldpresentationtypes.h"
#include "animcmd/animcommandsystem.h"
#line 11
#include "anim/animcmd/animsys.h"
#include "anim/animtree/addsqt.h"
#include "anim/animtree/animationevalparams.h"
#include "anim/animtree/pose.h"
#include "anim/database.h"
#include "anim/databasemanager.h"
#include "anim/playbackdata.h"
#include "be/be.h"
#include "be/be_game.h"
#include "entity/cacanim.h"
#include "generated/eventsys/messages/cmsgrendercharacter.h"
#include "presentation/presentation.h"
#include "recipes/schemamanager.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/fileloader.h"
#include "xcore/impl/xallocator.h"

#include <stdio.h>
#include <string.h>

/// Whether PreviewerUpdate still has to set up the two viewer animations.
bool first_time = true;

static cVarBoolRef kPreviewerFlush("Previewer", "kPreviewerFlush", "Flush", false, NULL);
static cVarBoolRef kPreviewerLoadNextBatch("Previewer", "kPreviewerLoadNextBatch", "Load Next Batch", false, NULL);
static cVarBoolRef kPreviewerLoad("Previewer", "kPreviewerLoad", "Load", false, NULL);
static cVarEnumRef kPreviewerCategory("Previewer", "kPreviewerCategory", "Category", 0, "marquee,livingworld,test", CatUpdate);
static cVarBoolRef cvAnimationBindPoseOnly("Previewer", "cvAnimationBindPoseOnly", "Animation BindPose Only", true, NULL);

/// The asset callback of the batch being loaded.
PreviewMarqueeAssetsLoaded assestsLoaded;

/**
  \brief kPreviewerCategory's update callback: makes the chosen category (marquee or living world)
         the back end's character category ("test" leaves it as it is).
*/
// 0x82DF2C10
void CatUpdate()
{
    Sk8::BE::GameBackEnd *gameBackEnd = static_cast<Sk8::BE::GameBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_GAME));

    if (kPreviewerCategory == 0)
        gameBackEnd->SetCharacterCategory(Schema::CharacterSchema::Category_Marquee);
    else if (kPreviewerCategory == 1)
        gameBackEnd->SetCharacterCategory(Schema::CharacterSchema::Category_LivingWorld);
}

namespace Sk8 {

/**
  \brief Adds the presentation to the scene and front end render views and allocates the pose
         buffer.
*/
// 0x82E37418
ViewerPresentation::ViewerPresentation()
{
    AddRenderView(&Render::RenderMan::Get()->GetRenderView(Render::eSceneView));
    AddRenderView(&Render::RenderMan::Get()->GetRenderView(Render::eFESceneView));
    mPoseBuffer[0] = new (kMemCategory_CAC, "CAC posebuffer...", EA::Allocator::MEM_PERM) rw::math::vpu::Matrix44[numBones];
}

// 0x82E33398
ViewerPresentation::~ViewerPresentation()
{
    delete[] mPoseBuffer[0];
}

} // namespace Sk8

// 0x82DF2DA0
PreviewMarqueeAssetsLoaded::PreviewMarqueeAssetsLoaded()
: mIsMarquee(true),
  mOccurenceCount(0),
  mNumRequests(0),
  mAllLoaded(true)
{
}

// 0x82DF2DD8
bool PreviewMarqueeAssetsLoaded::AllLoaded()
{
    return mAllLoaded;
}

/**
  \brief A recipe of the batch has loaded: has the presentation render it, the batch laid out on a
         grid of four columns (1.05 apart for marquee skaters, 3 for pedestrians); counts the
         request as done.
  \param assetID  The recipe (kNullAssetID when it failed to load).
*/
// 0x82E06878
void PreviewMarqueeAssetsLoaded::OnComplete(assman::cAssetID assetID)
{
    if (assetID != assman::kNullAssetID)
    {
        if (mIsMarquee)
        {
            const float row = static_cast<float>(mOccurenceCount / 4 - 2.0);
            const float column = static_cast<float>(mOccurenceCount % 4 - 2.0);
            cMsgRenderCharacter render_msg(assetID, Sk8::stdRecipe, rw::math::vpu::Matrix44FromTranslation(rw::math::vpu::Vector3(static_cast<float>(row * 1.05), 0.0f, static_cast<float>(column * 1.05))), Sk8::updateRecipe);
            Sk8::Presentation::Get()->GetBroadcaster().SendMsg(render_msg);
        }
        else
        {
            const float row = static_cast<float>(mOccurenceCount / 4 - 2.0);
            const float column = static_cast<float>(mOccurenceCount % 4 - 2.0);
            cMsgRenderCharacter render_msg(assetID, Sk8::stdRecipe, rw::math::vpu::Matrix44FromTranslation(rw::math::vpu::Vector3(row * 3.0f, 0.0f, column * 3.0f)), Sk8::updateRecipe);
            Sk8::Presentation::Get()->GetBroadcaster().SendMsg(render_msg);
        }

        ++mOccurenceCount;
    }

    if (--mNumRequests == 0)
        mAllLoaded = true;
}

namespace Sk8 {

/**
  \brief Creates an entity for each queued recipe update and adds it to the render views, poses
         the entities (PreviewerUpdate), then runs the commands the Previewer console variables
         ask for: Flush, Load (once the batch has loaded and none of it is shown) and Load Next
         Batch.
*/
// 0x82E33450
void ViewerPresentation::Update()
{
    mPendingUpdateMutex.Lock();

    if (mPendingUpdates.size() != 0)
    {
        for (eastl::vector<PendingUpdates,eastl::allocator>::iterator it = mPendingUpdates.begin(); it != mPendingUpdates.end(); ++it)
        {
            ViewerPresEntity *entity = new ViewerPresEntity();
            entity->Clear();
            entity->Init(it->mRecipe);
            if (entity->mMarqueeType)
                entity->m_animation_db_name = "CACAnimationDB";
            else
                entity->m_animation_db_name = "FullPedestrian";
            entity->BindConstants();
            entity->SetLocalToWorldMatrix(it->mTransformation);
            mPresEntities.push_back(entity);
            AddEntityToRenderViews(entity, Render::eRenderViewAll);
        }

        mPendingUpdates.clear();
    }

    PreviewerUpdate();

    if (kPreviewerFlush)
    {
        if (assestsLoaded.mAllLoaded)
            Flush();
        kPreviewerFlush.Set(false);
    }

    if (kPreviewerLoad)
    {
        if (assestsLoaded.mAllLoaded && assestsLoaded.mOccurenceCount == 0)
            LoadNextBatch();
        kPreviewerLoad.Set(false);
    }

    if (kPreviewerLoadNextBatch)
    {
        UnloadCurrentBatch();
        LoadNextBatch();
        kPreviewerLoadNextBatch.Set(false);
    }

    mPendingUpdateMutex.Unlock();
}

/**
  \brief Requests the unload of every recipe shown, then removes their entities (Flush).
*/
// 0x82E06B90
void ViewerPresentation::UnloadCurrentBatch()
{
    for (unsigned int i = 0; i < mPresEntities.size(); ++i)
    {
        Schema::CharacterSchema *recipe = mPresEntities[i]->GetRecipe();
        SingletonHolder<SchemaManager,DynamicMemorySingletonTypeTraits<SchemaManager> >::Get().RequestUnload(recipe, NULL);
    }

    Flush();
}

/**
  \brief Requests the next (up to) ten recipes of the back end's character category, read from
         data\\content\\recipe\\<category>\\*.xml; assestsLoaded counts them in.
*/
// 0x82E02788
void ViewerPresentation::LoadNextBatch()
{
    char fileName[256];
    char folder[256];

    const Schema::CharacterSchema::Category category = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetCharacterCategory();
    assestsLoaded.mAllLoaded = false;

    if (category == Schema::CharacterSchema::Category_Marquee)
    {
        kPreviewerCategory.Set(0);
        assestsLoaded.mIsMarquee = true;
    }
    else if (category == Schema::CharacterSchema::Category_LivingWorld)
    {
        kPreviewerCategory.Set(1);
        assestsLoaded.mIsMarquee = false;
    }
    else
    {
        kPreviewerCategory.Set(2);
        assestsLoaded.mIsMarquee = true;
    }

    // The directory stays open between batches: each batch goes on from the file the last one
    // stopped at.
    if (!m_directory_entry.IsValid())
    {
        sprintf(folder, "%s%s", "data\\content\\recipe\\", Schema::CharacterSchema::GetCategoryString(category));
        m_directory_entry.OpenDirectory(folder, "*.xml");
    }

    for (unsigned int i = 0; i < 10 && m_directory_entry.IsValid(); ++i)
    {
        sprintf(fileName, "%s", m_directory_entry.GetName());

        // The schema name is the file name without its directory and extension.
        int length = 0;
        char *schemaName = fileName;
        while (fileName[length] != '\0')
        {
            if (fileName[length] == '.')
                break;
            ++length;
            if (fileName[length] == '\\')
                schemaName = &fileName[length + 1];
        }
        fileName[length] = '\0';

        SingletonHolder<SchemaManager,DynamicMemorySingletonTypeTraits<SchemaManager> >::Get().LoadSchemaFromFile(schemaName, category, NULL, &assestsLoaded, kMemCategory_CharUnknown, NULL, Schema::CharacterSchema::CloneType_NoClone);
        ++assestsLoaded.mNumRequests;
        m_directory_entry.GetNextFile();
    }
}

/**
  \brief Advances the two viewer animations by a frame and poses each entity with the one of its
         kind (marquee skater or pedestrian): the entity's recipe names the bind pose to apply the
         animation to (the rig's default pose when the database has none of that name); with
         cvAnimationBindPoseOnly the bind pose alone is evaluated. The result is copied to the
         entity's pose buffer (allocated on first use). The first call sets the animations up.
*/
// 0x82E2DA38 (#line: the asserts report lines 265 and 316, as in the binary)
void ViewerPresentation::PreviewerUpdate()
{
    if (first_time)
    {
        FirstTimePreviewerAnimInit(mLwAnim, "FullPedestrian", "data\\anim/pedestriansDB.abin", "Pedestrian_rig_Tpose",
                                   "pedestrian", "NPC_CONV_STND_CELL_0_CYC");
        FirstTimePreviewerAnimInit(mMarqueeAnim, "CACAnimationDB", "data\\anim/CACAnimationDB.abin", "CACbindpose", "CACSkater", "Calastenics_new");
        first_time = false;
    }

    // A fixed 60 Hz step for both animations, whether or not an entity of their kind is shown.
    mMarqueeAnim.mAnim->AddTime(0.016f);
    mLwAnim.mAnim->AddTime(0.016f);

    // Marquee skaters and pedestrians take the same steps, each kind with its own animation.
    ViewerPresEntities::iterator itEnd = mPresEntities.end();
    for (ViewerPresEntities::iterator it = mPresEntities.begin(); it != itEnd; ++it)
    {
        if ((*it)->mMarqueeType)
        {
            if ((*it)->poseBuffer == NULL)
            {
                (*it)->poseBuffer = new (kMemCategory_FE, "CACCharacterManager::cCACAnim", EA::Allocator::MEM_PERM) rw::math::vpu::Matrix44[mMarqueeAnim.mAnim->GetNumBones()];
            }

            // The recipe's schema names its bind pose; the CAC skater's bind pose stands in when the
            // database has no pose of that name.
            const char *schemaName = (*it)->GetRecipe()->GetSchemaName();
            const Anim::DataHeaderSt *BP = mMarqueeAnim.mPlaybackData->GetPose(schemaName);
            if (BP == NULL)
                BP = mMarqueeAnim.mPlaybackData->GetPose("CACbindpose");
#line 265
            XCORE_ASSERT(BP);
            mMarqueeAnim.mAnim->SetBindPoseHdr(BP);

            // The tree's base node adds the animation to its pose operand: the bind pose the
            // animation is applied to.
            Anim::AnimTree::AddSQT *baseAnim = static_cast<Anim::AnimTree::AddSQT *>(mMarqueeAnim.mAnim->GetBaseAnim());
            if (baseAnim != NULL)
            {
                Anim::AnimTree::Pose *bindPoseNode = static_cast<Anim::AnimTree::Pose *>(baseAnim->GetPoseOperand());
                bindPoseNode->Init(BP);

                AnimCmdSys::AnimCommandSystem *ACS = mMarqueeAnim.mPlaybackData->GetAnimCommandSystem();

                ACS->BeginCommandSet();

                if (!cvAnimationBindPoseOnly)
                {
                    mMarqueeAnim.mAnim->EvalCurrAnimWithPoseBuffer(mMarqueeAnim.mPlaybackData, mMarqueeAnim.mAnim->GetPoseBuffer().GetBuffer(), it == mPresEntities.begin());
                }
                else
                {
                    ACS->BeginCommands();
                    Anim::AnimTree::tAnimationEvalParams params(ACS, mMarqueeAnim.mPlaybackData->GetFetchSys(), false, AnimCmdSys::FETCHFRAME, 0.0f);
                    bindPoseNode->Eval(params, true);
                    ACS->Pose();
                    ACS->ExtractMatrix(mMarqueeAnim.mAnim->GetPoseBuffer().GetBuffer());
                    ACS->EndCommands();
                }

                ACS->EndCommandSet();
                ACS->Sync();
                memcpy((*it)->poseBuffer, mMarqueeAnim.mAnim->GetPoseBuffer().GetBuffer(), mMarqueeAnim.mAnim->GetNumBones() * sizeof(rw::math::vpu::Matrix44));
            }
        }
        else
        {
            if ((*it)->poseBuffer == NULL)
            {
                (*it)->poseBuffer = new (kMemCategory_FE, "CACCharacterManager::cCACAnim", EA::Allocator::MEM_PERM) rw::math::vpu::Matrix44[mLwAnim.mAnim->GetNumBones()];
            }

            // The living world rig's T pose stands in for a recipe without a bind pose of its own.
            const char *schemaName = (*it)->GetRecipe()->GetSchemaName();
            const Anim::DataHeaderSt *BP = mLwAnim.mPlaybackData->GetPose(schemaName);
            if (BP == NULL)
                BP = mLwAnim.mPlaybackData->GetPose("Pedestrian_rig_Tpose");
#line 316
            XCORE_ASSERT(BP);
            mLwAnim.mAnim->SetBindPoseHdr(BP);

            Anim::AnimTree::AddSQT *baseAnim = static_cast<Anim::AnimTree::AddSQT *>(mLwAnim.mAnim->GetBaseAnim());
            if (baseAnim != NULL)
            {
                Anim::AnimTree::Pose *bindPoseNode = static_cast<Anim::AnimTree::Pose *>(baseAnim->GetPoseOperand());
                bindPoseNode->Init(BP);

                AnimCmdSys::AnimCommandSystem *ACS = mLwAnim.mPlaybackData->GetAnimCommandSystem();

                ACS->BeginCommandSet();

                if (!cvAnimationBindPoseOnly)
                {
                    mLwAnim.mAnim->EvalCurrAnimWithPoseBuffer(mLwAnim.mPlaybackData, mLwAnim.mAnim->GetPoseBuffer().GetBuffer(), it == mPresEntities.begin());
                }
                else
                {
                    ACS->BeginCommands();
                    Anim::AnimTree::tAnimationEvalParams params(ACS, mLwAnim.mPlaybackData->GetFetchSys(), false, AnimCmdSys::FETCHFRAME, 0.0f);
                    bindPoseNode->Eval(params, true);
                    ACS->Pose();
                    // The binary extracts into the marquee animation's buffer here too, so the
                    // copy below takes the pedestrian buffer's earlier contents.
                    ACS->ExtractMatrix(mMarqueeAnim.mAnim->GetPoseBuffer().GetBuffer());
                    ACS->EndCommands();
                }

                ACS->EndCommandSet();
                ACS->Sync();
                memcpy((*it)->poseBuffer, mLwAnim.mAnim->GetPoseBuffer().GetBuffer(), mLwAnim.mAnim->GetNumBones() * sizeof(rw::math::vpu::Matrix44));
            }
        }
    }
}

/**
  \brief Sets up one viewer animation: the animation database (loaded from db_filename unless
         the database manager has it already), a playback data with its own animation command
         system, the bind pose SQTs, and the animation itself, playing anim_name on the dummy
         entity.
  \param anim          The viewer animation to set up.
  \param db_name  The animation database's name.
  \param db_filename  The file it is loaded from.
  \param rig_name  The rig's bind pose (also the animation's rig name).
  \param playback_data_name The animation's playback data name.
  \param anim_name      The animation to play.
*/
// 0x82E29B80
void ViewerPresentation::FirstTimePreviewerAnimInit(ViewerPresentation::ViewerAnim &anim, const char *db_name, const char *db_filename, const char *rig_name, const char *playback_data_name, const char *anim_name)
{
    typedef SingletonHolder<Anim::DataBaseManager,DynamicMemorySingletonTypeTraits<Anim::DataBaseManager> > DataBaseManagerHolder;
    typedef SingletonHolder<xcore::XAllocator,StaticMemorySingletonTypeTraits<xcore::XAllocator> > XAllocatorHolder;
    typedef SingletonHolder<xcore::FileLoader,DynamicMemorySingletonTypeTraits<xcore::FileLoader> > FileLoaderHolder;

    const Anim::DataBase *db = DataBaseManagerHolder::Get().GetDataBase(db_name);
    if (db == NULL)
    {
        xcore::XAllocator &xallocator = XAllocatorHolder::Get();
        xcore::FileLoader &fileLoader = FileLoaderHolder::Get();
        void *buffer = fileLoader.SyncLoad(db_filename, NULL, EA::Allocator::MEM_PERM, 16, &xallocator.GetCoreAllocator(kMemCategory_Anim));
        Anim::DataBase *newDB = new Anim::DataBase(DataBaseManagerHolder::Get());
        db = newDB;
        newDB->SetDBContent(buffer, Anim::DataBase::E_DELETE);
    }

    anim.mPlaybackData = new Anim::PlaybackData(Presentation::Get()->GetPlaybackDataManager(), FE::kCACPlaybackDataName, 0);
    anim.mAnimHierarchy = db->GetHierarchy();

    AnimCmdSys::ACSParams params;
    params.SetSQTMatrixMaximums(2, 2, 5, 1, 2);
    params.SetSQTMatrixDefaultAverages();
    params.MaxNBlendCommandsPerAnimEntity = 0;
    params.mode = AnimCmdSys::IMMEDIATE;
    params.fetchmode = AnimCmdSys::FETCHBLEND;
    params.category = AnimCmdSys::JOB_CATEGORY_1;

    Anim::AnimCmd::FetchSys *fSys;
    anim.mPlaybackData->SetAnimCommandSystem(Presentation::Get()->GetACSManager().NewACS(DataBaseManagerHolder::Get(), "CACAcs", anim.mAnimHierarchy, fSys, 1, params, 0.5f, true, 0));
    anim.mPlaybackData->SetFetchSys(fSys);
    anim.mPlaybackData->SetSkeleton(anim.mAnimHierarchy);
    anim.mPlaybackData->GetDBList().push_back(db);

    anim.mBindPoseSQTs = XAllocatorHolder::Get().GetVectorAllocator(kMemCategory_CAC).AllocVectorPtr<AnimCmdSys::SQTExt>(anim.mAnimHierarchy->GetNbBones(), "CACManager::mBindPoseSQTs");

    const Anim::DataHeaderSt *bindPose = db->GetPose(rig_name);
    fSys->GetSQTsForPose(fSys->GetPoseGuid(bindPose), anim.mBindPoseSQTs);

    anim.mAnim = new (kMemCategory_CAC, "CACCharacterManager::cCACAnim", EA::Allocator::MEM_PERM) Anim::cCACAnim(&anim.mHmmm, anim.mBindPoseSQTs.GetPtr(), true, rig_name, playback_data_name);
    anim.mAnim->SetBindPoseHdr(bindPose);
    anim.mAnim->PlayAnim(anim_name, 1.0f, 0.0f);
}

/**
  \brief Queues a recipe update for Update (called from other threads).
  \param recipe   The recipe.
  \param type     Its eRecipeType.
  \param trans    Where to show it.
  \param command  Its eCommand update flags.
*/
// 0x82E2C0C0
void ViewerPresentation::UpdateRecipe(Schema::CharacterSchema *recipe, int type, rw::math::vpu::Matrix44 trans, int command)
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
  \brief Removes every entity from the render views and deletes it.
*/
// 0x82E029B0
void ViewerPresentation::Flush()
{
    ViewerPresEntities::iterator itEnd = mPresEntities.end();
    for (ViewerPresEntities::iterator it = mPresEntities.begin(); it != itEnd; ++it)
    {
        RmvEntityFrmRenderViews(*it, Render::eRenderViewAll);
        delete *it;
    }

    mPresEntities.clear();
    assestsLoaded.mOccurenceCount = 0;
}

// 0x82E02A50
void ViewerPresentation::Load()
{
    LoadNextBatch();
}

} // namespace Sk8
