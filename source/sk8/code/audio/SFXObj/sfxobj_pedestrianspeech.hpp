// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The pedestrian speech sound object.

#ifndef AUDIO_SFXOBJ_SFXOBJ_PEDESTRIANSPEECH_HPP
#define AUDIO_SFXOBJ_SFXOBJ_PEDESTRIANSPEECH_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "sfxobjbase.hpp"
#include "audio/speechsystem.h"
#include "audio/SFXObj/sfxobj_enums.hpp"
#include "audio/splicer/spliceobjects.h"
namespace Sk8 {
namespace Audio {

class CSTATE_Base;
class CSTATE_Pedestrian;
class SFXCTL;
class SFXCTL_PedestrianPhysics;

} // namespace Audio
} // namespace Sk8

class Splice;

namespace Sk8 {
namespace Audio {

/// Sound object of a pedestrian's speech and grunts: speech events by the pedestrian's audio state
/// (chases, photographers, timed samples) and the pedestrian's voice info for the speech system.
class SFXObj_PedestrianSpeech : public SFXObjBase
{
protected:
    static SndBase::TypeInfo s_TypeInfo;
private:
    SFXCTL_PedestrianPhysics *mpPhysicsCtrl;
    CSTATE_Pedestrian *mpPedestrianState;
    ePedestrianAudioState mPreviousAudioState;
    float mTimeInAudioState;
    SPCHType_LW_EventID mSpeechEventId;
    SPCHLWType_Char_ID_Context mCharIdContext;
    VoiceInfo mVoiceInfo;
    float mTimeInChaseState;
    bool mbPlayedGettingAway;
    bool mbPlayedGettingClose;
    bool mbPlayedPhotographerGreet;
    Splice *mpGrunt;

public:
    virtual SndBase::TypeInfo *GetTypeInfo() const;

    virtual const char *GetTypeName() const;

    // 0x828C1570
    static SndBase::TypeInfo *GetStaticTypeInfo()
    {
        return &SFXObj_PedestrianSpeech::s_TypeInfo;
    }

    static SndBase *CreateObject(unsigned int allocator);

    SFXObj_PedestrianSpeech();

    virtual ~SFXObj_PedestrianSpeech();

    virtual int GetController(int Index);

    virtual void AttachController(SFXCTL *psfxctl);

    virtual void SetupSFX(CSTATE_Base *StateBase);

    virtual void InitSFX();

    virtual void UpdateParams(float t);

    virtual void ProcessUpdate();

    SPCHType_LW_EventID GetSpeechEventId();

    SPCHLWType_Char_ID_Context GetCharIdContext();

    // 0x82958208
    const VoiceInfo *GetPedestrianVoiceInfoFromSfxObj()
    {
        return &mVoiceInfo;
    }

private:
    void PlayPedestrianSplicerGrunt(int index);

    void UpdatePedVoiceInfo();

    void UpdateSpeech(float t);

    void UpdatePedestrianGrunts();

    void PlayTimedSamples(ePedestrianAudioState state, float duration, float t);
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_SFXOBJ_SFXOBJ_PEDESTRIANSPEECH_HPP
