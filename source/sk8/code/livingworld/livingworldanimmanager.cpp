// (c) Electronic Arts. All Rights Reserved.
/// \file
/// cLivingWorldAnimManager: the pedestrians' simulation LOD animation (trajectory-only skeleton command buffers).
#include "livingworldanimmanager.h"

#include "livingworldconstants.h"
#include "livingworldmanager.h"
#include "anim/animcmd/animsys.h"
#include "anim/animcsmanager.h"
#include "anim/database.h"
#include "anim/databasemanager.h"
#include "livingworld/entity/pedestrian/pedestriancallbacktypes.h"
#include "sim/sim.h"
#include "scaffold/singletons/thexallocator.h"

#include <string.h>

#include "presentation/livingworld/livingworldpresentationtypes.h"
#include "animcmd/animcommandsystem.h"

typedef SingletonHolder<Anim::DataBaseManager, DynamicMemorySingletonTypeTraits<Anim::DataBaseManager> > TheDataBaseManager;
typedef SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> > TheFileLoader;

namespace Sk8 {
namespace LivingWorld {

// 0x82B03248
cLivingWorldAnimManager::cLivingWorldAnimManager()
    : AnimCommandBufferSize(0),
      AnimCommandBuffer(NULL),
      ActiveMotionGraphPool(0),
      SimLODFileBuffer(NULL)
#line 28
{
}

// 0x82ACAA20
cLivingWorldAnimManager::~cLivingWorldAnimManager()
#line 32
{
    XCORE_ASSERT(this->SimLODFileBuffer == 0);
    XCORE_ASSERT(this->AnimCommandBuffer == 0);
}

/**
  \brief Anim command system callback: the identity SQTs the set-SQT commands write.
  \param userdata    The animation manager.
  \param callbackID  The set-SQT callback (bind pose or head tracking).
  \param bufferID    Unused.
  \return            The address of SetIdentitySQTs.
*/
// 0x82AD72C0
unsigned int cLivingWorldAnimManager::SetPedestrianSQTCommandCallback(unsigned int userdata, unsigned char callbackID, unsigned int bufferID)
#line 40
{
    XCORE_ASSERT(callbackID <= Sk8::LivingWorld::eSetSQTCallbackID_HeadTracking);
    const cLivingWorldAnimManager *animManager = reinterpret_cast<const cLivingWorldAnimManager *>(userdata);
    return reinterpret_cast<unsigned int>(animManager->SetIdentitySQTs.GetPtr());
}

/**
  \brief Anim command system callback: the simulation LOD pose buffer of the pedestrian a command buffer names.
  \param userdata    The animation manager (unused).
  \param callbackID  eExtraxtMatrixCallbackID_PoseBuffer.
  \param bufferID    The pedestrian's living world id.
  \return            The address of its SimLODPoseBuffer, or 0 (asserting) when no such pedestrian exists.
*/
// 0x82AF8AD0
unsigned int cLivingWorldAnimManager::GetPedestrianPoseBufferFromCharacterID(unsigned int userdata, unsigned char callbackID, unsigned int bufferID)
#line 50
{
    XCORE_ASSERT(callbackID == Sk8::LivingWorld::eExtraxtMatrixCallbackID_PoseBuffer);

    Pedestrian *pedestrian = TheSimulation::Get().GetLivingWorldManager().GetPedestrian(bufferID);
    if (pedestrian != NULL)
    {
        return reinterpret_cast<unsigned int>(pedestrian->GetSimLODPoseBuffer());
    }

#line 64
    XCORE_ASSERT_MSG(false, "Couldn't find a character that is identified in the command buffer on sim side - this should never happen!");
    return 0;
}

/**
  \brief Anim command system callback: the registered inverse bind pose matrices.
  \param userdata    The animation manager.
  \param callbackID  eSetMatrixCallbackID_InverseBindPose.
  \param bufferID    Unused.
  \return            InvBindPoseMatId.
*/
// 0x82ACAAC8
unsigned int cLivingWorldAnimManager::GetPedestrianInvBindPoseBufferFromCharacterID(unsigned int userdata, unsigned char callbackID, unsigned int bufferID)
#line 72
{
    XCORE_ASSERT(callbackID == Sk8::LivingWorld::eSetMatrixCallbackID_InverseBindPose);
    const cLivingWorldAnimManager *animManager = reinterpret_cast<const cLivingWorldAnimManager *>(userdata);
    return animManager->InvBindPoseMatId;
}

/**
  \brief Anim command system callback: the buffer the extract-SQT commands write.
  \param userdata    The animation manager.
  \param callbackID  eExtraxtSQTCallbackID_LocalPose.
  \param bufferID    Unused.
  \return            The address of ExtractSQTs.
*/
// 0x82AD7328
unsigned int cLivingWorldAnimManager::GetPedestrianSQTBufferFromCharacterID(unsigned int userdata, unsigned char callbackID, unsigned int bufferID)
#line 83
{
    XCORE_ASSERT(callbackID == Sk8::LivingWorld::eExtraxtSQTCallbackID_LocalPose);
    const cLivingWorldAnimManager *animManager = reinterpret_cast<const cLivingWorldAnimManager *>(userdata);
    return reinterpret_cast<unsigned int>(animManager->ExtractSQTs.GetPtr());
}

/**
  \brief Loads the full and the trajectory-only pedestrian databases, creates the trajectory anim command system
         (60 pedestrians, recorded command buffers) and the full and simulation LOD playback data, and registers
         the bind pose, inverse bind pose, identity SQT and extract buffers and the callbacks that find them.
*/
// 0x82B08E38
void cLivingWorldAnimManager::Init()
#line 94
{
    Anim::DataBase *pedestriansDB = new (kMemCategory_Anim, "Anim::DataBase", EA::Allocator::MEM_PERM) Anim::DataBase(TheDataBaseManager::Get());
    pedestriansDB->SetDBContent("data\\anim/pedestriansDB.abin");
    const Anim::HierarchyData *pedestriansHir = pedestriansDB->GetHierarchy();

    // The trajectory-only database stays in SimLODFileBuffer (DeInit frees it).
    SimLODFileBuffer = static_cast<char *>(TheFileLoader::Get().SyncLoad("data\\anim/pedestriansDBtrajonly.abin", NULL, 1, 16, &TheXAllocator::Get().GetCoreAllocator(kMemCategory_Anim)));
    Anim::DataBase *db = new (kMemCategory_Anim, "Anim::DataBase", EA::Allocator::MEM_PERM) Anim::DataBase(TheDataBaseManager::Get());
    db->SetDBContent(SimLODFileBuffer, Anim::DataBase::E_DONT_DELETE);
    const Anim::HierarchyData *hir = db->GetHierarchy();

    AnimCmdSys::ACSParams params;
    params.SetSQTMatrixMaximums(4, 2, 12, 0, 1);
    params.SetSQTMatrixAverages(AverageFetchesPerPedestrian, AverageSetReplaceSQTNodesPerPedestrian, AverageFetchesPerPedestrian + AverageSetReplaceSQTNodesPerPedestrian + AverageOtherSQTsPerPedestrian, 0.0f, 1.0f);
    params.MaxNBlendCommandsPerAnimEntity = 2;
    params.MaxRegisteredSQTBuffers = 1;
    params.MaxRegisteredMatrixBuffers = 1;
    params.mode = AnimCmdSys::CMDBUFFER;
    params.fetchmode = AnimCmdSys::FETCHFRAME;
    params.category = AnimCmdSys::JOB_CATEGORY_0;

    Anim::AnimCmd::FetchSys *fSys;
    AnimCmdSys::AnimCommandSystem *acs = TheSimulation::Get().GetACSManager().NewACS(TheDataBaseManager::Get(), Util::FastString<36>("TrajPedestrianACS"), hir, fSys, 60, params, 0.0f, true, 0);

    // The full skeleton playback data shares the trajectory command system.
    mFullPlaybackData = new (kMemCategory_Anim, "Anim::PlaybackData", EA::Allocator::MEM_PERM) Anim::PlaybackData(TheSimulation::Get().GetPlaybackDataManager(), kPedestrianPlaybackName, 0);
    mFullPlaybackData->SetAnimCommandSystem(acs);
    mFullPlaybackData->SetFetchSys(fSys);
    mFullPlaybackData->SetSkeleton(pedestriansHir);
    mFullPlaybackData->GetDBList().push_back(pedestriansDB);

    AnimCommandBuffer = new (kMemCategory_Anim, "AnimCommandSystem", EA::Allocator::MEM_PERM) char[acs->GetMaxSizeOfCmdBufferInfo()];

    const unsigned int numBones = pedestriansHir->GetNbBones();
    xcore::XVectorPtr<AnimCmdSys::SQTExt> bindPoseSQTs = TheXAllocator::Get().GetVectorAllocator(kMemCategory_LivingWorld).AllocVectorPtr<AnimCmdSys::SQTExt>(numBones, "cLivingWorldAnimManager::BindPoseSQTs");
    xcore::XVectorPtr<rw::math::vpu::Matrix44> invBindPoseMats = TheXAllocator::Get().GetVectorAllocator(kMemCategory_LivingWorld).AllocVectorPtr<rw::math::vpu::Matrix44>(numBones, "cLivingWorldAnimManager::InvBindPoseMats");
    for (unsigned int bone = 0; bone < numBones; ++bone)
    {
        invBindPoseMats[bone] = rw::math::vpu::GetMatrix44_Identity();
    }

    ExtractSQTs = TheXAllocator::Get().GetVectorAllocator(kMemCategory_LivingWorld).AllocVectorPtr<AnimCmdSys::SQTExt>(numBones, "cLivingWorldAnimManager::ExtractSQTs");
    SetIdentitySQTs = TheXAllocator::Get().GetVectorAllocator(kMemCategory_LivingWorld).AllocVectorPtr<AnimCmdSys::SQTExt>(numBones, "cLivingWorldAnimManager::SetIdentitySQTs");
    for (unsigned int bone = 0; bone < numBones; ++bone)
    {
        SetIdentitySQTs[bone].mScale = rw::math::vpu::GetVector4_One();
        SetIdentitySQTs[bone].mQuat = rw::math::vpu::GetQuaternion_Identity();
        SetIdentitySQTs[bone].mTrans = rw::math::vpu::GetVector4_Zero();
    }

    // The command system keeps its own copies of the fixed buffers.
    fSys->GetSQTsForPose(fSys->GetPoseGuid(pedestriansDB->GetPose(pedestriansHir->GetName())), bindPoseSQTs);
    BindPoseSQTId = acs->RegisterFixedSQT(bindPoseSQTs.GetPtr());
    InvBindPoseMatId = acs->RegisterFixedMatrix(reinterpret_cast<rw::math::vpu::Matrix44Affine *>(invBindPoseMats.GetPtr()));

    acs->RegisterExtractSQTCallback(GetPedestrianSQTBufferFromCharacterID, (unsigned int)this);
    acs->RegisterExtractMatrixCallback(GetPedestrianPoseBufferFromCharacterID, (unsigned int)this);
    acs->RegisterSetSQTCallback(SetPedestrianSQTCommandCallback, (unsigned int)this);
    acs->RegisterSetMatrixCallback(GetPedestrianInvBindPoseBufferFromCharacterID, (unsigned int)this);

    tAnimData::InitSimLODBoneLookupIDs(hir);

    mTrajPlaybackData = new Anim::PlaybackData(TheSimulation::Get().GetPlaybackDataManager(), kSimLODPedestrianPlaybackName, 0);
#line 184
    XCORE_ASSERT(hir->GetNbBones() <= tAnimData::kMaxSimLODBones);
    mTrajPlaybackData->SetAnimCommandSystem(acs);
    mTrajPlaybackData->SetFetchSys(fSys);
    mTrajPlaybackData->SetSkeleton(hir);
    mTrajPlaybackData->GetDBList().push_back(db);

    TheXAllocator::Get().GetVectorAllocator(kMemCategory_LivingWorld).Free(bindPoseSQTs);
    TheXAllocator::Get().GetVectorAllocator(kMemCategory_LivingWorld).Free(invBindPoseMats);
}

// 0x82ACAB30
void cLivingWorldAnimManager::BuildSimLODAnimWorld(xcore::XVectorPtr<AnimCmdSys::SQTExt> BindPoseSQTs, xcore::XVectorPtr<rw::math::vpu::Matrix44Affine> InvBindPoseMats)
#line 204
{
}

/**
  \brief Frees what Init allocated: the trajectory database file, the command buffer and the SQT buffers.
*/
// 0x82AE3A80
void cLivingWorldAnimManager::DeInit()
#line 209
{
    XCORE_ASSERT(this->SimLODFileBuffer != 0);
    delete[] SimLODFileBuffer;
    SimLODFileBuffer = NULL;

    XCORE_ASSERT(this->AnimCommandBuffer != 0);
    delete[] AnimCommandBuffer;
    AnimCommandBuffer = NULL;
    AnimCommandBufferSize = 0;

#line 219
    XCORE_ASSERT(this->SetIdentitySQTs.GetPtr() != 0);
    TheXAllocator::Get().GetVectorAllocator(kMemCategory_LivingWorld).Free(SetIdentitySQTs);

#line 223
    XCORE_ASSERT(this->ExtractSQTs.GetPtr() != 0);
    TheXAllocator::Get().GetVectorAllocator(kMemCategory_LivingWorld).Free(ExtractSQTs);
}

/**
  \brief Animates the pedestrians that are uncull and renderable (animation data, motion graph trees and the
         simulation LOD command buffer), evaluates the mid-sim blend pose buffers and switches motion graph pool.
  \param dT                       The frame time.
  \param pedestrianList           All pedestrians.
  \param numMidSimAnimCharacters  Number of mid-sim pedestrians.
  \param midSimAnimPedestrians    The mid-sim pedestrians.
*/
// 0x82B12EE0
void cLivingWorldAnimManager::Update(float dT, eastl::fixed_list<Sk8::Pedestrian *,60,0,eastl::allocator> &pedestrianList, unsigned int numMidSimAnimCharacters, Sk8::ILivingEntity *midSimAnimPedestrians[kMaxMidSimAnimCharacters])
#line 235
{
    PROFILE_FUNCTION();

    tPedestrianAnimUpdateVector requiredUpdatePedestrians;
    FillAnimationPedestrianList(pedestrianList, requiredUpdatePedestrians);

    {
#line 243
        PROFILE_SCOPE(UpdateAnimationData);
        for (tPedestrianAnimUpdateVector::iterator it = requiredUpdatePedestrians.begin(), itEnd = requiredUpdatePedestrians.end(); it != itEnd; ++it)
        {
            (*it)->UpdateAnimationData(dT);
        }
    }

    UpdateAnimationTrees(dT, requiredUpdatePedestrians);
    UpdateBlendPoseBuffers(dT, numMidSimAnimCharacters, midSimAnimPedestrians);
    ActiveMotionGraphPool = tAnimData::IncrementMotionGraphPool(ActiveMotionGraphPool);
}

/**
  \brief Lists the pedestrians to animate (ValidAnimatingPedestrian).
  \param allpedestrians        All pedestrians.
  \param animatingPedestrians  Receives the ones to animate.
*/
// 0x82B10ED8
void cLivingWorldAnimManager::FillAnimationPedestrianList(eastl::fixed_list<Sk8::Pedestrian *,60,0,eastl::allocator> &allpedestrians, eastl::fixed_vector<Sk8::Pedestrian *,60,0,eastl::allocator> &animatingPedestrians)
#line 261
{
    for (eastl::fixed_list<Sk8::Pedestrian *,60,0,eastl::allocator>::iterator it = allpedestrians.begin(); it != allpedestrians.end(); ++it)
    {
        Pedestrian *pedestrian = *it;
        if (ValidAnimatingPedestrian(pedestrian))
        {
            animatingPedestrians.push_back(pedestrian);
        }
    }
}

/**
  \brief Whether an entity is a pedestrian to animate: an uncull, renderable pedestrian.
  \param entity  The entity (may be NULL).
  \return        True to animate it.
*/
// 0x82ACAB38
bool cLivingWorldAnimManager::ValidAnimatingPedestrian(Sk8::ILivingEntity *entity)
#line 275
{
    if (entity != NULL && entity->GetEntityType() == eBaseEntityType_PEDESTRIANTYPE && entity->GetCullStatus() == tCoreEntityData::eCullStatus_Normal)
    {
        return entity->IsRenderable() != 0;
    }
    return false;
}

// 0x82ACABD0
void cLivingWorldAnimManager::BuildFullSkeletonCommandBuffer(eastl::fixed_vector<Sk8::Pedestrian *,60,0,eastl::allocator> &pedestrianList, bool updateOldTime)
#line 304
{
}

// 0x82ACABD8
void cLivingWorldAnimManager::SyncFullSkeletonCommandBuffer()
#line 334
{
}

/**
  \brief Records one command set on the trajectory command system: the setup callback of each uncull pedestrian,
         then extracts the command buffer into AnimCommandBuffer.
  \param pedestrianList          The pedestrians.
  \param setupAnimationCallback  The Pedestrian member that issues its commands.
  \param updateOldTime           Passed to the callback.
*/
// 0x82AF8C20
void cLivingWorldAnimManager::EvaluatePedCommandBuffer(eastl::fixed_vector<Sk8::Pedestrian *,60,0,eastl::allocator> &pedestrianList, void (Sk8::Pedestrian::*setupAnimationCallback)(const Anim::PlaybackData *, bool), bool updateOldTime)
#line 346
{
    PROFILE_FUNCTION();

    AnimCmdSys::AnimCommandSystem *acs = mTrajPlaybackData->GetAnimCommandSystem();
    acs->BeginCommandSet();
    for (tPedestrianAnimUpdateVector::iterator it = pedestrianList.begin(); it != pedestrianList.end(); ++it)
    {
        if ((*it)->GetCullStatus() == tCoreEntityData::eCullStatus_Normal)
        {
            ((*it)->*setupAnimationCallback)(mTrajPlaybackData, updateOldTime);
        }
    }
    acs->ExtractCmdBufferInfo((unsigned int)AnimCommandBuffer, &AnimCommandBufferSize);
    acs->EndCommandSet();
#line 367
    XCORE_ASSERT(this->AnimCommandBufferSize < acs->GetMaxSizeOfCmdBufferInfo());
}

// 0x82AF8D58
void cLivingWorldAnimManager::SyncPedCommandBuffer(AnimCmdSys::AnimCommandSystem *acs)
#line 372
{
    PROFILE_FUNCTION();
    acs->Sync();
}

/**
  \brief Updates the motion graph trees of the pedestrians to animate and records their simulation LOD commands;
         with none, the command buffer is empty.
  \param dT              The frame time.
  \param pedestrianList  The pedestrians to animate.
*/
// 0x82AF8DD0
void cLivingWorldAnimManager::UpdateAnimationTrees(float dT, eastl::fixed_vector<Sk8::Pedestrian *,60,0,eastl::allocator> &pedestrianList)
#line 378
{
    PROFILE_FUNCTION();

    if (pedestrianList.size() > 0)
    {
        {
#line 385
            PROFILE_SCOPE(MotionGraphTree);
            for (tPedestrianAnimUpdateVector::iterator it = pedestrianList.begin(); it != pedestrianList.end(); ++it)
            {
                Pedestrian *entity = *it;
#line 391
                XCORE_ASSERT(entity->GetEntityType() == eBaseEntityType_PEDESTRIANTYPE);
                entity->AnimUpdate(dT, ActiveMotionGraphPool);
            }
        }

        {
#line 403
            PROFILE_SCOPE(SimLOD);
            EvaluatePedCommandBuffer(pedestrianList, &Pedestrian::SetUpSimLODAnimation, true);
        }
    }
    else
    {
        AnimCommandBufferSize = 0;
    }
}

/**
  \brief Waits for the simulation LOD command buffer of the pedestrians being animated.
  \param pedestrianList  All pedestrians.
*/
// 0x82B10FD8
void cLivingWorldAnimManager::SyncAnimationTrees(eastl::fixed_list<Sk8::Pedestrian *,60,0,eastl::allocator> &pedestrianList)
#line 418
{
#line 420
    PROFILE_FUNCTION();

    tPedestrianAnimUpdateVector requiredUpdatePedestrians;
    FillAnimationPedestrianList(pedestrianList, requiredUpdatePedestrians);

    if (requiredUpdatePedestrians.size() > 0)
    {
#line 430
        PROFILE_SCOPE(SimLOD);
        SyncPedCommandBuffer(mTrajPlaybackData->GetAnimCommandSystem());
    }
}

/**
  \brief Empties the blend pose token pools and evaluates the blend pose buffers of the mid-sim pedestrians.
  \param dt                       The frame time.
  \param numMidSimAnimCharacters  Number of mid-sim pedestrians.
  \param midSimAnimPedestrians    The mid-sim pedestrians.
*/
// 0x82AF8F80
void cLivingWorldAnimManager::UpdateBlendPoseBuffers(float dt, unsigned int numMidSimAnimCharacters, Sk8::ILivingEntity *midSimAnimPedestrians[kMaxMidSimAnimCharacters])
#line 439
{
    PROFILE_FUNCTION();

    Anim::AnimTree::BlendPoseBuffer::Reset();
    for (unsigned int i = 0; i < numMidSimAnimCharacters; ++i)
    {
        Pedestrian *entity = static_cast<Pedestrian *>(midSimAnimPedestrians[i]);
#line 446
        XCORE_ASSERT(entity->GetEntityType() == eBaseEntityType_PEDESTRIANTYPE);
        entity->EvalBlendPoseBuffer();
    }
}

/**
  \brief Debug-draws the animation of every pedestrian.
  \param pedestrianList  All pedestrians.
*/
// 0x82AE3C20
void cLivingWorldAnimManager::DebugAnims(eastl::fixed_list<Sk8::Pedestrian *,60,0,eastl::allocator> &pedestrianList)
#line 454
{
    for (eastl::fixed_list<Sk8::Pedestrian *,60,0,eastl::allocator>::iterator it = pedestrianList.begin(); it != pedestrianList.end(); ++it)
    {
        Pedestrian *entity = *it;
        if (entity != NULL)
        {
#line 462
            XCORE_ASSERT(entity->GetEntityType() == eBaseEntityType_PEDESTRIANTYPE);
            entity->AnimDebugDraw();
        }
    }
}

} // namespace LivingWorld
} // namespace Sk8
