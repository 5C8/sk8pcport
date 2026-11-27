// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The engine/exhaust sound object of a traffic car.

#ifndef AUDIO_SFXOBJ_SFXOBJ_TRAFFICENGINE_HPP
#define AUDIO_SFXOBJ_SFXOBJ_TRAFFICENGINE_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "sfxobjbase.hpp"
#include "generated/attribsys/classes/aud_traffic_engine.h"

namespace Csis {

class TRAFFIC_CAR;

} // namespace Csis

namespace Sk8 {
namespace Audio {

class SFXCTL;
class SFXCTL_3DTrafficCarPos;
class SFXCTL_3DTrafficEngPos;
class SFXCTL_3DTrafficExhPos;
class SFXCTL_TrafficCarPhysics;

/// Sound object of a traffic car's engine and exhaust: simulates RPM, gears and gas from the car's
/// speed and aud_traffic_engine attributes and drives one Csis TRAFFIC_CAR sound.
class SFXObj_TrafficEngine : public SFXObjBase
{
protected:
    static SndBase::TypeInfo s_TypeInfo;
private:
    SFXCTL_TrafficCarPhysics *mpTrafficCarPhysicsCtrl;
    SFXCTL_3DTrafficCarPos *mpSFXCTLTrafficCarPos;
    SFXCTL_3DTrafficEngPos *mpSFXCTLTrafficEngPos;
    SFXCTL_3DTrafficExhPos *mpSFXCTLTrafficExhPos;
    Csis::TRAFFIC_CAR *mpTrafficCarEngExh;
    int mCarID;
    float mCurrentRPM;
    float mCurrentSpeed;
    float mRpmModulate;
    float mRpmDirection;
    float mGas;
    float mDeltaTime;
    float mMinRPM;
    float mMaxRPM;
    float mDeltaTimeScaler;
    float mGasOffScaler;
    float mGasSpeedScaler;
    float mModulationAmplitude;
    float mModulationPeriod;
    float mRpmDownshiftScaler;
    float mRpmUpshiftScaler;
    float mRpmDropsPerSecond;
    float mSpeedDeltaPerGear;
    int mNumGears;
    int mUseGasFilterScaler;
    int mUseGasPitchScaler;
    int mUseGasVolScaler;
    bool mVolumeOn;
    int mEngExhBias;
    int mDownShift;
    int mUpShift;
    Attrib::Gen::aud_traffic_engine mEngineAttrib;

public:
    virtual SndBase::TypeInfo *GetTypeInfo() const;

    virtual const char *GetTypeName() const;

    // 0x828BF220
    static SndBase::TypeInfo *GetStaticTypeInfo()
    {
        return &SFXObj_TrafficEngine::s_TypeInfo;
    }

    static SndBase *CreateObject(unsigned int allocator);

    SFXObj_TrafficEngine();

    virtual ~SFXObj_TrafficEngine();

    virtual int GetController(int Index);

    virtual void AttachController(SFXCTL *psfxctl);

    virtual void InitSFX();

    virtual void UpdateParams(float t);

    virtual void ProcessUpdate();

    virtual void Detach();

private:
    virtual void Destroy();
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_SFXOBJ_SFXOBJ_TRAFFICENGINE_HPP
