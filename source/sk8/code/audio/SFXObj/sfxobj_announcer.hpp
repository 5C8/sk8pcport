// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The announcer sound object: the dynamic-mix outputs of announcer speech.

#ifndef AUDIO_SFXOBJ_SFXOBJ_ANNOUNCER_HPP
#define AUDIO_SFXOBJ_SFXOBJ_ANNOUNCER_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "sfxobjbase.hpp"

namespace Sk8 {
namespace Audio {

class SFXCTL;

/// Sound object of the announcer: azimuth, pitch, volume and filter outputs of its dynamic mix,
/// with separate dry and wet volumes for X Games events.
class SFXObj_Announcer : public SFXObjBase
{
protected:
    static SndBase::TypeInfo s_TypeInfo;
private:
    int mVol;
    int mAzimuth;
    int mPitch;
    int mHighPass;
    int mLowPass;
    int mWetVol;
    int mXGamesVol;
    int mXGamesWetVol;

public:
    virtual SndBase::TypeInfo *GetTypeInfo() const;

    virtual const char *GetTypeName() const;

    static SndBase::TypeInfo *GetStaticTypeInfo()
    {
        return &SFXObj_Announcer::s_TypeInfo;
    }

    static SndBase *CreateObject(unsigned int allocator);

    SFXObj_Announcer();

    virtual ~SFXObj_Announcer();

    virtual int GetController(int Index);

    virtual void AttachController(SFXCTL *psfxctl);

    virtual void InitSFX();

    virtual void UpdateParams(float t);

    virtual void ProcessUpdate();

    int GetVol();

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

    int GetWetVol();
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_SFXOBJ_SFXOBJ_ANNOUNCER_HPP
