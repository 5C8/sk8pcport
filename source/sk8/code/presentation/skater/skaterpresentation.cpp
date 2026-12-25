// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::SkaterPresentation: the skaters of the presentation. Submits each skater's state and its
/// compressed pose to the data system, and on restore rebuilds the skaters' render models from
/// their recipes, blends their poses between the recorded frames and updates the models.
#include "skaterpresentation.h"

#include "skaterpresentity.h"
#include "ai/skater/aiskatermanager.h"
#include "anim/animcmd/animsys.h"
#include "anim/database.h"
#include "anim/databasemanager.h"
#include "anim/skateranim.h"
#include "anim/skaternames.h"
#include "assets/gameassetmanager.h"
#include "be/be_players.h"
#include "fe/cac/cacmanager.h"
#include "ghost/ghost.h"
#include "physics/output/data/physout_skateboardmotion.h"
#include "physics/output/data/physout_skeleton.h"
#include "physics/output/data/physout_state.h"
#include "rw/math/vpu/detail/quaternion_operation_platform_inline.h"
#include "scene/icharacteranimsaver.h"
#include "scene/scenemanager.h"
#include "util/globalattributecollection.h"

#include <string.h>
#include <xboxmath.h>

typedef SingletonHolder<Anim::DataBaseManager, DynamicMemorySingletonTypeTraits<Anim::DataBaseManager> > TheDataBaseManager;
typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > TheGameAssetManager;
typedef SingletonHolder<Sk8::Scene::SceneManager, DynamicMemorySingletonTypeTraits<Sk8::Scene::SceneManager> > TheSceneManager;
typedef SingletonHolder<Sk8::FE::CaCManager, DynamicMemorySingletonTypeTraits<Sk8::FE::CaCManager> > TheCaCManager;
typedef SingletonHolder<Sk8::GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<Sk8::GlobalAttributeCollection> > TheGlobalAttributes;
typedef cStateHandle<cDepthStateDefinition, renderengine::DepthStencilState>::AutoSetAndRestore AutoDepthState;
typedef cStateHandle<cBlendStateDefinition, renderengine::BlendState>::AutoSetAndRestore AutoBlendState;

#line 35
static cVarBoolRef kTransparentSkaters("Render_Skaters", "kTransparentSkaters", "Enable Transparent Skaters", false, NULL);
static cVarFloatRef kSkaterOpacity("Render_Skaters", "kSkaterOpacity", "Skater Opacity", 1.0f, 0.0f, 1.0f, NULL);
static cVarBoolRef cv_FacialBindposeOnly("Animation", "cv_FacialBindposeOnly", "Facial bindpose only", false, NULL);
static cVarBoolRef cv_IndividualFullbindpose("Animation", "cv_IndividualFullbindpose", "Individual full(on)/facial(off) bindpose", false, NULL);
static cVarBoolRef cv_ShowRenderSkeleton("Animation", "cv_ShowRenderSkeleton", "Show Skater render skeleton", false, NULL);
static cVarEnumRef cvReplayCompressionType("Animation", "cvReplayCompressionType", "Replay compression type", 2, "None, AxisAngle, Quantize3, Quantize4", NULL);
static cVarBoolRef kbShowGhost("Ghost", "kbShowGhost", "Show Ghost", false, NULL);

static cVarBoolRef kDebugPrintRecipeManagement("Render_Skaters", "kDebugPrintRecipeManagement", "DebugPrint Console recipe management", false, NULL);

/// Average number of fetches per skater (anim command system sizing; .rdata 0x82164DA8).
static const float AverageFetchesPerSkaterPres = 3.0f;
/// Average number of set/replace SQT nodes per skater (.rdata 0x82164DAC).
static const float AverageSetReplaceSQTNodesPerSkaterPres = 1.0f;
/// Average number of other SQT nodes per skater (.rdata 0x82164DB0).
static const float AverageOtherSQTNodesPerSkaterPres = 2.0f;

/// The default face pose (a skater whose recipe has no face pose of its own).
#define kDefaultFacePoseName "CAC_Bindpose"

namespace Sk8 {

/**
  \brief No skaters yet: empty pose buffers, recipe table and render models; the bones are looked
         up by InitAnimation.
*/
// 0x82E0AF70
SkaterPresentation::SkaterPresentation()
#line 55
    : mCount(0)
    , m_uiNumParts(0)
    , mHipsBone(-1)
    , mSkateboardBone(-1)
    , mDebugStringSpeedkmh("Speed: ")
    , mDebugStringSpeedms("Speed: ")
    , mDebugStringDeckPosition("Deck Position: ")
{
    mFaceInit = false;
    mNbBonesT = 0;
    mNbBonesQ3 = 0;
    mNbBonesQ4 = 0;
    mIsAnimInit = false;
    mWipeoutFrames = 0;
}

/**
  \brief Releases the animation systems if they are still set up.
*/
// 0x82E2D6D0
SkaterPresentation::~SkaterPresentation()
#line 67
{
    if (mIsAnimInit)
        UnInitAnimation();
}

/**
  \brief The skater of a player.
  \param playerIndex  The player.
  \return             The skater's index, -1 when no skater is that player's.
*/
// 0x82DF1D00
unsigned int SkaterPresentation::GetIndexFromPlayerIndex(int playerIndex) const
#line 75
{
    for (unsigned int i = 0; i < mCount; ++i)
    {
        if ((int)mInterpolatedData[i].playerIndex == playerIndex)
        {
            return i;
        }
    }


    return (unsigned int)-1;
}

/**
  \brief The local player's skater.
  \return  The skater's index, -1 when no skater is local.
*/
// 0x82DF1D58
unsigned int SkaterPresentation::GetLocalPlayerIndex() const
#line 89
{
    for (unsigned int i = 0; i < mCount; ++i)
    {
        if (mInterpolatedData[i].local)
        {
            return i;
        }
    }


    return (unsigned int)-1;
}

/**
  \brief The recipe registered for the local player (the invalid peer id).
  \return  The recipe's asset id, 0 when none is registered.
*/
// 0x82E0B1E8
assman::cAssetID SkaterPresentation::GetPlayerRecipeID()
#line 101
{
    assman::cAssetID recipeID = 0ull;

    SkaterPIDToRMap::iterator SkaterRecipeIter = m_SkaterPIDtoRMap.find(Net::INVALID_PEERID);
    if (SkaterRecipeIter != m_SkaterPIDtoRMap.end())
    {




        recipeID = SkaterRecipeIter->second->GetAssetID();
    }
    return recipeID;
}

/**
  \brief The render model built from a recipe.
  \param RecipeID  The recipe's asset id.
  \return          The model, or NULL.
*/
// 0x82DF8D00
SkaterPresEntity *SkaterPresentation::GetSkaterPresEntity(assman::cAssetID RecipeID)
#line 115
{
    SkaterPresEntity *pSkaterPresEnt = NULL;


    for (unsigned int i = 0; i < 7; ++i)
    {



        const SkaterRMIPtr &rmi = mModels[i];
        if (rmi && RecipeID == rmi->GetRecipe()->GetAssetID())
        {
            pSkaterPresEnt = rmi.get();
            break;
        }
    }






    return pSkaterPresEnt;
}

/**
  \brief The render model of a player's skater.
  \param playerIndex  The player.
  \return             The model, or NULL.
*/
// 0x82DF8D70
SkaterPresEntity *SkaterPresentation::GetSkaterPresEntityFromPlayerIndex(int playerIndex)
#line 137
{
    const unsigned int index = GetIndexFromPlayerIndex(playerIndex);
    if (index < 7)
        return mModels[index].get();
    return NULL;
}

/**
  \brief Registers the recipe a peer's skater is built from; a skater already registered for that
         peer is removed first.
  \param recipeID  The recipe's asset id (it must be loaded).
  \param remoteId  The peer.
*/
// 0x82E12F58
void SkaterPresentation::RegRecipe(assman::cAssetID recipeID, __int64 remoteId)
#line 148
{
    Schema::CharacterSchema *recipe = TheGameAssetManager::Get().GetRegistryObject<Schema::CharacterSchema>(recipeID);

    XCORE_ASSERT_MSG(recipe != NULL, "Recipe doesn't exist or not loaded yet\n");


    if (kDebugPrintRecipeManagement)
    {
        xcore::ConsolePrintFunction("SkaterPresentation::RegRecipe: Recipe [%s] registered for peerId %I64d,%I64d\n", recipe->GetSchemaName(), remoteId, recipeID);
    }

    SkaterPIDToRMap::iterator iter = m_SkaterPIDtoRMap.find(remoteId);

    if (iter != m_SkaterPIDtoRMap.end())
    {

        if (kDebugPrintRecipeManagement)
        {
#line 167
            xcore::ConsolePrintFunction("SkaterPresentation: RegRecipe peer Id already existing ... Removing Skater with recipe ID %I64d\n", iter->second->GetAssetID());
        }

        RemoveSkater(remoteId, true, assman::kInvalidAssetID);
    }



    m_SkaterPIDtoRMap.insert(SkaterPIDToRMap::value_type(remoteId, recipe));
}

/**
  \brief Checks that every registered recipe has parts.
  \return  Whether the table is good.
*/
// 0x82E04A68
bool SkaterPresentation::CheckRecipeTable()
#line 178
{
    static __int64 infoPeerID;

    // Never set: the retry below reads its parts through NULL (binary bug, kept).
    Schema::CharacterSchema *badRecipe = NULL;
    bool isBad = false;

    for (SkaterPIDToRMap::iterator iter = m_SkaterPIDtoRMap.begin(); iter != m_SkaterPIDtoRMap.end() && !isBad; ++iter)
    {
        infoPeerID = iter->first;
        XCORE_ASSERT_MSG(iter->second != NULL, "SkaterPresentation: Recipe iterator Stomped to null for peerID %I64d\n", infoPeerID);


        isBad = iter->second->GetNumParts(0) == 0;
    }


#line 194
    XCORE_ASSERT_MSG(!isBad, "SkaterPresentation: bad recipe");
    if (isBad)
    {
        isBad = badRecipe->GetNumParts(0) == 0;
    }


    return !isBad;
}

/**
  \brief Unregisters a peer's recipe and removes its skater.
  \param recipeID  The recipe's asset id.
  \param remoteId  The peer.
*/
// 0x82E0B288
void SkaterPresentation::DRegRecipe(assman::cAssetID recipeID, __int64 remoteId)
#line 206
{
    RemoveSkater(remoteId, true, recipeID);
}

/**
  \brief Sets the animation systems up, empties the recipe table and joins the scene and shadow
         render views.
*/
// 0x82E2D838
void SkaterPresentation::Init()
#line 211
{
    InitAnimation();

    m_SkaterPIDtoRMap.clear();


    AddRenderView(&Render::RenderMan::Get()->GetRenderView(Render::eSceneView));
    AddRenderView(&Render::RenderMan::Get()->GetRenderView(Render::eShadowView));
}

/**
  \brief Releases the animation systems.
*/
// 0x82E2D8D8
void SkaterPresentation::DeInit()
#line 222
{
    UnInitAnimation();
}

/**
  \brief Sets the skater animation up: the skeleton database and its bones, the body and face anim
         command systems with their playback data, the pose buffers, the bind pose (evaluated into
         mBPSQTBuffer), the twist bones, and the replay data offsets of the body, hand and face
         skeletons.
*/
// 0x82E19128
void SkaterPresentation::InitAnimation()
#line 227
{
    PROFILE_FUNCTION();

    // The body anim command system: 7 skaters, recorded command buffers.
    AnimCmdSys::ACSParams params;
    params.SetSQTMatrixMaximums(6, 3, 13, 1, 2);
    params.SetSQTMatrixAverages(AverageFetchesPerSkaterPres, AverageSetReplaceSQTNodesPerSkaterPres, AverageFetchesPerSkaterPres + AverageSetReplaceSQTNodesPerSkaterPres + AverageOtherSQTNodesPerSkaterPres, 1.0f, 2.0f);
    params.MaxNBlendCommandsPerAnimEntity = 0;
    params.MaxRegisteredSQTBuffers = 0;
    params.MaxRegisteredMatrixBuffers = 0;
    params.mode = AnimCmdSys::CMDBUFFER;
    params.fetchmode = AnimCmdSys::FETCHBLEND;
    params.category = AnimCmdSys::JOB_CATEGORY_2;






    Anim::DataBase *db = new (kMemCategory_Anim, "Anim::DataBase", EA::Allocator::MEM_PERM) Anim::DataBase(TheDataBaseManager::Get());
    db->SetDBContent("data\\anim/SkaterPresentationDB.abin");
    const Anim::HierarchyData *hir = db->GetHierarchy();

    mHipsBone = hir->GetBone(Util::FastString<30>("hips"));
    mSkateboardBone = hir->GetBone(Util::FastString<30>("skateboard_root"));










    Anim::AnimCmd::FetchSys *fSys;
    AnimCmdSys::AnimCommandSystem *acs = Presentation::Get()->GetACSManager().NewACS(TheDataBaseManager::Get(), Util::FastString<36>("SkaterACS"), hir, fSys, 7, params, 0.5f, true, 0);


    Anim::PlaybackData *playbackData = new (kMemCategory_Anim, "PlaybackData", EA::Allocator::MEM_PERM) Anim::PlaybackData(Presentation::Get()->GetPlaybackDataManager(), Skater::Names::szSkaterFullPlaybackData, 0);
    playbackData->SetAnimCommandSystem(acs);
    playbackData->SetFetchSys(fSys);
    playbackData->SetSkeleton(hir);

    playbackData->GetDBList().push_back(db);

    mBPSQTBuffer.Init(hir, EA::Allocator::MEM_PERM);

    for (unsigned int i = 0; i < 14; ++i)
    {
        mReplaySQTBuffer[i].Init(hir, EA::Allocator::MEM_PERM);
    }
    for (unsigned int i = 0; i < 7; ++i)
    {
        mInterpolatedData[i].mPoseBuffer.Init(hir, EA::Allocator::MEM_PERM);
    }


    mPoseBufferForSave.Init(hir, EA::Allocator::MEM_PERM);

    // The bind pose, evaluated once into mBPSQTBuffer.
    const Anim::DataHeaderSt *bindPose = db->GetPose(Util::FastString<36>("rig_Tpose"));

    Anim::AnimTree::Pose bindposeNode;
    bindposeNode.Init(bindPose);
    Anim::AnimTree::tAnimationEvalParams evalParams(acs, fSys, true, 0.0f);


    acs->BeginCommandSet();
    acs->BeginCommands();
    bindposeNode.Eval(evalParams, true);
    acs->ExtractSQT(mBPSQTBuffer.GetBuffer());
    acs->EndCommands();
    acs->EndCommandSet();

    // The bones ComputeExpressions twists.
    mLeftArm = hir->GetBone(Util::FastString<30>("LeftArm"));
    mLeftArmTwist = hir->GetBone(Util::FastString<30>("LeftArmTwist"));
    mLeftForeArm = hir->GetBone(Util::FastString<30>("LeftForeArm"));
    mLeftForeArmTwist = hir->GetBone(Util::FastString<30>("LeftForeArmTwist"));
    mLeftForeArmTwist1 = hir->GetBone(Util::FastString<30>("LeftForeArmTwist1"));
    mLeftUpLeg = hir->GetBone(Util::FastString<30>("LeftUpLeg"));
    mLeftUpLegTwist = hir->GetBone(Util::FastString<30>("LeftUpLegTwist"));

    mRightArm = hir->GetBone(Util::FastString<30>("RightArm"));
    mRightArmTwist = hir->GetBone(Util::FastString<30>("RightArmTwist"));
    mRightForeArm = hir->GetBone(Util::FastString<30>("RightForeArm"));
    mRightForeArmTwist = hir->GetBone(Util::FastString<30>("RightForeArmTwist"));
    mRightForeArmTwist1 = hir->GetBone(Util::FastString<30>("RightForeArmTwist1"));
    mRightUpLeg = hir->GetBone(Util::FastString<30>("RightUpLeg"));
    mRightUpLegTwist = hir->GetBone(Util::FastString<30>("RightUpLegTwist"));

    acs->Sync();

    // The face anim command system.



    db = new (kMemCategory_Anim, "Anim::DataBase", EA::Allocator::MEM_PERM) Anim::DataBase(TheDataBaseManager::Get());
    db->SetDBContent("data\\anim/SkaterFacePres.abin");
    hir = db->GetHierarchy();
    params.SetSQTMatrixMaximums(1, 1, 2, 0, 0);
    params.SetSQTMatrixAverages(0.5f, 0.5f, 1.0f, 0.0f, 0.0f);
    params.MaxNBlendCommandsPerAnimEntity = 0;
    params.mode = AnimCmdSys::CMDBUFFER;
    params.fetchmode = AnimCmdSys::FETCHFRAME;
















    acs = Presentation::Get()->GetACSManager().NewACS(TheDataBaseManager::Get(), Util::FastString<36>("FacePres"), hir, fSys, 7, params, 0.5f, false, 0);

    playbackData = new (kMemCategory_Anim, "Anim::PlaybackData", EA::Allocator::MEM_PERM) Anim::PlaybackData(Presentation::Get()->GetPlaybackDataManager(), Skater::Names::szSkaterFacePlaybackData, 0);
    playbackData->SetAnimCommandSystem(acs);
    playbackData->SetFetchSys(fSys);
    playbackData->SetSkeleton(hir);

    playbackData->GetDBList().push_back(db);

    // The replay data layout from the body, hand and face skeletons.



    Anim::DataBase *faceSimDB = new (kMemCategory_Anim, "Anim::DataBase", EA::Allocator::MEM_PERM) Anim::DataBase(TheDataBaseManager::Get());
    faceSimDB->SetDBContent("data\\anim/SkaterFaceSimPres.abin");
    const Anim::HierarchyData *hirFace = faceSimDB->GetHierarchy();

    Anim::DataBase *leftHandDB = new (kMemCategory_Anim, "Anim::DataBase", EA::Allocator::MEM_PERM) Anim::DataBase(TheDataBaseManager::Get());
    leftHandDB->SetDBContent("data\\anim/SkaterLeftHandPres.abin");
    const Anim::HierarchyData *hirLeftHand = leftHandDB->GetHierarchy();

    Anim::DataBase *rightHandDB = new (kMemCategory_Anim, "Anim::DataBase", EA::Allocator::MEM_PERM) Anim::DataBase(TheDataBaseManager::Get());
    rightHandDB->SetDBContent("data\\anim/SkaterRightHandPres.abin");
    const Anim::HierarchyData *hirRightHand = rightHandDB->GetHierarchy();

    Anim::DataBase *bodyDB = new (kMemCategory_Anim, "Anim::DataBase", EA::Allocator::MEM_PERM) Anim::DataBase(TheDataBaseManager::Get());
    bodyDB->SetDBContent("data\\anim/SkaterBodyPres.abin");


    InitOffsets(bodyDB->GetHierarchy(), hirLeftHand, hirRightHand, hirFace);

    delete faceSimDB;
    delete leftHandDB;
    delete rightHandDB;
    delete bodyDB;

    mIsAnimInit = true;
}

/**
  \brief Releases what InitAnimation set up: both anim command systems, their playback data and
         databases.
*/
// 0x82E222D0
void SkaterPresentation::UnInitAnimation()
#line 384
{
    if (Presentation::Get() == NULL || !mIsAnimInit)
        return;

    Anim::AnimCmd::AnimCommandSystemManager &acsManager = Presentation::Get()->GetACSManager();

    acsManager.DeleteACS(Util::FastString<36>("SkaterACS"));
    acsManager.DeleteACS(Util::FastString<36>("FacePres"));

    Anim::PlaybackDataManager &pbdm = Presentation::Get()->GetPlaybackDataManager();


    Anim::PlaybackData *playbackData = pbdm.GetPlaybackData(Skater::Names::szSkaterFullPlaybackData, 0);
    delete playbackData;

    playbackData = pbdm.GetPlaybackData(Util::FastString<36>("SkaterFace"), 0);
    delete playbackData;

    Anim::DataBaseManager &dbm = TheDataBaseManager::Get();

    delete dbm.GetDataBase(Util::FastString<36>("SkaterPresentationDB"));
    delete dbm.GetDataBase(Util::FastString<36>("FacePres"));



    mIsAnimInit = false;
}

/**
  \brief Removes every skater, and with flushRecipes empties the recipe table too.
  \param flushRecipes  Whether the recipes go as well.
*/
// 0x82E0B2A0
void SkaterPresentation::Flush(bool flushRecipes)
#line 412
{

    if (kDebugPrintRecipeManagement)
    {
        xcore::ConsolePrintFunction("SkaterPresentation::Flush: flushRecipes=%s\n", flushRecipes ? "true" : "false");
    }



    for (unsigned int i = 0; i < 7; ++i)
    {


        if (mModels[i])
        {

            RemoveSkater(mModels[i]->GetPeerID(), flushRecipes, assman::kInvalidAssetID);
            mModels[i] = NULL;
        }
    }

    if (flushRecipes)
    {
        m_SkaterPIDtoRMap.clear();
    }
}

/**
  \brief Removes the default skater (no peer, no recipe).
*/
// 0x82E0B410
void SkaterPresentation::FlushDefault()
#line 439
{

    if (kDebugPrintRecipeManagement)
    {
        xcore::ConsolePrintFunction("SkaterPresentation::FlushDefault\n");
    }


    RemoveSkater(-1, false, assman::kInvalidAssetID);
}

/**
  \brief Removes a skater: with removeRecipe, the recipe table entries of the peer and recipe
         (both must match when both are valid, either otherwise), then each render model of the
         recipe or peer.
  \param peerId        The peer, -1 for none.
  \param removeRecipe  Whether the table entries go too.
  \param assetID       The recipe, kInvalidAssetID for none.
*/
// 0x82E04C58
void SkaterPresentation::RemoveSkater(__int64 peerId, bool removeRecipe, assman::cAssetID assetID)
#line 450
{

    if (kDebugPrintRecipeManagement)
    {
        if (assetID != assman::kInvalidAssetID)
        {
            xcore::ConsolePrintFunction("SkaterPresentation::RemoveSkater recipe for id: %I64d,%I64d \n", peerId, assetID);
        }
        else
        {
            xcore::ConsolePrintFunction("SkaterPresentation::RemoveSkater recipe for id: %I64d,%\n", peerId);
        }
    }





    if (peerId != -1 && assetID != assman::kInvalidAssetID)
    {

        SkaterPIDToRMap::iterator it = m_SkaterPIDtoRMap.begin();
        while (it != m_SkaterPIDtoRMap.end())
        {
            if (it->second->GetAssetID() == assetID && it->first == peerId && removeRecipe)
            {
                it = m_SkaterPIDtoRMap.erase(it);
            }
            else
            {
                ++it;
            }
        }
    }
    else
    {
        SkaterPIDToRMap::iterator it = m_SkaterPIDtoRMap.begin();
        while (it != m_SkaterPIDtoRMap.end())
        {
            if ((it->second->GetAssetID() == assetID || it->first == peerId) && removeRecipe)
            {
                it = m_SkaterPIDtoRMap.erase(it);
            }
            else
            {
                ++it;
            }
        }
    }






    for (unsigned int i = 0; i < 7; ++i)
    {



        if (mModels[i])
        {
            const unsigned int index = mModels[i]->GetIndex();
#line 508
            XCORE_ASSERT(index < mCount);
            const __int64 modelPeerId = mInterpolatedData[index].peerId;

            if (mModels[i]->GetRecipe()->GetAssetID() == assetID || peerId == modelPeerId)
            {


                if (kDebugPrintRecipeManagement)
                {
                    xcore::ConsolePrintFunction("SkaterPresentation::RemoveSkater: removing skater with recipe [%s] and peerId %I64d \n", mModels[i]->GetRecipe()->GetSchemaName(), modelPeerId);
                }

                RmvEntityFrmRenderViews(mModels[i].get(), Render::eRenderViewAll);
                mModels[i] = NULL;
            }
        }
    }
}

} // namespace Sk8

/**
  \brief Adds a bone's offset to a pose's bone: dst's rotation becomes src's rotation times q, and
         dst's translation moves by t rotated by src's rotation.
  \param src  The bone the offset is relative to.
  \param dst  The bone that receives the offset.
  \param q    The rotation offset.
  \param t    The translation offset.
*/
// 0x82DF1E18
void AddSQT(AnimCmdSys::SQTExt &src, AnimCmdSys::SQTExt &dst, const rw::math::vpu::Quaternion &q, const rw::math::vpu::Vector3 &t)
#line 529
{
    dst.mTrans = rw::math::vpu::Add(dst.mTrans, rw::math::vpu::Vector4(rw::math::vpu::TransformVector(t, src.mQuat).mV));
    dst.mQuat = rw::math::vpu::Mult(src.mQuat, q);

}

namespace Sk8 {

/**
  \brief Submits the skaters of a frame: their count, then per valid skater (a ghost only with
         kbShowGhost, only players with a type) its Data, then per skater its compressed pose.
  \param provider  The data provider.
  \param obj_      The skater manager.
*/
// 0x82E0B4A0
void SkaterPresentation::DoSubmit(DataSystem::DataProvider *provider, const SkaterManager *obj_) const
#line 538
{
    PROFILE_FUNCTION();
    XCORE_ASSERT(obj_);

    const unsigned int count = TheCaCManager::Get().IsActive() ? 0 : obj_->GetCount();
    XCORE_ASSERT(count <= PLAYER_COUNT);




    unsigned int validSkaterCount = count;

    const Ghost *ghost = obj_->GetGhost();
    BE::PlayersBackEnd *players = static_cast<BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS));
    const int ghostPlayerID = ghost != NULL ? ghost->GetSimPlayerID() : -1;
    SK8_ONLINE(Sk8Online::BeginSkaterSubmit(*obj_, mNbBonesQ4, mNbBonesQ3, mNbBonesT);)

    bool isSkaterValid[PLAYER_COUNT];
    for (unsigned int i = 0; i < count; ++i)
    {
        const int playerID = obj_->GetActor(i)->GetPlayerID();



        if ((playerID != ghostPlayerID || kbShowGhost) && (playerID == PLAYER_GHOST || players->GetPlayerType(playerID) != BE::PT_None))
        {

            isSkaterValid[i] = true;
        }
        else
        {





            isSkaterValid[i] = false;
            --validSkaterCount;
        }
    }
    SK8_ONLINE(validSkaterCount += Sk8Online::RemoteSkaterCount(validSkaterCount);)

    provider->SubmitData(&validSkaterCount, sizeof(validSkaterCount), __alignof(unsigned int));

    if (validSkaterCount != 0)
    {
#line 577
        PROFILE_SCOPE(SUBMIT);

        // Each skater's pose follows the Data array: poseBufferOffset goes from a Data to its pose.












        const int skaterPoseSize = 6 * (mNbBonesT + mNbBonesQ3) + 8 * mNbBonesQ4;
        unsigned int submittedCount = 0;
        int poseOffset = 0;
        for (unsigned int i = 0; i < count; ++i)
        {

            if (isSkaterValid[i])
            {

                const Actor *actor = obj_->GetActor(i);

                const Skater::SkaterAnim *skaterAnim = static_cast<const Skater::SkaterAnim *>(UCOM::QueryInterface<Anim::IAnimatable>(actor));
                const Physics::IPhysical *physical = UCOM::QueryInterface<Physics::IPhysical>(actor);
                const Physics::Skateboard *board = physical != NULL ? physical->GetSkateboard() : NULL;
#line 600
                XCORE_ASSERT(skaterAnim && physical && board);

                Data data;
                data.playerIndex = actor->GetPlayerID();


                data.peerId = players->GetPlayerPeerID(data.playerIndex == PLAYER_GHOST ? ghostPlayerID : data.playerIndex);


                data.local = data.playerIndex == obj_->GetLocalIndex();
                data.ghosted = data.playerIndex == ghostPlayerID;
                data.collideable = ghost != NULL ? ghost->IsActorCollideable(actor) : true;
                data.opacity = (__int64)(skaterAnim->GetOpacity() * 255.0f);
                data.opacityMainCameraOnly = skaterAnim->GetOpacityMainCameraOnly();


                data.wasteleported = physical->GetPhysOut()->GetState()->GetHasJustTeleported();


                data.boardSpeed = physical->GetPhysOut()->GetSkateboardMotion()->GetSkateboardSurfaceSpeed();
                data.root = rw::math::vpu::QuatPosFromMatrix44Affine(physical->GetPhysOut()->GetSkeleton()->GetSkeletonRootMatrix());

                if (physical->GetPhysOut()->GetState()->GetIsWipingOut())
                {
                    data.wipingOut = ++const_cast<SkaterPresentation *>(this)->mWipeoutFrames;
                }
                else
                {
                    data.wipingOut = 0;
                }

                const rw::math::vpu::Matrix44Affine *localPoseBuffer = physical->GetLocalPoseBuffer();
                data.localHipsT = localPoseBuffer[mHipsBone];
                data.localSkateboardT = localPoseBuffer[mSkateboardBone];
                SK8_ONLINE(Sk8Online::SubmitSkaterData(&data);)







                data.poseBufferOffset = (validSkaterCount - submittedCount) * sizeof(Data) + poseOffset;
                provider->SubmitData(&data, sizeof(Data), __alignof(Data));
                ++submittedCount;
                poseOffset += skaterPoseSize;
            }
        }
        SK8_ONLINE(Sk8Online::SubmitRemoteData(provider, validSkaterCount, submittedCount, poseOffset);)




#line 655
        PROFILE_SCOPE(SUBMIT_SKATERS);

        char workBufferQ[95 * 8];
        char workBufferT[95 * 6];
        const rw::math::vpu::VecFloat vRatio(32767.0f);
        const rw::math::vpu::VecFloat vZero(0.0f);
        const rw::math::vpu::VecFloat vOne(1.0f);
        const rw::math::vpu::VecFloat vMinusOne(-1.0f);
        for (unsigned int i = 0; i < count; ++i)
        {

            if (isSkaterValid[i])
            {
                const Actor *actor = obj_->GetActor(i);
                const Skater::SkaterAnim *skaterAnim = static_cast<const Skater::SkaterAnim *>(UCOM::QueryInterface<Anim::IAnimatable>(actor));
                const Physics::IPhysical *physical = UCOM::QueryInterface<Physics::IPhysical>(actor);








                WriteSkater(provider, skaterAnim, physical, workBufferQ, workBufferT, vRatio, vZero, vOne, vMinusOne);
                SK8_ONLINE(Sk8Online::CaptureLocalPose(actor->GetPlayerID(), workBufferQ, workBufferT);)
            }
        }
        SK8_ONLINE(Sk8Online::SubmitRemotePoses(provider);)


    }
    SK8_ONLINE(Sk8Online::EndSkaterSubmit();)
}

/**
  \brief Lays the replay pose data out from the skeletons: the bones of the body parts compressed
         from the matrices (rotations; the trucks with translations too), then the hand bones, then
         the three face parts (rotations and translations).
  \param hirBody       The body skeleton.
  \param hirLeftHand   The left hand skeleton.
  \param hirRightHand  The right hand skeleton.
  \param hirFace       The face skeleton.
*/
// 0x82E13138
void SkaterPresentation::InitOffsets(const Anim::HierarchyData *hirBody, const Anim::HierarchyData *hirLeftHand, const Anim::HierarchyData *hirRightHand, const Anim::HierarchyData *hirFace)
#line 689
{
    mNbBonesQ3 = 0;
    mNbBonesQ4 = 0;
    mNbBonesT = 0;

    const Anim::HierarchyData *hir = hirBody;
    unsigned int partIndex;
    int offsetQ = 0;


    XCORE_ASSERT(hir->GetPartIndex(Sk8::Skater::Skeleton::szTorso,partIndex));
    {
        const int nbBones = hir->GetNbPartBones(partIndex);
        const int offset = hir->GetPartOffset(partIndex);
        mNbBonesQ4 += nbBones;
        for (int bone = 0; bone < nbBones; ++bone)
            mOffsetsQ[offsetQ++] = (unsigned char)(offset + bone);
    }
    XCORE_ASSERT(hir->GetPartIndex(Sk8::Skater::Skeleton::szHead,partIndex));
    {
        const int nbBones = hir->GetNbPartBones(partIndex);
        const int offset = hir->GetPartOffset(partIndex);
        mNbBonesQ4 += nbBones;
        for (int bone = 0; bone < nbBones; ++bone)
            mOffsetsQ[offsetQ++] = (unsigned char)(offset + bone);
    }
    XCORE_ASSERT(hir->GetPartIndex(Sk8::Skater::Skeleton::szArms,partIndex));
    {
        const int nbBones = hir->GetNbPartBones(partIndex);
        const int offset = hir->GetPartOffset(partIndex);
        mNbBonesQ4 += nbBones;
        for (int bone = 0; bone < nbBones; ++bone)
            mOffsetsQ[offsetQ++] = (unsigned char)(offset + bone);
    }
    XCORE_ASSERT(hir->GetPartIndex(Sk8::Skater::Skeleton::szLegs,partIndex));
    {
        const int nbBones = hir->GetNbPartBones(partIndex);
        const int offset = hir->GetPartOffset(partIndex);
        mNbBonesQ4 += nbBones;
        for (int bone = 0; bone < nbBones; ++bone)
            mOffsetsQ[offsetQ++] = (unsigned char)(offset + bone);
    }
    XCORE_ASSERT(hir->GetPartIndex(Sk8::Skater::Skeleton::szSkateboard,partIndex));
    {
        const int nbBones = hir->GetNbPartBones(partIndex);
        const int offset = hir->GetPartOffset(partIndex);
        mNbBonesQ4 += nbBones;
        for (int bone = 0; bone < nbBones; ++bone)
            mOffsetsQ[offsetQ++] = (unsigned char)(offset + bone);
    }
    XCORE_ASSERT(hir->GetPartIndex(Sk8::Skater::Skeleton::szSkateboard_Trucks,partIndex));
    {
        // The trucks also record their translations.
        const int nbBones = hir->GetNbPartBones(partIndex);
        const int offset = hir->GetPartOffset(partIndex);
        mNbBonesT += nbBones;
        mNbBonesQ4 += nbBones;
        for (int bone = 0; bone < nbBones; ++bone)
        {
            mOffsetsT[bone] = (unsigned char)(offset + bone);
            mOffsetsQ[offsetQ++] = (unsigned char)(offset + bone);
        }
    }

    mNbBonesQFromMat = mNbBonesQ4;
    mNbBonesTFromMat = mNbBonesT;

    mNbBonesLeftHand = hirLeftHand->GetNbBones();
    mNbBonesQ3 += mNbBonesLeftHand;
    mNbBonesRightHand = hirRightHand->GetNbBones();
    mNbBonesQ3 += mNbBonesRightHand;

    hirFace->GetPartIndex(Sk8::Skater::Skeleton::szFace0, partIndex);
    mOffFace0 = hirFace->GetPartOffset(partIndex);
    mNbBonesFace0 = hirFace->GetNbPartBones(partIndex);
    mNbBonesQ3 += mNbBonesFace0;
    mNbBonesT += mNbBonesFace0;

    hirFace->GetPartIndex(Sk8::Skater::Skeleton::szFace1, partIndex);
    mOffFace1 = hirFace->GetPartOffset(partIndex);
    mNbBonesFace1 = hirFace->GetNbPartBones(partIndex);
    mNbBonesQ3 += mNbBonesFace1;
    mNbBonesT += mNbBonesFace1;

    hirFace->GetPartIndex(Sk8::Skater::Skeleton::szFace2, partIndex);
    mOffFace2 = hirFace->GetPartOffset(partIndex);
    mNbBonesFace2 = hirFace->GetNbPartBones(partIndex);
    mNbBonesQ3 += mNbBonesFace2;
    mNbBonesT += mNbBonesFace2;
}

/**
  \brief Submits one skater's compressed pose: the body rotations (quantized from the physics pose
         matrices, 4 shorts each) and truck translations, the hand rotations (3 shorts each), then
         the face rotations and translations (zero while the face is not set up).
  \param provider     The data provider.
  \param skaterAnim   The skater's animation.
  \param physical     The skater's physics.
  \param ptrQ         Work buffer for the rotations.
  \param ptrT         Work buffer for the translations.
  \param vRatio       Quantization scale (32767).
  \param vZero        0.
  \param vOne         1.
  \param vMinusOne    -1.
*/
// 0x82DFFA60
void SkaterPresentation::WriteSkater(DataSystem::DataProvider *provider, const Skater::SkaterAnim *skaterAnim, const Physics::IPhysical *physical, char *ptrQ, char *ptrT, const rw::math::vpu::VecFloat &vRatio, const rw::math::vpu::VecFloat &vZero, const rw::math::vpu::VecFloat &vOne, const rw::math::vpu::VecFloat &vMinusOne) const
#line 792
{
    const rw::math::vpu::Matrix44Affine *localPoseBuffer = physical->GetLocalPoseBuffer();




    const int nbBonesQFromMat = mNbBonesQFromMat;
    const AnimCmdSys::SQTExt *leftHand = skaterAnim->GetLeftHandLocalPoseBuffer().GetBuffer();
    const AnimCmdSys::SQTExt *rightHand = skaterAnim->GetRightHandLocalPoseBuffer().GetBuffer();
    const AnimCmdSys::SQTExt *face = skaterAnim->GetFaceLocalPoseBuffer().GetBuffer();
    char *const startQ = ptrQ;
    char *const startT = ptrT;
    const int sizeQ = 8 * mNbBonesQ4 + 6 * mNbBonesQ3;
    const int sizeT = 6 * mNbBonesT;




    for (int i = 0; i < nbBonesQFromMat; ++i)
    {
        const rw::math::vpu::Quaternion q = rw::math::vpu::QuaternionFromMatrix44Affine(localPoseBuffer[mOffsetsQ[i]], rw::math::vpu::VecFloat(rw::math::fpu::ZERO_FLOAT));





        const rw::math::vpu::Vector4 quantized = rw::math::vpu::Vector4(q.mV) * rw::math::vpu::Vector4(vRatio);
        short *quantizedQ = reinterpret_cast<short *>(ptrQ);
        quantizedQ[0] = (short)quantized.mV.x;
        quantizedQ[1] = (short)quantized.mV.y;
        quantizedQ[2] = (short)quantized.mV.z;
        quantizedQ[3] = (short)quantized.mV.w;
        ptrQ += 8;
    }

    for (int i = 0; i < mNbBonesTFromMat; ++i)
    {



        rw::math::vpu::Vector4 t(localPoseBuffer[mOffsetsT[i]].wAxis);
        t.SetW(1.0f);
        Anim::TransCompress(t, reinterpret_cast<Anim::tTransCompressed *>(ptrT), 0.5f, vRatio);
        ptrT += sizeof(Anim::tTransCompressed);
    }














    Anim::QuatCompressQuantize3(mNbBonesLeftHand, &leftHand->mQuat, 3, reinterpret_cast<Anim::tQuatQuantize3 *>(ptrQ), vRatio, vZero, vOne, vMinusOne);
    ptrQ += mNbBonesLeftHand * sizeof(Anim::tQuatQuantize3);













    Anim::QuatCompressQuantize3(mNbBonesRightHand, &rightHand->mQuat, 3, reinterpret_cast<Anim::tQuatQuantize3 *>(ptrQ), vRatio, vZero, vOne, vMinusOne);







    ptrQ += mNbBonesRightHand * sizeof(Anim::tQuatQuantize3);
    if (skaterAnim->IsInitFace())
    {


        Anim::QuatTransCompressQ3(mNbBonesFace0, &face[mOffFace0].mQuat, &face[mOffFace0].mTrans, 3, reinterpret_cast<Anim::tQuatQuantize3 *>(ptrQ), reinterpret_cast<Anim::tTransCompressed *>(ptrT), 0.5f, vRatio, vZero, vOne, vMinusOne);

        ptrQ += mNbBonesFace0 * sizeof(Anim::tQuatQuantize3);
        ptrT += mNbBonesFace0 * sizeof(Anim::tTransCompressed);











        Anim::QuatTransCompressQ3(mNbBonesFace1, &face[mOffFace1].mQuat, &face[mOffFace1].mTrans, 3, reinterpret_cast<Anim::tQuatQuantize3 *>(ptrQ), reinterpret_cast<Anim::tTransCompressed *>(ptrT), 0.5f, vRatio, vZero, vOne, vMinusOne);

        ptrQ += mNbBonesFace1 * sizeof(Anim::tQuatQuantize3);
        ptrT += mNbBonesFace1 * sizeof(Anim::tTransCompressed);











        Anim::QuatTransCompressQ3(mNbBonesFace2, &face[mOffFace2].mQuat, &face[mOffFace2].mTrans, 3, reinterpret_cast<Anim::tQuatQuantize3 *>(ptrQ), reinterpret_cast<Anim::tTransCompressed *>(ptrT), 0.5f, vRatio, vZero, vOne, vMinusOne);




    }
    else
    {
        // No face yet: zero rotations and translations.






        for (int i = 0; i < mNbBonesFace0 + mNbBonesFace1 + mNbBonesFace2; ++i)
        {
            Anim::tQuatQuantize3 *q = reinterpret_cast<Anim::tQuatQuantize3 *>(ptrQ);
            q->data[0] = 0;
            q->data[1] = 0;
            q->data[2] = 0;
            short *t = reinterpret_cast<short *>(ptrT);
            t[0] = 0;
            t[1] = 0;
            t[2] = 0;
            ptrQ += sizeof(Anim::tQuatQuantize3);
            ptrT += sizeof(Anim::tTransCompressed);
        }
    }

    provider->SubmitData(startQ, sizeQ, 2);
    provider->SubmitData(startT, sizeT, 2);
}

} // namespace Sk8

namespace Sk8 {

/**
  \brief Reads one skater's recorded pose into the anim command system: decompresses its rotations
         and translations, writes the body parts, the trucks and the hands into destSQT, adds the face
         parts (offsets to srcSQT's face bones), then sets the hips and skateboard bones from the
         recorded transforms.
  \param acs   The body anim command system.
  \param hir   Replaced by the full skater skeleton.
  \param qPtr  Work buffer for the rotations.
  \param tPtr  Work buffer for the translations.
  \param data  The skater's recorded data (its pose follows at poseBufferOffset).
  \param srcSQT  The face pose the face offsets apply to.
  \param destSQT  Receives the pose.
*/
// 0x82E13830
void SkaterPresentation::ReadSkater(AnimCmdSys::AnimCommandSystem *acs, const Anim::HierarchyData *hir, rw::math::vpu::Quaternion *qPtr, rw::math::vpu::Vector3 *tPtr, const SkaterPresentation::Data *data, AnimCmdSys::SQTExt *srcSQT, AnimCmdSys::SQTExt *destSQT)
#line 950
{
    const char *poseData = reinterpret_cast<const char *>(data) + data->poseBufferOffset;





    Anim::QuatDecompressQuantize4(mNbBonesQ4, reinterpret_cast<const Anim::tQuatQuantize4 *>(poseData), qPtr);
    Anim::QuatDecompressQuantize3(mNbBonesQ3, reinterpret_cast<const Anim::tQuatQuantize3 *>(poseData + 8 * mNbBonesQ4), qPtr + mNbBonesQ4);
    Anim::TransDecompress(mNbBonesT, reinterpret_cast<const Anim::tTransCompressed *>(poseData + 8 * mNbBonesQ4 + 6 * mNbBonesQ3), reinterpret_cast<rw::math::vpu::Vector4 *>(tPtr), 0.5f);




    hir = Presentation::Get()->GetPlaybackDataManager().GetPlaybackData(Skater::Names::szSkaterFullPlaybackData, 0)->GetSkeleton();
    unsigned int partIndex;


#line 966
    XCORE_ASSERT(hir->GetPartIndex(Sk8::Skater::Skeleton::szTorso,partIndex));
    for (unsigned int bone = 0, offset = hir->GetPartOffset(partIndex); bone < hir->GetNbPartBones(partIndex); ++bone)
        destSQT[offset + bone].mQuat = *qPtr++;




    XCORE_ASSERT(hir->GetPartIndex(Sk8::Skater::Skeleton::szHead,partIndex));
    for (unsigned int bone = 0, offset = hir->GetPartOffset(partIndex); bone < hir->GetNbPartBones(partIndex); ++bone)
        destSQT[offset + bone].mQuat = *qPtr++;




    XCORE_ASSERT(hir->GetPartIndex(Sk8::Skater::Skeleton::szArms,partIndex));
    for (unsigned int bone = 0, offset = hir->GetPartOffset(partIndex); bone < hir->GetNbPartBones(partIndex); ++bone)
        destSQT[offset + bone].mQuat = *qPtr++;




    XCORE_ASSERT(hir->GetPartIndex(Sk8::Skater::Skeleton::szLegs,partIndex));
    for (unsigned int bone = 0, offset = hir->GetPartOffset(partIndex); bone < hir->GetNbPartBones(partIndex); ++bone)
        destSQT[offset + bone].mQuat = *qPtr++;




    XCORE_ASSERT(hir->GetPartIndex(Sk8::Skater::Skeleton::szSkateboard,partIndex));
    for (unsigned int bone = 0, offset = hir->GetPartOffset(partIndex); bone < hir->GetNbPartBones(partIndex); ++bone)
        destSQT[offset + bone].mQuat = *qPtr++;




    XCORE_ASSERT(hir->GetPartIndex(Sk8::Skater::Skeleton::szSkateboard_Trucks,partIndex));
    for (unsigned int bone = 0, offset = hir->GetPartOffset(partIndex); bone < hir->GetNbPartBones(partIndex); ++bone)
    {
        destSQT[offset + bone].mQuat = *qPtr++;
        destSQT[offset + bone].mTrans = rw::math::vpu::Vector4(tPtr->mV);
        ++tPtr;
    }







#line 1011
    XCORE_ASSERT(hir->GetPartIndex(Sk8::Skater::Skeleton::szLeftHand,partIndex));
    for (unsigned int bone = 0, offset = hir->GetPartOffset(partIndex); bone < hir->GetNbPartBones(partIndex); ++bone)
        destSQT[offset + bone].mQuat = *qPtr++;




    XCORE_ASSERT(hir->GetPartIndex(Sk8::Skater::Skeleton::szRightHand,partIndex));
    for (unsigned int bone = 0, offset = hir->GetPartOffset(partIndex); bone < hir->GetNbPartBones(partIndex); ++bone)
        destSQT[offset + bone].mQuat = *qPtr++;




    // The face parts are offsets to the face pose.
#line 1025
    XCORE_ASSERT(hir->GetPartIndex(Sk8::Skater::Skeleton::szFace0,partIndex));
    for (unsigned int bone = 0, offset = hir->GetPartOffset(partIndex); bone < hir->GetNbPartBones(partIndex); ++bone)
    {
        AddSQT(srcSQT[offset + bone], destSQT[offset + bone], *qPtr++, *tPtr++);
    }





#line 1034
    XCORE_ASSERT(hir->GetPartIndex(Sk8::Skater::Skeleton::szFace1,partIndex));
    for (unsigned int bone = 0, offset = hir->GetPartOffset(partIndex); bone < hir->GetNbPartBones(partIndex); ++bone)
    {
        AddSQT(srcSQT[offset + bone], destSQT[offset + bone], *qPtr++, *tPtr++);
    }





#line 1043
    XCORE_ASSERT(hir->GetPartIndex(Sk8::Skater::Skeleton::szFace2,partIndex));
    for (unsigned int bone = 0, offset = hir->GetPartOffset(partIndex); bone < hir->GetNbPartBones(partIndex); ++bone)
    {
        AddSQT(srcSQT[offset + bone], destSQT[offset + bone], *qPtr++, *tPtr++);
    }




    destSQT[mHipsBone].mTrans = data->localHipsT.wAxis;
    destSQT[mHipsBone].mQuat = rw::math::vpu::QuaternionFromMatrix44Affine(data->localHipsT, rw::math::vpu::VecFloat(rw::math::fpu::ZERO_FLOAT));
    destSQT[mSkateboardBone].mTrans = data->localSkateboardT.wAxis;
    destSQT[mSkateboardBone].mQuat = rw::math::vpu::QuaternionFromMatrix44Affine(data->localSkateboardT, rw::math::vpu::VecFloat(rw::math::fpu::ZERO_FLOAT));

    acs->SetSQT(destSQT);
}

/**
  \brief Shows the local skater's speed and deck position on the debug strings (empty without a
         local skater).
  \param local  The local skater, or NULL.
*/
// 0x82DF8DE0
void SkaterPresentation::SetDebugStrings(const SkaterPresentation::DataPostBlend *local)
#line 1064
{
    if (local != NULL)
    {
        // m/s to km/h.

        mDebugStringSpeedkmh.SetValue(local->boardSpeed * 3600.0f / 1000.0f, 2, "km/h");




        mDebugStringSpeedms.SetValue(local->boardSpeed, 2, "m/s");



        const rw::math::vpu::Matrix44 deck = rw::math::vpu::Mult(local->mPoseBuffer[mSkateboardBone], local->root);
        char buffer[256];
        rw::core::stdc::Snprintf(buffer, sizeof(buffer), "( %0.3f, %0.3f, %0.3f )", (float)deck.wAxis.GetX(), (float)deck.wAxis.GetY(), (float)deck.wAxis.GetZ());
        mDebugStringDeckPosition.SetValue(buffer);
    }
    else
    {


        mDebugStringSpeedkmh.SetValue("");
        mDebugStringSpeedms.SetValue("");
        mDebugStringDeckPosition.SetValue("");
    }
}

/**
  \brief A recipe for an AI skater whose own is missing: the first registered AI skater's recipe.
  \param data  The skater.
  \return      The recipe, or NULL (the skater is not shown).
*/
// 0x82E0BE78
Schema::CharacterSchema *SkaterPresentation::AdjustRecipeForAiSkater(const SkaterPresentation::Data &data)
#line 1094
{
    SkaterPIDToRMap::const_iterator iter;


    for (int skaterID = 1; skaterID < 6; ++skaterID)
    {

        iter = m_SkaterPIDtoRMap.find(AI::AISkaterManager::GetPeerIDFromSkaterID(skaterID));
        if (iter != m_SkaterPIDtoRMap.end())
        {
            if (kDebugPrintRecipeManagement)
            {
#line 1105
                xcore::ConsolePrintFunction("SkaterPresentation::Using BACKUP recipe for peerId %I64d\n", data.peerId);
            }
            break;
        }
    }



    if (iter == m_SkaterPIDtoRMap.end())
    {

        if (kDebugPrintRecipeManagement)
        {
#line 1117
            xcore::ConsolePrintFunction("SkaterPresentation::Restore warning using INVISIBLE skater for peerId %I64d\n", data.peerId);
        }
        return NULL;
    }

    return iter->second;
}

/**
  \brief A recipe for an online skater whose own is missing: the local player's recipe.
  \param data  The skater.
  \return      The recipe, or NULL.
*/
// 0x82E0BF88
Schema::CharacterSchema *SkaterPresentation::AdjustRecipeForOnlineSkater(const SkaterPresentation::Data &data)
#line 1127
{


    SkaterPIDToRMap::const_iterator iter = m_SkaterPIDtoRMap.find(Net::INVALID_PEERID);

    if (iter != m_SkaterPIDtoRMap.end())
    {

        if (kDebugPrintRecipeManagement)
        {
            xcore::ConsolePrintFunction("SkaterPresentation::Restore warning using default skater for peerId %I64d\n", data.peerId);
        }

        return iter->second;
    }

    XCORE_ASSERT_MSG(false, "SkaterPresentation::Restore warning NO DEFAULT SKATER AVAILABLE! Panic!\n", data.peerId);
    return NULL;
}

/**
  \brief A recipe for a skater whose own is not registered: another AI skater's for an AI skater,
         the local player's for an online skater.
  \param data  The skater.
  \return      The recipe, or NULL.
*/
// 0x82E0C058
Schema::CharacterSchema *SkaterPresentation::RecipeNotFound(const SkaterPresentation::Data &data)
#line 1148
{
    if (data.playerIndex != 0 && data.peerId == AI::AISkaterManager::GetPeerIDFromSkaterID(data.playerIndex))
    {
        return AdjustRecipeForAiSkater(data);
    }
    else if (data.peerId != -1)
    {
        return AdjustRecipeForOnlineSkater(data);
    }



    if (kDebugPrintRecipeManagement)
    {
#line 1161
        xcore::ConsolePrintFunction("SkaterPresentation::Restore unable to find recipe for id: %I64d \n", data.peerId);
    }

    return NULL;
}

/**
  \brief Creates a skater's render model from its recipe if it has none.
  \param data  The skater.
  \param rmi   The skater's render model.
  \param i     The skater's index.
  \param hir   The skater skeleton.
  \return      Whether the skater has a render model.
*/
// 0x82E34638
bool SkaterPresentation::UpdatePresEntity(const SkaterPresentation::Data &data, eastl::intrusive_ptr<SkaterPresEntity> &rmi, int i, const Anim::HierarchyData *hir)
#line 1168
{
    bool failed = true;
    if (!rmi)
    {
        SkaterPIDToRMap::const_iterator iter = m_SkaterPIDtoRMap.find(data.peerId);

        Schema::CharacterSchema *recipe;
        if (iter == m_SkaterPIDtoRMap.end())
        {

            recipe = RecipeNotFound(data);

        }
        else
            recipe = iter->second;

        if (recipe != NULL)
        {
            if (recipe->GetNumParts(0) != 0)
            {


                SkaterPresEntity *pSkaterPresEnt = new (kMemCategory_Render, "SkaterPresEntity", EA::Allocator::MEM_PERM) SkaterPresEntity(eEntTypSkater, i, *this, hir, recipe, data.peerId != -1, data.peerId);
#line 1190
                XCORE_ASSERT_MSG(pSkaterPresEnt != NULL, "SkaterPresentation: not enough memory to create a skaterpresentity");
                if (pSkaterPresEnt != NULL)
                {

                    rmi = pSkaterPresEnt;


                    if (kDebugPrintRecipeManagement)
                    {
                        xcore::ConsolePrintFunction("SkaterPresentation:: Creating Skater with recipe [%s] for %I64d, %I64d\n", recipe->GetSchemaName(), recipe->GetAssetID(), data.peerId);
                    }

                    AddEntityToRenderViews(rmi.get(), Render::eRenderViewAll);







                    failed = false;
                }
            }
            else if (kDebugPrintRecipeManagement)
            {

#line 1212
                xcore::ConsolePrintFunction("SkaterPresentation:: UpdatePresentity bad recipe [%s] for %I64d, %I64d\n", recipe->GetSchemaName(), recipe->GetAssetID(), data.peerId);
            }
        }
    }
    else
    {
        failed = false;
    }

    return !failed;
}

/**
  \brief Restores the skaters between two recorded frames: matches the skaters of both frames,
         rebuilds the render models and face poses, blends root, board speed and opacity, the
         bodies and faces, and updates the render models (opacity, transform, wipe-out); models no
         skater uses any more are removed.
  \param restoredata  The recorded frames.
  \param percent      The blend between them.
*/
// 0x82E34928
void SkaterPresentation::DoRestore(const DataSystem::IRestoreable::RestoreData &restoredata, float percent)
#line 1228
{
    PROFILE_FUNCTION();
    if (!TheSceneManager::Get().IsInCharacterNIS())
    {


        const void *pdataNext = restoredata.mRestoreDataContainer[0].pdata;

        const void *pdataPrev = restoredata.mRestoreDataContainer[1].pdata;
        if (restoredata.IsRewinding())
        {
            percent = 1.0f - percent;
            const void *swap = pdataNext;
            pdataNext = pdataPrev;
            pdataPrev = swap;
        }

        mCount = *PtrUtil::GetPtr<unsigned int>(pdataNext, 1);
        const Data *dataNext = mCount != 0 ? PtrUtil::GetPtr<Data>(pdataNext, mCount) : NULL;
        const unsigned int prevCount = *PtrUtil::GetPtr<unsigned int>(pdataPrev, 1);
        // Tested against this frame's count, not the previous one's (as in the binary).
        const Data *dataPrev = mCount != 0 ? PtrUtil::GetPtr<Data>(pdataPrev, prevCount) : NULL;

        Anim::PlaybackDataManager &pbdm = Presentation::Get()->GetPlaybackDataManager();
        const Anim::PlaybackData *pbd = pbdm.GetPlaybackData(Skater::Names::szSkaterFullPlaybackData, 0);



        // Only the first skater of each frame tells whether the frames are a teleport apart.
        const bool wasteleported = (dataNext != NULL && dataNext[0].wasteleported) || (dataPrev != NULL && dataPrev[0].wasteleported);




        if (pbd != NULL)
        {
            const Anim::HierarchyData *hir = mBPSQTBuffer.GetHierarchy();
            const Util::FastString<36> *facePlaybackName;
            unsigned int faceOffset;
            if (cv_IndividualFullbindpose)
            {
                facePlaybackName = &Skater::Names::szSkaterFullPlaybackData;
                faceOffset = 0;
            }
            else
            {
                unsigned int partIndex;
#line 1276
                XCORE_ASSERT_MSG(hir->GetPartIndex(Skater::Skeleton::szFace_Offset0, partIndex), "In valid part name, please update from character rig file");
                facePlaybackName = &Skater::Names::szSkaterFacePlaybackData;
                faceOffset = hir->GetPartOffset(partIndex);
            }

            const Anim::PlaybackData *pbdFace = pbdm.GetPlaybackData(*facePlaybackName, 0);
            AnimCmdSys::AnimCommandSystem *acsFace = pbdFace->GetAnimCommandSystem();
            Anim::AnimCmd::FetchSys *fSys = pbdFace->GetFetchSys();


            // Each skater of this frame in the previous frame (-1 when it was not there).
            int frameDataMap[7];
            {
#line 1291
                PROFILE_SCOPE(RESTORE_INIT);
                for (unsigned int i = 0; i < mCount; ++i)
                {

                    frameDataMap[i] = -1;
                    for (unsigned int j = 0; j < prevCount; ++j)
                    {
                        if (dataNext[i].peerId == dataPrev[j].peerId && dataNext[i].playerIndex == dataPrev[j].playerIndex)
                        {
                            frameDataMap[i] = j;
                            break;
                        }
                    }
                }
            }


            {
#line 1312
                PROFILE_SCOPE(RESTORE_COPYBUFFER1);
                for (unsigned int i = 0; i < mCount; ++i)
                    mReplaySQTBuffer[2 * i + 1].OverrideWith(mBPSQTBuffer);
            }



            RenderModelsCont used;
            {
#line 1319
                PROFILE_SCOPE(RESTORE_FACES);

                acsFace->BeginCommandSet();

                for (unsigned int i = 0; i < mCount; ++i)
                {
                    const Data &data = dataNext[i];
                    SkaterRMIPtr &rmi = mModels[data.playerIndex];
                    if ((data.ghosted && !kbShowGhost) || !UpdatePresEntity(data, rmi, i, pbd->GetSkeleton()))
                        continue;

                    if (!rmi)
                    {
#line 1368
                        xcore::ConsolePrintFunction("SkaterPresentation:: NULL rmi for index %d\n", i);
                        continue;
                    }

                    if (rmi->GetRecipe() != NULL)
                    {
                        // The face pose named for the recipe, else the default one.
                        const Anim::DataHeaderSt *pose = pbdFace->GetPose(Util::FastString<36>(rmi->GetRecipe()->GetSchemaName()));
                        if (pose == NULL)
                            pose = pbdFace->GetPose(Util::FastString<36>(kDefaultFacePoseName));

                        acsFace->BeginCommands();
                        if (pose != NULL)
                        {
                            acsFace->FetchPose(fSys->GetPoseGuid(pose));
                            acsFace->ExtractSQT(&mReplaySQTBuffer[2 * i + 1].GetBuffer()[faceOffset]);
                        }
                        acsFace->EndCommands();
                    }

                    used.push_back(rmi);
                    rmi->SetIndex(i);
                }

                acsFace->EndCommandSet();
            }

            {
#line 1378
                PROFILE_SCOPE(RESTORE_UPDATE_STUFF);
                for (unsigned int i = 0; i < mCount; ++i)
                {
                    const Data &data = dataNext[i];
                    DataPostBlend &result = mInterpolatedData[i];
                    result.playerIndex = data.playerIndex;
                    result.peerId = data.peerId;
                    result.ghosted = data.ghosted;
                    result.collideable = data.collideable;
                    result.local = data.local;
                    result.wasteleported = wasteleported;
                    result.wipingOut = data.wipingOut;
                    if (mModels[result.playerIndex])
                    {
                        const Data *prev = (frameDataMap[i] == -1 || wasteleported) ? &data : &dataPrev[frameDataMap[i]];
                        result.boardSpeed = rw::math::vpu::VecFloat(prev->boardSpeed) + (rw::math::vpu::VecFloat(data.boardSpeed) - rw::math::vpu::VecFloat(prev->boardSpeed)) * rw::math::vpu::VecFloat(percent);
                        if (!result.ghosted || kbShowGhost)
                            UpdateSkater(mModels[result.playerIndex].get(), pbd, prev, &data, &result, percent);
                        if (result.local)
                            SetDebugStrings(&result);
                    }
                    else
                    {
#line 1422
                        xcore::ConsolePrintFunction("SkaterPresentation:: NULL rmi for player index %d\n", result.playerIndex);
                    }
                }
            }

            {
#line 1429
                PROFILE_SCOPE(RESTORE_SYNC_FACES);
                acsFace->Sync();
            }

            {
                PROFILE_SCOPE(RESTORE_COPYBUFFERS2);
                for (unsigned int i = 0; i < mCount; ++i)
                    mReplaySQTBuffer[2 * i].OverrideWith(mReplaySQTBuffer[2 * i + 1]);
            }

            {
#line 1441
                PROFILE_SCOPE(RESTORE_SKATERS);
                UpdateBodies(pbdm, dataPrev, dataNext, frameDataMap, percent);
            }

            // Models no skater of this frame uses go; the others take their skater's state.
            for (unsigned int i = 0; i < 7; ++i)
            {
                if (!mModels[i])
                    continue;

                if (mModels[i]->UseCount() == 1)
                {
                    RmvEntityFrmRenderViews(mModels[i].get(), Render::eRenderViewAll);
                    mModels[i] = NULL;
                    continue;
                }

                const unsigned int index = mModels[i]->GetIndex();
#line 1462
                XCORE_ASSERT(index < mCount);
                if (kTransparentSkaters)
                    mModels[i]->SetOpacity(kSkaterOpacity, false);
                else if (!mInterpolatedData[index].collideable)
                    mModels[i]->SetOpacity(0.5f, false);
                else
                    mModels[i]->SetOpacity(mInterpolatedData[index].opacity * (1.0f / 255.0f), mInterpolatedData[index].opacityMainCameraOnly);

                mModels[i]->SetLocalToWorldMatrix(rw::math::vpu::Mult(mInterpolatedData[index].mHipsTransform, mInterpolatedData[index].root));
                mModels[i]->SetWipeoutFrames(mInterpolatedData[index].wipingOut);
                mModels[i]->SetWasRestored();
            }
        }
    }
}

/**
  \brief Reads a skater's pose into the body anim command system: the previous frame's pose (when
         not teleported), then this frame's blended over it.
  \param i           The skater.
  \param poseBuffer  Unused.
  \param bup         The update parameters.
*/
// 0x82E14528
void SkaterPresentation::UpdateBody(unsigned int i, rw::math::vpu::Matrix44 *poseBuffer, SkaterPresentation::BodyUpdateParams_t &bup)
#line 1492
{
    const Data *dataNext = &bup.dataNext[i];
    const Data *dataPrev = bup.frameDataMap[i] != -1 ? &bup.dataPrev[bup.frameDataMap[i]] : dataNext;
    if (!mInterpolatedData[i].wasteleported)
        ReadSkater(bup.acs, bup.hir, bup.qPtr, bup.tPtr, dataPrev, mReplaySQTBuffer[2 * i + 1].GetBuffer(), mReplaySQTBuffer[2 * i].GetBuffer());
    if (dataPrev != dataNext || mInterpolatedData[i].wasteleported)
    {
        ReadSkater(bup.acs, bup.hir, bup.qPtr, bup.tPtr, dataNext, mReplaySQTBuffer[2 * i + 1].GetBuffer(), mReplaySQTBuffer[2 * i + 1].GetBuffer());
        if (!mInterpolatedData[i].wasteleported)
            bup.acs->Blend(bup.percent);
    }
}

/**
  \brief Blends the skaters' bodies: reads each shown skater's pose, moves the root to the hips,
         twists the twist bones, skins the pose into each skater's pose buffer (hips transform
         first), and saves the local skater's pose while the scene's anim saver records.
  \param pbdm          The playback data manager.
  \param dataPrev      The previous frame's skaters.
  \param dataNext      This frame's skaters.
  \param frameDataMap  Each skater's index in the previous frame (-1 when it was not there).
  \param percent       The blend between the frames.
*/
// 0x82E14680
void SkaterPresentation::UpdateBodies(const Anim::PlaybackDataManager &pbdm, const SkaterPresentation::Data *dataPrev, const SkaterPresentation::Data *dataNext, const int *frameDataMap, const float percent)
#line 1520
{
    const Anim::PlaybackData *pbd = pbdm.GetPlaybackData(Skater::Names::szSkaterFullPlaybackData, 0);

    rw::math::vpu::Quaternion workBufferQ[95];
    rw::math::vpu::Vector3 workBufferT[95];
    BodyUpdateParams_t bup;
    bup.qPtr = workBufferQ;
    bup.tPtr = workBufferT;
    bup.dataPrev = dataPrev;
    bup.dataNext = dataNext;
    bup.frameDataMap = frameDataMap;
    bup.percent = percent;
    bup.acs = pbd->GetAnimCommandSystem();
    bup.hir = pbd->GetSkeleton();
    bup.hasFacePart = bup.hir->GetPartIndex(Skater::Skeleton::szFace_Offset0, bup.facepartIdx);
    bup.facenbBones = bup.hir->GetNbPartBones(bup.facepartIdx);
    bup.facepartOffset = bup.hir->GetPartOffset(bup.facepartIdx);
    AnimCmdSys::AnimCommandSystem *acs = bup.acs;

    acs->BeginCommandSet();
    for (unsigned int i = 0; i < mCount; ++i)
    {
        if (mModels[mInterpolatedData[i].playerIndex] && (!mInterpolatedData[i].ghosted || kbShowGhost))
        {
            acs->BeginCommands();
            UpdateBody(i, mInterpolatedData[i].mPoseBuffer.GetBuffer(), bup);
            acs->ExtractSQT(mReplaySQTBuffer[2 * i].GetBuffer());
            acs->EndCommands();
        }
    }
    acs->EndCommandSet();
    acs->Sync();

    MoveRootToHips();
    ComputeExpressions();

    acs->BeginCommandSet();
    for (unsigned int i = 0; i < mCount; ++i)
    {
        if (mModels[mInterpolatedData[i].playerIndex] && (!mInterpolatedData[i].ghosted || kbShowGhost))
        {
            acs->BeginCommands();
            acs->SetSQT(mReplaySQTBuffer[2 * i].GetBuffer());
            acs->SetMatrix(reinterpret_cast<const rw::math::vpu::Matrix44Affine *>(mModels[mInterpolatedData[i].playerIndex]->GetInvBindPoseMatrixBuffer()));
            acs->PoseWithMatMult();
            acs->ExtractMatrix(reinterpret_cast<rw::math::vpu::Matrix44Affine *>(mInterpolatedData[i].mPoseBuffer.GetBuffer()));
            acs->EndCommands();
        }
    }
    acs->EndCommandSet();
    acs->Sync();

    // The root bone is the hips transform.
    for (unsigned int i = 0; i < mCount; ++i)
        mInterpolatedData[i].mPoseBuffer.GetBuffer()[0] = mInterpolatedData[i].mHipsTransform;

    Scene::ICharacterAnimSaver *animSaver = TheSceneManager::Get().AnimSaver();
    if (animSaver->IsSaving())
    {
        // Without a local skater the index is -1 (as in the binary).
        const unsigned int localIndex = GetLocalPlayerIndex();
        if (mModels[localIndex])
        {
            rw::math::vpu::Matrix44 *poseBuffer = mPoseBufferForSave.GetBuffer();
            acs->BeginCommandSet();
            acs->BeginCommands();
            UpdateBody(localIndex, poseBuffer, bup);
            acs->Pose();
            acs->ExtractMatrix(reinterpret_cast<rw::math::vpu::Matrix44Affine *>(poseBuffer));
            acs->EndCommands();
            acs->EndCommandSet();
            acs->Sync();

            // Each bone relative to its parent.
            const unsigned int nbBones = mPoseBufferForSave.GetHierarchy()->GetNbBones();
            animSaver->SaveFrameBegin(nbBones);
            for (int bone = (int)nbBones - 1; bone >= 0; --bone)
            {
                const int parent = bup.hir->GetParent(bone);
                if (parent != -1 && parent != 0)
                    poseBuffer[bone] = poseBuffer[bone] * rw::math::vpu::Inverse(poseBuffer[parent]);
            }
            animSaver->SavePoseBuffer(&mModels[localIndex]->GetLocalToWorldMatrix(), poseBuffer);
            animSaver->SaveFrameEnd();
        }
    }
}

/**
  \brief Moves each skater's root to its hips: the hips bone's transform becomes the skater's hips
         transform (the hips bone is reset), and the skateboard bone is made relative to it.
*/
// 0x82DF8F40
void SkaterPresentation::MoveRootToHips()
#line 1649
{
    for (unsigned int i = 0; i < mCount; ++i)
    {




        AnimCmdSys::SQTExt &hips = mReplaySQTBuffer[2 * i].GetBuffer()[mHipsBone];
        mInterpolatedData[i].mHipsTransform = rw::math::vpu::Matrix44FromQuaternionTranslation(hips.mQuat, rw::math::vpu::Vector3(hips.mTrans.mV));
        hips.mScale = rw::math::vpu::Vector4(1.0f, 1.0f, 1.0f, 1.0f);
        hips.mTrans = rw::math::vpu::Vector4(0.0f, 0.0f, 0.0f, 1.0f);
        hips.mQuat = rw::math::vpu::Quaternion(0.0f, 0.0f, 0.0f, 1.0f);





        AnimCmdSys::SQTExt &skateboard = mReplaySQTBuffer[2 * i].GetBuffer()[mSkateboardBone];
        const rw::math::vpu::Matrix44 temp = rw::math::vpu::Mult(rw::math::vpu::Matrix44FromQuaternionTranslation(skateboard.mQuat, rw::math::vpu::Vector3(skateboard.mTrans.mV)), rw::math::vpu::Inverse(mInterpolatedData[i].mHipsTransform));
        skateboard.mScale = rw::math::vpu::Vector4(1.0f, 1.0f, 1.0f, 1.0f);
        skateboard.mQuat = rw::math::vpu::QuaternionFromMatrix44(temp, rw::math::vpu::VecFloat(rw::math::fpu::ZERO_FLOAT));
        skateboard.mTrans = temp.wAxis;


    }
}

/**
  \brief Twists a twist bone by part of its parent's twist: the parent's rotation from its bind
         pose, less its swing (the rotation taking the x axis where it goes), is a twist about x;
         ratio of that twist is applied to the twist bone's bind pose.
  \param qBPSrc  The parent's bind pose rotation.
  \param qSrc    The parent's rotation.
  \param qBPDst  The twist bone's bind pose rotation.
  \param qDst    Receives the twist bone's rotation.
  \param ratio   Part of the twist the bone takes.
*/
// 0x82DF9330
void SkaterPresentation::TwistThatBone(const rw::math::vpu::Quaternion &qBPSrc, const rw::math::vpu::Quaternion &qSrc, const rw::math::vpu::Quaternion &qBPDst, rw::math::vpu::Quaternion &qDst, float ratio)
#line 1674
{
    using namespace rw::math::vpu;



    const Quaternion qx = Mult(Inverse(qBPSrc), qSrc);
    const Vector3 v = TransformVector(Vector3(1.0f, 0.0f, 0.0f), qx);

    // The swing: the shortest rotation taking x to v.







    const float s = Sqrt(VecFloat(v.mV.y * v.mV.y + v.mV.z * v.mV.z)).GetFloat();
    const float angle = ATan2(VecFloat(s), VecFloat(v.mV.x)).GetFloat();

    const float cosa = Cos(VecFloat(angle * 0.5f)).GetFloat();
    const float sina = Sin(VecFloat(angle * 0.5f)).GetFloat();

    const float x = sina * (1.0f / s);

    const Quaternion twist = Mult(Quaternion(0.0f, x * v.mV.z, -(x * v.mV.y), cosa), qx);

    // The twist about x, the shorter way round.
    float twistAngle;
    if (twist.mV.w < 0.0f)
        twistAngle = ATan2(VecFloat(-twist.mV.x), VecFloat(-twist.mV.w)).GetFloat();
    else
        twistAngle = ATan2(VecFloat(twist.mV.x), VecFloat(twist.mV.w)).GetFloat();


    const float c = Cos(VecFloat(twistAngle * ratio)).GetFloat();
    const float sn = Sin(VecFloat(twistAngle * ratio)).GetFloat();

    qDst = Quaternion(sn, 0.0f, 0.0f, c);

    qDst = Mult(qBPDst, qDst);
}

/**
  \brief Twists each skater's arm, forearm and upper leg twist bones by their share of the twist
         of the bone above (animation_twistbones ratios).
*/
// 0x82DFFF38
void SkaterPresentation::ComputeExpressions()
#line 1714
{
    for (unsigned int i = 0; i < mCount; ++i)
    {
        AnimCmdSys::SQTExt *sqt = mReplaySQTBuffer[2 * i].GetBuffer();
        const AnimCmdSys::SQTExt *bindPose = mBPSQTBuffer.GetBuffer();





#line 1723
        TwistThatBone(bindPose[mLeftArm].mQuat, sqt[mLeftArm].mQuat, bindPose[mLeftArmTwist].mQuat, sqt[mLeftArmTwist].mQuat, TheGlobalAttributes::Get().animation_twistbones->ArmTwistRatio());
        TwistThatBone(bindPose[mLeftForeArm].mQuat, sqt[mLeftForeArm].mQuat, bindPose[mLeftForeArmTwist].mQuat, sqt[mLeftForeArmTwist].mQuat, TheGlobalAttributes::Get().animation_twistbones->ForeArmTwistRatio());
        TwistThatBone(bindPose[mLeftForeArm].mQuat, sqt[mLeftForeArm].mQuat, bindPose[mLeftForeArmTwist1].mQuat, sqt[mLeftForeArmTwist1].mQuat, TheGlobalAttributes::Get().animation_twistbones->ForeArmTwist1Ratio());
        TwistThatBone(bindPose[mLeftUpLeg].mQuat, sqt[mLeftUpLeg].mQuat, bindPose[mLeftUpLegTwist].mQuat, sqt[mLeftUpLegTwist].mQuat, TheGlobalAttributes::Get().animation_twistbones->UpLegTwistRatio());

        TwistThatBone(bindPose[mRightArm].mQuat, sqt[mRightArm].mQuat, bindPose[mRightArmTwist].mQuat, sqt[mRightArmTwist].mQuat, TheGlobalAttributes::Get().animation_twistbones->ArmTwistRatio());
        TwistThatBone(bindPose[mRightForeArm].mQuat, sqt[mRightForeArm].mQuat, bindPose[mRightForeArmTwist].mQuat, sqt[mRightForeArmTwist].mQuat, TheGlobalAttributes::Get().animation_twistbones->ForeArmTwistRatio());
        TwistThatBone(bindPose[mRightForeArm].mQuat, sqt[mRightForeArm].mQuat, bindPose[mRightForeArmTwist1].mQuat, sqt[mRightForeArmTwist1].mQuat, TheGlobalAttributes::Get().animation_twistbones->ForeArmTwist1Ratio());
        TwistThatBone(bindPose[mRightUpLeg].mQuat, sqt[mRightUpLeg].mQuat, bindPose[mRightUpLegTwist].mQuat, sqt[mRightUpLegTwist].mQuat, TheGlobalAttributes::Get().animation_twistbones->UpLegTwistRatio());
    }
}

/**
  \brief Blends a skater's root transform (slerp and lerp) and opacity between two frames.
  \param pSkaterPresEnt  The skater's render model (unused).
  \param pbd             The playback data (unused).
  \param dataPrev        The previous frame's skater.
  \param dataNext        This frame's skater.
  \param result          Receives the blend.
  \param percent         The blend between the frames.
*/
// 0x82DF9848
void SkaterPresentation::UpdateSkater(SkaterPresEntity *pSkaterPresEnt, const Anim::PlaybackData *pbd, const SkaterPresentation::Data *dataPrev, const SkaterPresentation::Data *dataNext, SkaterPresentation::DataPostBlend *result, float percent)
#line 1779
{

    if (dataPrev != dataNext)
    {

        const rw::math::vpu::QuatPos prevRootQuat = dataPrev->root;
        const rw::math::vpu::QuatPos nextRootQuat = dataNext->root;

        rw::math::vpu::QuatPos resultQuatPos;
        resultQuatPos.quat = rw::math::vpu::SLerp(prevRootQuat.quat, nextRootQuat.quat, rw::math::vpu::VecFloat(percent));

        resultQuatPos.pos = rw::math::vpu::Lerp(prevRootQuat.pos, nextRootQuat.pos, rw::math::vpu::VecFloat(percent));
        result->root = rw::math::vpu::Matrix44FromQuaternionTranslation(resultQuatPos.quat, resultQuatPos.pos);


        result->opacity = (__int64)(((float)dataNext->opacity - (float)dataPrev->opacity) * percent + (float)dataPrev->opacity);

    }
    else
    {

        result->root = rw::math::vpu::Matrix44FromQuaternionTranslation(dataPrev->root.quat, dataPrev->root.pos);

        result->opacity = dataPrev->opacity;
    }


    result->wasteleported = dataPrev->wasteleported;
}

/**
  \brief Debug display of the skaters' render models, with cv_ShowRenderSkeleton their skinned
         skeletons: a line from each bone to its parent.
*/
// 0x82E0C198
void SkaterPresentation::DebugDraw()
#line 1808
{
    for (unsigned int i = 0; i < mCount; ++i)
    {




        if (mModels[i])
        {
            mModels[i]->DebugDraw();

            if (cv_ShowRenderSkeleton)
            {
                AutoDepthState depthState(States::ZTestEnable_ZWriteDisable);
                AutoBlendState blendState(States::CSrcSrcAlpha_CDestInvSrcAlpha_Add);

                Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_GAMEVIEWPORT1);

                const rw::math::vpu::Matrix44 *poseBuffer = mInterpolatedData[i].mPoseBuffer.GetBuffer();
                const Anim::HierarchyData *hir = mInterpolatedData[i].mPoseBuffer.GetHierarchy();
                const rw::math::vpu::Matrix44 &LtoW = mModels[i]->GetLocalToWorldMatrix();
                const rw::math::vpu::Matrix44 *invBindPose = mModels[i]->GetInvBindPoseMatrixBuffer();
                rw::math::vpu::Matrix44 temp;
                rw::math::vpu::Matrix44 parentTemp;
                for (unsigned int bone = 0; bone < hir->GetNbBones(); ++bone)
                {
                    const int parent = hir->GetParent(bone);
                    if (parent != -1)
                    {
                        temp = rw::math::vpu::Mult(rw::math::vpu::Inverse(invBindPose[bone]), poseBuffer[bone]);
                        parentTemp = rw::math::vpu::Mult(rw::math::vpu::Inverse(invBindPose[parent]), poseBuffer[parent]);

                        Render::SimpleDraw::Line(temp.wAxis, parentTemp.wAxis, xcore::tRGBA(0.0f, 1.0f, 1.0f, 1.0f), LtoW).Draw();
                    }
                }
            }
        }
    }
}

} // namespace Sk8
