// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The emitter sound object: plays the sound of a placed world audio emitter (Csis C_emitter) at its position.

#ifndef AUDIO_SFXOBJ_SFXOBJ_EMITTER_HPP
#define AUDIO_SFXOBJ_SFXOBJ_EMITTER_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "sfxobjbase.hpp"

namespace Csis {

class C_emitter;

} // namespace Csis

namespace Sk8 {
namespace Audio {

class CSTATE_Base;
class CSTATE_Emitter;
class SFXCTL;
class SFXCTL_3DEmitterPos;
struct tEmitterInfo;

/// Sound object of one world audio emitter: plays its Csis emitter at the 3D position of its
/// SFXCTL_3DEmitterPos controller, from the emitter state's tEmitterInfo.
class SFXObj_Emitter : public SFXObjBase
{
protected:
    static SndBase::TypeInfo s_TypeInfo;
private:
    CSTATE_Emitter *mpEmitterState;
    tEmitterInfo *mpEmitterInfo;
    SFXCTL_3DEmitterPos *mpSFXCTLPosition;
    Csis::C_emitter *mpEmitter;
    float mCurrentTime;

public:
    virtual SndBase::TypeInfo *GetTypeInfo() const;

    virtual const char *GetTypeName() const;

    // 0x828C15A0
    static SndBase::TypeInfo *GetStaticTypeInfo()
    {
        return &SFXObj_Emitter::s_TypeInfo;
    }

    static SndBase *CreateObject(unsigned int allocator);

    SFXObj_Emitter();

    virtual ~SFXObj_Emitter();

    virtual int GetController(int Index);

    virtual void AttachController(SFXCTL *psfxctl);

    virtual void SetupSFX(CSTATE_Base *StateBase);

    virtual void InitSFX();

    virtual void UpdateParams(float t);

    virtual void ProcessUpdate();

    virtual void Detach();

private:
    virtual void Destroy();
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_SFXOBJ_SFXOBJ_EMITTER_HPP
