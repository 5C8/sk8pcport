// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The master sound object: master, menu and HUD volumes and midnight mode.

#ifndef AUDIO_SFXOBJ_SFXOBJ_MASTER_HPP
#define AUDIO_SFXOBJ_SFXOBJ_MASTER_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "sfxobjbase.hpp"

namespace Sk8 {
namespace Audio {

class SFXCTL;

/// Sound object of the master mix: master music, effects and speech volumes, midnight mode, and the
/// pause menu, HUD and front-end volumes and pause-menu slider levels.
class SFXObj_Master : public SFXObjBase
{
protected:
    static SndBase::TypeInfo s_TypeInfo;
private:
    int mInit;
    int mMasterMusicVol;
    int mMasterSFXVol;
    int mMasterSpeechVol;
    bool mMidnightMode;
    int mPauseMenuVol;
    int mHudVol;
    int mFESFXVol;
    int mPauseSpeechSliderVol;
    int mPauseMusicSliderVol;

public:
    virtual SndBase::TypeInfo *GetTypeInfo() const;

    virtual const char *GetTypeName() const;

    static SndBase::TypeInfo *GetStaticTypeInfo()
    {
        return &SFXObj_Master::s_TypeInfo;
    }

    static SndBase *CreateObject(unsigned int allocator);

    SFXObj_Master();

    virtual ~SFXObj_Master();

    virtual int GetController(int Index);

    virtual void AttachController(SFXCTL *psfxctl);

    virtual void InitSFX();

    virtual void UpdateParams(float t);

    virtual void ProcessUpdate();

    int GetPauseMenuVol()
    {
        return mPauseMenuVol;
    }

    int GetHudVol()
    {
        return mHudVol;
    }

    int GetFESFXVol()
    {
        return mFESFXVol;
    }

    bool InMidnightMode();

    int GetPauseMenuSpeechSliderVol()
    {
        return mPauseSpeechSliderVol;
    }

    int GetPauseMenuMusicSliderVol()
    {
        return mPauseMusicSliderVol;
    }
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_SFXOBJ_SFXOBJ_MASTER_HPP
