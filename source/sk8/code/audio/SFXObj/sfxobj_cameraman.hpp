// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The camera man sound object: the dynamic-mix outputs of the filmer's speech.

#ifndef AUDIO_SFXOBJ_SFXOBJ_CAMERAMAN_HPP
#define AUDIO_SFXOBJ_SFXOBJ_CAMERAMAN_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "sfxobjbase.hpp"

namespace Sk8 {
namespace Audio {

class SFXCTL;

/// Sound object of the camera man (filmer): azimuth, pitch, volume, filter and wet volume outputs of
/// its dynamic mix.
class SFXObj_CameraMan : public SFXObjBase
{
protected:
    static SndBase::TypeInfo s_TypeInfo;
private:
    int mInit;
    int mVol;
    int mAzimuth;
    int mPitch;
    int mHighPass;
    int mLowPass;
    int mWetVol;

public:
    virtual SndBase::TypeInfo *GetTypeInfo() const;

    virtual const char *GetTypeName() const;

    static SndBase::TypeInfo *GetStaticTypeInfo()
    {
        return &SFXObj_CameraMan::s_TypeInfo;
    }

    static SndBase *CreateObject(unsigned int allocator);

    SFXObj_CameraMan();

    virtual ~SFXObj_CameraMan();

    virtual int GetController(int Index);

    virtual void AttachController(SFXCTL *psfxctl);

    virtual void InitSFX();

    virtual void UpdateParams(float t);

    virtual void ProcessUpdate();

    int GetVol()
    {
        return mVol;
    }

    int GetAzimuth()
    {
        return mAzimuth;
    }

    int GetPitch()
    {
        return mPitch;
    }

    int GetHighPass()
    {
        return mHighPass;
    }

    int GetLowPass()
    {
        return mLowPass;
    }

    int GetWetVol()
    {
        return mWetVol;
    }
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_SFXOBJ_SFXOBJ_CAMERAMAN_HPP
