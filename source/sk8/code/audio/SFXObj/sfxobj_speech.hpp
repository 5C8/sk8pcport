// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The speech sound object (mixer object of the speech system).

#ifndef AUDIO_SFXOBJ_SFXOBJ_SPEECH_HPP
#define AUDIO_SFXOBJ_SFXOBJ_SPEECH_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "sfxobjbase.hpp"

namespace Sk8 {
namespace Audio {

class SFXCTL;

/// Sound object of the speech system's mix.
class SFXObj_Speech : public SFXObjBase
{
protected:
    static SndBase::TypeInfo s_TypeInfo;

public:
    virtual SndBase::TypeInfo *GetTypeInfo() const;

    virtual const char *GetTypeName() const;

    // 0x828C15D0
    static SndBase::TypeInfo *GetStaticTypeInfo()
    {
        return &SFXObj_Speech::s_TypeInfo;
    }

    static SndBase *CreateObject(unsigned int allocator);

    SFXObj_Speech();

    virtual ~SFXObj_Speech();

    virtual int GetController(int Index);

    virtual void AttachController(SFXCTL *psfxctl);

    virtual void InitSFX();

    virtual void UpdateParams(float t);

    virtual void ProcessUpdate();
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_SFXOBJ_SFXOBJ_SPEECH_HPP
