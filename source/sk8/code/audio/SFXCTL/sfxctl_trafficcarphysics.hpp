// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The traffic car physics sound controller and the 3D position controllers of a car's engine and exhaust.

#ifndef AUDIO_SFXCTL_SFXCTL_TRAFFICCARPHYSICS_HPP
#define AUDIO_SFXCTL_SFXCTL_TRAFFICCARPHYSICS_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "sfxctl_3dobjpos.hpp"
#include "rw/math/vpu/vector3.h"

namespace Sk8 {
namespace Audio {

class CSTATE_Base;
class CSTATE_TrafficCar;
class SFXCTL_3DTrafficCarPos;

/// 3D position controller that places a sound at a traffic car's engine.
class SFXCTL_3DTrafficEngPos : public SFXCTL_3DObjPos
{
protected:
    static SndBase::TypeInfo s_TypeInfo;

public:
    virtual SndBase::TypeInfo *GetTypeInfo() const;

    virtual const char *GetTypeName() const;

    // 0x828C15F0
    static SndBase::TypeInfo *GetStaticTypeInfo()
    {
        return &SFXCTL_3DTrafficEngPos::s_TypeInfo;
    }

    static SndBase *CreateObject(unsigned int allocator);

    // 0x829236D0
    SFXCTL_3DTrafficEngPos()
    {
    }

    // 0x82923720
    virtual ~SFXCTL_3DTrafficEngPos()
    {
    }
};

/// 3D position controller that places a sound at a traffic car's exhaust.
class SFXCTL_3DTrafficExhPos : public SFXCTL_3DObjPos
{
protected:
    static SndBase::TypeInfo s_TypeInfo;

public:
    virtual SndBase::TypeInfo *GetTypeInfo() const;

    virtual const char *GetTypeName() const;

    // 0x828C1600
    static SndBase::TypeInfo *GetStaticTypeInfo()
    {
        return &SFXCTL_3DTrafficExhPos::s_TypeInfo;
    }

    static SndBase *CreateObject(unsigned int allocator);

    // 0x82923820
    SFXCTL_3DTrafficExhPos()
    {
    }

    // 0x82923870
    virtual ~SFXCTL_3DTrafficExhPos()
    {
    }
};

/// Sound controller of a traffic car (176 bytes): reads the car's state each update (positions of the
/// car, engine and exhaust, direction, velocity, speed, acceleration, distance to the camera, horn and
/// skid state, engine attribute key) and feeds the three 3D position controllers.
class SFXCTL_TrafficCarPhysics : public SFXCTL
{
protected:
    static SndBase::TypeInfo s_TypeInfo;
private:
    SFXCTL_3DTrafficCarPos *mpSFXCTLTrafficCarPosition;
    SFXCTL_3DTrafficEngPos *mpSFXCTLTrafficEngPosition;
    SFXCTL_3DTrafficExhPos *mpSFXCTLTrafficExhPosition;
    CSTATE_TrafficCar *mpTrafficCarState;
    rw::math::vpu::Vector3 mvCarPos;
    rw::math::vpu::Vector3 mvPrevCarPos;
    rw::math::vpu::Vector3 mvEngPos;
    rw::math::vpu::Vector3 mvExhPos;
    rw::math::vpu::Vector3 mvForward;
    rw::math::vpu::Vector3 mvVelocity;
    float mVehicleAcceleration;
    float mVehicleSpeed;
    float mVehicleDistanceToCamera;
    int mVehicleHornState;
    int mVehicleIsSkidding;
    unsigned __int64 mVehicleEngineAttribKey;

public:
    virtual SndBase::TypeInfo *GetTypeInfo() const;

    virtual const char *GetTypeName() const;

    // 0x828C1610
    static SndBase::TypeInfo *GetStaticTypeInfo()
    {
        return &SFXCTL_TrafficCarPhysics::s_TypeInfo;
    }

    static SndBase *CreateObject(unsigned int allocator);

    SFXCTL_TrafficCarPhysics();

    virtual ~SFXCTL_TrafficCarPhysics();

    virtual void SetupSFX(CSTATE_Base *StateBase);

    virtual void InitSFX();

    virtual int GetController(int Index);

    virtual void AttachController(SFXCTL *psfxctl);

    virtual void UpdateParams(float t);

    // 0x8290D208
    float GetVehicleSpeed()
    {
        return mVehicleSpeed;
    }

    // 0x8290D218
    float GetVehicleAcceleration()
    {
        return mVehicleAcceleration;
    }

    float GetVehicleDistanceToCamera();

    // 0x8290D228
    int GetVehicleHornState()
    {
        return mVehicleHornState;
    }

    // 0x8290D238
    int GetVehicleIsSkidding()
    {
        return mVehicleIsSkidding;
    }

    // 0x8290D248
    rw::math::vpu::Vector3 GetVehiclePosVector()
    {
        return mvCarPos;
    }

    // 0x8290D260
    rw::math::vpu::Vector3 GetVehicleEngPosVector()
    {
        return mvEngPos;
    }

    // 0x8290D278
    rw::math::vpu::Vector3 GetVehicleExhPosVector()
    {
        return mvExhPos;
    }

    // 0x8290D290
    rw::math::vpu::Vector3 GetVehicleFwdVector()
    {
        return mvForward;
    }

    // 0x8290D2A8
    rw::math::vpu::Vector3 GetVehicleVelVector()
    {
        return mvVelocity;
    }

    // 0x8290D2C0
    unsigned __int64 GetVehicleEngineAttribKey()
    {
        return mVehicleEngineAttribKey;
    }
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_SFXCTL_SFXCTL_TRAFFICCARPHYSICS_HPP
