// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The NIS sound object: volumes of scripted speech and in-game cinematics.

#ifndef AUDIO_SFXOBJ_SFXOBJ_NIS_HPP
#define AUDIO_SFXOBJ_SFXOBJ_NIS_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "sfxobjbase.hpp"

namespace Sk8 {
namespace Audio {

class SFXCTL;

/// Sound object of the NIS (non-interactive sequence) mix: scripted speech volume and pitch, and the
/// volumes of flythroughs, tutorials, pro and spot intros/outros, the photographer and the cell phone.
class SFXObj_NIS : public SFXObjBase
{
protected:
    static SndBase::TypeInfo s_TypeInfo;
private:
    int mScriptedSpeechVol;
    int mOtherNISVol;
    int mFlythroughVol;
    int mTutorialVol;
    int mProIntroVol;
    int mNisSpotIntro;
    int mNisSpotOutro;
    int mNisPhotographerVol;
    int mCellPhoneVol;
    int mNISProVol;
    int mScriptedSpeechPitch;

public:
    virtual SndBase::TypeInfo *GetTypeInfo() const;

    virtual const char *GetTypeName() const;

    static SndBase::TypeInfo *GetStaticTypeInfo()
    {
        return &SFXObj_NIS::s_TypeInfo;
    }

    static SndBase *CreateObject(unsigned int allocator);

    SFXObj_NIS();

    virtual ~SFXObj_NIS();

    virtual int GetController(int Index);

    virtual void AttachController(SFXCTL *psfxctl);

    virtual void InitSFX();

    virtual void UpdateParams(float t);

    virtual void ProcessUpdate();

    int GetScriptedSpeechVol()
    {
        return mScriptedSpeechVol;
    }

    int GetNISVol();

    int GetNISPhotographerVol()
    {
        return mNisPhotographerVol;
    }

    int GetCellPhoneVol()
    {
        return mCellPhoneVol;
    }

    int GetNISProVol()
    {
        return mNISProVol;
    }

    int GetScriptedSpeechPitch()
    {
        return mScriptedSpeechPitch;
    }
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_SFXOBJ_SFXOBJ_NIS_HPP
