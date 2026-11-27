// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::cLivingWorldPresEntityManager: creates, animates and renders the living world presentation entities.

#ifndef PRESENTATION_LIVINGWORLD_LIVINGWORLDPRESENTITYMANAGER_H
#define PRESENTATION_LIVINGWORLD_LIVINGWORLDPRESENTITYMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "livingworldprespedestrianhandfacemanager.h"
#include "EASTL/fixed_map.h"
#include "livingworldskinnedpresentity.h"
#include "eventsys/runtime/hermes.h"
#include "presentation/renderpresentation.h"

class cMsgAssetPresDRegLWSchema;
class cMsgAssetPresRegLWSchema;

namespace Anim {
namespace AnimCmd {

class FetchSys;

} // namespace AnimCmd

class DataBase;
struct HierarchyData;
class PlaybackData;

} // namespace Anim

namespace AnimCmdSys {

class AnimCommandSystem;

} // namespace AnimCmdSys

namespace Schema {

class CharacterSchema;

} // namespace Schema

namespace Sk8 {
namespace LivingWorld {

struct tLivingWorldBlendPoseDataBlock;
struct tLivingWorldReplayData;

} // namespace LivingWorld

class cFullHandFacePresPedestrian;
class cLivingWorldPresEntity;
class cLivingWorldPresMemoryManager;
class cPresProp;
class cPresVehicle;

/// Search predicate: the entity has the living world ID.
struct FindLivingWorldEnityByID
{
    bool operator()(const cLivingWorldPresEntity *entity, unsigned int id) const;
};

/// Sort predicate: orders entities by living world ID.
struct SortLivingWorldEnityByID
{
    bool operator()(const cLivingWorldPresEntity *entity1, const cLivingWorldPresEntity *entity2) const;
};

/// The living world part of the presentation: one presentation entity per living world object (map by
/// ID), lists of the pedestrians, full hand/face pedestrians, vehicles and props, the pedestrian, marquee
/// pedestrian and vehicle animation systems and the hand/face manager, the memory manager and the
/// character recipes registered by the asset messages.
class cLivingWorldPresEntityManager : public RenderPresentation
{
public:
    /// An entity of the map and whether it was seen in the current frame.
    struct tEntityMapInfo
    {
        cLivingWorldPresEntity *PresEntity;
        bool Active;

        // 0x82E8C9F0
        tEntityMapInfo(cLivingWorldPresEntity *entity)
            : PresEntity(entity),
              Active(false)
        {
        }

        // 0x82E8C9D8
        tEntityMapInfo()
            : PresEntity(NULL),
              Active(false)
        {
        }
    };

    typedef eastl::fixed_map<unsigned int,cLivingWorldPresEntityManager::tEntityMapInfo,340,1,eastl::less<unsigned int>,eastl::allocator> tLivingWorldPresEntityMap;
    /// Where a replaced bone range starts in an SQT buffer (-1: none) and how many bones it has.
    struct tMarqueeSQTReplaceInfo
    {
        int Offset;
        int BoneCount;

        // 0x82E8CA08
        tMarqueeSQTReplaceInfo()
            : Offset(-1),
              BoneCount(0)
        {
        }
    };

    typedef eastl::fixed_map<unsigned __int64,tLivingWorldPresEntityTypeAnimData *,32,0,eastl::less<unsigned __int64>,eastl::allocator> tVehicleAnimDataMap;
    typedef eastl::fixed_map<assman::cAssetID,Schema::CharacterSchema *,128,0,eastl::less<assman::cAssetID>,eastl::allocator> tEntitySchemaMap;
private:
    eastl::fixed_map<unsigned int,cLivingWorldPresEntityManager::tEntityMapInfo,340,1,eastl::less<unsigned int>,eastl::allocator> PresEntityMap;
    eastl::fixed_vector<cPresPedestrian *,60,0,eastl::allocator> Pedestrians;
    eastl::fixed_vector<cFullHandFacePresPedestrian *,3,0,eastl::allocator> FullHandFacePedestrians;
    eastl::fixed_vector<cPresVehicle *,24,0,eastl::allocator> Vehicles;
    eastl::fixed_vector<cPresProp *,256,0,eastl::allocator> Props;
    Util::FastString<36> PedestrianRigName;
    tLivingWorldPresEntityTypeAnimData PedestrianTypeAnimData;
    AnimCmdSys::AnimCommandSystem *PedestrianACS;
    signed char mRegisteredDefaultPedestrianInvBindPoseId;
    signed char mRegisteredPedestrianInvBindPoseId;
    char *MarqueeDBBuffer;
    Anim::DataBase *MarqueePedestrianDB;
    Util::FastString<36> MarqueePedestrianRigName;
    tLivingWorldPresEntityTypeAnimData MarqueeTypeAnimData;
    cLivingWorldPresEntityManager::tMarqueeSQTReplaceInfo MarqueeBaseSkeletonReplaceInfo;
    AnimCmdSys::AnimCommandSystem *MarqueePedestrianACS;
    cLivingWorldPresEntityManager::tMarqueeSQTReplaceInfo FaceBindPoseReplaceInfo;
    xcore::XVectorPtr<AnimCmdSys::SQTExt> FaceBindPoseBuffer[3];
    Anim::AnimCmd::FetchSys *MarqueeFaceBindPoseFetchSystem;
    const Anim::PlaybackData *MarqueeFaceBindPosePlaybackData;
    cLivingWorldPresPedestrianHandFaceManager PedestrianHandFaceManager;
    eastl::fixed_map<unsigned __int64,tLivingWorldPresEntityTypeAnimData *,32,0,eastl::less<unsigned __int64>,eastl::allocator> mVehicleAnimDataMap;
    Util::FastString<36> mVehicleRigName;
    AnimCmdSys::AnimCommandSystem *mVehicleACS;
    cLivingWorldPresMemoryManager *MemoryManager;
    rw::math::vpu::Matrix44 *MissingCharacterExtractMatrixBuffer;
    rw::math::vpu::Matrix44 *MissingCharacterSetMatrixBuffer;
    AnimCmdSys::SQTExt *MissingCharacterExtractSQTBuffer;
    AnimCmdSys::SQTExt *MissingCharacterSetSQTBuffer;
    eastl::fixed_map<assman::cAssetID,Schema::CharacterSchema *,128,0,eastl::less<assman::cAssetID>,eastl::allocator> EntitySchemaMap;
    Hermes::SmartHandle RegLWSchemaHandle;
    Hermes::SmartHandle DRegLWSchemaHandle;

public:
    cLivingWorldPresEntityManager();

    virtual ~cLivingWorldPresEntityManager();

    const cPresPedestrian *GetPresPedestrian(unsigned int id) const;

    cPresPedestrian *GetPresPedestrian(unsigned int id);

    const cFullHandFacePresPedestrian *GetFullHandFacePresPedestrian(unsigned int id) const;

    cFullHandFacePresPedestrian *GetFullHandFacePresPedestrian(unsigned int id);

    const cPresVehicle *GetPresVehicle(unsigned int id) const;

    cPresVehicle *GetPresVehicle(unsigned int id);

    void InitVehicleMemory(const Anim::HierarchyData *hir);

    void InitRegularPedestrianMemory(const Anim::HierarchyData *hir);

    void InitFullHandFacePedestrianMemory(const Anim::HierarchyData *hir);

    void InitPropMemory();

    void DeInitMemory();

    void RegRecipe(assman::cAssetID assetID);

    void DRegRecipe(assman::cAssetID assetID);

private:
    void InitRegularPedestrianAnimSys();

    void DestroyRegularPedestrianAnimSys();

    void InitFullHandFacePedestrianAnimSys();

    void DestoryFullHandFacePedestrianAnimSys();

    void InitVehicleAnimSys();

    void DestroyVehicleAnimSys();

    void InitVehicleAnimDataMap();

    void DeInitVehicleAnimDataMap();

public:
    void UpdateLivingWorldPresentationEntities(const LivingWorld::tLivingWorldReplayData *prevFrameData, unsigned int prevFrameEntityCount, const LivingWorld::tLivingWorldReplayData *currentFrameData, unsigned int currentFrameEntityCount, float percent);

private:
    cLivingWorldPresEntity *CreateLivingWorldEntity(const LivingWorld::tLivingWorldReplayData &data, float &spawningOffset);

    void DestroyLivingWorldEntity(LivingWorld::tEntityLivingWorldID id);

public:
    void Update(float dT, unsigned int animCommandBufferSize, const char *animCmdBuffer, const LivingWorld::tLivingWorldBlendPoseDataBlock &blendPoseData);

    void SyncAnimationPoses(unsigned int animCommandBufferSize);

    void DebugDraw(const LivingWorld::tLivingWorldBlendPoseDataBlock &blendPoseData);

private:
    void UpdateAnimationPoses(unsigned int animCommandBufferSize, const char *animCmdBuffer);

    void UpdateFullHandFacePedestrians();

    void ReceiveRegLWSchemaMsg(const cMsgAssetPresRegLWSchema &msg);

    void ReceiveDRegLWSchemaMsg(const cMsgAssetPresDRegLWSchema &msg);

public:
    void Flush();

private:
    static unsigned int GetPedestrianPoseBufferFromCharacterID(unsigned int userdata, unsigned char callbackID, unsigned int bufferID);

    static unsigned int SetPedestrianSQTCommandCallback(unsigned int callbackID, unsigned char bufferID, unsigned int a3);

    static unsigned int GetPedestrianInvBindPoseBufferFromCharacterID(unsigned int userdata, unsigned char callbackID, unsigned int bufferID);

    static unsigned int GetPedestrianSQTBufferFromCharacterID(unsigned int userdata, unsigned char callbackID, unsigned int bufferID);
};

} // namespace Sk8

#endif // PRESENTATION_LIVINGWORLD_LIVINGWORLDPRESENTITYMANAGER_H
