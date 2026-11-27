// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The player speech sound object.

#ifndef AUDIO_SFXOBJ_SFXOBJ_PLAYERSPEECH_HPP
#define AUDIO_SFXOBJ_SFXOBJ_PLAYERSPEECH_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "sfxobjbase.hpp"
#include "audio/speechsystem.h"
#include "audio/SFXObj/sfxobj_pedestrianspeech.hpp"
namespace Sk8 {
namespace Audio {

class CSTATE_Base;
class CSTATE_Player;
class SFXCTL;
class SFXCTL_PlayerPhysics;

/// Sound object of the player skater's speech: picks speech events from the player's state (wipe-outs,
/// landings, notifications) and keeps the player's voice info for the speech system.
class SFXObj_PlayerSpeech : public SFXObjBase
{
protected:
    static SndBase::TypeInfo s_TypeInfo;
private:
    SFXCTL_PlayerPhysics *mpPhysicsCtrl;
    CSTATE_Player *mpPlayerState;
    bool mbWasWipingOut;
    bool mbWasInAir;
    SPCHType_SK8_EventID mLastEvent;
    VoiceInfo mVoiceInfo;
    float mSpeechTimer;
    float mNotifyTime;

public:
    virtual SndBase::TypeInfo *GetTypeInfo() const;

    virtual const char *GetTypeName() const;

    // 0x828C1580
    static SndBase::TypeInfo *GetStaticTypeInfo()
    {
        return &SFXObj_PlayerSpeech::s_TypeInfo;
    }

    static SndBase *CreateObject(unsigned int allocator);

    SFXObj_PlayerSpeech();

    virtual ~SFXObj_PlayerSpeech();

    virtual int GetController(int Index);

    virtual void AttachController(SFXCTL *psfxctl);

    virtual void SetupSFX(CSTATE_Base *StateBase);

    virtual void InitSFX();

    virtual void UpdateParams(float t);

    virtual void ProcessUpdate();

    // 0x829578B8
    const VoiceInfo *GetPlayerVoiceInfoFromSfxObj()
    {
        return &mVoiceInfo;
    }

private:
    void CheckForSpeech(float t);

    void UpdatePlayerVoiceInfo();

    void CheckForNotifySpeech(float t);
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_SFXOBJ_SFXOBJ_PLAYERSPEECH_HPP
