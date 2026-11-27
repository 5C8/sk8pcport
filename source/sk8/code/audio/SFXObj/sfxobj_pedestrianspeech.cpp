// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::SFXObj_PedestrianSpeech: the speech sound object of a pedestrian. It plays the
/// pedestrian's speech for its audio state (conversations, collisions, security guard chases, photos),
/// the camera man's comments on chases, knockdowns and pros met in the world, splicer grunts, and keeps
/// the pedestrian's voice mix.

#include "sfxobj_pedestrianspeech.hpp"

#include <new>

#include "audio/audiocore.h"
#include "audio/audiosystem.h"
#include "audio/pedestrianaudio.hpp"
#include "audio/SFXCTL/sfxctl_pedestrianphysics.hpp"
#include "audio/sk8speechsystem.h"
#include "audio/splicer/spliceobjects.h"
#include "audio/States/state_pedestrian.hpp"
#include "coreallocator/icoreallocator.h"
#include "generated/attribsys/classes/aud_cm_speechtuning.h"
#include "generated/attribsys/classes/aud_lw_speechtuning.h"
#include "generated/attribsys/classes/aud_pedestrian.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/util/singletonholder.h"
#include "util/globalattributecollection.h"

namespace Sk8 {
namespace Audio {

typedef SingletonHolder<AudioSystem, DynamicMemorySingletonTypeTraits<AudioSystem> > AudioSystemSingleton;
typedef SingletonHolder<AudioCore, DynamicMemorySingletonTypeTraits<AudioCore> > AudioCoreSingleton;
typedef SingletonHolder<Sk8SpeechSystem, DynamicMemorySingletonTypeTraits<Sk8SpeechSystem> > Sk8SpeechSystemSingleton;
typedef SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> > GlobalAttributesSingleton;

enum
{
    // Outputs of the pedestrian speech preset: pedestrians, crowd members and photographers, and
    // security guards each have their own dry and wet volume.
    kPedestrianSpeechMixOutAzimuth = 0,
    kPedestrianSpeechMixOutPitch = 1,
    kPedestrianSpeechMixOutVol = 2,
    kPedestrianSpeechMixOutGuardVol = 3,
    kPedestrianSpeechMixOutHighPass = 4,
    kPedestrianSpeechMixOutLowPass = 5,
    kPedestrianSpeechMixOutCrowdVol = 6,
    kPedestrianSpeechMixOutWetVol = 7,
    kPedestrianSpeechMixOutCrowdWetVol = 8,
    kPedestrianSpeechMixOutGuardWetVol = 9,

    /// Largest index ConvertSEDToIndex returns for a pro id (Sk8SpeechSystem proximity speech flags).
    kPedestrianSpeechMaxProIndex = 29
};

#line 31
SndBase::TypeInfo SFXObj_PedestrianSpeech::s_TypeInfo = { 327680, "SFXObj_PedestrianSpeech", &SndBase::s_TypeInfo, SFXObj_PedestrianSpeech::CreateObject };

// 0x8291E890
#line 31
SndBase::TypeInfo *SFXObj_PedestrianSpeech::GetTypeInfo() const
{
    return &SFXObj_PedestrianSpeech::s_TypeInfo;
}

// 0x8291E8A0
#line 31
const char *SFXObj_PedestrianSpeech::GetTypeName() const
{
    return SFXObj_PedestrianSpeech::s_TypeInfo.typeName;
}

/**
  \brief Creates a pedestrian speech sound object.
  \param allocator  Non-zero: allocate from the default allocator; zero: from the audio memory category.
  \return           The new object, or NULL when out of memory.
*/
// 0x82927EE8
#line 31
SndBase *SFXObj_PedestrianSpeech::CreateObject(unsigned int allocator)
{
    if (allocator == 0)
    {
        SFXObj_PedestrianSpeech *object = new (kMemCategory_Audio, "SFXObj_PedestrianSpeech", EA::Allocator::MEM_PERM) SFXObj_PedestrianSpeech;
        if (object != NULL)
            return object;
    }
    else
    {
        const char *name = s_TypeInfo.typeName;
        void *memory = EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(sizeof(SFXObj_PedestrianSpeech), name, EA::Allocator::MEM_PERM);
        if (memory != NULL)
            return new (memory) SFXObj_PedestrianSpeech;
    }

    return NULL;
}

// 0x8291E8B8
#line 43
SFXObj_PedestrianSpeech::SFXObj_PedestrianSpeech() : mpPhysicsCtrl(NULL), mpPedestrianState(NULL), mPreviousAudioState(ePedestrianAudioState_Max), mTimeInAudioState(0.0f), mSpeechEventId(kSPCHLW_EventID_MaxEventID), mCharIdContext(kSPCHLW_Invalid_Char_ID_Context), mTimeInChaseState(0.0f), mbPlayedGettingAway(false), mbPlayedGettingClose(false), mbPlayedPhotographerGreet(false)
{
    mVoiceInfo.Init();
    mpGrunt = NULL;
}

/**
  \brief Frees the grunt splice.
*/
// 0x8291E978
#line 49
SFXObj_PedestrianSpeech::~SFXObj_PedestrianSpeech()
{
    if (mpGrunt != NULL)
    {
        delete mpGrunt;
        mpGrunt = NULL;
    }
}

/**
  \brief The SFX id of controller Index: controller 0 is the pedestrian physics.
*/
// 0x8291EA10
#line 58
int SFXObj_PedestrianSpeech::GetController(int Index)
{
    return (Index == 0) ? 0 : -1;
}

/**
  \brief Takes psfxctl as the pedestrian physics controller when it is controller 0.
*/
// 0x8291EA20
#line 68
void SFXObj_PedestrianSpeech::AttachController(SFXCTL *psfxctl)
{
    if (psfxctl->GetSFX_ID() == 0)
        mpPhysicsCtrl = static_cast<SFXCTL_PedestrianPhysics *>(psfxctl);
}

// 0x8291EA40
#line 81
void SFXObj_PedestrianSpeech::InitSFX()
{
    SndBase::InitSFX();
}

// 0x8291EA70
#line 87
void SFXObj_PedestrianSpeech::SetupSFX(CSTATE_Base *StateBase)
{
    SndBase::SetupSFX(StateBase);
    mpPedestrianState = static_cast<CSTATE_Pedestrian *>(m_pStateBase);
}

// 0x82956480
#line 99
void SFXObj_PedestrianSpeech::UpdateParams(float t)
{
    UpdateSpeech(t);
}

/**
  \brief Reads the voice mix (azimuth, pitch, filters, and the dry and wet volumes of the pedestrian's
         kind scaled by its aud_pedestrian speech volume), passes the volume on to the speech system
         when this pedestrian is the one speaking, and updates the grunt splice.
*/
// 0x82940618
#line 104
void SFXObj_PedestrianSpeech::UpdatePedVoiceInfo()
{
    mVoiceInfo.azimuth = GetDMixOutput(kPedestrianSpeechMixOutAzimuth, Nicotine::DMixIO::DMX_AZIM);
    mVoiceInfo.pitch = GetDMixOutput(kPedestrianSpeechMixOutPitch, Nicotine::DMixIO::DMX_PITCH);

    float volumeScale;
    switch (mpPedestrianState->GetPedestrianType())
    {
    case kSPCHLW_CharType_Context_SecurityGuard:
        volumeScale = GlobalAttributesSingleton::Get().aud_pedestrian_default->Security_Speech_Volume();
        mVoiceInfo.vol = (int)(GetDMixOutput(kPedestrianSpeechMixOutGuardVol, Nicotine::DMixIO::DMX_VOL) * volumeScale);
        mVoiceInfo.wetVol = (int)(GetDMixOutput(kPedestrianSpeechMixOutGuardWetVol, Nicotine::DMixIO::DMX_VOL) * volumeScale);
        break;

    case kSPCHLW_CharType_Context_Crowd:
    case kSPCHLW_CharType_Context_Photographer:
        volumeScale = GlobalAttributesSingleton::Get().aud_pedestrian_default->Pedestrian_Speech_Volume();
        mVoiceInfo.vol = (int)(GetDMixOutput(kPedestrianSpeechMixOutCrowdVol, Nicotine::DMixIO::DMX_VOL) * volumeScale);
        mVoiceInfo.wetVol = (int)(GetDMixOutput(kPedestrianSpeechMixOutCrowdWetVol, Nicotine::DMixIO::DMX_VOL) * volumeScale);
        break;

    default:
        volumeScale = GlobalAttributesSingleton::Get().aud_pedestrian_default->Pedestrian_Speech_Volume();
        mVoiceInfo.vol = (int)(GetDMixOutput(kPedestrianSpeechMixOutVol, Nicotine::DMixIO::DMX_VOL) * volumeScale);
        mVoiceInfo.wetVol = (int)(GetDMixOutput(kPedestrianSpeechMixOutWetVol, Nicotine::DMixIO::DMX_VOL) * volumeScale);
        break;
    }

    if (Sk8SpeechSystemSingleton::Get().GetSpeakingPedestrian() == mpPedestrianState->GetPedestrianID())
        Sk8SpeechSystemSingleton::Get().SetSpeakingPedestrianVolume(mVoiceInfo.vol);

    mVoiceInfo.highPass = GetDMixOutput(kPedestrianSpeechMixOutHighPass, Nicotine::DMixIO::DMX_FREQ);
    mVoiceInfo.lowPass = GetDMixOutput(kPedestrianSpeechMixOutLowPass, Nicotine::DMixIO::DMX_FREQ);
    UpdatePedestrianGrunts();
}

// 0x82940A10
#line 158
void SFXObj_PedestrianSpeech::ProcessUpdate()
{
    UpdatePedVoiceInfo();
}

/**
  \brief The pedestrian's speech for its audio state:
         - during a security guard chase, the camera man comments when it lasts too long and when the
           guard gets away or close;
         - outside challenges, the camera man greets (or meets) a pro the first time the player comes
           within ProRecognition_Min_Distance of one;
         - in an unchanged state, timed samples (radio chatter, photographer idles, conversations);
         - on a new state, the state's speech sample, or for collisions a grunt (a splicer grunt when
           another pedestrian is speaking) and, for a knockdown by the player, the camera man's comment
           and the recovery sample.
  \param t  Frame time.
*/
// 0x82952948
#line 163
void SFXObj_PedestrianSpeech::UpdateSpeech(float t)
{
    const ePedestrianAudioState state = mpPedestrianState->GetAudioState();
    mCharIdContext = mpPedestrianState->GetSpeechId();

    if (state == ePedestrianAudioState_SecurityAttemptTakeDown || state == ePedestrianAudioState_SecurityChaseStarted
        || state == ePedestrianAudioState_SecurityAlmostCaught || state == ePedestrianAudioState_SecurityChaseEscape
        || state == ePedestrianAudioState_SecurityWaitingForSkaterToLeaveArea)
    {
        mTimeInChaseState += t;
        if (GlobalAttributesSingleton::Get().aud_cm_speechtuning_default->ChaseTooLongTime() <= mTimeInChaseState)
        {
            Sk8SpeechSystemSingleton::Get().PlayCameraManSpeech(kSPCH2_EventID_C0607_Chase_TooLong, 0);
            mTimeInChaseState = 0.0f;
        }

        // Each of "getting away" and "getting close" is said once until the other one is.
        if (mpPedestrianState->GetDistance() > GlobalAttributesSingleton::Get().aud_cm_speechtuning_default->ChaseGettingAwayDistance())
        {
            mbPlayedGettingClose = false;
            if (!mbPlayedGettingAway)
            {
                mbPlayedGettingAway = true;
                Sk8SpeechSystemSingleton::Get().PlayCameraManSpeech(kSPCH2_EventID_C0600_GenChase_GettingAway, 0);
            }
        }
        else if (mpPedestrianState->GetDistance() < GlobalAttributesSingleton::Get().aud_cm_speechtuning_default->ChaseGettingCloseDistance())
        {
            mbPlayedGettingAway = false;
            if (!mbPlayedGettingClose)
            {
                mbPlayedGettingClose = true;
                Sk8SpeechSystemSingleton::Get().PlayCameraManSpeech(kSPCH2_EventID_C0601_GenChase_GettingClose, 0);
            }
        }
    }
    else
    {
        mbPlayedGettingAway = false;
        mbPlayedGettingClose = false;
        mTimeInChaseState = 0.0f;
    }

    const SPCHLWType_Distance distance = mpPedestrianState->GetSEDDistance();

    if (!AudioSystemSingleton::Get().IsInChallenge())
    {
        const SPCHLWType_Pro_ID_ proId = mpPedestrianState->GetPedestrianMarqueeType();
        if (proId != kSPCHLW_Invalid_Pro_ID_)
        {
            const int proIndex = Utils::ConvertSEDToIndex(proId, kPedestrianSpeechMaxProIndex);
            if (Sk8SpeechSystemSingleton::Get().GetPlayFirstProximitySpeech(proIndex)
                && mpPedestrianState->GetDistance() > 0.0f
                && mpPedestrianState->GetDistance() < GlobalAttributesSingleton::Get().aud_cm_speechtuning_default->ProRecognition_Min_Distance()
                && !Sk8SpeechSystemSingleton::Get().SpeechPlaying(eSpeechInstance_Voices))
            {
                SPCHType_2_EventID proEvent;
                switch (proId)
                {
                case kSPCHLW_Pro_ID__IP30_Joel:
                case kSPCHLW_Pro_ID__IP32_eric:
                case kSPCHLW_Pro_ID__IP33_Shingo:
                case kSPCHLW_Pro_ID__IP35_Slappy:
                case kSPCHLW_Pro_ID__IP36_Freeway:
                case kSPCHLW_Pro_ID__IP37_Sammi:
                case kSPCHLW_Pro_ID__IP38_Mike:
                case kSPCHLW_Pro_ID__IP39_Photog1:
                    proEvent = kSPCH2_EventID_C1502_Pro_Greet;
                    break;
                default:
                    proEvent = kSPCH2_EventID_C1501_Pro_Encounter;
                    break;
                }

                Sk8SpeechSystemSingleton::Get().PlayCameraManSpeech(proEvent, proId);
                Sk8SpeechSystemSingleton::Get().SetPlayFirstProximitySpeech(proIndex, false);
            }
        }
    }

    if (state != mPreviousAudioState)
    {
        mTimeInAudioState = 0.0f;

        if ((mpPedestrianState->GetPedestrianType() == kSPCHLW_CharType_Context_SecurityGuard || mpPedestrianState->GetAllowedToPlaySFX())
            && mpPedestrianState->GetAllowedToPlaySpeech())
        {
            if (state == ePedestrianAudioState_PedestrianCollisionKnockdown || state == ePedestrianAudioState_PedestrianCollisionStanding
                || state == ePedestrianAudioState_PedestrianColliding)
            {
                // While this pedestrian speaks its speech is cut for the grunt; while another one
                // speaks it grunts through the splicer instead.
                bool playGrunt = true;
                if (Sk8SpeechSystemSingleton::Get().SpeechPlaying(eSpeechInstance_Characters))
                {
                    if (Sk8SpeechSystemSingleton::Get().GetSpeakingPedestrian() != mpPedestrianState->GetPedestrianID())
                    {
                        playGrunt = false;
                        const SPCHLWType_CharType_Context type = mpPedestrianState->GetPedestrianType();
                        if (type != kSPCHLW_CharType_Context_Crowd)
                            PlayPedestrianSplicerGrunt(AudioSystemSingleton::Get().GetLivingWorldGruntIndex(type));
                        else
                            PlayPedestrianSplicerGrunt(AudioSystemSingleton::Get().GetMainCastGruntIndex((SPCHSK8Type_Main_Cast_Context)mpPedestrianState->GetPedestrianMarqueeType()));
                    }
                    else
                    {
                        Sk8SpeechSystemSingleton::Get().StopSpeechByChannel(eSpeechChannel_Living_World);
                    }
                }

                if (playGrunt)
                {
                    const ePedestrianAudioState gruntState = (mPreviousAudioState == ePedestrianAudioState_PictureTaking) ? ePedestrianAudioState_BumpedWhileTakingPictures : ePedestrianAudioState_PedGrunt;
                    mSpeechEventId = Sk8SpeechSystemSingleton::Get().PlayPedestrianSpeechSample(mpPedestrianState->GetPedestrianType(), mpPedestrianState->GetPedestrianMarqueeType(), mpPedestrianState->GetSpeechId(), gruntState, mpPedestrianState->GetPedestrianID(), false, distance, mpPedestrianState->GetWasInCollisionWithPlayer());
                }

                if (state == ePedestrianAudioState_PedestrianCollisionKnockdown)
                {
                    if (mpPedestrianState->GetWasInCollisionWithPlayer() && !AudioSystemSingleton::Get().IsInChallenge())
                    {
                        switch (mpPedestrianState->GetPedestrianType())
                        {
                        case kSPCHLW_CharType_Context_Granny:
                            Sk8SpeechSystemSingleton::Get().PlayCameraManSpeech(kSPCH2_EventID_C0814_NPCKnockdown_Granny, 0);
                            break;
                        case kSPCHLW_CharType_Context_Jock:
                            Sk8SpeechSystemSingleton::Get().PlayCameraManSpeech(kSPCH2_EventID_C0812_NPCKnockdown_Jock, 0);
                            break;
                        case kSPCHLW_CharType_Context_SecurityGuard:
                            Sk8SpeechSystemSingleton::Get().PlayCameraManSpeech(kSPCH2_EventID_C0811_NPCKnockdown_Guard, 0);
                            break;
                        default:
                            Sk8SpeechSystemSingleton::Get().PlayCameraManSpeech(kSPCH2_EventID_C0815_NPCKnockdown_General, 0);
                            break;
                        }
                    }

                    mSpeechEventId = Sk8SpeechSystemSingleton::Get().PlayPedestrianSpeechSample(mpPedestrianState->GetPedestrianType(), mpPedestrianState->GetPedestrianMarqueeType(), mpPedestrianState->GetSpeechId(), ePedestrianAudioState_PedestrianRecoveringFromCollision, mpPedestrianState->GetPedestrianID(), false, distance, mpPedestrianState->GetWasInCollisionWithPlayer());
                }
            }
            else
            {
                // Saying goodbye cuts this pedestrian's conversation.
                if (state == ePedestrianAudioState_PedestrianConverseNegativeBye || state == ePedestrianAudioState_PedestrianConversePositiveBye
                    || state == ePedestrianAudioState_PedestrianConverseNeutralBye)
                {
                    if (Sk8SpeechSystemSingleton::Get().GetSpeakingPedestrian() == mpPedestrianState->GetPedestrianID())
                        Sk8SpeechSystemSingleton::Get().StopSpeechByChannel(eSpeechChannel_Living_World);
                }

                mSpeechEventId = Sk8SpeechSystemSingleton::Get().PlayPedestrianSpeechSample(mpPedestrianState->GetPedestrianType(), mpPedestrianState->GetPedestrianMarqueeType(), mpPedestrianState->GetSpeechId(), state, mpPedestrianState->GetPedestrianID(), false, distance, mpPedestrianState->GetWasInCollisionWithPlayer());
            }
        }
    }
    else
    {
        if (state == ePedestrianAudioState_SecurityGuardArea)
        {
            PlayTimedSamples(ePedestrianAudioState_SecurityGuardArea, GlobalAttributesSingleton::Get().aud_lw_speechtuning_default->RadioChatter_RepeatTime(), t);
        }
        else if (state == ePedestrianAudioState_PictureTaking)
        {
            PlayTimedSamples(ePedestrianAudioState_PictureTaking, GlobalAttributesSingleton::Get().aud_lw_speechtuning_default->Photographer_Idle_Repeat_Time(), t);
        }
        else if (state == ePedestrianAudioState_PedestrianConverseNeutral || state == ePedestrianAudioState_PedestrianConversePositive
                 || state == ePedestrianAudioState_PedestrianConverseNegative)
        {
            PlayTimedSamples(state, GlobalAttributesSingleton::Get().aud_lw_speechtuning_default->ConversationStateRepeatTime(), t);
        }
        else
        {
            mTimeInAudioState += t;
        }
    }

    mPreviousAudioState = state;
}

/**
  \brief Plays the state's idle sample each time the pedestrian has been in it for duration seconds.
  \param state     The pedestrian's audio state.
  \param duration  Seconds between samples.
  \param t         Frame time.
*/
// 0x82940A18
#line 402
void SFXObj_PedestrianSpeech::PlayTimedSamples(ePedestrianAudioState state, float duration, float t)
{
    if (mTimeInAudioState > duration && mpPedestrianState->GetAllowedToPlaySpeech())
    {
        mTimeInAudioState = 0.0f;
        mSpeechEventId = Sk8SpeechSystemSingleton::Get().PlayPedestrianSpeechSample(mpPedestrianState->GetPedestrianType(), mpPedestrianState->GetPedestrianMarqueeType(), mpPedestrianState->GetSpeechId(), state, mpPedestrianState->GetPedestrianID(), true, mpPedestrianState->GetSEDDistance(), mpPedestrianState->GetWasInCollisionWithPlayer());
    }
    else
    {
        mTimeInAudioState += t;
    }
}

/**
  \brief Keeps the grunt splice on the voice mix while it plays and frees it once it has finished.
*/
// 0x8291EAB8
#line 425
void SFXObj_PedestrianSpeech::UpdatePedestrianGrunts()
{
    if (mpGrunt == NULL)
        return;

    if (!mpGrunt->IsPlaying())
    {
        delete mpGrunt;
        mpGrunt = NULL;
    }
    else
    {
        mpGrunt->Update(mVoiceInfo.vol, mVoiceInfo.pitch, mVoiceInfo.azimuth, m_pStateBase->GetDeltaTime(), 0.0f);
    }
}

/**
  \brief Replaces the grunt splice with grunt index and plays it.
  \param index  Grunt splice index.
*/
// 0x82940B18
#line 445
void SFXObj_PedestrianSpeech::PlayPedestrianSplicerGrunt(int index)
{
    if (mpGrunt != NULL)
    {
        delete mpGrunt;
        mpGrunt = NULL;
    }

    // No null check before Play (binary behaviour, kept).
    mpGrunt = new (kMemCategory_Audio, "Splice", EA::Allocator::MEM_TEMP) Splice(SPLICE_TYPE_GRUNTS, index, AudioCoreSingleton::Get().GetMasterSubMix(), NULL, 0.0f);
    mpGrunt->Play(0, 0, 0, 0.0f);
}

} // namespace Audio
} // namespace Sk8
