// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The tyre skid sound object of a traffic car.

#ifndef AUDIO_SFXOBJ_SFXOBJ_TRAFFICSKIDS_HPP
#define AUDIO_SFXOBJ_SFXOBJ_TRAFFICSKIDS_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "sfxobjbase.hpp"

namespace Csis {

class TRAFFIC_SKID;

} // namespace Csis

namespace Sk8 {
namespace Audio {

class SFXCTL;
class SFXCTL_3DTrafficCarPos;
class SFXCTL_TrafficCarPhysics;

/// Sound object of a traffic car's tyre skids and squeaks: one Csis TRAFFIC_SKID sound.
class SFXObj_TrafficSkids : public SFXObjBase
{
protected:
    static SndBase::TypeInfo s_TypeInfo;
private:
    SFXCTL_TrafficCarPhysics *mpTrafficCarPhysicsCtrl;
    SFXCTL_3DTrafficCarPos *mpSFXCTLTrafficCarPos;
    Csis::TRAFFIC_SKID *mpTrafficSkid;

public:
    virtual SndBase::TypeInfo *GetTypeInfo() const;

    virtual const char *GetTypeName() const;

    // 0x828C1530
    static SndBase::TypeInfo *GetStaticTypeInfo()
    {
        return &SFXObj_TrafficSkids::s_TypeInfo;
    }

    static SndBase *CreateObject(unsigned int allocator);

    SFXObj_TrafficSkids();

    virtual ~SFXObj_TrafficSkids();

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

#endif // AUDIO_SFXOBJ_SFXOBJ_TRAFFICSKIDS_HPP
