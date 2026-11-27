// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The horn and car alarm sound object of a traffic car.

#ifndef AUDIO_SFXOBJ_SFXOBJ_TRAFFICHORN_HPP
#define AUDIO_SFXOBJ_SFXOBJ_TRAFFICHORN_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "sfxobjbase.hpp"
#include "generated/attribsys/classes/aud_traffic_engine.h"

namespace Csis {

class C_car_alarm;
class TRAFFIC_HORN;

} // namespace Csis

namespace Sk8 {
namespace Audio {

class SFXCTL;
class SFXCTL_3DTrafficEngPos;
class SFXCTL_TrafficCarPhysics;

/// Sound object of a traffic car's horn (Csis TRAFFIC_HORN, random horn sample) and car alarm (Csis
/// car alarm sound), by the car's horn state.
class SFXObj_TrafficHorn : public SFXObjBase
{
protected:
    static SndBase::TypeInfo s_TypeInfo;
private:
    SFXCTL_TrafficCarPhysics *mpTrafficCarPhysicsCtrl;
    SFXCTL_3DTrafficEngPos *mpSFXCTLHornPosition;
    Csis::TRAFFIC_HORN *mpTrafficHorn;
    Csis::C_car_alarm *mpCarAlarm;
    Attrib::Gen::aud_traffic_engine mEngineAttrib;
    int mpLastHornState;

public:
    virtual SndBase::TypeInfo *GetTypeInfo() const;

    virtual const char *GetTypeName() const;

    // 0x828C1540
    static SndBase::TypeInfo *GetStaticTypeInfo()
    {
        return &SFXObj_TrafficHorn::s_TypeInfo;
    }

    static SndBase *CreateObject(unsigned int allocator);

    SFXObj_TrafficHorn();

    virtual ~SFXObj_TrafficHorn();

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

#endif // AUDIO_SFXOBJ_SFXOBJ_TRAFFICHORN_HPP
