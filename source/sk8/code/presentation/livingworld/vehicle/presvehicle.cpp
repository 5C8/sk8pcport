// (c) Electronic Arts. All Rights Reserved.
/// \file presvehicle.cpp
/// Sk8::cPresVehicle: the skinned presentation entity of a living world vehicle: its pose and inverse
/// bind pose matrices and wheel SQTs from the shared memory stores, the wheel spin and steering and
/// the light status from the replay data, its shader constants and the skeleton debug draw.

#include "presvehicle.h"

#include "livingworld/datatypes.h"
#include "livingworld/entity/vehicle/vehicle.h"
#include "presentation/livingworld/livingworldpresentationtypes.h"
#include "presentation/presentationhelper.h"
#include "animcmd/animcommandsystem.h"
#include "receffects/stateman.h"
#include "render/debugdraw.h"
#include "render/debugobjects.h"
#include "render/modelinstance.h"
#include "render/renderman.h"
#include "render/simpledraw.h"
#include "rw/math/vpu/detail/quaternion_operation_inline.h"
#include "rw/math/vpu/detail/quaternion_operation_platform_inline.h"
#include "util/memstore.h"

#include <stdio.h>
#include <string.h>

namespace Sk8 {

typedef cStateHandle<cDepthStateDefinition, renderengine::DepthStencilState>::AutoSetAndRestore AutoDepthState;
typedef cStateHandle<cBlendStateDefinition, renderengine::BlendState>::AutoSetAndRestore AutoBlendState;

static cVarBoolRef kShowVehicleSkeleton("Animation", "kShowVehicleSkeleton", "Show Vehicles Presentation Side Skeleton", false, NULL);

/**
  \brief Creates the vehicle: copies its two colours, takes a pose matrix block and an inverse bind
         pose block from the matrix store and a procedural SQT block from the SQT store, sets every
         bone to identity, finds the chassis and wheel bones, binds the shader constants and sets
         the skinning up.
  \param entityID               The living world entity.
  \param modelAttribKey         The livingworld_models collection of its model.
  \param recipe                 Its character recipe.
  \param matrixMemStore         The store of the pose and inverse bind pose matrix blocks.
  \param proceduralSQTMemStore  The store of the procedural SQT blocks.
  \param colours                The two colorize colours.
  \param animData               The animation data of the vehicle type.
*/
// 0x82EAB5D0
cPresVehicle::cPresVehicle(LivingWorld::tEntityLivingWorldID entityID, unsigned __int64 modelAttribKey, Schema::CharacterSchema *recipe, MemStore &matrixMemStore, MemStore &proceduralSQTMemStore, rw::math::vpu::Vector4 colours[2], tLivingWorldPresEntityTypeAnimData &animData)
    : cLivingWorldSkinnedPresEntity(entityID, modelAttribKey, recipe, eEntTypVehicle)
    , PoseBuffer(NULL), InvBindPoseBuffer(NULL), ProceduralAnimSQTs(NULL)
    , AnimTypeData(animData), MatrixMemStore(matrixMemStore), ProceduralSQTMemStore(proceduralSQTMemStore)
#line 25
{
    for (int i = 0; i < 2; ++i)
    {
        Colours[i] = colours[i];
    }

    // The pose and the inverse bind pose start as identity for every bone.
    PoseBuffer = reinterpret_cast<rw::math::vpu::Matrix44 *>(matrixMemStore.RequestBlock());
    XCORE_ASSERT(this->PoseBuffer != 0);

    InvBindPoseBuffer = reinterpret_cast<rw::math::vpu::Matrix44 *>(matrixMemStore.RequestBlock());
    XCORE_ASSERT(this->InvBindPoseBuffer != 0);


    XCORE_ASSERT(animData.mHir != 0);
    for (unsigned int bone = 0; bone < animData.mHir->mNbBones; ++bone)
    {
        PoseBuffer[bone].SetIdentity();
        InvBindPoseBuffer[bone].SetIdentity();
    }

    ProceduralAnimSQTs = reinterpret_cast<AnimCmdSys::SQTExt *>(proceduralSQTMemStore.RequestBlock());
    XCORE_ASSERT(this->ProceduralAnimSQTs != 0);

    for (unsigned int bone = 0; bone < animData.mHir->mNbBones; ++bone)
    {
        ProceduralAnimSQTs[bone].mScale = rw::math::vpu::GetVector4_One();
        ProceduralAnimSQTs[bone].mQuat = rw::math::vpu::GetQuaternion_Identity();
        ProceduralAnimSQTs[bone].mTrans = rw::math::vpu::GetVector4_Zero();
    }

    // All lights off.

    for (int i = 0; i < 2; ++i) mLightsStatus[i] = rw::math::vpu::GetVector4_Zero();

    // The procedurally animated bones, in the order UpdateFromReplayData drives them: the chassis,
    // the two front wheels, then the rear wheels (two pairs).
    char rearWheelBoneName[64] = "";

    mOrderedBoneIndices.push_back(animData.mHir->GetBone(Util::FastString<30>("Chassis")));
    mOrderedBoneIndices.push_back(animData.mHir->GetBone(Util::FastString<30>("LeftFront_wheel")));
    mOrderedBoneIndices.push_back(animData.mHir->GetBone(Util::FastString<30>("RightFront_wheel")));

    for (unsigned int rearWheel = 0; rearWheel < 2; ++rearWheel)
    {

        sprintf(rearWheelBoneName, "LeftRear_wheel_%d", rearWheel + 1);
        mOrderedBoneIndices.push_back(animData.mHir->GetBone(Util::FastString<30>(rearWheelBoneName)));


        sprintf(rearWheelBoneName, "RightRear_wheel_%d", rearWheel + 1);
        mOrderedBoneIndices.push_back(animData.mHir->GetBone(Util::FastString<30>(rearWheelBoneName)));
    }


    BindConstants();


    InitSkinning();
}

/**
  \brief Returns the matrix and SQT blocks to their stores.
*/
// 0x82E94880
cPresVehicle::~cPresVehicle()
#line 87
{
    XCORE_ASSERT(this->PoseBuffer != 0);
    MatrixMemStore.FreeBlock(PoseBuffer);
    PoseBuffer = NULL;

    XCORE_ASSERT(this->InvBindPoseBuffer != 0);
    MatrixMemStore.FreeBlock(InvBindPoseBuffer);
    InvBindPoseBuffer = NULL;

    XCORE_ASSERT(this->ProceduralAnimSQTs != 0);
    ProceduralSQTMemStore.FreeBlock(ProceduralAnimSQTs);
    ProceduralAnimSQTs = NULL;
}

/**
  \brief Rebuilds the bone remap table of each mesh of the current level of detail against the
         vehicle hierarchy (unknown bones map to "Chassis"), then the inverse bind pose.
*/
// 0x82E8DC38
void cPresVehicle::InitSkinning()
#line 102
{



    for (unsigned int part = 0; part < m_uiLODNumParts[m_uiCurrLODLvl]; ++part)
    {
        if (msBoneRemapTable[part] != NULL)
            delete[] msBoneRemapTable[part];

        msBoneRemapTable[part] = RemapBones(m_vLODMdlInstances[m_uiCurrLODLvl][part].GetModel(), m_uiMaxBones[part], AnimTypeData.mHir, "Chassis");
    }


    FillInvBPBuffer(m_vLODMdlInstances[m_uiCurrLODLvl], m_uiLODNumParts[m_uiCurrLODLvl], AnimTypeData.mHir, InvBindPoseBuffer, "Chassis");
}

/// The vertex buffer of the skeleton debug draw.
enum { kMaxPedDrawVerts = 58 };

/**
  \brief Draws the vehicle skeleton (kShowVehicleSkeleton): a blue line from each bone to its parent
         with a small sphere at the bone, and the bone's axes.
*/
// 0x82E990E0
void cPresVehicle::DebugDraw()
#line 120
{
    if (kShowVehicleSkeleton)
    {
        AutoDepthState depthState(States::ZTestEnable_ZWriteEnable);
        AutoBlendState blendState(States::CSrcSrcAlpha_CDestInvSrcAlpha_Add);
        Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_GAMEVIEWPORT1);



        const unsigned int numBones = AnimTypeData.mHir->mNbBones;
        XCORE_ASSERT(( ( numBones + 1 ) * 2 ) < ( unsigned int ) kMaxPedDrawVerts);

        const rw::math::vpu::Matrix44 *pose = GetPoseBoneMatrixBuffer();
        rw::math::vpu::Matrix44 *invBindPose = GetInvBindPoseMatrixBuffer();
        const rw::math::vpu::Matrix44 LtoW = GetLocalToWorldMatrix();

        rw::math::vpu::Vector4 pedDrawVerts[kMaxPedDrawVerts];
        int vertCount = 0;
        for (unsigned int bone = 0; bone < numBones; ++bone)
        {
            // The binary resets the bone's inverse bind pose to identity here, so the skeleton is
            // drawn from the pose alone (kept as is).
            invBindPose[bone].SetIdentity();

            rw::math::vpu::Matrix44 boneWorld;
            boneWorld = rw::math::vpu::Mult(rw::math::vpu::Mult(rw::math::vpu::Inverse(invBindPose[bone]), pose[bone]), LtoW);
            const int parentBone = AnimTypeData.mHir->GetParent(bone);
            if (parentBone != -1)
            {
                rw::math::vpu::Matrix44 parentWorld;
                parentWorld = rw::math::vpu::Mult(rw::math::vpu::Mult(rw::math::vpu::Inverse(invBindPose[parentBone]), pose[parentBone]), LtoW);
                pedDrawVerts[vertCount++] = rw::math::vpu::Vector4(boneWorld.wAxis.GetX(), boneWorld.wAxis.GetY(), boneWorld.wAxis.GetZ(), 1.0f);
                pedDrawVerts[vertCount++] = rw::math::vpu::Vector4(parentWorld.wAxis.GetX(), parentWorld.wAxis.GetY(), parentWorld.wAxis.GetZ(), 1.0f);

                Render::Debug::FlatSphere boneSphere(boneWorld, 0.012f, xcore::tRGBA::kBlue);
                boneSphere.Draw();
            }

            // The bone's axes, one unit long.
            rw::math::vpu::Vector4 axisEnd;
            pedDrawVerts[vertCount++] = boneWorld.wAxis;
            axisEnd = boneWorld.wAxis + boneWorld.xAxis * 1.0f;
            axisEnd.SetW(1.0f);
            pedDrawVerts[vertCount++] = axisEnd;
            pedDrawVerts[vertCount++] = boneWorld.wAxis;
            axisEnd = boneWorld.wAxis + boneWorld.yAxis * 1.0f;
            axisEnd.SetW(1.0f);
            pedDrawVerts[vertCount++] = axisEnd;
            pedDrawVerts[vertCount++] = boneWorld.wAxis;
            axisEnd = boneWorld.wAxis + boneWorld.zAxis * 1.0f;
            axisEnd.SetW(1.0f);
            pedDrawVerts[vertCount++] = axisEnd;
        }

#line 162
        XCORE_ASSERT(( vertCount % 2 ) == 0);
        if (vertCount > 0)
        {
            Render::SimpleDraw::LineList lines(vertCount, pedDrawVerts, xcore::tRGBA::kBlue);
            lines.Draw();
        }
    }
}

/**
  \brief Animates the wheels from the replay data: spins every wheel about its x axis and steers
         the front wheels about the y axis (each angle blended between the two replay frames), and
         sets the light shader constants from the light status bits.
  \param prevData     The replay record of the previous frame.
  \param currentData  The replay record of this frame.
  \param percent      The blend between the two.
*/
// 0x82E916C8
void cPresVehicle::UpdateFromReplayData(const LivingWorld::tLivingWorldReplayData &prevData, const LivingWorld::tLivingWorldReplayData &currentData, float percent)
#line 171
{
    // The spin angle is a 16-bit fraction of a turn (the binary's scale is a little above 2 pi /
    // 65536), the steering angle a signed 8-bit fraction of 45 degrees.
    const rw::math::vpu::VecFloat kSpinAngleScale(9.5875264e-5f);
    const rw::math::vpu::VecFloat kTurnAngleScale(0.25f * 3.14159265f / 127.0f);
    const rw::math::vpu::Vector3 xAxis = rw::math::vpu::GetVector3_XAxis();
    const rw::math::vpu::Vector3 yAxis = rw::math::vpu::GetVector3_YAxis();



    const rw::math::vpu::VecFloat fPrevSpinAngle = rw::math::vpu::VecFloat(static_cast<float>(prevData.VehicleData.WheelSpinAngle)) * kSpinAngleScale;
    const rw::math::vpu::VecFloat fCurrSpinAngle = rw::math::vpu::VecFloat(static_cast<float>(currentData.VehicleData.WheelSpinAngle)) * kSpinAngleScale;
    const rw::math::vpu::VecFloat fPrevTurnAngle = rw::math::vpu::VecFloat(static_cast<float>(static_cast<signed char>(prevData.VehicleData.WheelTurnAngle))) * kTurnAngleScale;
    const rw::math::vpu::VecFloat fCurrTurnAngle = rw::math::vpu::VecFloat(static_cast<float>(static_cast<signed char>(currentData.VehicleData.WheelTurnAngle))) * kTurnAngleScale;


    const rw::math::vpu::Quaternion xRotQuatPrev = rw::math::vpu::QuaternionFromAxisRotationAngle(xAxis, fPrevSpinAngle);
    const rw::math::vpu::Quaternion xRotQuatCurr = rw::math::vpu::QuaternionFromAxisRotationAngle(xAxis, fCurrSpinAngle);
    const rw::math::vpu::Quaternion xRotQuat = rw::math::vpu::SLerp(xRotQuatPrev, xRotQuatCurr, rw::math::vpu::VecFloat(percent));

    const rw::math::vpu::Quaternion yRotQuatPrev = rw::math::vpu::QuaternionFromAxisRotationAngle(yAxis, fPrevTurnAngle);
    const rw::math::vpu::Quaternion yRotQuatCurr = rw::math::vpu::QuaternionFromAxisRotationAngle(yAxis, fCurrTurnAngle);
    const rw::math::vpu::Quaternion yRotQuat = rw::math::vpu::SLerp(yRotQuatPrev, yRotQuatCurr, rw::math::vpu::VecFloat(percent));

    const rw::math::vpu::Quaternion frontWheelQuat = yRotQuat * xRotQuat;







    // The chassis does not turn.
    ProceduralAnimSQTs[mOrderedBoneIndices[0]].mQuat = rw::math::vpu::GetQuaternion_Identity();

    // The front wheels (bones 1 and 2) steer and spin.
    for (unsigned int i = 0; i < 2; ++i)
    {
        ProceduralAnimSQTs[mOrderedBoneIndices[1 + i]].mQuat = frontWheelQuat;
    }

    // The rear wheels (bones 3 to 6) spin.
    for (unsigned int i = 0; i < 4; ++i)
    {
        ProceduralAnimSQTs[mOrderedBoneIndices[3 + i]].mQuat = xRotQuat;
    }

    // Each light constant is 2 when on: the signals only while they blink on.
    const bool signalBlinkOn = (currentData.VehicleData.LightsStatus & Vehicle::LIGHT_SIGNALBLINK) != 0;


    mLightsStatus[0] = rw::math::vpu::Vector4((currentData.VehicleData.LightsStatus & Vehicle::LIGHT_HEADLIGHT) ? 2.0f : 0.0f, (currentData.VehicleData.LightsStatus & Vehicle::LIGHT_BRAKE) ? 2.0f : 0.0f, (currentData.VehicleData.LightsStatus & Vehicle::LIGHT_BACKUP) ? 2.0f : 0.0f, (signalBlinkOn && (currentData.VehicleData.LightsStatus & Vehicle::LIGHT_LEFTSIGNAL)) ? 2.0f : 0.0f);



    mLightsStatus[1] = rw::math::vpu::Vector4((signalBlinkOn && (currentData.VehicleData.LightsStatus & Vehicle::LIGHT_RIGHTSIGNAL)) ? 2.0f : 0.0f, 0.0f, 0.0f, 0.0f);
}

/**
  \brief Binds the shader constants of every mesh of the current level of detail: the two colorize
         colours, the render manager's GPU skinning switch and the two light status vectors.
*/
// 0x82E99778
void cPresVehicle::BindConstants()
#line 230
{
    cLivingWorldPresEntity::BindConstants();

    for (unsigned int i = 0; i < m_uiLODNumParts[m_uiCurrLODLvl]; ++i)
    {
        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gPixelParam, "colorize_red", &Colours[0], Render::cModelInstance::instanceLevelParam, 1);
        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gPixelParam, "colorize_blue", &Colours[1], Render::cModelInstance::instanceLevelParam, 1);
        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gVertexParam, "fDoGPUSkin", &Render::RenderMan::Get()->GetRenderParams().fDoGPUSkinOn, Render::cModelInstance::instanceLevelParam, 1);





        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gVertexParam, "vLightsStatus", mLightsStatus, Render::cModelInstance::instanceLevelParam, 2);
    }
}

} // namespace Sk8
