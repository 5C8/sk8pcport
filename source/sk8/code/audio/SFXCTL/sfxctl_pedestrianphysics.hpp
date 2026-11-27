// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The pedestrian physics sound controller and the 3D position controller of pedestrian sounds.

#ifndef AUDIO_SFXCTL_SFXCTL_PEDESTRIANPHYSICS_HPP
#define AUDIO_SFXCTL_SFXCTL_PEDESTRIANPHYSICS_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "sfxctl_3dobjpos.hpp"
#include "rw/math/vpu/vector3.h"

namespace Sk8 {
namespace Audio {

class CSTATE_Base;
class CSTATE_Pedestrian;

/// 3D position controller that places a sound at a pedestrian.
class SFXCTL_3DPedestrianPos : public SFXCTL_3DObjPos
{
protected:
    static SndBase::TypeInfo s_TypeInfo;

public:
    virtual SndBase::TypeInfo *GetTypeInfo() const;

    virtual const char *GetTypeName() const;

    // 0x828C1620
    static SndBase::TypeInfo *GetStaticTypeInfo()
    {
        return &SFXCTL_3DPedestrianPos::s_TypeInfo;
    }

    static SndBase *CreateObject(unsigned int allocator);
};

/// Sound controller of a pedestrian: reads the pedestrian's position, direction and velocity each
/// update and feeds its 3D position controller.
class SFXCTL_PedestrianPhysics : public SFXCTL
{
protected:
    static SndBase::TypeInfo s_TypeInfo;
private:
    SFXCTL_3DPedestrianPos *mpSFXCTLPedestrianPosition;
    CSTATE_Pedestrian *mpPedestrianState;
    rw::math::vpu::Vector3 mvPedestrianPos;
    rw::math::vpu::Vector3 mvPrevPedestrianPos;
    rw::math::vpu::Vector3 mvForward;
    rw::math::vpu::Vector3 mvVelocity;

public:
    virtual SndBase::TypeInfo *GetTypeInfo() const;

    virtual const char *GetTypeName() const;

    // 0x828C1630
    static SndBase::TypeInfo *GetStaticTypeInfo()
    {
        return &SFXCTL_PedestrianPhysics::s_TypeInfo;
    }

    static SndBase *CreateObject(unsigned int allocator);

    SFXCTL_PedestrianPhysics();

    virtual ~SFXCTL_PedestrianPhysics();

    virtual void SetupSFX(CSTATE_Base *StateBase);

    virtual void InitSFX();

    virtual int GetController(int Index);

    virtual void AttachController(SFXCTL *psfxctl);

    virtual void UpdateParams(float t);

    // 0x8290D940
    rw::math::vpu::Vector3 GetPedestrianVelocity()
    {
        return mvVelocity;
    }

    // 0x8290D958
    rw::math::vpu::Vector3 GetPedestrianPosition()
    {
        return mvPedestrianPos;
    }
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_SFXCTL_SFXCTL_PEDESTRIANPHYSICS_HPP
