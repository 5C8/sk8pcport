// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::SFXObj_PlayerSpeech: the speech sound object of a non-local skater (a main cast
/// member). It makes the skater react to the local player (gasps, slams, big tricks, hero or anti-hero
/// taunts), plays Gonz's gallery line, and keeps the skater's voice mix.

#include "sfxobj_playerspeech.hpp"

#include <new>

#include "audio/audiosystem.h"
#include "audio/emittersystem.h"
#include "audio/SFXCTL/sfxctl_physics.hpp"
#include "audio/sk8speechsystem.h"
#include "audio/StateManager/statemgr_player.hpp"
#include "audio/States/state_player.hpp"
#include "coreallocator/icoreallocator.h"
#include "generated/attribsys/classes/aud_mc_speechtuning.h"
#include "rw/math/random.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/util/singletonholder.h"
#include "util/globalattributecollection.h"

namespace Sk8 {
namespace Audio {

typedef SingletonHolder<AudioSystem, DynamicMemorySingletonTypeTraits<AudioSystem> > AudioSystemSingleton;
typedef SingletonHolder<Sk8SpeechSystem, DynamicMemorySingletonTypeTraits<Sk8SpeechSystem> > Sk8SpeechSystemSingleton;
typedef SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> > GlobalAttributesSingleton;

enum
{
    // Mixer input and outputs of the player speech preset.
    kPlayerSpeechMixInSpeaking = 0,
    kPlayerSpeechMixOutAzimuth = 0,
    kPlayerSpeechMixOutPitch = 1,
    kPlayerSpeechMixOutVol = 2,
    kPlayerSpeechMixOutCompetitorVol = 3,   ///< volume of the skater the player is competing against
    kPlayerSpeechMixOutHighPass = 4,
    kPlayerSpeechMixOutLowPass = 5,
    kPlayerSpeechMixOutWetVol = 6
};

#line 24
SndBase::TypeInfo SFXObj_PlayerSpeech::s_TypeInfo = { 65648, "SFXObj_PlayerSpeech", &SndBase::s_TypeInfo, SFXObj_PlayerSpeech::CreateObject };

// 0x8291EB78
#line 24
SndBase::TypeInfo *SFXObj_PlayerSpeech::GetTypeInfo() const
{
    return &SFXObj_PlayerSpeech::s_TypeInfo;
}

// 0x8291EB88
#line 24
const char *SFXObj_PlayerSpeech::GetTypeName() const
{
    return SFXObj_PlayerSpeech::s_TypeInfo.typeName;
}

/**
  \brief Creates a player speech sound object.
  \param allocator  Non-zero: allocate from the default allocator; zero: from the audio memory category.
  \return           The new object, or NULL when out of memory.
*/
// 0x82928038
#line 24
SndBase *SFXObj_PlayerSpeech::CreateObject(unsigned int allocator)
{
    if (allocator == 0)
    {
        SFXObj_PlayerSpeech *object = new (kMemCategory_Audio, "SFXObj_PlayerSpeech", EA::Allocator::MEM_PERM) SFXObj_PlayerSpeech;
        if (object != NULL)
            return object;
    }
    else
    {
        const char *name = s_TypeInfo.typeName;
        void *memory = EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(sizeof(SFXObj_PlayerSpeech), name, EA::Allocator::MEM_PERM);
        if (memory != NULL)
            return new (memory) SFXObj_PlayerSpeech;
    }

    return NULL;
}

// 0x8291EBA0
#line 28
SFXObj_PlayerSpeech::SFXObj_PlayerSpeech() : mpPhysicsCtrl(NULL), mpPlayerState(NULL), mbWasWipingOut(false), mbWasInAir(false), mLastEvent(kSPCHSK8_EventID_MaxEventID)
{
    mVoiceInfo.Init();
    mSpeechTimer = 0.0f;
    mNotifyTime = 0.0f;
}

// 0x8291EC40
#line 38
SFXObj_PlayerSpeech::~SFXObj_PlayerSpeech()
{
}

/**
  \brief The SFX id of controller Index: controller 0 is the player physics.
*/
// 0x8291EC58
#line 43
int SFXObj_PlayerSpeech::GetController(int Index)
{
    return (Index == 0) ? 0 : -1;
}

/**
  \brief Takes psfxctl as the player physics controller when it is controller 0.
*/
// 0x8291EC68
#line 53
void SFXObj_PlayerSpeech::AttachController(SFXCTL *psfxctl)
{
    if (psfxctl->GetSFX_ID() == 0)
        mpPhysicsCtrl = static_cast<SFXCTL_PlayerPhysics *>(psfxctl);
}

// 0x8291EC88
#line 66
void SFXObj_PlayerSpeech::InitSFX()
{
    SndBase::InitSFX();
}

/**
  \brief Keeps the player state and takes the voice id the player state manager hands out.
*/
// 0x8291ECB8
#line 72
void SFXObj_PlayerSpeech::SetupSFX(CSTATE_Base *StateBase)
{
    SndBase::SetupSFX(StateBase);
    mpPlayerState = static_cast<CSTATE_Player *>(m_pStateBase);

    CSTATEMGR_Player *playerManager = static_cast<CSTATEMGR_Player *>(mpPlayerState->m_pStateMgr);
    if (playerManager != NULL)
        mVoiceInfo.id = playerManager->GetIDCount();
}

/**
  \brief Picks and plays the skater's speech, updates the voice mix and tells the mixer whether the
         skater is speaking.
  \param t  Frame time.
*/
// 0x82953318
#line 88
void SFXObj_PlayerSpeech::UpdateParams(float t)
{
    CheckForSpeech(t);
    CheckForNotifySpeech(t);
    UpdatePlayerVoiceInfo();

    if (Sk8SpeechSystemSingleton::Get().IsVoiceInfoWithIDPlaying(mVoiceInfo.id))
        Set3DMix_Input(kPlayerSpeechMixInSpeaking, kDMixInputMax);
    else
        Set3DMix_Input(kPlayerSpeechMixInSpeaking, 0);
}

// 0x8291ED18
#line 100
void SFXObj_PlayerSpeech::ProcessUpdate()
{
}

/**
  \brief Reads the voice mix (azimuth, pitch, filters, and the volumes scaled by the speech tuning
         Volume_Scaler; the skater competing against the player has its own volume output).
*/
// 0x82940C40
#line 104
void SFXObj_PlayerSpeech::UpdatePlayerVoiceInfo()
{
    mVoiceInfo.azimuth = GetDMixOutput(kPlayerSpeechMixOutAzimuth, Nicotine::DMixIO::DMX_AZIM);
    mVoiceInfo.pitch = GetDMixOutput(kPlayerSpeechMixOutPitch, Nicotine::DMixIO::DMX_PITCH);

    const float volumeScaler = GlobalAttributesSingleton::Get().aud_mc_speechtuning_default->Volume_Scaler();

    const SPCHSK8Type_Main_Cast_Context mainCast = mpPlayerState->GetSkaterMainCastContext();
    const int volumeOutput = (mainCast != kSPCHSK8_Invalid_Main_Cast_Context && AudioSystemSingleton::Get().GetCurrentSkateCompetitor() == mainCast)
                                 ? kPlayerSpeechMixOutCompetitorVol
                                 : kPlayerSpeechMixOutVol;

    mVoiceInfo.vol = (int)(GetDMixOutput(volumeOutput, Nicotine::DMixIO::DMX_VOL) * volumeScaler);
    mVoiceInfo.highPass = GetDMixOutput(kPlayerSpeechMixOutHighPass, Nicotine::DMixIO::DMX_FREQ);
    mVoiceInfo.lowPass = GetDMixOutput(kPlayerSpeechMixOutLowPass, Nicotine::DMixIO::DMX_FREQ);
    mVoiceInfo.wetVol = (int)(GetDMixOutput(kPlayerSpeechMixOutWetVol, Nicotine::DMixIO::DMX_VOL) * volumeScaler);
}

/**
  \brief Picks what a non-local skater says about the local player this frame (avoiding the player,
         the player slamming, a big trick or line, a big trick of its own, or a hero/anti-hero taunt
         outside challenges) and plays it, unless it is the same line as last time and the minimum time
         between events has not passed.
  \param t  Frame time.
*/
// 0x82940E40
#line 131
void SFXObj_PlayerSpeech::CheckForSpeech(float t)
{
    if (mpPlayerState == NULL || mpPlayerState->IsLocalSkater())
        return;

    SPCHType_SK8_EventID eventId = kSPCHSK8_EventID_MaxEventID;
    const SPCHSK8Type_Char_ID_Context charId = mpPlayerState->GetSkaterCharIDContext();
    const SPCHSK8Type_Main_Cast_Context mainCast = mpPlayerState->GetSkaterMainCastContext();
    const Challenge::eChallengeTypes challenge = AudioSystemSingleton::Get().GetCurrentChallengeType();

    if (mpPhysicsCtrl->IsAvoidingByBraking() || mpPhysicsCtrl->IsAvoidingByTurning())
        eventId = kSPCHSK8_EventID_P204_Gasp;

    // The player slammed in front of the skater.
    if (mpPhysicsCtrl->WipeoutSeen() && challenge != Challenge::eChallengeTypes_SKATE)
    {
        switch (mainCast)
        {
        case kSPCHSK8_Main_Cast_Context_13_Smit:
        case kSPCHSK8_Main_Cast_Context_14_Tken:
        case kSPCHSK8_Main_Cast_Context_18_Ratt:
        case kSPCHSK8_Main_Cast_Context_IP36_Freeway:
            eventId = (challenge == Challenge::eChallengeTypes_DeathRace) ? kSPCHSK8_EventID_P309_RaceUserSlam : kSPCHSK8_EventID_P104_IPSpectateSlam;
            break;

        case kSPCHSK8_Main_Cast_Context_IP31_Fabio:
        case kSPCHSK8_Main_Cast_Context_IP32_eric:
        case kSPCHSK8_Main_Cast_Context_IP33_Shingo:
            eventId = (rw::math::Random() & 1) ? kSPCHSK8_EventID_P409_SKATE_UserSlam : kSPCHSK8_EventID_P104_IPSpectateSlam;
            break;

        case kSPCHSK8_Main_Cast_Context_IP38_Mike:
            if (challenge == Challenge::eChallengeTypes_DeathRace)
            {
                eventId = kSPCHSK8_EventID_P309_RaceUserSlam;
                break;
            }
            // Outside a death race Mike reacts as Sammi does.
        case kSPCHSK8_Main_Cast_Context_IP37_Sammi:
            eventId = (challenge == Challenge::eChallengeTypes_Jam) ? kSPCHSK8_EventID_P322_JamUserLandNeg : kSPCHSK8_EventID_P104_IPSpectateSlam;
            break;

        default:
            eventId = kSPCHSK8_EventID_P104_IPSpectateSlam;
            break;
        }
    }

    // The player landed a big trick (best trick challenges) or a big line in front of the skater.
    if (mpPhysicsCtrl->BigTrickSeen())
    {
        bool playSpeech = false;
        switch (challenge)
        {
        case Challenge::eChallengeTypes_Jam:
            if (Sk8SpeechSystemSingleton::Get().GetPlayBigLineSeenSpeech(AudioSystemSingleton::Get().GetPlayerLastLineScoreChange(), mainCast))
                playSpeech = true;
            break;

        case Challenge::eChallengeTypes_BestTrick:
            if (Sk8SpeechSystemSingleton::Get().GetPlayBigTrickSeenSpeech(AudioSystemSingleton::Get().GetPlayerLastScoreChange(), mainCast))
                playSpeech = true;
            break;

        case Challenge::eChallengeTypes_DeathRace:
        case Challenge::eChallengeTypes_SpotRace:
        case Challenge::eChallengeTypes_SKATE:
            break;

        default:
            if (Sk8SpeechSystemSingleton::Get().GetPlayBigLineSeenSpeech(AudioSystemSingleton::Get().GetPlayerLastLineScoreChange(), mainCast))
                playSpeech = true;
            break;
        }

        if (playSpeech)
        {
            switch (mainCast)
            {
            case kSPCHSK8_Main_Cast_Context_IP31_Fabio:
                switch (rw::math::Random() % 3)
                {
                case 0:
                    eventId = kSPCHSK8_EventID_P411_SKATE_UserVeryPos;
                    break;
                case 1:
                    eventId = kSPCHSK8_EventID_P410_SKATE_UserTrkPos;
                    break;
                case 2:
                    eventId = kSPCHSK8_EventID_P101_SpectatePositive;
                    break;
                }
                break;

            case kSPCHSK8_Main_Cast_Context_IP37_Sammi:
            case kSPCHSK8_Main_Cast_Context_IP38_Mike:
                eventId = (challenge == Challenge::eChallengeTypes_Jam) ? kSPCHSK8_EventID_P321_JamUserLandPos : kSPCHSK8_EventID_P101_SpectatePositive;
                break;

            case kSPCHSK8_Main_Cast_Context_SkaterFemale:
            case kSPCHSK8_Main_Cast_Context_SkaterMale:
                eventId = (rw::math::Random() & 1) ? kSPCHSK8_EventID_P102_SpectateVeryPos : kSPCHSK8_EventID_P101_SpectatePositive;
                break;

            default:
                eventId = kSPCHSK8_EventID_P101_SpectatePositive;
                break;
            }
        }
    }

    // The skater itself landed a big trick.
    if (mpPhysicsCtrl->BigTrickCompleted())
    {
        switch (mainCast)
        {
        case kSPCHSK8_Main_Cast_Context_IP31_Fabio:
            if (challenge != Challenge::eChallengeTypes_SKATE)
                eventId = (rw::math::Random() & 1) ? kSPCHSK8_EventID_P415_SKATE_IPGenPos : kSPCHSK8_EventID_P417_SKATE_IPVeryPos;
            break;

        case kSPCHSK8_Main_Cast_Context_IP37_Sammi:
        case kSPCHSK8_Main_Cast_Context_IP38_Mike:
            eventId = (rw::math::Random() & 1) ? kSPCHSK8_EventID_P319_JamIPLandPos : kSPCHSK8_EventID_P318_JamTaunt;
            break;

        case kSPCHSK8_Main_Cast_Context_SkaterFemale:
        case kSPCHSK8_Main_Cast_Context_SkaterMale:
            eventId = kSPCHSK8_EventID_P319_JamIPLandPos;
            break;

        default:
            break;
        }
    }

    // Nothing else to say: outside challenges, a skater who sees the player taunts them by their hero
    // or anti-hero rank.
    if (eventId == kSPCHSK8_EventID_MaxEventID && mpPhysicsCtrl->CanSeePlayer() && !AudioSystemSingleton::Get().IsInChallenge())
    {
        if (rw::math::Random() & 1)
        {
            switch (AudioSystemSingleton::Get().GetHeroRanking())
            {
            case BE::ProfileBackEnd::eProgressionRank_Amateur:
                eventId = kSPCHSK8_EventID_P302_HeroAm;
                break;
            case BE::ProfileBackEnd::eProgressionRank_Pro:
                eventId = kSPCHSK8_EventID_P303_HeroPro;
                break;
            case BE::ProfileBackEnd::eProgressionRank_Icon:
                eventId = kSPCHSK8_EventID_P304_HeroIcon;
                break;
            default:
                break;
            }
        }
        else
        {
            switch (AudioSystemSingleton::Get().GetAntiHeroRanking())
            {
            case BE::ProfileBackEnd::eProgressionRank_Amateur:
                eventId = kSPCHSK8_EventID_P305_AntiAm;
                break;
            case BE::ProfileBackEnd::eProgressionRank_Pro:
                eventId = kSPCHSK8_EventID_P306_AntiPro;
                break;
            case BE::ProfileBackEnd::eProgressionRank_Icon:
                eventId = kSPCHSK8_EventID_P307_AntiIcon;
                break;
            default:
                break;
            }
        }
    }

    // The same line again only after the minimum time between events.
    if (eventId == mLastEvent && mSpeechTimer <= GlobalAttributesSingleton::Get().aud_mc_speechtuning_default->Min_Time_Between_Events())
    {
        mSpeechTimer += t;
        return;
    }

    mLastEvent = eventId;
    mSpeechTimer = 0.0f;
    if (eventId != kSPCHSK8_EventID_MaxEventID)
        Sk8SpeechSystemSingleton::Get().PlayMainCastSpeech(eventId, mainCast, charId, kSPCHSK8_Invalid_ShopTalklevel_Context, false);
}

/**
  \brief Gonz announces his gallery: every GonzRepeatTime seconds, when the player is within
         GonzGalleryDistance of him and inside the gallery's notification zone.
  \param t  Frame time.
*/
// 0x829413F8
#line 412
void SFXObj_PlayerSpeech::CheckForNotifySpeech(float t)
{
    if (mpPlayerState->GetSkaterMainCastContext() != kSPCHSK8_Main_Cast_Context_07_Gonz)
        return;

    mNotifyTime += t;
    if (mNotifyTime < GlobalAttributesSingleton::Get().aud_mc_speechtuning_default->GonzRepeatTime())
        return;

    const float distance = mpPhysicsCtrl->GetDistance();
    if (distance > 0.0f && distance < GlobalAttributesSingleton::Get().aud_mc_speechtuning_default->GonzGalleryDistance())
    {
        EmitterSystem *emitterSystem = AudioSystemSingleton::Get().GetEmitterSystem();
        if (emitterSystem != NULL)
        {
            float notifyDistance = 0.0f;
            if (emitterSystem->CheckForNotification(eNotifyType_GonzGallery, notifyDistance) == eNotifyType_GonzGallery)
                Sk8SpeechSystemSingleton::Get().PlayMainCastSpeech(kSPCHSK8_EventID_P650_Gonz_Gallery, kSPCHSK8_Main_Cast_Context_07_Gonz, kSPCHSK8_Invalid_Char_ID_Context, kSPCHSK8_Invalid_ShopTalklevel_Context, false);
        }
    }

    mNotifyTime = 0.0f;
}

} // namespace Audio
} // namespace Sk8
