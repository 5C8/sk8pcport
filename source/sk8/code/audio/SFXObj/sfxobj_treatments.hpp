// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The treatments sound object of the local skater.

#ifndef AUDIO_SFXOBJ_SFXOBJ_TREATMENTS_HPP
#define AUDIO_SFXOBJ_SFXOBJ_TREATMENTS_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "sfxobjbase.hpp"

namespace Csis {

class Class_Treatment;

} // namespace Csis

namespace Sk8 {
namespace Audio {

class CSTATE_Base;
class CSTATE_Player;
class SFXCTL;
class SFXCTL_PlayerPhysics;

/// Sound object of the local skater's audio treatments (Csis Class_Treatment): game events, air time,
/// speed, fun meter and personal bests.
class SFXObj_Treatments : public SFXObjBase
{
protected:
    static SndBase::TypeInfo s_TypeInfo;
private:
    CSTATE_Player *mpPlayerState;
    SFXCTL_PlayerPhysics *mpPhysicsCtrl;
    Csis::Class_Treatment *mpTreatments;
    bool mbCheckForFirstFourWheels;

public:
    virtual SndBase::TypeInfo *GetTypeInfo() const;

    virtual const char *GetTypeName() const;

    // 0x828C15B0
    static SndBase::TypeInfo *GetStaticTypeInfo()
    {
        return &SFXObj_Treatments::s_TypeInfo;
    }

    static SndBase *CreateObject(unsigned int allocator);

    SFXObj_Treatments();

    virtual ~SFXObj_Treatments();

    virtual int GetController(int Index);

    virtual void AttachController(SFXCTL *psfxctl);

    virtual void SetupSFX(CSTATE_Base *StateBase);

    virtual void InitSFX();

    virtual void Destroy();

    virtual void UpdateParams(float t);

    virtual void ProcessUpdate();

    virtual void Detach();

private:
    virtual int GetAzimuthFromMixer(int enumval);

    virtual int GetPitchFromMixer(int enumval);
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_SFXOBJ_SFXOBJ_TREATMENTS_HPP
