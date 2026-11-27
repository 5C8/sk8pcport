// (c) Electronic Arts. All Rights Reserved.
/// \file livingworldpresentitymanager.cpp
/// Sk8::cLivingWorldPresEntityManager: creates, updates and destroys the presentation entities of the
/// living world (pedestrians, full hand/face pedestrians, vehicles, props) from the replay data, and runs
/// their animation command systems.
#include "livingworldpresentitymanager.h"
#include "livingworldpresmemorymanager.h"
#include "anim/animcmd/animsys.h"
#include "anim/database.h"
#include "anim/databasemanager.h"
#include "animcmd/animcommandsystem.h"
#include "user/acsshareduserinclude.h"
#include "assets/gameassetmanager.h"
#include "EASTL/sort.h"
#include "generated/eventsys/messages/cmsgassetpresdreglwschema.h"
#include "generated/eventsys/messages/cmsgassetpresreglwschema.h"
#include "livingworld/entity/pedestrian/pedestriancallbacktypes.h"
#include "livingworld/livingworldconstants.h"
#include "main/simpres/presthreadbroadcaster.h"
#include "main/sk8appman.h"
#include "presentation/livingworld/pedestrian/fullhandfaceprespedestrian.h"
#include "presentation/livingworld/prop/presprop.h"
#include "presentation/livingworld/vehicle/presvehicle.h"
#include "presentation/presentation.h"
#include "scaffold/attrib/attribsysutils.h"
#include "scaffold/singletons/thexallocator.h"
#include "presentation/livingworld/livingworldpresentationtypes.h"
#include <string.h>

namespace Sk8 {

typedef SingletonHolder<Anim::DataBaseManager, DynamicMemorySingletonTypeTraits<Anim::DataBaseManager> > TheDataBaseManager;
typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > TheGameAssetManager;
typedef SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> > TheFileLoader;

static cVarBoolRef kAssertOnMissingPedestrianAnimationLookup("AI_LivingWorld", "kAssertOnMissingPedestrianAnimationLookup", "Assert on Missing Pedestrian Animation Lookup", false, NULL);

/**
  \brief lower_bound predicate: whether the entity's living world ID is below id.
*/
// 0x82E8CCF0
bool FindLivingWorldEnityByID::operator()(const cLivingWorldPresEntity *entity, unsigned int id) const
{
    return entity->GetEntityID() < id;
}

/**
  \brief Sort predicate: whether entity1's living world ID is below entity2's.
*/
// 0x82E8CD50
bool SortLivingWorldEnityByID::operator()(const cLivingWorldPresEntity *entity1, const cLivingWorldPresEntity *entity2) const
{
    return entity1->GetEntityID() < entity2->GetEntityID();
}

/**
  \brief Creates the memory pools, the pedestrian, full hand/face pedestrian and vehicle animation
         systems and the hand/face systems; finds the bone ranges the marquee pedestrians replace;
         makes the identity buffers used for characters missing from the command buffer; registers
         with the scene and shadow views and for the living world schema messages.
*/
// 0x82EB25A0
cLivingWorldPresEntityManager::cLivingWorldPresEntityManager()
    : RenderPresentation()
    , PedestrianRigName(LivingWorld::kPedestrianRigName)
    , PedestrianACS(NULL)
    , mRegisteredDefaultPedestrianInvBindPoseId(-1)
    , mRegisteredPedestrianInvBindPoseId(-1)
    , MarqueeDBBuffer(NULL)
    , MarqueePedestrianDB(NULL)
    , MarqueePedestrianRigName("rig_Tpose")
    , MarqueePedestrianACS(NULL)
    , MarqueeFaceBindPoseFetchSystem(NULL)
    , MarqueeFaceBindPosePlaybackData(NULL)
    , mVehicleRigName(LivingWorld::kVehicleRigName)
    , mVehicleACS(NULL)
    , MemoryManager(NULL)
    , MissingCharacterExtractMatrixBuffer(NULL)
    , MissingCharacterSetMatrixBuffer(NULL)
    , MissingCharacterExtractSQTBuffer(NULL)
    , MissingCharacterSetSQTBuffer(NULL)
{
    MemoryManager = new (kMemCategory_LivingWorld, "cLivingWorldPresEntityManager::MemoryManager", EA::Allocator::MEM_PERM) cLivingWorldPresMemoryManager;
    InitPropMemory();

    InitRegularPedestrianAnimSys();
    InitFullHandFacePedestrianAnimSys();

    const Anim::HierarchyData *hierarchies[LivingWorld::ePedestrianHandFaceTypes_Count] = { PedestrianTypeAnimData.mHir, MarqueeTypeAnimData.mHir };
    PedestrianHandFaceManager.InitHandFaceAnimSys(hierarchies);

    // The marquee pedestrians take the base skeleton (Trajectory .. Prop_Root) from the regular
    // pedestrian animation and the face bones (Face .. UpperLip) from the face bind pose.
    MarqueeBaseSkeletonReplaceInfo.Offset = MarqueeTypeAnimData.mHir->GetBone(Util::FastString<30>("Trajectory"));
    MarqueeBaseSkeletonReplaceInfo.BoneCount = PedestrianTypeAnimData.mHir->GetBone(Util::FastString<30>("Prop_Root")) - PedestrianTypeAnimData.mHir->GetBone(Util::FastString<30>("Trajectory")) + 1;
    FaceBindPoseReplaceInfo.Offset = MarqueeTypeAnimData.mHir->GetBone(Util::FastString<30>("Face"));
    FaceBindPoseReplaceInfo.BoneCount = MarqueeTypeAnimData.mHir->GetBone(Util::FastString<30>("UpperLip")) - MarqueeTypeAnimData.mHir->GetBone(Util::FastString<30>("Face")) + 1;

    InitVehicleAnimSys();

    // What the animation callbacks hand out for characters the command buffer names but the
    // presentation does not have: identity matrices and SQTs (one full hand/face pedestrian's worth).
    MissingCharacterExtractMatrixBuffer = reinterpret_cast<rw::math::vpu::Matrix44 *>(MemoryManager->RequestBlock(cLivingWorldPresMemoryManager::eLivingWorldPresMemStore_FullHandFaceMatrices));
    MissingCharacterSetMatrixBuffer = reinterpret_cast<rw::math::vpu::Matrix44 *>(MemoryManager->RequestBlock(cLivingWorldPresMemoryManager::eLivingWorldPresMemStore_FullHandFaceMatrices));
    MissingCharacterExtractSQTBuffer = reinterpret_cast<AnimCmdSys::SQTExt *>(MemoryManager->RequestBlock(cLivingWorldPresMemoryManager::eLivingWorldPresMemStore_FullHandFaceSQTs));
    MissingCharacterSetSQTBuffer = reinterpret_cast<AnimCmdSys::SQTExt *>(MemoryManager->RequestBlock(cLivingWorldPresMemoryManager::eLivingWorldPresMemStore_FullHandFaceSQTs));

    for (unsigned int bone = 0; bone < MarqueeTypeAnimData.mHir->GetNbBones(); ++bone)
    {
        MissingCharacterSetMatrixBuffer[bone].SetIdentity();
        MissingCharacterSetSQTBuffer[bone].mScale = rw::math::vpu::GetVector4_One();
        MissingCharacterSetSQTBuffer[bone].mQuat = rw::math::vpu::GetQuaternion_Identity();
        MissingCharacterSetSQTBuffer[bone].mTrans = rw::math::vpu::GetVector4_Zero();
    }

    AddRenderView(&Render::RenderMan::Get()->GetRenderView(Render::eSceneView));
    AddRenderView(&Render::RenderMan::Get()->GetRenderView(Render::eShadowView));

    RegLWSchemaHandle = SK8App->GetPresThreadBroadcaster().AddHandler(this, &cLivingWorldPresEntityManager::ReceiveRegLWSchemaMsg, 0);
    DRegLWSchemaHandle = SK8App->GetPresThreadBroadcaster().AddHandler(this, &cLivingWorldPresEntityManager::ReceiveDRegLWSchemaMsg, 0);
}

/**
  \brief Destroys every entity, the animation systems, the recipes, the missing character buffers
         and the memory pools.
*/
// 0x82EA8E78
cLivingWorldPresEntityManager::~cLivingWorldPresEntityManager()
{
    Flush();

    DestroyVehicleAnimSys();
    DestoryFullHandFacePedestrianAnimSys();
    DestroyRegularPedestrianAnimSys();
    PedestrianHandFaceManager.DestroyHandFaceAnimSys();

    EntitySchemaMap.clear();

    MemoryManager->FreeBlock(cLivingWorldPresMemoryManager::eLivingWorldPresMemStore_FullHandFaceMatrices, MissingCharacterExtractMatrixBuffer);
    MemoryManager->FreeBlock(cLivingWorldPresMemoryManager::eLivingWorldPresMemStore_FullHandFaceMatrices, MissingCharacterSetMatrixBuffer);
    MemoryManager->FreeBlock(cLivingWorldPresMemoryManager::eLivingWorldPresMemStore_FullHandFaceSQTs, MissingCharacterExtractSQTBuffer);
    MemoryManager->FreeBlock(cLivingWorldPresMemoryManager::eLivingWorldPresMemStore_FullHandFaceSQTs, MissingCharacterSetSQTBuffer);

    DeInitMemory();
}

/**
  \brief The regular or full hand/face pedestrian with a living world ID, or NULL.
*/
// 0x82E96258
const cPresPedestrian *cLivingWorldPresEntityManager::GetPresPedestrian(unsigned int id) const
{
    eastl::fixed_vector<cPresPedestrian *,60,0,eastl::allocator>::const_iterator it = eastl::lower_bound(Pedestrians.begin(), Pedestrians.end(), id, FindLivingWorldEnityByID());

    if (it == Pedestrians.end() || (*it)->GetEntityID() != id)
        return NULL;

    return *it;
}

// 0x82E962F8
cPresPedestrian *cLivingWorldPresEntityManager::GetPresPedestrian(unsigned int id)
{
    eastl::fixed_vector<cPresPedestrian *,60,0,eastl::allocator>::iterator it = eastl::lower_bound(Pedestrians.begin(), Pedestrians.end(), id, FindLivingWorldEnityByID());

    if (it == Pedestrians.end() || (*it)->GetEntityID() != id)
        return NULL;

    return *it;
}

/**
  \brief The full hand/face pedestrian with a living world ID, or NULL.
*/
// 0x82E96398
cFullHandFacePresPedestrian *cLivingWorldPresEntityManager::GetFullHandFacePresPedestrian(unsigned int id)
{
    eastl::fixed_vector<cFullHandFacePresPedestrian *,3,0,eastl::allocator>::iterator it = eastl::lower_bound(FullHandFacePedestrians.begin(), FullHandFacePedestrians.end(), id, FindLivingWorldEnityByID());

    if (it == FullHandFacePedestrians.end() || (*it)->GetEntityID() != id)
        return NULL;

    return *it;
}

// 0x82E96438
const cFullHandFacePresPedestrian *cLivingWorldPresEntityManager::GetFullHandFacePresPedestrian(unsigned int id) const
{
    eastl::fixed_vector<cFullHandFacePresPedestrian *,3,0,eastl::allocator>::const_iterator it = eastl::lower_bound(FullHandFacePedestrians.begin(), FullHandFacePedestrians.end(), id, FindLivingWorldEnityByID());

    if (it == FullHandFacePedestrians.end() || (*it)->GetEntityID() != id)
        return NULL;

    return *it;
}

/**
  \brief The vehicle with a living world ID, or NULL.
*/
// 0x82E964D8
const cPresVehicle *cLivingWorldPresEntityManager::GetPresVehicle(unsigned int id) const
{
    eastl::fixed_vector<cPresVehicle *,24,0,eastl::allocator>::const_iterator it = eastl::lower_bound(Vehicles.begin(), Vehicles.end(), id, FindLivingWorldEnityByID());

    if (it == Vehicles.end() || (*it)->GetEntityID() != id)
        return NULL;

    return *it;
}

// 0x82E96578
cPresVehicle *cLivingWorldPresEntityManager::GetPresVehicle(unsigned int id)
{
    eastl::fixed_vector<cPresVehicle *,24,0,eastl::allocator>::iterator it = eastl::lower_bound(Vehicles.begin(), Vehicles.end(), id, FindLivingWorldEnityByID());

    if (it == Vehicles.end() || (*it)->GetEntityID() != id)
        return NULL;

    return *it;
}

/**
  \brief Creates the vehicle pools: up to 24 vehicles, their pose matrices and procedural SQTs.
  \param hir  The vehicle hierarchy.
*/
// 0x82E8CE28
void cLivingWorldPresEntityManager::InitVehicleMemory(const Anim::HierarchyData *hir)
{
    MemoryManager->Init(cLivingWorldPresMemoryManager::eLivingWorldPresMemStore_Vehicles, sizeof(cPresVehicle), 24, "PresVehicle MemStore");
    MemoryManager->Init(cLivingWorldPresMemoryManager::eLivingWorldPresMemStore_VehicleMatrices, hir->GetNbBones() * sizeof(rw::math::vpu::Matrix44), 48, "PresVehicle Matrices MemStore");
    MemoryManager->Init(cLivingWorldPresMemoryManager::eLivingWorldPresMemStore_VehicleProcSQTs, hir->GetNbBones() * sizeof(AnimCmdSys::SQTExt), 24, "PresVehicle ProcSQTs MemStore");
}

/**
  \brief Creates the regular pedestrian pools: up to 60 pedestrians, their pose matrices and
         post-adjust SQTs.
  \param hir  The pedestrian hierarchy.
*/
// 0x82E8CED8
void cLivingWorldPresEntityManager::InitRegularPedestrianMemory(const Anim::HierarchyData *hir)
{
    MemoryManager->Init(cLivingWorldPresMemoryManager::eLivingWorldPresMemStore_Pedestrians, sizeof(cPresPedestrian), 60, "PresPedestrian MemStore");
    MemoryManager->Init(cLivingWorldPresMemoryManager::eLivingWorldPresMemStore_PedestrianMatrices, hir->GetNbBones() * sizeof(rw::math::vpu::Matrix44), 60, "PresPedestrian Matrices MemStore");
    MemoryManager->Init(cLivingWorldPresMemoryManager::eLivingWorldPresMemStore_PedestrianPostAdjustSQTs, hir->GetNbBones() * sizeof(AnimCmdSys::SQTExt), 60, "PresPedestrian PostAdjustSQTs MemStore");
}

/**
  \brief Creates the full hand/face pedestrian pools: up to 3 pedestrians and 8 matrix and SQT
         buffers (theirs, and the missing character buffers).
  \param hir  The marquee pedestrian hierarchy.
*/
// 0x82E8CF88
void cLivingWorldPresEntityManager::InitFullHandFacePedestrianMemory(const Anim::HierarchyData *hir)
{
    MemoryManager->Init(cLivingWorldPresMemoryManager::eLivingWorldPresMemStore_FullHandFacePedestrians, sizeof(cFullHandFacePresPedestrian), 3, "PresFullHandFacePedestrian MemStore");
    MemoryManager->Init(cLivingWorldPresMemoryManager::eLivingWorldPresMemStore_FullHandFaceMatrices, hir->GetNbBones() * sizeof(rw::math::vpu::Matrix44), 8, "PresFullHandFacePedestrian Matrices MemStore");
    MemoryManager->Init(cLivingWorldPresMemoryManager::eLivingWorldPresMemStore_FullHandFaceSQTs, hir->GetNbBones() * sizeof(AnimCmdSys::SQTExt), 8, "PresFullHandFacePedestrian SQTs MemStore");
}

/**
  \brief Creates the prop pool: up to 256 props.
*/
// 0x82E8D038
void cLivingWorldPresEntityManager::InitPropMemory()
{
    MemoryManager->Init(cLivingWorldPresMemoryManager::eLivingWorldPresMemStore_Props, sizeof(cPresProp), 256, "PresProp MemStore");
}

/**
  \brief Frees the pools and the memory manager.
*/
// 0x82E93ED0
void cLivingWorldPresEntityManager::DeInitMemory()
{
    MemoryManager->DeInit();
    delete MemoryManager;
    MemoryManager = NULL;
}

// 0x82EB1A20
void cLivingWorldPresEntityManager::ReceiveRegLWSchemaMsg(const cMsgAssetPresRegLWSchema &msg)
{
    RegRecipe(msg.GetRecipeID());
}

// 0x82EAE490
void cLivingWorldPresEntityManager::ReceiveDRegLWSchemaMsg(const cMsgAssetPresDRegLWSchema &msg)
{
    DRegRecipe(msg.GetRecipeID());
}

/**
  \brief Remembers a living world character recipe (once loaded), so that entities using it can be
         created.
  \param assetID  The recipe.
*/
// 0x82EAE4A0
void cLivingWorldPresEntityManager::RegRecipe(assman::cAssetID assetID)
{
    Schema::CharacterSchema *recipe = TheGameAssetManager::Get().GetRegistryObject<Schema::CharacterSchema>(assetID);

    if (recipe != NULL)
    {
        tEntitySchemaMap::iterator it = EntitySchemaMap.find(assetID);
        if (it == EntitySchemaMap.end())
            EntitySchemaMap[assetID] = recipe;
    }
}

/**
  \brief Forgets a living world character recipe and destroys the full hand/face pedestrians that
         use it.
  \param assetID  The recipe.
*/
// 0x82EA9030
void cLivingWorldPresEntityManager::DRegRecipe(assman::cAssetID assetID)
{
    tEntitySchemaMap::iterator it = EntitySchemaMap.find(assetID);
    if (it != EntitySchemaMap.end())
        EntitySchemaMap.erase(it);

    unsigned int fullHandFaceCharacterIds[3];
    unsigned int numFullHandFaceCharacters = 0;

    for (unsigned int i = 0; i < FullHandFacePedestrians.size(); ++i)
    {
        if (FullHandFacePedestrians[i]->GetRecipe()->GetAssetID() == assetID)
            fullHandFaceCharacterIds[numFullHandFaceCharacters++] = FullHandFacePedestrians[i]->GetEntityID();
    }

    for (unsigned int i = 0; i < numFullHandFaceCharacters; ++i)
    {
        tLivingWorldPresEntityMap::iterator entityIt = PresEntityMap.find(fullHandFaceCharacterIds[i]);
        if (entityIt != PresEntityMap.end())
            PresEntityMap.erase(entityIt);

        DestroyLivingWorldEntity(LivingWorld::tEntityLivingWorldID(fullHandFaceCharacterIds[i]));
    }
}

/**
  \brief Builds the bind pose SQTs of every vehicle model (livingworld_models under the vehicles
         collection, loaded, with a pose of its model file name in the vehicle animations).
*/
// 0x82EAE560 (#line: the assert reports line 367, as in the binary)
void cLivingWorldPresEntityManager::InitVehicleAnimDataMap()
#line 340
{
    eastl::vector<unsigned __int64> modelKeys;
    AttribSysUtils::GetLeafCollections(Attrib::Gen::livingworld_models::ClassKey(), 0x8BE1D151F9DA2D29ull, modelKeys);

    const unsigned int numModelKeys = modelKeys.size();

    for (unsigned int i = 0; i < numModelKeys; ++i)
    {
        const unsigned __int64 modelKey = modelKeys[i];
        Attrib::Gen::livingworld_models model(modelKey, 0);

        if (model.Load_Model())
        {
            Anim::PlaybackData *playbackData = Presentation::Get()->GetPlaybackDataManager().GetPlaybackData(LivingWorld::kVehiclePlaybackName, 0);

            if (playbackData != NULL)
            {
                const Anim::DataHeaderSt *pose = playbackData->GetPose(Util::FastString<36>(model.Model_File_Name()));

                if (pose != NULL)
                {
                    tVehicleAnimDataMap::iterator vehicleAnimDataIter = mVehicleAnimDataMap.find(modelKey);
                    if (vehicleAnimDataIter == mVehicleAnimDataMap.end())
                    {
                        tLivingWorldPresEntityTypeAnimData *animData = new (kMemCategory_LivingWorld, "tLivingWorldPresEntityTypeAnimData", EA::Allocator::MEM_PERM) tLivingWorldPresEntityTypeAnimData;
                        animData->mHir = playbackData->GetSkeleton();
                        const unsigned int numBones = animData->mHir->GetNbBones();
                        XCORE_ASSERT(numBones > 0);

                        animData->mBindPoseSQTs = TheXAllocator::Get().GetVectorAllocator(kMemCategory_LivingWorld).AllocVectorPtr<AnimCmdSys::SQTExt>(numBones, "VehicleBindPoseSQTs");

                        Anim::AnimCmd::FetchSys *fetchSys = playbackData->GetFetchSys();
                        fetchSys->SetHasTrajectoryBone(false);
                        fetchSys->GetSQTsForPose(fetchSys->GetPoseGuid(pose), animData->mBindPoseSQTs);

                        mVehicleAnimDataMap[modelKey] = animData;
                    }
                }
            }
        }
    }
}

/**
  \brief Frees the vehicle bind pose SQTs and empties the map.
*/
// 0x82E98320
void cLivingWorldPresEntityManager::DeInitVehicleAnimDataMap()
{
    for (tVehicleAnimDataMap::iterator it = mVehicleAnimDataMap.begin(); it != mVehicleAnimDataMap.end(); ++it)
    {
        tLivingWorldPresEntityTypeAnimData *animData = it->second;

        if (animData != NULL)
        {
            TheXAllocator::Get().GetVectorAllocator(kMemCategory_LivingWorld).Free(animData->mBindPoseSQTs);
            delete animData;
        }
    }

    mVehicleAnimDataMap.clear();
}

/**
  \brief Creates the regular pedestrian animation system on the full pedestrian database: its anim
         command system (60 characters, recorded command buffers), playback data, callbacks, the
         fixed bind pose SQTs and identity inverse bind pose, and the pools.
*/
// 0x82E9CA18
#line 406
void cLivingWorldPresEntityManager::InitRegularPedestrianAnimSys()
{
    const Anim::DataBase *db = TheDataBaseManager::Get().GetDataBase(LivingWorld::kFullPedestrianDBName);

    AnimCmdSys::ACSParams params;
    params.SetSQTMatrixMaximums(4, 2, 12, 0, 1);
    params.SetSQTMatrixAverages(AverageFetchesPerPedestrian, AverageSetReplaceSQTNodesPerPedestrian, AverageFetchesPerPedestrian + AverageSetReplaceSQTNodesPerPedestrian + AverageOtherSQTsPerPedestrian, 0.0f, 1.0f);
    params.MaxNBlendCommandsPerAnimEntity = 2;
    params.MaxRegisteredSQTBuffers = 1;
    params.MaxRegisteredMatrixBuffers = 2;
    params.mode = AnimCmdSys::CMDBUFFER;
    params.fetchmode = AnimCmdSys::FETCHFRAME;
    params.category = AnimCmdSys::JOB_CATEGORY_2;

    const Anim::HierarchyData *hir = db->GetHierarchy();
    Anim::AnimCmd::FetchSys *fSys;
    PedestrianACS = Presentation::Get()->GetACSManager().NewACS(TheDataBaseManager::Get(), Util::FastString<36>("FullPedestrianACS"), hir, fSys, 60, params, 0.0f, true, 0);

    Anim::PlaybackData *playbackData = new Anim::PlaybackData(Presentation::Get()->GetPlaybackDataManager(), LivingWorld::kPedestrianPlaybackName, 0);
    playbackData->SetAnimCommandSystem(PedestrianACS);
    playbackData->SetFetchSys(fSys);
    playbackData->SetSkeleton(db->GetHierarchy());
    playbackData->GetDBList().push_back(db);

    // The command buffer names the characters; these callbacks map them to their buffers.
    PedestrianACS->RegisterExtractMatrixCallback(GetPedestrianPoseBufferFromCharacterID, (unsigned int)this);
    PedestrianACS->RegisterExtractSQTCallback(GetPedestrianSQTBufferFromCharacterID, (unsigned int)this);
    PedestrianACS->RegisterSetSQTCallback(SetPedestrianSQTCommandCallback, (unsigned int)this);
    PedestrianACS->RegisterSetMatrixCallback(GetPedestrianInvBindPoseBufferFromCharacterID, (unsigned int)this);

    // The system keeps its own copies of the fixed buffers.
    xcore::XVectorPtr<AnimCmdSys::SQTExt> bindPoseSQTs = TheXAllocator::Get().GetVectorAllocator(kMemCategory_LivingWorld).AllocVectorPtr<AnimCmdSys::SQTExt>(hir->GetNbBones(), "PedestrianBindPoseSQTs");
    fSys->GetSQTsForPose(fSys->GetPoseGuid(playbackData->GetPose(PedestrianRigName)), bindPoseSQTs);
    PedestrianACS->RegisterFixedSQT(bindPoseSQTs.GetPtr());
    TheXAllocator::Get().GetVectorAllocator(kMemCategory_LivingWorld).Free(bindPoseSQTs);

    xcore::XVectorPtr<rw::math::vpu::Matrix44> invBindPoseMats = TheXAllocator::Get().GetVectorAllocator(kMemCategory_LivingWorld).AllocVectorPtr<rw::math::vpu::Matrix44>(hir->GetNbBones(), "cLivingWorldPresEntityManager::InvBindPoseMats");
    for (unsigned int bone = 0; bone < hir->GetNbBones(); ++bone)
        invBindPoseMats[bone].SetIdentity();
    mRegisteredDefaultPedestrianInvBindPoseId = PedestrianACS->RegisterFixedMatrix(reinterpret_cast<rw::math::vpu::Matrix44Affine *>(invBindPoseMats.GetPtr()));
    TheXAllocator::Get().GetVectorAllocator(kMemCategory_LivingWorld).Free(invBindPoseMats);

    PedestrianTypeAnimData.mHir = hir;
    InitRegularPedestrianMemory(hir);
}

// 0x82E93F48
#line 477
void cLivingWorldPresEntityManager::DestroyRegularPedestrianAnimSys()
{
    if (PedestrianTypeAnimData.mBindPoseSQTs.GetPtr() != NULL)
        TheXAllocator::Get().GetVectorAllocator(kMemCategory_LivingWorld).Free(PedestrianTypeAnimData.mBindPoseSQTs);
}

/**
  \brief Creates the full hand/face (marquee) pedestrian animation system: loads its database, its
         anim command system (3 characters), bind pose SQTs, the face bind pose playback data and the
         face bind pose buffers, and the pools.
*/
// 0x82E9D8A0 (#line: the asserts report lines 543 and 545, as in the binary)
void cLivingWorldPresEntityManager::InitFullHandFacePedestrianAnimSys()
#line 488
{
    MarqueeDBBuffer = static_cast<char *>(TheFileLoader::Get().SyncLoad("data\\anim/SkaterPresentationLWDB.abin", NULL, 1, 16, &TheXAllocator::Get().GetCoreAllocator(kMemCategory_Anim)));
    MarqueePedestrianDB = new (kMemCategory_Anim, "cLivingWorldPresEntityManager::MarqueePedestrianDB", EA::Allocator::MEM_PERM) Anim::DataBase(TheDataBaseManager::Get());
    MarqueePedestrianDB->SetDBContent(MarqueeDBBuffer, Anim::DataBase::E_DONT_DELETE);

    AnimCmdSys::ACSParams params;
    params.SetSQTMatrixMaximums(0, 4, 5, 1, 2);
    params.SetSQTMatrixDefaultAverages();
    params.MaxNBlendCommandsPerAnimEntity = 0;
    params.MaxRegisteredSQTBuffers = 0;
    params.MaxRegisteredMatrixBuffers = 1;
    params.mode = AnimCmdSys::CMDBUFFER;
    params.fetchmode = AnimCmdSys::FETCHFRAME;
    params.category = AnimCmdSys::JOB_CATEGORY_2;

    const Anim::HierarchyData *hir = MarqueePedestrianDB->GetHierarchy();
    Anim::AnimCmd::FetchSys *fSys;
    MarqueePedestrianACS = Presentation::Get()->GetACSManager().NewACS(TheDataBaseManager::Get(), Util::FastString<36>("FullHandFacePedestrianACS"), hir, fSys, 3, params, 0.0f, true, 0);

    MarqueeTypeAnimData.mHir = hir;
    MarqueeTypeAnimData.mBindPoseSQTs = TheXAllocator::Get().GetVectorAllocator(kMemCategory_LivingWorld).AllocVectorPtr<AnimCmdSys::SQTExt>(hir->GetNbBones(), "FullHandFacePedestrianBindPoseSQTs");
    fSys->GetSQTsForPose(fSys->GetPoseGuid(MarqueePedestrianDB->GetPose(MarqueePedestrianRigName)), MarqueeTypeAnimData.mBindPoseSQTs);

    // Each marquee pedestrian's face bind pose (from its recipe) is fetched into its own buffer.









    MarqueeFaceBindPosePlaybackData = Presentation::Get()->GetPlaybackDataManager().GetPlaybackData(Util::FastString<36>("SkaterFace"), 0);





















    XCORE_ASSERT(this->MarqueeFaceBindPosePlaybackData != 0);
    MarqueeFaceBindPoseFetchSystem = MarqueeFaceBindPosePlaybackData->GetFetchSys();
    XCORE_ASSERT(this->MarqueeFaceBindPoseFetchSystem != 0);

    for (unsigned int i = 0; i < 3; ++i)
        FaceBindPoseBuffer[i] = TheXAllocator::Get().GetVectorAllocator(kMemCategory_LivingWorld).AllocVectorPtr<AnimCmdSys::SQTExt>(MarqueeFaceBindPosePlaybackData->GetSkeleton()->GetNbBones(), "FaceBindPoseBuffer");

    InitFullHandFacePedestrianMemory(hir);
}

/**
  \brief Frees the marquee pedestrian database, bind pose SQTs and face bind pose buffers.
*/
// 0x82E93FE8
#line 561
void cLivingWorldPresEntityManager::DestoryFullHandFacePedestrianAnimSys()
{
    if (MarqueePedestrianDB != NULL)
    {
        delete MarqueePedestrianDB;
        MarqueePedestrianDB = NULL;
    }

    if (MarqueeDBBuffer != NULL)
    {
        delete[] MarqueeDBBuffer;
        MarqueeDBBuffer = NULL;
    }

    if (MarqueeTypeAnimData.mBindPoseSQTs.GetPtr() != NULL)
        TheXAllocator::Get().GetVectorAllocator(kMemCategory_LivingWorld).Free(MarqueeTypeAnimData.mBindPoseSQTs);

    for (unsigned int i = 0; i < 3; ++i)
        TheXAllocator::Get().GetVectorAllocator(kMemCategory_LivingWorld).Free(FaceBindPoseBuffer[i]);
}

/**
  \brief Creates the vehicle animation system: loads the vehicle database, its anim command system
         (24 vehicles) and playback data, the pools and the vehicle bind poses.
*/
// 0x82EAF380
#line 587
void cLivingWorldPresEntityManager::InitVehicleAnimSys()
{
    Anim::DataBase *db = new (kMemCategory_Anim, "Anim::DataBase", EA::Allocator::MEM_PERM) Anim::DataBase(TheDataBaseManager::Get());
    db->SetDBContent("data\\anim/vehiclesDB.abin");

    AnimCmdSys::ACSParams params;
    params.SetSQTMatrixMaximums(0, 3, 5, 1, 3);
    params.SetSQTMatrixAverages(AverageFetchesPerVehicle, AverageSetReplaceSQTNodesPerVehicle, AverageFetchesPerVehicle + AverageSetReplaceSQTNodesPerVehicle + AverageOtherSQTsPerVehicle, 1.0f, 3.0f);
    params.MaxNBlendCommandsPerAnimEntity = 0;
    params.MaxRegisteredSQTBuffers = 0;
    params.MaxRegisteredMatrixBuffers = 0;
    params.mode = AnimCmdSys::CMDBUFFER;
    params.fetchmode = AnimCmdSys::FETCHFRAME;
    params.category = AnimCmdSys::JOB_CATEGORY_2;

    const Anim::HierarchyData *hir = db->GetHierarchy();
    Anim::AnimCmd::FetchSys *fSys;
    mVehicleACS = Presentation::Get()->GetACSManager().NewACS(TheDataBaseManager::Get(), Util::FastString<36>("VehiclePres"), hir, fSys, 24, params, 0.0f, false, 0);

    Anim::PlaybackData *playbackData = new (kMemCategory_Anim, "Anim::PlaybackData", EA::Allocator::MEM_PERM) Anim::PlaybackData(Presentation::Get()->GetPlaybackDataManager(), LivingWorld::kVehiclePlaybackName, 0);
    playbackData->SetAnimCommandSystem(mVehicleACS);
    playbackData->SetSkeleton(hir);
    playbackData->SetFetchSys(fSys);
    playbackData->GetDBList().push_back(db);

    InitVehicleMemory(hir);
    InitVehicleAnimDataMap();
}

// 0x82E98420
#line 632
void cLivingWorldPresEntityManager::DestroyVehicleAnimSys()
{
    DeInitVehicleAnimDataMap();
}

/**
  \brief Moves the presentation to a replay frame: entities already present take the transform
         interpolated between their previous and current records; entities no longer recorded are
         destroyed; newly recorded ones are created.
  \param prevFrameData            The records of the previous frame.
  \param prevFrameEntityCount     Their number.
  \param currentFrameData         The records of the current frame.
  \param currentFrameEntityCount  Their number.
  \param percent                  Where between the two frames (0: previous, 1: current).
*/
// 0x82EB1A30 (#line: the assert reports line 679, as in the binary)
void cLivingWorldPresEntityManager::UpdateLivingWorldPresentationEntities(const LivingWorld::tLivingWorldReplayData *prevFrameData, unsigned int prevFrameEntityCount, const LivingWorld::tLivingWorldReplayData *currentFrameData, unsigned int currentFrameEntityCount, float percent)
#line 640
{
    PROFILE_FUNCTION();

    eastl::fixed_vector<const LivingWorld::tLivingWorldReplayData *,340,0,eastl::allocator> replayAddVector;
    eastl::fixed_map<unsigned int,unsigned int,340,1,eastl::less<unsigned int>,eastl::allocator> prevReplayDataIndexMap;

    for (unsigned int i = 0; i < prevFrameEntityCount; ++i)
        prevReplayDataIndexMap[prevFrameData[i].ID] = i;

    for (unsigned int i = 0; i < currentFrameEntityCount; ++i)
    {
        const LivingWorld::tLivingWorldReplayData *currentEntityData = &currentFrameData[i];
        tLivingWorldPresEntityMap::iterator it = PresEntityMap.find(currentEntityData->ID);

        if (it == PresEntityMap.end())
        {
            // Created below, once the entities no longer recorded are gone.
            replayAddVector.push_back(currentEntityData);
        }
        else
        {
            tEntityMapInfo &info = it->second;
            cLivingWorldPresEntity *entity = info.PresEntity;
            info.Active = true;















            XCORE_ASSERT(entity != 0);

            // Without a previous record, the current one is used for both frames.
            const LivingWorld::tLivingWorldReplayData *prevEntityData = currentEntityData;
            float blend = 1.0f;
            eastl::fixed_map<unsigned int,unsigned int,340,1,eastl::less<unsigned int>,eastl::allocator>::iterator prevIt = prevReplayDataIndexMap.find(currentEntityData->ID);
            if (prevIt != prevReplayDataIndexMap.end())
            {
                blend = percent;
                prevEntityData = &prevFrameData[prevIt->second];
            }

            // The record's rotation and translation (the binary loads Transform.pos into the w row: lvx128
            // at +0x20 of each record, f 0x82700F34 / 0x82700F88); the rotation alone left every living
            // world entity at the world origin.
            const rw::math::vpu::Matrix44 prevMat(rw::math::vpu::Matrix44AffineFromQuaternionTranslation(prevEntityData->Transform.quat, prevEntityData->Transform.pos));
            const rw::math::vpu::Matrix44 currMat(rw::math::vpu::Matrix44AffineFromQuaternionTranslation(currentEntityData->Transform.quat, currentEntityData->Transform.pos));
            rw::math::vpu::VecFloat angleResult;
            const rw::math::vpu::Matrix44 mat = rw::math::vpu::SLerp(prevMat, currMat, rw::math::vpu::VecFloat(percent), angleResult);

            entity->SetLocalToWorldMatrix(mat);
            entity->UpdateFromReplayData(*prevEntityData, *currentEntityData, blend);
        }
    }

    for (tLivingWorldPresEntityMap::iterator it = PresEntityMap.begin(); it != PresEntityMap.end();)
    {
        tEntityMapInfo &info = it->second;

        if (info.Active)
        {
            info.Active = false;
            ++it;
        }
        else
        {
            // Binary bug, kept: the entity is read through info after erase freed its node.
            it = PresEntityMap.erase(it);
            DestroyLivingWorldEntity(info.PresEntity->GetEntityID());
        }
    }

    for (eastl::fixed_vector<const LivingWorld::tLivingWorldReplayData *,340,0,eastl::allocator>::iterator it = replayAddVector.begin(); it != replayAddVector.end(); ++it)
    {
        const LivingWorld::tLivingWorldReplayData *data = *it;
        float spawningOffset;
        cLivingWorldPresEntity *entity = CreateLivingWorldEntity(*data, spawningOffset);

        if (entity != NULL)
        {
            PresEntityMap[data->ID] = tEntityMapInfo(entity);

            // Rotation and translation, as above (f 0x82701288).
            const rw::math::vpu::Matrix44 mat(rw::math::vpu::Matrix44AffineFromQuaternionTranslation(data->Transform.quat, data->Transform.pos));
            entity->SetLocalToWorldMatrix(mat);
            entity->UpdateFromReplayData(*data, *data, 1.0f);
        }
    }
}

/**
  \brief Creates the presentation entity of a living world record: a prop, a vehicle (with known
         recipe and vehicle bind pose), or a regular or full hand/face pedestrian (with known
         recipe), coloured by its model's colour tables, and adds it to the render views.
  \param data            The record.
  \param spawningOffset  Unused.
  \return                The entity, or NULL when it cannot be created.
*/
// 0x82EAFF58 (#line: the asserts report lines 761, 840, 841, 853, 899 and 935, as in the binary)
cLivingWorldPresEntity *cLivingWorldPresEntityManager::CreateLivingWorldEntity(const LivingWorld::tLivingWorldReplayData &data, float &spawningOffset)
#line 741
{
    Attrib::Gen::livingworld_models modelInfo(data.ModelKey, 0);
    cLivingWorldPresEntity *entity = NULL;

    const Attrib::Types::Vector4 attribColor1 = modelInfo.Colors1(data.ColorIndex[0]);
    const Attrib::Types::Vector4 attribColor2 = modelInfo.Colors2(data.ColorIndex[1]);
    rw::math::vpu::Vector4 colours[LivingWorld::tLivingWorldReplayData::kReplayColourIndexCount];
    colours[0] = AttribSysUtils::ConvertAttribVector4(attribColor1);
    colours[1] = AttribSysUtils::ConvertAttribVector4(attribColor2);

    switch (data.ID.Type)
    {
    case LivingWorld::eBaseEntityType_PROPTYPE:
    {
        Schema::CharacterSchema *recipe = TheGameAssetManager::Get().GetRegistryObject<Schema::CharacterSchema>(data.RecipeID);
        void *mem = MemoryManager->RequestBlock(cLivingWorldPresMemoryManager::eLivingWorldPresMemStore_Props);




        XCORE_ASSERT(mem != 0);
        cPresProp *prop = new (mem) cPresProp(data.ID, data.ModelKey, recipe);

        Props.push_back(prop);
        eastl::quick_sort(Props.begin(), Props.end(), SortLivingWorldEnityByID());
        entity = prop;
        break;
    }

    case LivingWorld::eBaseEntityType_PEDESTRIANTYPE:
    {
        if (EntitySchemaMap.find(data.RecipeID) == EntitySchemaMap.end())
            break;

        Schema::CharacterSchema *recipe = TheGameAssetManager::Get().GetRegistryObject<Schema::CharacterSchema>(data.RecipeID);
        Attrib::Gen::livingworld_models modelInfo(data.ModelKey, 0);
        cPresPedestrian *pedestrian = NULL;

        if (modelInfo.Model_Type() == LivingWorld::eLivingWorldModelCategory_RegularPedestrian)
        {
            void *mem = MemoryManager->RequestBlock(cLivingWorldPresMemoryManager::eLivingWorldPresMemStore_Pedestrians);

            if (mem != NULL)
            {
                // The first regular pedestrian also gives the system its identity inverse bind pose.
                xcore::XVectorPtr<rw::math::vpu::Matrix44> invBindPoseMats;
                if (mRegisteredPedestrianInvBindPoseId < 0)
                {
                    const Anim::HierarchyData *hir = TheDataBaseManager::Get().GetDataBase(LivingWorld::kFullPedestrianDBName)->GetHierarchy();
                    invBindPoseMats = TheXAllocator::Get().GetVectorAllocator(kMemCategory_LivingWorld).AllocVectorPtr<rw::math::vpu::Matrix44>(hir->GetNbBones(), "cLivingWorldPresEntityManager::InvBindPoseMats");
                    for (unsigned int bone = 0; bone < hir->GetNbBones(); ++bone)
                        invBindPoseMats[bone].SetIdentity();
                }

                pedestrian = new (mem) cPresPedestrian(data.ID, data.ModelKey, recipe, MemoryManager->GetMemStore(cLivingWorldPresMemoryManager::eLivingWorldPresMemStore_PedestrianMatrices), MemoryManager->GetMemStore(cLivingWorldPresMemoryManager::eLivingWorldPresMemStore_PedestrianPostAdjustSQTs), colours, PedestrianTypeAnimData, invBindPoseMats.GetPtr());

                if (mRegisteredPedestrianInvBindPoseId < 0)
                {
                    mRegisteredPedestrianInvBindPoseId = PedestrianACS->RegisterFixedMatrix(reinterpret_cast<rw::math::vpu::Matrix44Affine *>(invBindPoseMats.GetPtr()));
                    TheXAllocator::Get().GetVectorAllocator(kMemCategory_LivingWorld).Free(invBindPoseMats);
                }
            }
        }
        else
        {
            void *mem = MemoryManager->RequestBlock(cLivingWorldPresMemoryManager::eLivingWorldPresMemStore_FullHandFacePedestrians);

            if (mem != NULL)
            {






























                XCORE_ASSERT(this->MarqueeFaceBindPosePlaybackData != 0);
                XCORE_ASSERT(this->MarqueeFaceBindPoseFetchSystem != 0);

                // The face bind pose named like the recipe, else the default one.
                const Anim::DataHeaderSt *faceBindPose = MarqueeFaceBindPosePlaybackData->GetPose(Util::FastString<36>(recipe->GetSchemaName()));
                if (faceBindPose == NULL)
                {
                    static const Util::FastString<36> kDefaultFacialBindPoseName("CAC_bindpose");
                    faceBindPose = MarqueeFaceBindPosePlaybackData->GetPose(kDefaultFacialBindPoseName);




                    XCORE_ASSERT(faceBindPose != 0);
                }

                const unsigned int faceBindPoseGUID = MarqueeFaceBindPoseFetchSystem->GetPoseGuid(faceBindPose);
                rw::math::vpu::Matrix44 *invBindPoseBuffer = reinterpret_cast<rw::math::vpu::Matrix44 *>(MemoryManager->GetMemStore(cLivingWorldPresMemoryManager::eLivingWorldPresMemStore_FullHandFaceMatrices).RequestBlock());

                cFullHandFacePresPedestrian *fullHandFacePedestrian = new (mem) cFullHandFacePresPedestrian(data.ID, data.ModelKey, recipe, MemoryManager->GetMemStore(cLivingWorldPresMemoryManager::eLivingWorldPresMemStore_FullHandFaceMatrices), MemoryManager->GetMemStore(cLivingWorldPresMemoryManager::eLivingWorldPresMemStore_FullHandFaceSQTs), colours, MarqueeTypeAnimData, faceBindPoseGUID, invBindPoseBuffer);

                FullHandFacePedestrians.push_back(fullHandFacePedestrian);
                eastl::quick_sort(FullHandFacePedestrians.begin(), FullHandFacePedestrians.end(), SortLivingWorldEnityByID());
                pedestrian = fullHandFacePedestrian;
            }
        }

        // Full hand/face pedestrians are in the pedestrian list too.
        if (pedestrian != NULL)
        {
            Pedestrians.push_back(pedestrian);
            eastl::quick_sort(Pedestrians.begin(), Pedestrians.end(), SortLivingWorldEnityByID());
            entity = pedestrian;
        }
        break;
    }

    case LivingWorld::eBaseEntityType_VEHICLETYPE:
    {
        if (EntitySchemaMap.find(data.RecipeID) == EntitySchemaMap.end())
            break;

        Schema::CharacterSchema *recipe = TheGameAssetManager::Get().GetRegistryObject<Schema::CharacterSchema>(data.RecipeID);
        void *mem = MemoryManager->RequestBlock(cLivingWorldPresMemoryManager::eLivingWorldPresMemStore_Vehicles);















        XCORE_ASSERT(mem != 0);

        tVehicleAnimDataMap::iterator vehicleAnimDataIter = mVehicleAnimDataMap.find(data.ModelKey);
        if (vehicleAnimDataIter != mVehicleAnimDataMap.end() && mem != NULL)
        {
            cPresVehicle *vehicle = new (mem) cPresVehicle(data.ID, data.ModelKey, recipe, MemoryManager->GetMemStore(cLivingWorldPresMemoryManager::eLivingWorldPresMemStore_VehicleMatrices), MemoryManager->GetMemStore(cLivingWorldPresMemoryManager::eLivingWorldPresMemStore_VehicleProcSQTs), colours, *vehicleAnimDataIter->second);

            if (vehicle != NULL)
            {
                Vehicles.push_back(vehicle);
                eastl::quick_sort(Vehicles.begin(), Vehicles.end(), SortLivingWorldEnityByID());
                entity = vehicle;
            }
        }
        break;
    }

    default:


















        XCORE_ASSERT_MSG(false, "Invalid Presentation Entity Type");
        return entity;
    }

    if (entity != NULL)
        AddEntityToRenderViews(entity, Render::eRenderViewAll);

    return entity;
}

/**
  \brief Destroys the presentation entity of a living world ID (removed from its lists and the
         render views, its block given back to its pool).
  \param id  The entity.
*/
// 0x82EA79D8 (#line: the asserts report lines 991, 992 and 1053, as in the binary)
void cLivingWorldPresEntityManager::DestroyLivingWorldEntity(LivingWorld::tEntityLivingWorldID id)
#line 949
{
    switch (id.Type)
    {
    case LivingWorld::eBaseEntityType_PROPTYPE:
    {
        eastl::fixed_vector<cPresProp *,256,0,eastl::allocator>::iterator it = eastl::lower_bound(Props.begin(), Props.end(), id, FindLivingWorldEnityByID());

        if (it != Props.end() && (*it)->GetEntityID() == id)
        {
            cPresProp *prop = *it;
            RmvEntityFrmRenderViews(prop, Render::eRenderViewAll);
            Props.erase(it);
            prop->~cPresProp();
            MemoryManager->FreeBlock(cLivingWorldPresMemoryManager::eLivingWorldPresMemStore_Props, prop);
            eastl::quick_sort(Props.begin(), Props.end(), SortLivingWorldEnityByID());
        }
        break;
    }

    case LivingWorld::eBaseEntityType_VEHICLETYPE:
    {
        eastl::fixed_vector<cPresVehicle *,24,0,eastl::allocator>::iterator it = eastl::lower_bound(Vehicles.begin(), Vehicles.end(), id, FindLivingWorldEnityByID());
        if (it != Vehicles.end() && (*it)->GetEntityID() == id)
        {
            cPresVehicle *vehicle = *it;
            RmvEntityFrmRenderViews(vehicle, Render::eRenderViewAll);
            Vehicles.erase(it);
            vehicle->~cPresVehicle();
            MemoryManager->FreeBlock(cLivingWorldPresMemoryManager::eLivingWorldPresMemStore_Vehicles, vehicle);
            eastl::quick_sort(Vehicles.begin(), Vehicles.end(), SortLivingWorldEnityByID());
        }
        break;
    }
    case LivingWorld::eBaseEntityType_PEDESTRIANTYPE:
    {
        // A full hand/face pedestrian is in both lists.
        eastl::fixed_vector<cFullHandFacePresPedestrian *,3,0,eastl::allocator>::iterator fullHandFaceIt = eastl::lower_bound(FullHandFacePedestrians.begin(), FullHandFacePedestrians.end(), id, FindLivingWorldEnityByID());
        if (fullHandFaceIt != FullHandFacePedestrians.end() && (*fullHandFaceIt)->GetEntityID() == id)
        {
            cFullHandFacePresPedestrian *fullHandFacePedestrian = *fullHandFaceIt;
            RmvEntityFrmRenderViews(fullHandFacePedestrian, Render::eRenderViewAll);
            eastl::fixed_vector<cPresPedestrian *,60,0,eastl::allocator>::iterator regularIt = eastl::lower_bound(Pedestrians.begin(), Pedestrians.end(), id, FindLivingWorldEnityByID());
            XCORE_ASSERT(regularIt != this->Pedestrians.end());
            XCORE_ASSERT(( *regularIt )->GetEntityID() == id);

            FullHandFacePedestrians.erase(fullHandFaceIt);
            eastl::quick_sort(FullHandFacePedestrians.begin(), FullHandFacePedestrians.end(), SortLivingWorldEnityByID());
            Pedestrians.erase(regularIt);
            eastl::quick_sort(Pedestrians.begin(), Pedestrians.end(), SortLivingWorldEnityByID());

            fullHandFacePedestrian->~cFullHandFacePresPedestrian();
            MemoryManager->FreeBlock(cLivingWorldPresMemoryManager::eLivingWorldPresMemStore_FullHandFacePedestrians, fullHandFacePedestrian);
        }
        else
        {
            eastl::fixed_vector<cPresPedestrian *,60,0,eastl::allocator>::iterator it = eastl::lower_bound(Pedestrians.begin(), Pedestrians.end(), id, FindLivingWorldEnityByID());

            if (it != Pedestrians.end() && (*it)->GetEntityID() == id)
            {
                cPresPedestrian *pedestrian = *it;
                RmvEntityFrmRenderViews(pedestrian, Render::eRenderViewAll);
                Pedestrians.erase(it);
                eastl::quick_sort(Pedestrians.begin(), Pedestrians.end(), SortLivingWorldEnityByID());
                pedestrian->~cPresPedestrian();
                MemoryManager->FreeBlock(cLivingWorldPresMemoryManager::eLivingWorldPresMemStore_Pedestrians, pedestrian);
            }
        }
        break;
    }

    default:

































        XCORE_ASSERT_MSG(false, "Invalid Presentation Entity Type");
        break;
    }
}

/**
  \brief Evaluates the hands and faces of the pedestrians and starts the frame's animation commands.
  \param dT                     The time step.
  \param animCommandBufferSize  The size of the recorded pedestrian command buffer.
  \param animCmdBuffer          The recorded pedestrian command buffer.
  \param blendPoseData          The blend pose data of the frame.
*/
// 0x82EB2238
#line 1063
void cLivingWorldPresEntityManager::Update(float dT, unsigned int animCommandBufferSize, const char *animCmdBuffer, const LivingWorld::tLivingWorldBlendPoseDataBlock &blendPoseData)
{
    PedestrianHandFaceManager.Update(dT, Pedestrians, blendPoseData);
    PedestrianHandFaceManager.Sync();
    UpdateAnimationPoses(animCommandBufferSize, animCmdBuffer);
}

// 0x82E90960
#line 1072
void cLivingWorldPresEntityManager::DebugDraw(const LivingWorld::tLivingWorldBlendPoseDataBlock &blendPoseData)
{
    for (eastl::fixed_vector<cPresPedestrian *,60,0,eastl::allocator>::iterator it = Pedestrians.begin(); it != Pedestrians.end(); ++it)
        (*it)->DebugDraw(blendPoseData);

    for (eastl::fixed_vector<cPresVehicle *,24,0,eastl::allocator>::iterator it = Vehicles.begin(); it != Vehicles.end(); ++it)
        (*it)->DebugDraw();
}

/**
  \brief Waits for the frame's animation commands; evaluates the full hand/face pedestrians once
         the pedestrian commands are done.
  \param animCommandBufferSize  The size of the recorded pedestrian command buffer.
*/
// 0x82E94120
#line 1088
void cLivingWorldPresEntityManager::SyncAnimationPoses(unsigned int animCommandBufferSize)
{
    if (animCommandBufferSize != 0 && Pedestrians.size() > 0)
        PedestrianACS->Sync();

    const bool hasFullHandFacePedestrians = FullHandFacePedestrians.size() > 0;
    if (hasFullHandFacePedestrians)
        UpdateFullHandFacePedestrians();

    if (Vehicles.size() > 0)
        mVehicleACS->Sync();

    if (hasFullHandFacePedestrians)
        MarqueePedestrianACS->Sync();
}

/**
  \brief Starts the frame's animation commands: the recorded pedestrian command buffer, and per
         vehicle its procedural SQTs added to its bind pose, posed into its bone matrices.
  \param animCommandBufferSize  The size of the recorded pedestrian command buffer.
  \param animCmdBuffer          The recorded pedestrian command buffer.
*/
// 0x82E98438
#line 1118
void cLivingWorldPresEntityManager::UpdateAnimationPoses(unsigned int animCommandBufferSize, const char *animCmdBuffer)
{
    {
        PROFILE_SCOPE(PEDESTRIANS);
        if (animCommandBufferSize != 0 && Pedestrians.size() > 0)
        {
            PedestrianACS->BeginCommandSet();
            PedestrianACS->LoadCmdBufferInfo(animCmdBuffer);
            PedestrianACS->EndCommandSet();
        }
    }

    PROFILE_SCOPE(VEHICLES);
    if (Vehicles.size() > 0)
    {
        mVehicleACS->BeginCommandSet();

        for (unsigned int i = 0; i < Vehicles.size(); ++i)
        {
            mVehicleACS->BeginCommands();
            mVehicleACS->SetSQT(Vehicles[i]->GetProceduralAnimSQTs());
            mVehicleACS->SetSQT(Vehicles[i]->GetAnimTypeData().mBindPoseSQTs.GetPtr());
            mVehicleACS->AddSQT(true);
            mVehicleACS->SetMatrix(reinterpret_cast<const rw::math::vpu::Matrix44Affine *>(Vehicles[i]->GetInvBindPoseMatrixBuffer()));
            mVehicleACS->PoseWithMatMult();
            mVehicleACS->ExtractMatrix(reinterpret_cast<rw::math::vpu::Matrix44Affine *>(Vehicles[i]->GetPoseBoneMatrixBuffer()));
            mVehicleACS->EndCommands();
        }

        mVehicleACS->EndCommandSet();
    }
}

/**
  \brief Evaluates the full hand/face pedestrians: their pedestrian pose added to the marquee bind
         pose, with the face bones of their face bind pose and their own hand/face SQTs, posed into
         their bone matrices.
*/
// 0x82E90A10 (#line: the assert reports line 1162, as in the binary)
void cLivingWorldPresEntityManager::UpdateFullHandFacePedestrians()
#line 1161
{
    XCORE_ASSERT(this->FullHandFacePedestrians.size() > 0);

    MarqueePedestrianACS->BeginCommandSet();

    for (unsigned int i = 0; i < FullHandFacePedestrians.size(); ++i)
    {
        cFullHandFacePresPedestrian *pedestrian = FullHandFacePedestrians[i];

        MarqueePedestrianACS->BeginCommands();
        MarqueePedestrianACS->SetSQT(pedestrian->GetPostAdjustAnimSQTs());
        MarqueePedestrianACS->SetSQT(MarqueeTypeAnimData.mBindPoseSQTs.GetPtr());
        MarqueeFaceBindPoseFetchSystem->GetSQTsForPose(pedestrian->GetFaceBindPoseGUID(), FaceBindPoseBuffer[i]);
        MarqueePedestrianACS->ReplaceSQT(FaceBindPoseBuffer[i].GetPtr(), FaceBindPoseReplaceInfo.Offset, FaceBindPoseReplaceInfo.BoneCount);
        MarqueePedestrianACS->AddSQT(true);
        MarqueePedestrianACS->ReplaceSQT(pedestrian->GetFullHandFaceLocalSQTs(), MarqueeBaseSkeletonReplaceInfo.Offset, MarqueeBaseSkeletonReplaceInfo.BoneCount);
        MarqueePedestrianACS->SetMatrix(reinterpret_cast<const rw::math::vpu::Matrix44Affine *>(pedestrian->GetInvBindPoseMatrixBuffer()));
        MarqueePedestrianACS->PoseWithMatMult();
        MarqueePedestrianACS->ExtractMatrix(reinterpret_cast<rw::math::vpu::Matrix44Affine *>(pedestrian->GetPoseBoneMatrixBuffer()));
        MarqueePedestrianACS->EndCommands();
    }

    MarqueePedestrianACS->EndCommandSet();
}

/**
  \brief Destroys every presentation entity.
*/
// 0x82EA7EA8
#line 1196
void cLivingWorldPresEntityManager::Flush()
{
    for (tLivingWorldPresEntityMap::iterator it = PresEntityMap.begin(); it != PresEntityMap.end();)
    {
        // As in UpdateLivingWorldPresentationEntities, the entity is read after erase freed its node.
        tEntityMapInfo &info = it->second;
        it = PresEntityMap.erase(it);
        DestroyLivingWorldEntity(info.PresEntity->GetEntityID());
    }
}

/**
  \brief Extract matrix callback of the pedestrian command buffer: the pose bone matrices of the
         pedestrian a character ID names, or the missing character buffer.
  \param userdata     The manager.
  \param callbackID   The callback (eExtraxtMatrixCallbackID_PoseBuffer).
  \param bufferID     The character's living world ID.
  \return             The buffer address.
*/
// 0x82E96620 (#line: the asserts report lines 1210 and 1224, as in the binary)
unsigned int cLivingWorldPresEntityManager::GetPedestrianPoseBufferFromCharacterID(unsigned int userdata, unsigned char callbackID, unsigned int bufferID)
#line 1209
{
    XCORE_ASSERT(callbackID == Sk8::LivingWorld::eExtraxtMatrixCallbackID_PoseBuffer);

    cLivingWorldPresEntityManager *manager = reinterpret_cast<cLivingWorldPresEntityManager *>(userdata);
    cPresPedestrian *pedestrian = manager->GetPresPedestrian(bufferID);

    if (pedestrian != NULL)
        return reinterpret_cast<unsigned int>(pedestrian->GetPoseBoneMatrixBuffer());







    XCORE_ASSERT_MSG(!kAssertOnMissingPedestrianAnimationLookup, "Couldn't find a character that is identified in the command buffer");
    return reinterpret_cast<unsigned int>(manager->MissingCharacterExtractMatrixBuffer);
}

/**
  \brief Set SQT callback of the pedestrian command buffer: for head tracking, the post-adjust SQTs
         of the pedestrian a character ID names, else the missing character buffer.
  \param userdata     The manager.
  \param callbackID   The callback (eSetSQTCallbackID_BindPose is not used).
  \param bufferID     The character's living world ID.
  \return             The buffer address.
*/
// 0x82E966F8 (#line: the asserts report lines 1233, 1245 and 1263, as in the binary)
unsigned int cLivingWorldPresEntityManager::SetPedestrianSQTCommandCallback(unsigned int userdata, unsigned char callbackID, unsigned int bufferID)
#line 1232
{
    XCORE_ASSERT(callbackID <= Sk8::LivingWorld::eSetSQTCallbackID_HeadTracking);

    cLivingWorldPresEntityManager *manager = reinterpret_cast<cLivingWorldPresEntityManager *>(userdata);

    switch (callbackID)
    {
    case LivingWorld::eSetSQTCallbackID_BindPose:
    {




        XCORE_ASSERT(0);
        break;
    }

    case LivingWorld::eSetSQTCallbackID_HeadTracking:
    {
        cPresPedestrian *pedestrian = manager->GetPresPedestrian(bufferID);
        if (pedestrian != NULL)
        {
            AnimCmdSys::SQTExt *sqts = pedestrian->GetPostAdjustAnimSQTs();
            if (sqts != NULL)
                return reinterpret_cast<unsigned int>(sqts);
        }
        break;
    }
    }


    XCORE_ASSERT_MSG(!kAssertOnMissingPedestrianAnimationLookup, "Couldn't find a character that is identified in the command buffer");
    return reinterpret_cast<unsigned int>(manager->MissingCharacterSetSQTBuffer);
}

/**
  \brief Set matrix callback of the pedestrian command buffer: the registered inverse bind pose
         (the regular pedestrians', else the default identity one).
  \param userdata     The manager.
  \param callbackID   The callback (eSetMatrixCallbackID_InverseBindPose).
  \param bufferID     Unused.
  \return             The registered matrix buffer ID.
*/
// 0x82E8D0D0 (#line: the assert reports line 1274, as in the binary)
unsigned int cLivingWorldPresEntityManager::GetPedestrianInvBindPoseBufferFromCharacterID(unsigned int userdata, unsigned char callbackID, unsigned int bufferID)
#line 1273
{
    XCORE_ASSERT(callbackID == Sk8::LivingWorld::eSetMatrixCallbackID_InverseBindPose);

    cLivingWorldPresEntityManager *manager = reinterpret_cast<cLivingWorldPresEntityManager *>(userdata);
    if (manager->mRegisteredPedestrianInvBindPoseId < 0)
        return manager->mRegisteredDefaultPedestrianInvBindPoseId;

    return manager->mRegisteredPedestrianInvBindPoseId;
}

/**
  \brief Extract SQT callback of the pedestrian command buffer: the hand/face SQTs of the full
         hand/face pedestrian a character ID names, or the missing character buffer.
  \param userdata     The manager.
  \param callbackID   The callback (eExtraxtSQTCallbackID_LocalPose).
  \param bufferID     The character's living world ID.
  \return             The buffer address.
*/
// 0x82E967F0 (#line: the asserts report lines 1288 and 1302, as in the binary)
unsigned int cLivingWorldPresEntityManager::GetPedestrianSQTBufferFromCharacterID(unsigned int userdata, unsigned char callbackID, unsigned int bufferID)
#line 1287
{
    XCORE_ASSERT(callbackID == Sk8::LivingWorld::eExtraxtSQTCallbackID_LocalPose);

    cLivingWorldPresEntityManager *manager = reinterpret_cast<cLivingWorldPresEntityManager *>(userdata);
    cFullHandFacePresPedestrian *pedestrian = manager->GetFullHandFacePresPedestrian(bufferID);

    if (pedestrian != NULL)
        return reinterpret_cast<unsigned int>(pedestrian->GetFullHandFaceLocalSQTs());







    XCORE_ASSERT_MSG(!kAssertOnMissingPedestrianAnimationLookup, "Couldn't find a character that is identified in the command buffer");
    return reinterpret_cast<unsigned int>(manager->MissingCharacterExtractSQTBuffer);
}

} // namespace Sk8
