// (c) Electronic Arts. All Rights Reserved.
/// \file prespedestrian.cpp
/// Sk8::cPresPedestrian: the skinned presentation entity of a living world pedestrian: its pose
/// matrices and post-adjust SQTs from the shared memory stores, the colorize shader constants, the
/// replayed bone adjustments and blend pose buffer, and the hand/face debug dump.

#include "prespedestrian.h"

#include "anim/animdebugdumper.h"
#include "anim/shared/quatcompress.h"
#include "livingworld/livingworldanimdebugdumper.h"
#include "presentation/livingworld/livingworldpresentationtypes.h"
#include "presentation/livingworld/livingworldprespedestrianhandfacemanager.h"
#include "presentation/presentationhelper.h"
#include "animcmd/animcommandsystem.h"
#include "render/modelinstance.h"
#include "render/renderman.h"
#include "util/memstore.h"

#include <string.h>

static cVarBoolRef kShowAnimationSkeletonLW("Animation", "kShowAnimationSkeletonLW", "Show Presentation LW Animation Skeleton", false, NULL);
static cVarBoolRef kMarkPedestrianHands("Animation", "kMarkPedestrianHands", "Mark Handed Pedestrians", false, NULL);
static cVarBoolRef kMarkPedestrianFace("Animation", "kMarkPedestrianFace", "Mark Faced Pedestrians", false, NULL);

namespace Sk8 {

/**
  \brief Creates the pedestrian: takes a pose matrix block and a post-adjust SQT block from the
         stores, sets every bone to identity, binds the shader constants, sets the skinning up and,
         when given a buffer, fills it with the inverse bind pose of the current level of detail.
  \param entityID               The living world entity.
  \param modelAttribKey         The livingworld_models collection of its model.
  \param recipe                 Its character recipe.
  \param matrixMemStore         The store of the pose matrix blocks.
  \param postAdjustSQTMemStore  The store of the post-adjust SQT blocks.
  \param colours                The two colorize colours.
  \param animData               The animation data of the pedestrian type.
  \param InvBPBuffer            The inverse bind pose buffer to fill, or NULL.
*/
// 0x82E9B228
#line 34
cPresPedestrian::cPresPedestrian(LivingWorld::tEntityLivingWorldID entityID, unsigned __int64 modelAttribKey, Schema::CharacterSchema *recipe, MemStore &matrixMemStore, MemStore &postAdjustSQTMemStore, rw::math::vpu::Vector4 colours[2], tLivingWorldPresEntityTypeAnimData &animData, rw::math::vpu::Matrix44 *InvBPBuffer)
    : cLivingWorldSkinnedPresEntity(entityID, modelAttribKey, recipe, eEntTypPedest)
    , BlendPoseBufferIndex(kInvalidBlendPoseBufferIndex), PoseBuffer(NULL), PostAdjustAnimSQTs(NULL)
    , AnimTypeData(animData), MatrixMemStore(matrixMemStore), PostAdjustSQTMemStore(postAdjustSQTMemStore)
{
    Colours[0] = colours[0];
    Colours[1] = colours[1];
    PoseBuffer = reinterpret_cast<rw::math::vpu::Matrix44 *>(matrixMemStore.RequestBlock());
    XCORE_ASSERT(this->PoseBuffer != 0);





    XCORE_ASSERT(animData.mHir != 0);

    for (unsigned int bone = 0; bone < animData.mHir->mNbBones; ++bone)
        PoseBuffer[bone].SetIdentity();

    PostAdjustAnimSQTs = reinterpret_cast<AnimCmdSys::SQTExt *>(postAdjustSQTMemStore.RequestBlock());


    XCORE_ASSERT(this->PostAdjustAnimSQTs != 0);

    for (unsigned int bone = 0; bone < animData.mHir->mNbBones; ++bone)
    {
        PostAdjustAnimSQTs[bone].mScale = rw::math::vpu::GetVector4_One();
        PostAdjustAnimSQTs[bone].mQuat = rw::math::vpu::GetQuaternion_Identity();
        PostAdjustAnimSQTs[bone].mTrans = rw::math::vpu::GetVector4_Zero();
    }

    for (int i = 0; i < 6; ++i)
        PreviousFrameProcSQTBoneIndices[i] = -1;

    BindConstants();
    InitSkinning();

    if (InvBPBuffer != NULL)
        FillInvBPBuffer(m_vLODMdlInstances[m_uiCurrLODLvl], m_uiLODNumParts[m_uiCurrLODLvl], AnimTypeData.mHir, InvBPBuffer, "Hips");
}

/**
  \brief Returns the pose matrix and post-adjust SQT blocks to their stores.
*/
// 0x82E8D978
cPresPedestrian::~cPresPedestrian()
#line 82
{
    XCORE_ASSERT(this->PoseBuffer != 0);
    MatrixMemStore.FreeBlock(PoseBuffer);
    PoseBuffer = NULL;





    XCORE_ASSERT(this->PostAdjustAnimSQTs != 0);
    PostAdjustSQTMemStore.FreeBlock(PostAdjustAnimSQTs);
    PostAdjustAnimSQTs = NULL;
}

/**
  \brief Rebuilds the bone remap table of each mesh of the current level of detail against the
         pedestrian hierarchy (unknown bones map to "Hips").
*/
// 0x82E8DA58
void cPresPedestrian::InitSkinning()
#line 97
{
    for (unsigned int part = 0; part < m_uiLODNumParts[m_uiCurrLODLvl]; ++part)
    {
        if (msBoneRemapTable[part] != NULL)
            delete[] msBoneRemapTable[part];

        msBoneRemapTable[part] = RemapBones(m_vLODMdlInstances[m_uiCurrLODLvl][part].GetModel(), m_uiMaxBones[part], AnimTypeData.mHir, "Hips");
    }
}

/**
  \brief Writes the validity and the dump of the pedestrian's hand and face blend poses as 3D text
         above it (kMarkPedestrianHands, kMarkPedestrianFace), when it has a blend pose buffer.
         The skeleton drawing kShowAnimationSkeletonLW switched produced no code in this build:
         the cvar is defined but never read.
  \param blendPoseData  The blend pose groups and tokens of the frame.
*/
// 0x82E91330
void cPresPedestrian::DebugDraw(const LivingWorld::tLivingWorldBlendPoseDataBlock &blendPoseData)
#line 115
{
    // The original lines 116 to 175 produce no code (the kShowAnimationSkeletonLW cvar is never read).
#line 176
    const rw::math::vpu::Matrix44 LtoW = GetLocalToWorldMatrix();
    Render::Debug::Text3D text;
    LivingWorld::cLivingWorldAnimDebugDumper dumper(rw::math::vpu::Vector3(LtoW.wAxis.GetX(), LtoW.wAxis.GetY(), LtoW.wAxis.GetZ()) + rw::math::vpu::Vector3(0.0f, 4.5f, 0.0f), text);




    if (BlendPoseBufferIndex != kInvalidBlendPoseBufferIndex)
    {
        XCORE_ASSERT(this->BlendPoseBufferIndex < blendPoseData.BlendPoseGroupCount);
        const LivingWorld::tLivingWorldReplayBlendPoseBufferGroup &group = blendPoseData.BlendPoseGroupData[BlendPoseBufferIndex];

        if (kMarkPedestrianHands)
        {
            const bool leftHandValid = cLivingWorldPresPedestrianHandFaceManager::IsValidBlendPoseBuffer(group.LeftHand, blendPoseData, NULL, cLivingWorldPresPedestrianHandFaceManager::kHandMaxAnimNodeData);
            dumper.DrawText(0, "Left Hand: %s", leftHandValid ? "Valid" : "Invalid");
            cLivingWorldPresPedestrianHandFaceManager::DebugDump(1, dumper, group.LeftHand, blendPoseData);

            const bool rightHandValid = cLivingWorldPresPedestrianHandFaceManager::IsValidBlendPoseBuffer(group.RightHand, blendPoseData, NULL, cLivingWorldPresPedestrianHandFaceManager::kHandMaxAnimNodeData);
            dumper.DrawText(0, "Right Hand: %s", rightHandValid ? "Valid" : "Invalid");
            cLivingWorldPresPedestrianHandFaceManager::DebugDump(1, dumper, group.RightHand, blendPoseData);
        }

        if (kMarkPedestrianFace)
        {
            const bool faceValid = cLivingWorldPresPedestrianHandFaceManager::IsValidBlendPoseBuffer(group.Face, blendPoseData, NULL, cLivingWorldPresPedestrianHandFaceManager::kFaceMaxAnimNodeData);
            dumper.DrawText(0, "Face: %s", faceValid ? "Valid" : "Invalid");
            cLivingWorldPresPedestrianHandFaceManager::DebugDump(1, dumper, group.Face, blendPoseData);
        }
    }
}

/**
  \brief Applies the replayed bone adjustments: the bones adjusted last frame go back to identity
         rotation, then each bone of this frame takes its decompressed post-adjust rotation; also
         takes the frame's blend pose buffer.
  \param prevData     The replay record of the previous frame (unused).
  \param currentData  The replay record of this frame.
  \param percent      The blend between the two (unused).
*/
// 0x82E946A0
void cPresPedestrian::UpdateFromReplayData(const LivingWorld::tLivingWorldReplayData &prevData, const LivingWorld::tLivingWorldReplayData &currentData, float percent)
#line 220
{
    // Bone index 0 (the root) is never adjusted: it marks an unused slot.
    for (int i = 0; i < 6; ++i)
    {
        if (PreviousFrameProcSQTBoneIndices[i] > 0)
        {
            PostAdjustAnimSQTs[PreviousFrameProcSQTBoneIndices[i]].mQuat = rw::math::vpu::GetQuaternion_Identity();
        }
    }

    for (int i = 0; i < 6; ++i)
    {
        const LivingWorld::tReplayBonePostAdjust &boneAdjust = currentData.PedestrianData.BoneAdjusts[i];

        if (boneAdjust.mBoneIndex > 0)
        {
            Anim::QuatDecompressAxisAngle(boneAdjust.mBonePostAdjustQuat, PostAdjustAnimSQTs[boneAdjust.mBoneIndex].mQuat);
        }
        PreviousFrameProcSQTBoneIndices[i] = boneAdjust.mBoneIndex;
    }

    BlendPoseBufferIndex = currentData.PedestrianData.BlendPoseBufferIndex;
}

/**
  \brief Binds the shader constants of every mesh of the current level of detail: the two colorize
         colours and the render manager's GPU skinning switch.
*/
// 0x82E98A68
void cPresPedestrian::BindConstants()
#line 245
{
    cLivingWorldPresEntity::BindConstants();

    for (unsigned int i = 0; i < m_uiLODNumParts[m_uiCurrLODLvl]; ++i)
    {
        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gPixelParam, "colorize_red", &Colours[0], Render::cModelInstance::instanceLevelParam, 1);
        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gPixelParam, "colorize_blue", &Colours[1], Render::cModelInstance::instanceLevelParam, 1);
        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gVertexParam, "fDoGPUSkin", &Render::RenderMan::Get()->GetRenderParams().fDoGPUSkinOn, Render::cModelInstance::instanceLevelParam, 1);
    }
}

} // namespace Sk8
