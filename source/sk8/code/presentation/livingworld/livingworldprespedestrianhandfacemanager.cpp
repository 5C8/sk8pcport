// (c) Electronic Arts. All Rights Reserved.
/// \file livingworldprespedestrianhandfacemanager.cpp
/// Sk8::cLivingWorldPresPedestrianHandFaceManager: evaluates the recorded hand and face blend poses
/// of the living world pedestrians, and the talking animation of the one speaking.
#include "livingworldprespedestrianhandfacemanager.h"
#include "anim/animdebugdumper.h"
#include "anim/animtree/clip.h"
#include "anim/database.h"
#include "anim/databasemanager.h"
#include "audio/sk8speechsystem.h"
#include "presentation/livingworld/pedestrian/prespedestrian.h"
#include "presentation/presentation.h"
#include "recipes/schemamanager.h"
#include "anim/animtree/blendposebuffer.h"
#include "anim/animtree/animproperty.h"
#include "presentation/livingworld/livingworldpresentationtypes.h"
#include "animcmd/animcommandsystem.h"
#include "scaffold/singletons/thexallocator.h"
#include "anim/shared/animsupport.h"
#include <string.h>

namespace Sk8 {

typedef SingletonHolder<Anim::DataBaseManager, DynamicMemorySingletonTypeTraits<Anim::DataBaseManager> > TheDataBaseManager;
typedef SingletonHolder<Audio::Sk8SpeechSystem, DynamicMemorySingletonTypeTraits<Audio::Sk8SpeechSystem> > Sk8SpeechSystemSingleton;

cLivingWorldPresPedestrianHandFaceManager::tPedestrianHandFaceDBInfo cLivingWorldPresPedestrianHandFaceManager::kPedestrianHandFaceDBInfo[2] = { { "PedestrianHandACS4BoneHands6BoneFace", "data\\anim/pedestriansDBlefthand.abin", "data\\anim/pedestriansDBlefthand.abin", "NPC_FACIAL_HANDS_POSES", "PedestrianFaceACS4BoneHands6BoneFace", "Face", "data\\anim/pedestriansDBface.abin", "NPC_FACIAL_HANDS_POSES", "NPC_FACE_MOUTH_N_0_CYC", true }, { "PedestrianHandACS17BoneHands48BoneFace", "data\\anim/pedestriansDBfulllefthand.abin", "data\\anim/pedestriansDBfulllefthand.abin", "SkaterRig_Hand_Ctrl", "PedestrianFaceACS17BoneHands48BoneFace", "Face_Offset0", "data\\anim/pedestriansDBfullface.abin", "SkaterRig_Hand_Ctrl", "SkaterRig_FACE_MOUTH_N_0_CYC", true } };
const cLivingWorldPresPedestrianHandFaceManager::tMaxAnimNodeData cLivingWorldPresPedestrianHandFaceManager::kHandMaxAnimNodeData(kMaxFetchesPerHand, kMaxOtherSQTNodesPerHand);
const cLivingWorldPresPedestrianHandFaceManager::tMaxAnimNodeData cLivingWorldPresPedestrianHandFaceManager::kFaceMaxAnimNodeData(kMaxFetchesPerFace, kMaxOtherSQTNodesPerFace);

/**
  \brief Two hand and two face systems (one per pedestrian kind), not initialized yet.
*/
// 0x82E98758
#line 34
cLivingWorldPresPedestrianHandFaceManager::cLivingWorldPresPedestrianHandFaceManager()
{
}

// 0x82E96CA0
cLivingWorldPresPedestrianHandFaceManager::~cLivingWorldPresPedestrianHandFaceManager()
{
}

/**
  \brief Initializes the hand and face systems of both pedestrian kinds.
  \param hierarchies  The pedestrian hierarchy of each kind (ePedestrianHandFaceTypes).
*/
// 0x82EA9270
#line 43
void cLivingWorldPresPedestrianHandFaceManager::InitHandFaceAnimSys(const Anim::HierarchyData *hierarchies[])
{
    InitHandAnimSys(hierarchies);
    InitFaceAnimSys(hierarchies);
}

// 0x82E988B0
#line 50
void cLivingWorldPresPedestrianHandFaceManager::DestroyHandFaceAnimSys()
{
    DestroyHandAnimSys();
    DestroyFaceAnimSys();
}

/**
  \brief Sorts the pedestrians by hand and face kind and evaluates their hands and faces.
  \param dT             The time step.
  \param pedestrians    The pedestrians to animate.
  \param blendPoseData  The blend pose data of the frame.
*/
// 0x82EB16F0
#line 59
void cLivingWorldPresPedestrianHandFaceManager::Update(float dT, eastl::fixed_vector<cPresPedestrian *,60,0,eastl::allocator> &pedestrians, const LivingWorld::tLivingWorldBlendPoseDataBlock &blendPoseData)
{
    eastl::fixed_vector<cPresPedestrian *,60,0,eastl::allocator> pedestrianClassification[LivingWorld::ePedestrianHandFaceTypes_Count];

    for (eastl::fixed_vector<cPresPedestrian *,60,0,eastl::allocator>::iterator it = pedestrians.begin(); it != pedestrians.end(); ++it)
    {
        cPresPedestrian *pedestrian = *it;
        pedestrianClassification[pedestrian->GetHandFaceType()].push_back(pedestrian);
    }

    UpdateHands(dT, pedestrianClassification, blendPoseData);
    UpdateFaces(dT, pedestrianClassification, blendPoseData);
}

// 0x82E96D60
#line 76
void cLivingWorldPresPedestrianHandFaceManager::Sync()
{
    SyncHands();
    SyncFaces();
}

// 0x82EA7F60
#line 83
void cLivingWorldPresPedestrianHandFaceManager::InitHandAnimSys(const Anim::HierarchyData *hierarchies[])
{
    for (int handFaceType = 0; handFaceType < LivingWorld::ePedestrianHandFaceTypes_Count; ++handFaceType)
        InitHandAnimSys(HandSystem[handFaceType], hierarchies[handFaceType], kPedestrianHandFaceDBInfo[handFaceType]);
}

/**
  \brief Initializes one hand system: the SQT buffer offsets of the hands in the pedestrian
         hierarchy, the left and right hand poses databases and the hand anim command system.
  \param handSystemInfo       The hand system.
  \param pedestrianHierarchy  The hierarchy of the pedestrians of this kind.
  \param info                 The database and system names of this kind.
*/
// 0x82E9EFA8 (#line: the asserts report lines 98, 100, 103 and 105, as in the binary)
void cLivingWorldPresPedestrianHandFaceManager::InitHandAnimSys(cLivingWorldPresPedestrianHandFaceManager::tHandSystemInformation &handSystemInfo, const Anim::HierarchyData *pedestrianHierarchy, cLivingWorldPresPedestrianHandFaceManager::tPedestrianHandFaceDBInfo &info)
#line 95
{
    // The hands' SQTs sit at their parts' offsets in the pedestrian's SQT buffer.
    unsigned int leftHandPartIndex = 0;
    XCORE_ASSERT(pedestrianHierarchy->GetPartIndex( Anim::Name( "LeftHand" ), leftHandPartIndex ));
    unsigned int rightHandPartIndex = 0;
    XCORE_ASSERT(pedestrianHierarchy->GetPartIndex( Anim::Name( "RightHand" ), rightHandPartIndex ));

    handSystemInfo.LeftHandSQTBufferOffset = pedestrianHierarchy->GetPartOffset(leftHandPartIndex);
    XCORE_ASSERT(handSystemInfo.LeftHandSQTBufferOffset != kInvalidSQTBufferOffset);
    handSystemInfo.RightHandSQTBufferOffset = pedestrianHierarchy->GetPartOffset(rightHandPartIndex);
    XCORE_ASSERT(handSystemInfo.RightHandSQTBufferOffset != kInvalidSQTBufferOffset);

    handSystemInfo.LeftHandPosesDatabase.InitPosesDatabaseFromFile(info.LeftHandDBFile, Anim::Name(info.HandPosesClipName));
    handSystemInfo.RightHandPosesDatabase.InitPosesDatabaseFromFile(info.RightHandDBFile, Anim::Name(info.HandPosesClipName));

    // Each hand evaluates at most kMaxFetchesPerHand poses and kMaxOtherSQTNodesPerHand blends, into
    // a command buffer; two hands per handed pedestrian.
    AnimCmdSys::ACSParams handACSParams;
    handACSParams.SetSQTMatrixMaximums(kMaxFetchesPerHand, kMaxSetReplaceSQTNodesPerHand, kMaxFetchesPerHand + kMaxOtherSQTNodesPerHand, kMaxSetMatrixNodesPerHand, kMaxMatrixNodesPerHand);
    handACSParams.SetSQTMatrixAverages(kAverageFetchesPerHand, kAverageSetReplaceSQTNodesPerHand, kAverageFetchesPerHand + kAverageOtherSQTNodesPerHand, 0.0f, 0.0f);
    handACSParams.MaxNBlendCommandsPerAnimEntity = kMaxNBlendNodesPerHand;
    handACSParams.mode = AnimCmdSys::CMDBUFFER;
    handACSParams.fetchmode = AnimCmdSys::FETCHFRAME;
    handACSParams.category = AnimCmdSys::JOB_CATEGORY_2;

    handSystemInfo.HandACS = Presentation::Get()->GetACSManager().NewACS(TheDataBaseManager::Get(), Anim::Name(info.HandACSName), handSystemInfo.LeftHandPosesDatabase.GetPosesHierarchy(), handSystemInfo.HandFetchSys, kMaxHandedCharacters * 2, handACSParams, 0.0f, false, 0);
    handSystemInfo.HandEvalParams.ACS = handSystemInfo.HandACS;
    handSystemInfo.HandEvalParams.FetchSystem = handSystemInfo.HandFetchSys;
}

// 0x82E90BF0
#line 148
void cLivingWorldPresPedestrianHandFaceManager::DestroyHandAnimSys()
{
    for (unsigned int handFaceType = 0; handFaceType < LivingWorld::ePedestrianHandFaceTypes_Count; ++handFaceType)
        DestroyHandAnimSys(HandSystem[handFaceType]);
}

/**
  \brief Frees one hand system's poses databases (the anim command system belongs to the
         presentation's manager).
  \param handSystemInfo  The hand system.
*/
// 0x82E8D270
#line 156
void cLivingWorldPresPedestrianHandFaceManager::DestroyHandAnimSys(cLivingWorldPresPedestrianHandFaceManager::tHandSystemInformation &handSystemInfo)
{
    handSystemInfo.LeftHandSQTBufferOffset = kInvalidSQTBufferOffset;
    handSystemInfo.NumHandedPedestriansForCurrentFrame = 0;
    handSystemInfo.RightHandSQTBufferOffset = kInvalidSQTBufferOffset;
    handSystemInfo.LeftHandPosesDatabase.DeinitPosesDatabase();
    handSystemInfo.RightHandPosesDatabase.DeinitPosesDatabase();
}

// 0x82EA92C8
#line 175
void cLivingWorldPresPedestrianHandFaceManager::UpdateHands(float dT, eastl::fixed_vector<cPresPedestrian *,60,0,eastl::allocator> pedestrianClassification[], const LivingWorld::tLivingWorldBlendPoseDataBlock &blendPoseData)
{
    for (unsigned int handFaceType = 0; handFaceType < LivingWorld::ePedestrianHandFaceTypes_Count; ++handFaceType)
        UpdateHands(HandSystem[handFaceType], dT, pedestrianClassification[handFaceType], blendPoseData);
}

/**
  \brief Evaluates the hand blend poses of up to kMaxHandedCharacters pedestrians (those with a
         valid left or right hand pose buffer) into their post-adjust SQTs.
  \param handSystemInfo  The hand system of these pedestrians' kind.
  \param dT              The time step (unused).
  \param pedestrians     The pedestrians of this kind.
  \param blendPoseData   The blend pose data of the frame.
*/
// 0x82EA7FD0 (#line: the asserts report lines 187, 203, 221, 232, 233, 243 and 256, as in the binary)
void cLivingWorldPresPedestrianHandFaceManager::UpdateHands(cLivingWorldPresPedestrianHandFaceManager::tHandSystemInformation &handSystemInfo, float dT, eastl::fixed_vector<cPresPedestrian *,60,0,eastl::allocator> &pedestrians, const LivingWorld::tLivingWorldBlendPoseDataBlock &blendPoseData)
#line 186
{
    XCORE_ASSERT(handSystemInfo.HandACS != 0);

    Anim::AnimTree::Clip *leftHandPosesClip = handSystemInfo.LeftHandPosesDatabase.GetPosesClip();
    Anim::AnimTree::Clip *rightHandPosesClip = handSystemInfo.RightHandPosesDatabase.GetPosesClip();

    // The pedestrians with hand poses this frame.
    eastl::fixed_vector<cPresPedestrian *,60,0,eastl::allocator> handedPedestrians;
    unsigned int numHandedPedestrians = 0;

    for (eastl::fixed_vector<cPresPedestrian *,60,0,eastl::allocator>::iterator it = pedestrians.begin(); it != pedestrians.end() && numHandedPedestrians < kMaxHandedCharacters; ++it)
    {
        cPresPedestrian *pedestrian = *it;
        const int blendPoseBufferIndex = pedestrian->GetBlendPoseBufferIndex();

        if (blendPoseBufferIndex != cPresPedestrian::kInvalidBlendPoseBufferIndex)
        {
            XCORE_ASSERT(blendPoseBufferIndex < blendPoseData.BlendPoseGroupCount);
            const LivingWorld::tLivingWorldReplayBlendPoseBufferGroup &poseBufferGroup = blendPoseData.BlendPoseGroupData[blendPoseBufferIndex];

            if (IsValidBlendPoseBuffer(poseBufferGroup.LeftHand, blendPoseData, leftHandPosesClip, kHandMaxAnimNodeData) ||
                IsValidBlendPoseBuffer(poseBufferGroup.RightHand, blendPoseData, rightHandPosesClip, kHandMaxAnimNodeData))
            {
                handedPedestrians.push_back(pedestrian);
                ++numHandedPedestrians;
            }
        }
    }

    handSystemInfo.NumHandedPedestriansForCurrentFrame = handedPedestrians.size();

    // Their hands evaluate into a command set.

    if (handSystemInfo.NumHandedPedestriansForCurrentFrame != 0)
    {
        XCORE_ASSERT(blendPoseData.BlendPoseGroupData != 0);

        handSystemInfo.HandACS->BeginCommandSet();

        for (unsigned int i = 0; i < handSystemInfo.NumHandedPedestriansForCurrentFrame; ++i)
        {
            cPresPedestrian *pedestrian = handedPedestrians[i];
            const int blendPoseBufferIndex = pedestrian->GetBlendPoseBufferIndex();
            AnimCmdSys::SQTExt *pedestrianSQTs = pedestrian->GetPostAdjustAnimSQTs();

            // Collected above, so its buffer index is valid.
            XCORE_ASSERT(blendPoseBufferIndex >= 0);
            XCORE_ASSERT(blendPoseBufferIndex < blendPoseData.BlendPoseGroupCount);
            const LivingWorld::tLivingWorldReplayBlendPoseBufferGroup &poseBufferGroup = blendPoseData.BlendPoseGroupData[blendPoseBufferIndex];

            // Each hand with a valid program evaluates into the hand's SQTs in the pedestrian's
            // buffer. evaluates into the hand's SQTs in the pedestrian's buffer.
            if (IsValidBlendPoseBuffer(poseBufferGroup.LeftHand, blendPoseData, leftHandPosesClip, kHandMaxAnimNodeData))
            {
                handSystemInfo.HandACS->BeginCommands();
                EvalBlendPose(poseBufferGroup.LeftHand, blendPoseData, leftHandPosesClip, handSystemInfo.HandEvalParams, kHandMaxAnimNodeData);

                XCORE_ASSERT(handSystemInfo.LeftHandSQTBufferOffset != kInvalidSQTBufferOffset);
                handSystemInfo.HandACS->ExtractSQT(&pedestrianSQTs[handSystemInfo.LeftHandSQTBufferOffset]);
                handSystemInfo.HandACS->EndCommands();
            }




            if (IsValidBlendPoseBuffer(poseBufferGroup.RightHand, blendPoseData, rightHandPosesClip, kHandMaxAnimNodeData))
            {
                handSystemInfo.HandACS->BeginCommands();
                EvalBlendPose(poseBufferGroup.RightHand, blendPoseData, rightHandPosesClip, handSystemInfo.HandEvalParams, kHandMaxAnimNodeData);

                XCORE_ASSERT(handSystemInfo.RightHandSQTBufferOffset != kInvalidSQTBufferOffset);
                handSystemInfo.HandACS->ExtractSQT(&pedestrianSQTs[handSystemInfo.RightHandSQTBufferOffset]);
                handSystemInfo.HandACS->EndCommands();
            }
        }

        handSystemInfo.HandACS->EndCommandSet();
    }
}

// 0x82E90D18
#line 269
void cLivingWorldPresPedestrianHandFaceManager::SyncHands()
{
    for (unsigned int handFaceType = 0; handFaceType < LivingWorld::ePedestrianHandFaceTypes_Count; ++handFaceType)
        SyncHands(HandSystem[handFaceType]);
}

// 0x82E8D2D0
#line 277
void cLivingWorldPresPedestrianHandFaceManager::SyncHands(cLivingWorldPresPedestrianHandFaceManager::tHandSystemInformation &handSystemInfo)
{
    if (handSystemInfo.NumHandedPedestriansForCurrentFrame > 0)
        handSystemInfo.HandACS->Sync();
}

// 0x82EA8408
#line 286
void cLivingWorldPresPedestrianHandFaceManager::InitFaceAnimSys(const Anim::HierarchyData *hierarchies[])
{
    for (int handFaceType = 0; handFaceType < LivingWorld::ePedestrianHandFaceTypes_Count; ++handFaceType)
        InitFaceAnimSys(FaceSystem[handFaceType], hierarchies[handFaceType], kPedestrianHandFaceDBInfo[handFaceType]);
}

/**
  \brief Initializes one face system: the SQT buffer offset of the face in the pedestrian
         hierarchy, the face poses database, the talking clip and its SQTs, the mouth and jaw bones
         in both hierarchies and the face anim command system.
  \param faceSystemInfo       The face system.
  \param pedestrianHierarchy  The hierarchy of the pedestrians of this kind.
  \param info                 The database and system names of this kind.
*/
// 0x82EA23C8 (#line: the asserts report lines 299 and 302, as in the binary)
void cLivingWorldPresPedestrianHandFaceManager::InitFaceAnimSys(cLivingWorldPresPedestrianHandFaceManager::tFaceSystemInformation &faceSystemInfo, const Anim::HierarchyData *pedestrianHierarchy, cLivingWorldPresPedestrianHandFaceManager::tPedestrianHandFaceDBInfo &info)
#line 296
{
    // The face's SQTs sit at its part's offset in the pedestrian's SQT buffer.
    unsigned int facePartIndex = 0;
    XCORE_ASSERT(pedestrianHierarchy->GetPartIndex( Anim::Name( info.FacePart ), facePartIndex ));

    faceSystemInfo.FaceSQTBufferOffset = pedestrianHierarchy->GetPartOffset(facePartIndex);
    XCORE_ASSERT(faceSystemInfo.FaceSQTBufferOffset != kInvalidSQTBufferOffset);

    faceSystemInfo.FacePosesDatabase.InitPosesDatabaseFromFile(info.FaceDBFile, Anim::Name(info.FacePosesClipName));

    // The talking ("gum flapping") clip comes from the face poses database; it plays on the face
    // hierarchy into its own SQTs, whose mouth and jaw then replace those of the speaking pedestrian.
    const Anim::DataHeaderSt *gumFlappingClipHeader = faceSystemInfo.FacePosesDatabase.GetDatabaseClipHeader(Anim::Name(info.FaceTalkingClipName));
    faceSystemInfo.GumFlappingClip = faceSystemInfo.GumFlappingTree.Push<Anim::AnimTree::Clip>();
    faceSystemInfo.GumFlappingClip->Init(gumFlappingClipHeader, 1.0f, 0.0f);

    const Anim::HierarchyData *faceHierarchy = faceSystemInfo.FacePosesDatabase.GetPosesHierarchy();
    faceSystemInfo.GumFlappingAnimSQTs = TheXAllocator::Get().GetVectorAllocator(kMemCategory_Anim).AllocVectorPtr<AnimCmdSys::SQTExt>(faceHierarchy->GetNbBones(), "Pedestrian Gum Flapping SQTs");

    faceSystemInfo.GumFlappingMainHeirarchyOffsets[eGumFlappingBoneOverrides_Mouth] = pedestrianHierarchy->GetBone(Util::FastString<30>("Mouth"));
    faceSystemInfo.GumFlappingFaceHeirarchyOffsets[eGumFlappingBoneOverrides_Mouth] = faceHierarchy->GetBone(Util::FastString<30>("Mouth"));
    faceSystemInfo.GumFlappingMainHeirarchyOffsets[eGumFlappingBoneOverrides_Jaw] = pedestrianHierarchy->GetBone(Util::FastString<30>("Jaw"));
    faceSystemInfo.GumFlappingFaceHeirarchyOffsets[eGumFlappingBoneOverrides_Jaw] = faceHierarchy->GetBone(Util::FastString<30>("Jaw"));

    // A face evaluates at most kMaxFetchesPerFace poses and kMaxOtherSQTNodesPerFace blends, into a
    // command buffer; one more character for the talking animation.
    AnimCmdSys::ACSParams faceACSParams;
    faceACSParams.SetSQTMatrixMaximums(kMaxFetchesPerFace, kMaxSetReplaceSQTNodesPerFace, kMaxFetchesPerFace + kMaxOtherSQTNodesPerFace, kMaxSetMatrixNodesPerFace, kMaxMatrixNodesPerFace);
    faceACSParams.SetSQTMatrixAverages(kAverageFetchesPerFace, kAverageSetReplaceSQTNodesPerFace, kAverageFetchesPerFace + kAverageOtherSQTNodesPerFace, 0.0f, 0.0f);
    faceACSParams.MaxNBlendCommandsPerAnimEntity = kMaxNBlendNodesPerFace;
    faceACSParams.mode = AnimCmdSys::CMDBUFFER;
    faceACSParams.fetchmode = AnimCmdSys::FETCHFRAME;
    faceACSParams.category = AnimCmdSys::JOB_CATEGORY_2;

    faceSystemInfo.FaceACS = Presentation::Get()->GetACSManager().NewACS(TheDataBaseManager::Get(), Anim::Name(info.FaceACSName), faceHierarchy, faceSystemInfo.FaceFetchSys, kMaxFacedCharacters + 1, faceACSParams, 0.0f, false, 0);
    faceSystemInfo.FaceEvalParams.ACS = faceSystemInfo.FaceACS;
    faceSystemInfo.FaceEvalParams.FetchSystem = faceSystemInfo.FaceFetchSys;
}

// 0x82E96DB0
#line 367
void cLivingWorldPresPedestrianHandFaceManager::DestroyFaceAnimSys()
{
    for (unsigned int handFaceType = 0; handFaceType < LivingWorld::ePedestrianHandFaceTypes_Count; ++handFaceType)
        DestroyFaceAnimSys(FaceSystem[handFaceType]);
}

/**
  \brief Frees one face system's talking SQTs and poses database (the anim command system belongs
         to the presentation's manager).
  \param faceSystemInfo  The face system.
*/
// 0x82E94338
#line 375
void cLivingWorldPresPedestrianHandFaceManager::DestroyFaceAnimSys(cLivingWorldPresPedestrianHandFaceManager::tFaceSystemInformation &faceSystemInfo)
{
    faceSystemInfo.GumFlappingClip = NULL;
    faceSystemInfo.CurrentFrameGumFlappingPedestrian = NULL;

    for (unsigned int boneIndex = 0; boneIndex < eGumFlappingBoneOverrides_Count; ++boneIndex)
    {
        faceSystemInfo.GumFlappingMainHeirarchyOffsets[boneIndex] = kInvalidSQTBufferOffset;
        faceSystemInfo.GumFlappingFaceHeirarchyOffsets[boneIndex] = kInvalidSQTBufferOffset;
    }

    TheXAllocator::Get().GetVectorAllocator(kMemCategory_Anim).Free(faceSystemInfo.GumFlappingAnimSQTs);

    faceSystemInfo.FaceSQTBufferOffset = kInvalidSQTBufferOffset;
    faceSystemInfo.NumFacedPedestriansForCurrentFrame = 0;
    faceSystemInfo.FacePosesDatabase.DeinitPosesDatabase();
}

// 0x82EA9340
#line 401
void cLivingWorldPresPedestrianHandFaceManager::UpdateFaces(float dT, eastl::fixed_vector<cPresPedestrian *,60,0,eastl::allocator> pedestrianClassification[], const LivingWorld::tLivingWorldBlendPoseDataBlock &blendPoseData)
{
    for (int handFaceType = 0; handFaceType < LivingWorld::ePedestrianHandFaceTypes_Count; ++handFaceType)
        UpdateFaces(FaceSystem[handFaceType], dT, pedestrianClassification[handFaceType], blendPoseData, kPedestrianHandFaceDBInfo[handFaceType].AllowTalking);
}

/**
  \brief Evaluates the face blend poses of up to kMaxFacedCharacters pedestrians (those with a
         valid face pose buffer) into their post-adjust SQTs, and the talking animation when one of
         these pedestrians speaks (audibly, on the living world channel).
  \param faceSystemInfo    The face system of these pedestrians' kind.
  \param dT                The time step.
  \param pedestrians       The pedestrians of this kind.
  \param blendPoseData     The blend pose data of the frame.
  \param allowGumFlapping  Whether pedestrians of this kind play the talking animation.
*/
// 0x82EA8478 (#line: the asserts report lines 418, 452, 485, 486, 489 and 494, as in the binary)
void cLivingWorldPresPedestrianHandFaceManager::UpdateFaces(cLivingWorldPresPedestrianHandFaceManager::tFaceSystemInformation &faceSystemInfo, float dT, eastl::fixed_vector<cPresPedestrian *,60,0,eastl::allocator> &pedestrians, const LivingWorld::tLivingWorldBlendPoseDataBlock &blendPoseData, bool allowGumFlapping)
#line 417
{
    XCORE_ASSERT(faceSystemInfo.FaceACS != 0);

    // The pedestrian speaking on the living world channel, unless he cannot be heard.
    unsigned int speakingPedestrianID = Sk8SpeechSystemSingleton::Get().GetSpeakingPedestrian();
    if (speakingPedestrianID != 0 && Sk8SpeechSystemSingleton::Get().GetSpeakingPedestrianVolume() == 0)
        speakingPedestrianID = 0;

    faceSystemInfo.CurrentFrameGumFlappingPedestrian = NULL;

    Anim::AnimTree::Clip *facePosesClip = faceSystemInfo.FacePosesDatabase.GetPosesClip();

    // The pedestrians with face poses this frame.
    eastl::fixed_vector<cPresPedestrian *,60,0,eastl::allocator> facedPedestrians;
    unsigned int numFacedPedestrians = 0;

    for (eastl::fixed_vector<cPresPedestrian *,60,0,eastl::allocator>::iterator it = pedestrians.begin(); it != pedestrians.end() && numFacedPedestrians < kMaxFacedCharacters; ++it)
    {
        cPresPedestrian *pedestrian = *it;

        // The speaking pedestrian moves his mouth while among the first kMaxFacedCharacters.
        if (pedestrian->GetEntityID() == speakingPedestrianID)
            faceSystemInfo.CurrentFrameGumFlappingPedestrian = pedestrian;

        const int blendPoseBufferIndex = pedestrian->GetBlendPoseBufferIndex();

        if (blendPoseBufferIndex != cPresPedestrian::kInvalidBlendPoseBufferIndex)
        {
            // Only pedestrians whose recorded face pose is valid get evaluated.






            XCORE_ASSERT(blendPoseBufferIndex < blendPoseData.BlendPoseGroupCount);
            const LivingWorld::tLivingWorldReplayBlendPoseBufferGroup &poseBufferGroup = blendPoseData.BlendPoseGroupData[blendPoseBufferIndex];

            if (IsValidBlendPoseBuffer(poseBufferGroup.Face, blendPoseData, facePosesClip, kFaceMaxAnimNodeData))
            {
                facedPedestrians.push_back(pedestrian);
                ++numFacedPedestrians;
            }
        }
    }

    if (!allowGumFlapping)
        faceSystemInfo.CurrentFrameGumFlappingPedestrian = NULL;

    faceSystemInfo.NumFacedPedestriansForCurrentFrame = facedPedestrians.size();

    if (faceSystemInfo.NumFacedPedestriansForCurrentFrame != 0 || faceSystemInfo.CurrentFrameGumFlappingPedestrian != NULL)
    {
        faceSystemInfo.FaceACS->BeginCommandSet();

        for (unsigned int i = 0; i < faceSystemInfo.NumFacedPedestriansForCurrentFrame; ++i)
        {
            cPresPedestrian *pedestrian = facedPedestrians[i];
            const int blendPoseBufferIndex = pedestrian->GetBlendPoseBufferIndex();
            AnimCmdSys::SQTExt *pedestrianSQTs = pedestrian->GetPostAdjustAnimSQTs();








            XCORE_ASSERT(blendPoseBufferIndex >= 0);
            XCORE_ASSERT(blendPoseBufferIndex < blendPoseData.BlendPoseGroupCount);
            const LivingWorld::tLivingWorldReplayBlendPoseBufferGroup &poseBufferGroup = blendPoseData.BlendPoseGroupData[blendPoseBufferIndex];

            XCORE_ASSERT(IsValidBlendPoseBuffer( poseBufferGroup.Face, blendPoseData, facePosesClip, kFaceMaxAnimNodeData ));

            faceSystemInfo.FaceACS->BeginCommands();
            EvalBlendPose(poseBufferGroup.Face, blendPoseData, facePosesClip, faceSystemInfo.FaceEvalParams, kFaceMaxAnimNodeData);

            XCORE_ASSERT(faceSystemInfo.FaceSQTBufferOffset != kInvalidSQTBufferOffset);
            faceSystemInfo.FaceACS->ExtractSQT(&pedestrianSQTs[faceSystemInfo.FaceSQTBufferOffset]);
            faceSystemInfo.FaceACS->EndCommands();
        }

        if (faceSystemInfo.CurrentFrameGumFlappingPedestrian != NULL)
        {
            // The talking clip advances (by at most 0.8 s a frame) and evaluates into the gum
            // flapping SQTs; SyncFaces copies their mouth and jaw to the speaking pedestrian.
            faceSystemInfo.FaceACS->BeginCommands();

            Anim::AnimTree::AnimProperty properties;
            faceSystemInfo.GumFlappingClip->AddTime(rw::math::fpu::Clamp(dT, 0.0f, 0.8f), &properties);
            faceSystemInfo.GumFlappingClip->Eval(faceSystemInfo.FaceEvalParams, true);

            faceSystemInfo.FaceACS->ExtractSQT(faceSystemInfo.GumFlappingAnimSQTs.GetPtr());
            faceSystemInfo.FaceACS->EndCommands();
        }

        faceSystemInfo.FaceACS->EndCommandSet();
    }
}

// 0x82E94470
#line 520
void cLivingWorldPresPedestrianHandFaceManager::SyncFaces()
{
    for (unsigned int handFaceType = 0; handFaceType < LivingWorld::ePedestrianHandFaceTypes_Count; ++handFaceType)
        SyncFaces(FaceSystem[handFaceType]);
}

/**
  \brief Waits for one face system's commands, then copies the talking animation's mouth and jaw
         SQTs over those of the speaking pedestrian.
  \param faceSystemInfo  The face system.
*/
// 0x82E90D88
#line 528
void cLivingWorldPresPedestrianHandFaceManager::SyncFaces(cLivingWorldPresPedestrianHandFaceManager::tFaceSystemInformation &faceSystemInfo)
{
    if (faceSystemInfo.NumFacedPedestriansForCurrentFrame > 0 || faceSystemInfo.CurrentFrameGumFlappingPedestrian != NULL)
    {
        faceSystemInfo.FaceACS->Sync();

        if (faceSystemInfo.CurrentFrameGumFlappingPedestrian != NULL)
        {
            AnimCmdSys::SQTExt *pedestrianSQTs = faceSystemInfo.CurrentFrameGumFlappingPedestrian->GetPostAdjustAnimSQTs();

            for (unsigned int boneIndex = 0; boneIndex < eGumFlappingBoneOverrides_Count; ++boneIndex)
                pedestrianSQTs[faceSystemInfo.GumFlappingMainHeirarchyOffsets[boneIndex]] = faceSystemInfo.GumFlappingAnimSQTs[faceSystemInfo.GumFlappingFaceHeirarchyOffsets[boneIndex]];
        }
    }
}

/**
  \brief Runs a recorded blend pose program: each key token evaluates its pose of posesClip onto
         the anim command system's stack, each blend token blends the top two entries (once there
         are two), leaving one pose. Invalid programs are skipped.
  \param replayBlendPoseOffsets  Where the program's tokens are.
  \param blendPoseData           The blend pose data of the frame.
  \param posesClip               The clip holding the poses.
  \param evalParams              The anim command system and fetch system to evaluate with.
  \param maxAnimNodeData         The command limits of the system.
*/
// 0x82E90EB0 (#line: the asserts report lines 559 and 581, as in the binary)
void cLivingWorldPresPedestrianHandFaceManager::EvalBlendPose(const LivingWorld::tLivingWorldReplayBlendPoseTokenOffsets &replayBlendPoseOffsets, const LivingWorld::tLivingWorldBlendPoseDataBlock &blendPoseData, Anim::AnimTree::Clip *posesClip, const Anim::AnimTree::tAnimationEvalParams &evalParams, const cLivingWorldPresPedestrianHandFaceManager::tMaxAnimNodeData &maxAnimNodeData)
#line 550
{
    if (IsValidBlendPoseBuffer(replayBlendPoseOffsets, blendPoseData, posesClip, maxAnimNodeData))
    {
        unsigned int clipsOnStack = 0;

        for (unsigned int i = 0; i < replayBlendPoseOffsets.NumBlendPoseTokens; ++i)
        {
            const unsigned int tokenIndex = replayBlendPoseOffsets.BlendPoseTokenStartOffset + i;

            XCORE_ASSERT(tokenIndex <= blendPoseData.BlendPoseTokenCount);
            const Anim::AnimTree::BlendPoseBuffer::Token token = blendPoseData.BlendPoseTokenArray[tokenIndex];

            if (Anim::AnimTree::BlendPoseBuffer::GET_TYPE(token) == Anim::AnimTree::BlendPoseBuffer::KEY)
            {
                posesClip->SetFrame(Anim::AnimTree::BlendPoseBuffer::GET_POSE(token));
                posesClip->Eval(evalParams, true);
                ++clipsOnStack;
            }
            else
            {
                if (clipsOnStack >= 2)
                {
                    evalParams.ACS->Blend(Anim::AnimTree::BlendPoseBuffer::GET_COEF(token));
                    --clipsOnStack;
                }
            }
        }




        XCORE_ASSERT(clipsOnStack == 1);
    }
}

/**
  \brief Whether a recorded blend pose program can run: its tokens are in the token array, its
         poses in posesClip (when given), its blend coefficients in [0, 1], it stays within the key
         and blend limits and leaves exactly one pose.
  \param replayBlendPoseOffsets  Where the program's tokens are.
  \param blendPoseData           The blend pose data of the frame.
  \param posesClip               The clip holding the poses, or NULL to skip that check.
  \param maxAnimNodeData         The key (fetch) and blend command limits.
  \return                        Whether the program is valid; false for an empty one.
*/
// 0x82E8D320
#line 589
bool cLivingWorldPresPedestrianHandFaceManager::IsValidBlendPoseBuffer(const LivingWorld::tLivingWorldReplayBlendPoseTokenOffsets &replayBlendPoseOffsets, const LivingWorld::tLivingWorldBlendPoseDataBlock &blendPoseData, Anim::AnimTree::Clip *posesClip, const cLivingWorldPresPedestrianHandFaceManager::tMaxAnimNodeData &maxAnimNodeData)
{
    if (replayBlendPoseOffsets.NumBlendPoseTokens == 0)
        return false;

    unsigned int clipsOnStack = 0;
    unsigned int numFetches = 0;
    unsigned int numBlends = 0;

    for (unsigned int i = 0; i < replayBlendPoseOffsets.NumBlendPoseTokens; ++i)
    {
        const unsigned int tokenIndex = replayBlendPoseOffsets.BlendPoseTokenStartOffset + i;

        if (tokenIndex >= blendPoseData.BlendPoseTokenCount)
            return false;

        const Anim::AnimTree::BlendPoseBuffer::Token token = blendPoseData.BlendPoseTokenArray[tokenIndex];

        if (Anim::AnimTree::BlendPoseBuffer::GET_TYPE(token) == Anim::AnimTree::BlendPoseBuffer::KEY)
        {
            if (posesClip != NULL && Anim::AnimTree::BlendPoseBuffer::GET_POSE(token) >= (int)posesClip->GetNbFrames())
                return false;

            ++clipsOnStack;
            ++numFetches;
        }
        else
        {
            const float blendCoefficient = Anim::AnimTree::BlendPoseBuffer::GET_COEF(token);

            if (blendCoefficient > 1.0f || blendCoefficient < 0.0f)
                return false;

            if (clipsOnStack >= 2)
            {
                --clipsOnStack;
                ++numBlends;
            }
        }
    }

    if (numFetches > maxAnimNodeData.MaxFetchCommands || numBlends > maxAnimNodeData.MaxOtherSQTCommands)
        return false;

    return clipsOnStack == 1;
}

/**
  \brief Prints a recorded blend pose program: its keys, and its blend coefficients (each one
         level deeper than the last).
  \param indentLevel             The indentation of the first line.
  \param dumper                  Where to print.
  \param replayBlendPoseOffsets  Where the program's tokens are.
  \param blendPoseData           The blend pose data of the frame.
*/
// 0x82E8D480
#line 656
void cLivingWorldPresPedestrianHandFaceManager::DebugDump(int indentLevel, Anim::cAnimDebugDumper &dumper, const LivingWorld::tLivingWorldReplayBlendPoseTokenOffsets &replayBlendPoseOffsets, const LivingWorld::tLivingWorldBlendPoseDataBlock &blendPoseData)
{
    for (unsigned int i = 0; i < replayBlendPoseOffsets.NumBlendPoseTokens; ++i)
    {
        const unsigned int tokenIndex = replayBlendPoseOffsets.BlendPoseTokenStartOffset + i;

        if (tokenIndex <= blendPoseData.BlendPoseTokenCount)
        {
            const Anim::AnimTree::BlendPoseBuffer::Token token = blendPoseData.BlendPoseTokenArray[tokenIndex];

            if (Anim::AnimTree::BlendPoseBuffer::GET_TYPE(token) == Anim::AnimTree::BlendPoseBuffer::KEY)
                dumper.DrawText(indentLevel, "Clip: Key %d", Anim::AnimTree::BlendPoseBuffer::GET_POSE(token));
            else
                dumper.DrawText(++indentLevel, "Blend: Coeff %f", Anim::AnimTree::BlendPoseBuffer::GET_COEF(token));
        }
    }
}

} // namespace Sk8
