// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::cLivingWorldPresPedestrianHandFaceManager: the hand and face pose animation of the living world pedestrians.

#ifndef PRESENTATION_LIVINGWORLD_LIVINGWORLDPRESPEDESTRIANHANDFACEMANAGER_H
#define PRESENTATION_LIVINGWORLD_LIVINGWORLDPRESPEDESTRIANHANDFACEMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "livingworldposesdatabase.h"
#include "anim/animtree/animationevalparams.h"
#include "EASTL/fixed_vector.h"

namespace Anim {
namespace AnimCmd {

class FetchSys;

} // namespace AnimCmd

struct HierarchyData;
class cAnimDebugDumper;

} // namespace Anim

namespace AnimCmdSys {

class AnimCommandSystem;

} // namespace AnimCmdSys

namespace Sk8 {
namespace LivingWorld {

struct tLivingWorldBlendPoseDataBlock;
struct tLivingWorldReplayBlendPoseTokenOffsets;

} // namespace LivingWorld

class cPresPedestrian;

/// Animates the hands and faces of the living world pedestrians (two pedestrian kinds, each with a
/// hand and a face system): evaluates their blend poses each frame (also for replays), and plays the
/// talking animation on one pedestrian's face.
class cLivingWorldPresPedestrianHandFaceManager
{
public:
    /// One hand animation system (per pedestrian kind): the left and right hand poses databases,
    /// their SQT buffer offsets, the hand anim command and fetch systems and their eval parameters.
    struct tHandSystemInformation
    {
        cLivingWorldPoseDatabase LeftHandPosesDatabase;
        cLivingWorldPoseDatabase RightHandPosesDatabase;
        unsigned int LeftHandSQTBufferOffset;
        unsigned int RightHandSQTBufferOffset;
        unsigned int NumHandedPedestriansForCurrentFrame;
        AnimCmdSys::AnimCommandSystem *HandACS;
        Anim::AnimCmd::FetchSys *HandFetchSys;
        Anim::AnimTree::tAnimationEvalParams HandEvalParams;

        /**
          \brief No poses database loaded, no SQT buffers, no anim command system yet.
        */
        // 0x82E980E0
        tHandSystemInformation()
            : LeftHandSQTBufferOffset(0xFFFFFFFF),
              RightHandSQTBufferOffset(0xFFFFFFFF),
              NumHandedPedestriansForCurrentFrame(0),
              HandACS(NULL),
              HandFetchSys(NULL)
        {
        }
    };

    /// The bones the talking ("gum flapping") animation overrides.
    enum eGumFlappingBoneOverrides
    {
        eGumFlappingBoneOverrides_Mouth = 0,
        eGumFlappingBoneOverrides_Jaw = 1,
        eGumFlappingBoneOverrides_Count = 2,
    };

    /// One face animation system: the face poses database, SQT buffer offset, anim command and fetch
    /// systems, and the talking animation (tree, clip, SQTs, the pedestrian talking this frame and the
    /// mouth and jaw offsets in the main and face hierarchies).
    struct tFaceSystemInformation
    {
        cLivingWorldPoseDatabase FacePosesDatabase;
        unsigned int FaceSQTBufferOffset;
        unsigned int NumFacedPedestriansForCurrentFrame;
        AnimCmdSys::AnimCommandSystem *FaceACS;
        Anim::AnimCmd::FetchSys *FaceFetchSys;
        Anim::AnimTree::tAnimationEvalParams FaceEvalParams;
        xcore::XVectorPtr<AnimCmdSys::SQTExt> GumFlappingAnimSQTs;
        cPresPedestrian *CurrentFrameGumFlappingPedestrian;
        unsigned int GumFlappingMainHeirarchyOffsets[2];
        unsigned int GumFlappingFaceHeirarchyOffsets[2];
        PoolStack<Anim::AnimTree::Animation> GumFlappingTree;
        Anim::AnimTree::Clip *GumFlappingClip;

        /**
          \brief No poses database loaded, no SQT buffer, no anim command system yet, no gum flapping
                 bone offsets; the gum flapping tree gets a 1000-byte buffer for up to 3 nodes.
        */
        // 0x82E98180
        tFaceSystemInformation()
            : FaceSQTBufferOffset(0xFFFFFFFF),
              NumFacedPedestriansForCurrentFrame(0),
              FaceACS(NULL),
              FaceFetchSys(NULL),
              CurrentFrameGumFlappingPedestrian(NULL),
              GumFlappingClip(NULL)
        {
            GumFlappingTree.Resize(1000, 3, kMemCategory_Anim, EA::Allocator::MEM_PERM, "cLivingWorldPresPedestrianHandFaceManager::GumFlappingTree");
            for (unsigned int boneIndex = 0; boneIndex < eGumFlappingBoneOverrides_Count; ++boneIndex)
            {
                GumFlappingMainHeirarchyOffsets[boneIndex] = 0xFFFFFFFF;
                GumFlappingFaceHeirarchyOffsets[boneIndex] = 0xFFFFFFFF;
            }
        }
    };

    /// Names of the anim command systems, database files and clips of one pedestrian kind.
    struct tPedestrianHandFaceDBInfo
    {
        const char *HandACSName;
        const char *RightHandDBFile;
        const char *LeftHandDBFile;
        const char *HandPosesClipName;
        const char *FaceACSName;
        const char *FacePart;
        const char *FaceDBFile;
        const char *FacePosesClipName;
        const char *FaceTalkingClipName;
        bool AllowTalking;
    };

    /// Node limits of a blend pose evaluation: fetch commands and other SQT commands.
    struct tMaxAnimNodeData
    {
        unsigned int MaxFetchCommands;
        unsigned int MaxOtherSQTCommands;

        // 0x82E8C940
        tMaxAnimNodeData(unsigned int maxFetchCommands, unsigned int maxOtherSQTCommands)
        : MaxFetchCommands(maxFetchCommands),
              MaxOtherSQTCommands(maxOtherSQTCommands)
        {
        }
    };

    // In-class constants: their symbols are COMDATs the binary took from another unit (ai_lib).
    static const unsigned int kMaxFetchesPerHand = 6;
    static const unsigned int kMaxSetReplaceSQTNodesPerHand = 0;
    static const unsigned int kMaxOtherSQTNodesPerHand = 6;
    static const unsigned int kMaxSetMatrixNodesPerHand = 0;
    static const unsigned int kMaxMatrixNodesPerHand = 0;
    static const unsigned int kMaxNBlendNodesPerHand = 0;
    static const unsigned int kAverageFetchesPerHand = 2;
    static const unsigned int kAverageSetReplaceSQTNodesPerHand = 0;
    static const unsigned int kAverageOtherSQTNodesPerHand = 2;
    static const unsigned int kMaxHandedCharacters = 10;
    static const unsigned int kMaxFetchesPerFace = 6;
    static const unsigned int kMaxSetReplaceSQTNodesPerFace = 0;
    static const unsigned int kMaxOtherSQTNodesPerFace = 6;
    static const unsigned int kMaxSetMatrixNodesPerFace = 0;
    static const unsigned int kMaxMatrixNodesPerFace = 0;
    static const unsigned int kMaxNBlendNodesPerFace = 0;
    static const unsigned int kAverageFetchesPerFace = 2;
    static const unsigned int kAverageSetReplaceSQTNodesPerFace = 0;
    static const unsigned int kAverageOtherSQTNodesPerFace = 2;
    static const unsigned int kMaxFacedCharacters = 10;
    static const unsigned int kInvalidSQTBufferOffset = 0xFFFFFFFF;
    static const cLivingWorldPresPedestrianHandFaceManager::tMaxAnimNodeData kHandMaxAnimNodeData;
    static const cLivingWorldPresPedestrianHandFaceManager::tMaxAnimNodeData kFaceMaxAnimNodeData;
private:
    cLivingWorldPresPedestrianHandFaceManager::tHandSystemInformation HandSystem[2];
    cLivingWorldPresPedestrianHandFaceManager::tFaceSystemInformation FaceSystem[2];
    static cLivingWorldPresPedestrianHandFaceManager::tPedestrianHandFaceDBInfo kPedestrianHandFaceDBInfo[2];

public:
    cLivingWorldPresPedestrianHandFaceManager();

    virtual ~cLivingWorldPresPedestrianHandFaceManager();

    void InitHandFaceAnimSys(const Anim::HierarchyData *hierarchies[]);

    void DestroyHandFaceAnimSys();

    void Update(float dT, eastl::fixed_vector<cPresPedestrian *,60,0,eastl::allocator> &pedestrians, const LivingWorld::tLivingWorldBlendPoseDataBlock &blendPoseData);

    void Sync();

private:
    void InitHandAnimSys(cLivingWorldPresPedestrianHandFaceManager::tHandSystemInformation &handSystemInfo, const Anim::HierarchyData *pedestrianHierarchy, cLivingWorldPresPedestrianHandFaceManager::tPedestrianHandFaceDBInfo &info);

    void InitHandAnimSys(const Anim::HierarchyData *hierarchies[]);

    void DestroyHandAnimSys(cLivingWorldPresPedestrianHandFaceManager::tHandSystemInformation &handSystemInfo);

    void DestroyHandAnimSys();

    void UpdateHands(cLivingWorldPresPedestrianHandFaceManager::tHandSystemInformation &handSystemInfo, float dT, eastl::fixed_vector<cPresPedestrian *,60,0,eastl::allocator> &pedestrians, const LivingWorld::tLivingWorldBlendPoseDataBlock &blendPoseData);

    void UpdateHands(float dT, eastl::fixed_vector<cPresPedestrian *,60,0,eastl::allocator> pedestrianClassification[], const LivingWorld::tLivingWorldBlendPoseDataBlock &blendPoseData);

    void SyncHands(cLivingWorldPresPedestrianHandFaceManager::tHandSystemInformation &handSystemInfo);

    void SyncHands();

    void InitFaceAnimSys(cLivingWorldPresPedestrianHandFaceManager::tFaceSystemInformation &faceSystemInfo, const Anim::HierarchyData *pedestrianHierarchy, cLivingWorldPresPedestrianHandFaceManager::tPedestrianHandFaceDBInfo &info);

    void InitFaceAnimSys(const Anim::HierarchyData *hierarchies[]);

    void DestroyFaceAnimSys(cLivingWorldPresPedestrianHandFaceManager::tFaceSystemInformation &faceSystemInfo);

    void DestroyFaceAnimSys();

    void UpdateFaces(cLivingWorldPresPedestrianHandFaceManager::tFaceSystemInformation &faceSystemInfo, float dT, eastl::fixed_vector<cPresPedestrian *,60,0,eastl::allocator> &pedestrians, const LivingWorld::tLivingWorldBlendPoseDataBlock &blendPoseData, bool allowGumFlapping);

    void UpdateFaces(float dT, eastl::fixed_vector<cPresPedestrian *,60,0,eastl::allocator> pedestrianClassification[], const LivingWorld::tLivingWorldBlendPoseDataBlock &blendPoseData);

    void SyncFaces(cLivingWorldPresPedestrianHandFaceManager::tFaceSystemInformation &faceSystemInfo);

    void SyncFaces();

public:
    static void EvalBlendPose(const LivingWorld::tLivingWorldReplayBlendPoseTokenOffsets &replayBlendPoseOffsets, const LivingWorld::tLivingWorldBlendPoseDataBlock &blendPoseData, Anim::AnimTree::Clip *posesClip, const Anim::AnimTree::tAnimationEvalParams &evalParams, const cLivingWorldPresPedestrianHandFaceManager::tMaxAnimNodeData &maxAnimNodeData);

    static bool IsValidBlendPoseBuffer(const LivingWorld::tLivingWorldReplayBlendPoseTokenOffsets &replayBlendPoseOffsets, const LivingWorld::tLivingWorldBlendPoseDataBlock &blendPoseData, Anim::AnimTree::Clip *posesClip, const cLivingWorldPresPedestrianHandFaceManager::tMaxAnimNodeData &maxAnimNodeData);

    static void DebugDump(int indentLevel, Anim::cAnimDebugDumper &dumper, const LivingWorld::tLivingWorldReplayBlendPoseTokenOffsets &replayBlendPoseOffsets, const LivingWorld::tLivingWorldBlendPoseDataBlock &blendPoseData);
};

} // namespace Sk8

#endif // PRESENTATION_LIVINGWORLD_LIVINGWORLDPRESPEDESTRIANHANDFACEMANAGER_H
