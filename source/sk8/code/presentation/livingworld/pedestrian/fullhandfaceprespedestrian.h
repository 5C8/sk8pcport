// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::cFullHandFacePresPedestrian: the presentation entity of a marquee living world pedestrian.

#ifndef PRESENTATION_LIVINGWORLD_PEDESTRIAN_FULLHANDFACEPRESPEDESTRIAN_H
#define PRESENTATION_LIVINGWORLD_PEDESTRIAN_FULLHANDFACEPRESPEDESTRIAN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "prespedestrian.h"
#include "singletons/thespeechsystem.h"
namespace Schema {

class CharacterSchema;

} // namespace Schema

namespace Sk8 {

class MemStore;
struct tLivingWorldPresEntityTypeAnimData;

/// A marquee (full hand and face) living world pedestrian: a pedestrian whose 17-bone hands and
/// 48-bone face animate too, with its own local SQTs, inverse bind pose and face bind pose.
class cFullHandFacePresPedestrian : public cPresPedestrian
{
public:
    unsigned int FaceBindPoseGUID;
private:
    AnimCmdSys::SQTExt *FullHandFaceLocalSQTs;
    rw::math::vpu::Matrix44 *FullInvBindPoseBuffer;
    MemStore &FullHandFaceMatrixMemStore;
    MemStore &FullHandFaceLocalSQTMemStore;

public:
    cFullHandFacePresPedestrian(LivingWorld::tEntityLivingWorldID entityID, unsigned __int64 modelAttribKey, Schema::CharacterSchema *recipe, MemStore &matrixMemStore, MemStore &sqtMemStore, rw::math::vpu::Vector4 colours[2], tLivingWorldPresEntityTypeAnimData &animData, unsigned int faceBindPoseGUID, rw::math::vpu::Matrix44 *InvBPBuffer);

    virtual ~cFullHandFacePresPedestrian();

    // 0x82E8CB58
    rw::math::vpu::Matrix44 *GetInvBindPoseMatrixBuffer() const
    {
        return FullInvBindPoseBuffer;
    }

    // 0x82E8CB68
    AnimCmdSys::SQTExt *GetFullHandFaceLocalSQTs()
    {
        return FullHandFaceLocalSQTs;
    }

    const AnimCmdSys::SQTExt *GetFullHandFaceLocalSQTs() const;

    // 0x82E8DBD8
    virtual LivingWorld::ePedestrianHandFaceTypes GetHandFaceType() const
    {
        return LivingWorld::ePedestrianHandFaceTypes_17BoneHands48BoneFace;
    }

    // 0x82E8CB78
    unsigned int GetFaceBindPoseGUID() const
    {
        return FaceBindPoseGUID;
    }

protected:
    virtual void SwitchLOD(unsigned int uiNewLOD);

    virtual void BindConstants();

    virtual void Update();
};

} // namespace Sk8

#endif // PRESENTATION_LIVINGWORLD_PEDESTRIAN_FULLHANDFACEPRESPEDESTRIAN_H
