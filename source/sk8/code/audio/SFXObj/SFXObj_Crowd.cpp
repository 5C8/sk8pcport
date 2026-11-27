// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::SFXObj_Crowd: the sound of a crowd watching the skater: its ambience (murmur) and its
/// behaviour (cheers, ohhs, applause and boos), whose intensity follows the score envelopes of the
/// crowd's aud_crowds attributes.

#include "sfxobj_crowd.hpp"

#include <stdarg.h>
#include <stdio.h>
#include <new>

#include "audio/audiosystem.h"
#include "audio/microphone.hpp"
#include "audio/SFXCTL/sfxctl_crowd.hpp"
#include "audio/sk8_aems_crowds.h"
#include "audio/StateManager/statemgr_crowd.hpp"
#include "audio/States/state_crowd.hpp"
#include "debug/debugoverlay.h"
#include "rw/audio/core/system.h"
#include "rw/math/vpu.h"
#include "scaffold/core/memory/memcategories.h"
#include "xcore/impl/print.h"

namespace Sk8 {
namespace Audio {

typedef SingletonHolder<AudioSystem, DynamicMemorySingletonTypeTraits<AudioSystem> > AudioSystemSingleton;
typedef SingletonHolder<MicrophoneMan, DynamicMemorySingletonTypeTraits<MicrophoneMan> > MicrophoneManSingleton;
typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > DebugOverlaySingleton;

/// aud_crowds attribute keys (Attrib hash of the attribute name) the crowd tunes its volumes with.
#define SFXOBJ_CROWD_KEY_MASTER_VOLUME  0x05B6A504C779692Cull   // "master_volume"
#define SFXOBJ_CROWD_KEY_WET_VOLUME     0xE63495A293838642ull   // "wet_volume"
#define SFXOBJ_CROWD_KEY_DRY_VOLUME     0xC4D70B8F313D7F8Dull   // "dry_volume"
#define SFXOBJ_CROWD_KEY_MURMUR_VOLUME  0x35DC566DC649D77Eull   // "murmur_volume"
#define SFXOBJ_CROWD_KEY_CHEER_VOLUME   0x68CC0EBFC0024609ull   // "cheer_volume"

enum
{
    kCrowdFullLevel = 0x7FFF,           ///< full Csis volume
    kCrowdPitchUnity = 0x1000,          ///< Csis pitch that leaves a sample unchanged
    kCrowdLopassOpen = 24000,           ///< initial low-pass frequency (open)
    kCrowdPodPitchStep = 230,           ///< pitch added per crowd pod after the first
    kCrowdSmallGroup = 4,               ///< crowds smaller than this are group size 0
    kCrowdMediumGroup = 8,              ///< crowds smaller than this are group size 1, larger 2
    kCrowdVenueStreet = 1,
    kCrowdVenueArena = 7,
    kCrowdMaxDistance = 1000,           ///< distance to the listener the behaviour is told at most
    kCrowdOverlayFrames = 1000,         ///< frames a crowd debug overlay message shows
    kCrowdSizeOverlayFrames = 3000
};

SndBase::TypeInfo SFXObj_Crowd::s_TypeInfo = { 458752, "SFXObj_Crowd", &SndBase::s_TypeInfo, SFXObj_Crowd::CreateObject };
static cVarBoolRef kIgnoreNicotine("Audio_Crowds", "kIgnoreNicotine", "Ignore Nicotine Levels", false, NULL);
static cVarBoolRef kEnableCrowdOverlays("Audio_Crowds", "kEnableCrowdOverlays", "Enable Crowd Overlays", false, NULL);

/**
  \brief Prints a message in the world (debug overlay) at a position when kEnableCrowdOverlays is
         set, at most once per numFrames frames (45 frames per second) unless forced.
  \param position    World position of the message.
  \param numFrames   How long the message shows, and the minimum time between messages.
  \param forcePrint  Print even when the last message is more recent.
  \param format      printf format of the message.
*/
// 0x829460E8
void CrowdOverlayPrint3D(rw::math::vpu::Vector3 position, int numFrames, bool forcePrint, const char *format, ...)
{
    static double sLastOverlayPrint2DTime;
    static char msgbuf[512];

    if (!kEnableCrowdOverlays)
        return;

    const double now = rw::audio::core::System::GetInstance()->GetTime();
    if (!forcePrint && now - sLastOverlayPrint2DTime < static_cast<float>(numFrames) * (1.0f / 45.0f))
        return;

    sLastOverlayPrint2DTime = rw::audio::core::System::GetInstance()->GetTime();

    va_list val;
    va_start(val, format);
    if (format != NULL)
        vsprintf(msgbuf, format, val);

    DebugOverlaySingleton::Get().DrawText3DPersistent(position, 1000.0f, xcore::tRGBA::kBlue, numFrames, "%s", msgbuf);
}

// 0x829217E0
SndBase::TypeInfo *SFXObj_Crowd::GetTypeInfo() const
{
    return &SFXObj_Crowd::s_TypeInfo;
}

// 0x829217F0
const char *SFXObj_Crowd::GetTypeName() const
{
    return SFXObj_Crowd::s_TypeInfo.typeName;
}

/**
  \brief Creates a crowd sound object.
  \param allocator  Non-zero: allocate from the default allocator; zero: from the audio memory category.
  \return           The new object, or NULL when out of memory.
*/
// 0x82928958
SndBase *SFXObj_Crowd::CreateObject(unsigned int allocator)
{
    if (allocator == 0)
    {
        SFXObj_Crowd *crowd = new (kMemCategory_Audio, "SFXObj_Crowd", EA::Allocator::MEM_PERM) SFXObj_Crowd;
        if (crowd != NULL)
            return crowd;
    }
    else
    {
        const char *name = s_TypeInfo.typeName;
        void *memory = EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(sizeof(SFXObj_Crowd), name, EA::Allocator::MEM_PERM);
        if (memory != NULL)
            return new (memory) SFXObj_Crowd;
    }

    return NULL;
}

/**
  \brief A quiet crowd with ambience and behaviour enabled, no scores yet and default sound
         parameters (unit pitch, open low pass, street venue size).
*/
// 0x82921808
SFXObj_Crowd::SFXObj_Crowd()
    : mpCrowdState(NULL)
    , mEnableAmbience(true)
    , mEnableBehaviour(true)
    , mpCrowdBehaviour(NULL)
    , mpCrowdAmbience(NULL)
    , mPreviousScore(0)
    , mPreviousWipedOutScore(0)
    , mPreviousScoreTime(0.0)
    , mLastScore(0)
    , mLastWipedOutScore(0)
    , mLastScoreTime(0.0)
    , mQuiet(true)
    , mSkaterID(0)
    , mPodID(0)
    , mArenaVolumeMult(1.0f)
    , mbWasCheer(false)
    , mbWasOhh(false)
    , mCheerIntensity(0)
{
    crowd_ambience_volume = 0;
    common_parms_Volume = 0;
    common_parms_Azimuth = 0;
    common_parms_Pitch = kCrowdPitchUnity;
    common_parms_DryVolume = 0;
    common_parms_WetVolume = 0;
    common_parms_Lopass = kCrowdLopassOpen;
    common_parms_Hipass = 0;
    Speed = 0;
    intensity = 0;
    cheer = 0;
    ohh = 0;
    pC_cheer_volume = 0;
    pC_ohh_volume = 0;
    nPC_cheer_volume = 0;
    nPC_ohh_volume = 0;
    skater = 0;
    anticipation_Start = 0;
    anticipation_Stop = 0;
    anticipation_Volume = 0;
    applause_Volume = 0;
    negative_reax = 0;
    distance = 0;
    venueSize = kCrowdVenueArena;
}

// 0x82954240
SFXObj_Crowd::~SFXObj_Crowd()
{
    StopCrowd();
}

// 0x82946278
void SFXObj_Crowd::Destroy()
{
    StopCrowd();
}

// 0x82921958
void SFXObj_Crowd::Detach()
{
    Destroy();
}

// 0x82921970
CSTATE_Crowd *SFXObj_Crowd::GetCrowdState()
{
    return mpCrowdState;
}

/**
  \brief The controller slot for Index: the crowd position controller is slot 0.
*/
// 0x82921980
int SFXObj_Crowd::GetController(int Index)
{
    return (Index == 0) ? 0 : -1;
}

/**
  \brief Takes psfxctl as the crowd position controller when it is controller 0.
*/
// 0x82921990
void SFXObj_Crowd::AttachController(SFXCTL *psfxctl)
{
    if (psfxctl->GetSFX_ID() == 0)
        mpSFXCTLPosition = static_cast<SFXCTL_3DCrowdPos *>(psfxctl);
}

// 0x829219B0
void SFXObj_Crowd::SetupSFX(CSTATE_Base *StateBase)
{
    SndBase::SetupSFX(StateBase);
    mpCrowdState = static_cast<CSTATE_Crowd *>(m_pStateBase);
}

/**
  \brief Switches the mixer output on, points the position controller at the crowd's position and
         starts the crowd sounds.
*/
// 0x829542B0
void SFXObj_Crowd::InitSFX()
{
    SndBase::InitSFX();

    if (mpCrowdState != NULL)
    {
        mpSFXCTLPosition->AssignPositionVector(mpCrowdState->GetPositionPtr());
        StartCrowd();
    }
}

// 0x829219F8
void SFXObj_Crowd::SetPodID(int id)
{
    mPodID = id;
}

/**
  \brief The crowd reacts to a skater's score: an ohh for a wipe-out, else a cheer for a score.
  \param skaterID       The skater (0 is the player).
  \param score          The trick score.
  \param wipedOutScore  The score lost in a wipe-out (0 when the skater landed).
  \param scaledScore    The score scaled to the cheer intensity (0..1000).
*/
// 0x82954348
void SFXObj_Crowd::PlayCrowdSound(int skaterID, int score, int wipedOutScore, int scaledScore)
{
    mSkaterID = skaterID;

    if (wipedOutScore > 0)
    {
        PlayOhh(1, wipedOutScore);
        mbWasOhh = true;
    }
    else if (score > 0)
    {
        PlayCheer(score, 1, scaledScore);
        mCheerIntensity = scaledScore;
        mbWasCheer = true;
    }
}

// 0x82921A08
void SFXObj_Crowd::UpdateParams(float t)
{
}

/**
  \brief Updates the crowd while its state is attached: the behaviour follows the watched skater
         (its intensity envelopes and its distance to the listener; an arena crowd sits at the
         listener), then the ambience is updated.
*/
// 0x82956968
void SFXObj_Crowd::ProcessUpdate()
{
    using namespace rw::math::vpu;

    if (mpCrowdState == NULL || !mpCrowdState->IsAttached())
        return;

    // A quiet crowd stops following its skater.
    if (mQuiet && mSkaterID >= 0 && mpCrowdState->GetCrowdSize() > 0)
        mSkaterID = -1;

    Vector3 crowdPos(0.0f, 0.0f, 0.0f);
    crowdPos = *mpCrowdState->GetPositionPtr();

    if (mSkaterID >= 0)
    {
        Vector3 listenerPos = MicrophoneManSingleton::Get().GetMicrophone(eMIC_CAMERA).Get3dCurPosition();

        float listenerDistance = Magnitude(listenerPos - crowdPos);
        if (listenerDistance > (float)kCrowdMaxDistance)
            listenerDistance = (float)kCrowdMaxDistance;
        else if (listenerDistance < 0.0f)
            listenerDistance = 0.0f;
        distance = (int)listenerDistance;

        if (mpCrowdState->GetCrowdType() == eArenaCrowd)
            mpCrowdState->SetPosition(listenerPos);

        UpdateEnvelopeValues();
        HandleBehaviour();
    }

    HandleAmbience();
}

/**
  \brief Whether every enabled crowd sound exists.
*/
// 0x82921A10
bool SFXObj_Crowd::CrowdStarted()
{
    return (mpCrowdAmbience != NULL || !mEnableAmbience) && (mpCrowdBehaviour != NULL || !mEnableBehaviour);
}

/**
  \brief Starts the crowd of an attached crowd state: selects its tuning (aud_crowds), derives its
         group and venue size (an arena crowd also fades its ambience in) and creates the ambience
         (not for small crowds) and behaviour sounds.
*/
// 0x82946280
void SFXObj_Crowd::StartCrowd()
{
    if (mpCrowdState == NULL || !mpCrowdState->IsAttached() || mpCrowdState->GetCrowdType() == eNoCrowd)
        return;

    if (mpCrowdState->GetCrowdType() == eSmallCrowd)
        mEnableAmbience = false;

    CrowdOverlayPrint3D(*mpCrowdState->GetPositionPtr(), kCrowdSizeOverlayFrames, true, "size = %d", mpCrowdState->GetCrowdSize());
    mAttribCrowds.Change(mpCrowdState->GetCrowdTuningKey());

    int crowdSize = mpCrowdState->GetCrowdSize();
    if (crowdSize > 0)
    {
        if (crowdSize < kCrowdSmallGroup)
            crowd_group_size = 0;
        else if (crowdSize < kCrowdMediumGroup)
            crowd_group_size = 1;
        else
            crowd_group_size = 2;
    }

    venueSize = kCrowdVenueStreet;
    if (mpCrowdState != NULL && mpCrowdState->GetCrowdType() == eArenaCrowd)
    {
        mArenaVolumeMult = 0.0f;
        venueSize = kCrowdVenueArena;
    }

    if (mpCrowdAmbience == NULL && mEnableAmbience)
    {
        mpCrowdAmbience = new Csis::C_crowd_ambience(0, GetAzimuth(common_parms_Azimuth), GetScaledPitch(common_parms_Pitch), common_parms_DryVolume,
                                                     common_parms_WetVolume, common_parms_Lopass, common_parms_Hipass, Speed, crowd_ambience_volume,
                                                     intensity, venueSize, 0, 0);
    }

    if (mpCrowdBehaviour == NULL && mEnableBehaviour)
    {
        mpCrowdBehaviour = new Csis::C_crowd_behaviour(0, GetAzimuth(common_parms_Azimuth), GetScaledPitch(common_parms_Pitch), common_parms_DryVolume,
                                                       common_parms_WetVolume, common_parms_Lopass, common_parms_Hipass, Speed, intensity, cheer, ohh,
                                                       pC_cheer_volume, pC_ohh_volume, nPC_cheer_volume, nPC_ohh_volume, skater, anticipation_Start,
                                                       anticipation_Stop, anticipation_Volume, applause_Volume, negative_reax, venueSize,
                                                       neg_reax_volume, distance, crowd_group_size, 0, 0);
    }
}

/**
  \brief Deletes the crowd sounds and clears the crowd state's challenge.
*/
// 0x82928A40
void SFXObj_Crowd::StopCrowd()
{
    if (mpCrowdBehaviour != NULL)
    {
        delete mpCrowdBehaviour;
        mpCrowdBehaviour = NULL;
    }

    if (mpCrowdAmbience != NULL)
    {
        delete mpCrowdAmbience;
        mpCrowdAmbience = NULL;
    }

    if (mpCrowdState != NULL)
        mpCrowdState->SetChallengeKey(0);
}

/**
  \brief Updates the crowd intensity from the score envelopes (CalcIntensity); a negative
         intensity (the reaction is over) makes the crowd quiet.
*/
// 0x829543F0
void SFXObj_Crowd::UpdateEnvelopeValues()
{
    static double sLastPrintTime;

    if (mQuiet)
        return;

    int newintensity = (int)CalcIntensity();
    mQuiet = newintensity < 0.0f;

    if (newintensity != intensity)
    {
        double now = rw::audio::core::System::GetInstance()->GetTime();
        if (sLastPrintTime + 0.5 < now)
        {
            sLastPrintTime = now;
#line 420
            XCORE_PRINT("AudioCrowds", "[CROWDS] %.2f:   intensity = %d\n", (float)now, newintensity);
        }

        if (newintensity < 0)
            newintensity = 0;
        intensity = newintensity;
    }
}

/**
  \brief Updates the ambience: tuned volumes, the mixer's volume, azimuth and pitch (unless
         kIgnoreNicotine), the arena fade-in, the cheer intensity and the cheer/ohh triggers.
*/
// 0x82946640
void SFXObj_Crowd::HandleAmbience()
{
    static double sLastPrintTime;

    if (mpCrowdAmbience == NULL)
        return;

    int volume_common = TuneFromAttribulator(SFXOBJ_CROWD_KEY_MASTER_VOLUME, 32767.0f, common_parms_Volume);
    int wetVolume = TuneFromAttribulator(SFXOBJ_CROWD_KEY_WET_VOLUME, 32767.0f, common_parms_WetVolume);
    int dryVolume = TuneFromAttribulator(SFXOBJ_CROWD_KEY_DRY_VOLUME, 32767.0f, common_parms_DryVolume);
    int murmurVolume = TuneFromAttribulator(SFXOBJ_CROWD_KEY_MURMUR_VOLUME, 32767.0f, crowd_ambience_volume);

    int volume = volume_common;
    if (!kIgnoreNicotine)
        volume = GetScaledVolume(volume_common);
    int azimuth = GetAzimuth(common_parms_Azimuth);
    int pitch;
    if (kIgnoreNicotine)
        pitch = common_parms_Pitch;
    else
        pitch = GetScaledPitch(common_parms_Pitch);

    double now = rw::audio::core::System::GetInstance()->GetTime();
    if (sLastPrintTime + 0.5 < now)
    {
        sLastPrintTime = now;
#line 454
        XCORE_PRINT("AudioCrowds", "[CROWDS] %.2f HandleAmbience: skaterID=%d, volume=%d, distance=%d, azimuth=%d\n", (float)now, mSkaterID, volume,
                    distance, azimuth);
    }

    if (mpCrowdState->GetCrowdType() == eArenaCrowd)
    {
        // An arena crowd fades in.
        mpCrowdAmbience->SetCommon_parms_Volume((int)(volume * mArenaVolumeMult));
        if (mArenaVolumeMult < 1.0f)
            mArenaVolumeMult = mArenaVolumeMult + 0.005;
    }
    else
    {
        mpCrowdAmbience->SetCommon_parms_Volume(volume);
    }

    mpCrowdAmbience->SetCommon_parms_WetVolume(wetVolume);
    mpCrowdAmbience->SetCommon_parms_DryVolume(dryVolume);
    mpCrowdAmbience->SetCommon_parms_Azimuth(azimuth);
    mpCrowdAmbience->SetCommon_parms_Pitch(pitch);
    mpCrowdAmbience->SetCommon_parms_Hipass(common_parms_Hipass);
    mpCrowdAmbience->SetCommon_parms_Lopass(common_parms_Lopass);
    mpCrowdAmbience->SetIntensity(mCheerIntensity);

    // The ohh and cheer triggers last one update.
    if (mbWasOhh)
    {
        mpCrowdAmbience->SetOhh(1);
        mbWasOhh = false;
    }
    else
    {
        mpCrowdAmbience->SetOhh(0);
    }

    if (mbWasCheer)
    {
        mpCrowdAmbience->SetCheer(1);
        mbWasCheer = false;
    }
    else
    {
        mpCrowdAmbience->SetCheer(0);
    }

    mpCrowdAmbience->SetCrowd_ambience_volume(murmurVolume);
    mpCrowdAmbience->CommitMemberData();
}

/**
  \brief Updates the behaviour: tuned volumes, the mixer's volume, azimuth and pitch (each crowd
         pod a little higher), the player's or the other skaters' cheer and ohh volumes, the
         distance and venue size; the cheer, ohh and boo triggers are reset after each commit.
*/
// 0x82946B40
void SFXObj_Crowd::HandleBehaviour()
{
    static bool resetTriggers = true;
    static double sLastPrintTime;

    if (mpCrowdBehaviour == NULL)
        return;

    // Binary bug, kept: the applause and every cheer and ohh volume are tuned by cheer_volume.
    int volume_common = TuneFromAttribulator(SFXOBJ_CROWD_KEY_MASTER_VOLUME, 32767.0f, common_parms_Volume);
    int applauseVolume = TuneFromAttribulator(SFXOBJ_CROWD_KEY_CHEER_VOLUME, 32767.0f, applause_Volume);
    int pcCheerVolume = TuneFromAttribulator(SFXOBJ_CROWD_KEY_CHEER_VOLUME, 32767.0f, pC_cheer_volume);
    int npcCheerVolume = TuneFromAttribulator(SFXOBJ_CROWD_KEY_CHEER_VOLUME, 32767.0f, nPC_cheer_volume);
    int pcOhhVolume = TuneFromAttribulator(SFXOBJ_CROWD_KEY_CHEER_VOLUME, 32767.0f, pC_ohh_volume);
    int npcOhhVolume = TuneFromAttribulator(SFXOBJ_CROWD_KEY_CHEER_VOLUME, 32767.0f, nPC_ohh_volume);
    int wetVolume = TuneFromAttribulator(SFXOBJ_CROWD_KEY_WET_VOLUME, 32767.0f, common_parms_WetVolume);
    int dryVolume = TuneFromAttribulator(SFXOBJ_CROWD_KEY_DRY_VOLUME, 32767.0f, common_parms_DryVolume);

    int volume = volume_common;
    if (!kIgnoreNicotine)
        volume = GetScaledVolume(volume_common);
    int azimuth = GetAzimuth(common_parms_Azimuth);
    int scaledPitch = (mPodID - 1) * kCrowdPodPitchStep + common_parms_Pitch;
    if (!kIgnoreNicotine)
        scaledPitch = GetScaledPitch(scaledPitch);

    mpCrowdBehaviour->SetCommon_parms_Volume(volume);
    mpCrowdBehaviour->SetCommon_parms_WetVolume(wetVolume);
    mpCrowdBehaviour->SetCommon_parms_DryVolume(dryVolume);
    mpCrowdBehaviour->SetCommon_parms_Hipass(common_parms_Hipass);
    mpCrowdBehaviour->SetCommon_parms_Lopass(common_parms_Lopass);
    mpCrowdBehaviour->SetCommon_parms_Azimuth(azimuth);
    mpCrowdBehaviour->SetCommon_parms_Pitch(scaledPitch);

    // Skater 0 is the player: only its own (PC) or only the other skaters' (NPC) volumes sound.
    int npc = (mSkaterID != 0);
    int player = (mSkaterID == 0);
    mpCrowdBehaviour->SetSkater(npc);
    mpCrowdBehaviour->SetNPC_ohh_volume(npc * npcOhhVolume);
    mpCrowdBehaviour->SetNPC_cheer_volume(npc * npcCheerVolume);
    mpCrowdBehaviour->SetPC_ohh_volume(player * pcOhhVolume);
    mpCrowdBehaviour->SetPC_cheer_volume(player * pcCheerVolume);
    mpCrowdBehaviour->SetApplause_Volume(applauseVolume);
    mpCrowdBehaviour->SetDistance(distance);
    mpCrowdBehaviour->SetVenue_Size(venueSize);

    double now = rw::audio::core::System::GetInstance()->GetTime();
    if (sLastPrintTime + 0.5 < now)
    {
        sLastPrintTime = now;
#line 566
        XCORE_PRINT("AudioCrowds", "[CROWDS] %.2f HandleBehaviour: skaterID=%d, volume=%d, distance=%d, azimuth=%d\n", (float)now, mSkaterID, volume,
                    distance, azimuth);
    }

    mpCrowdBehaviour->CommitMemberData();

    if (resetTriggers)
    {
        mpCrowdBehaviour->SetOhh(0);
        mpCrowdBehaviour->SetCheer(0);
        mpCrowdBehaviour->SetNegative_reax(0);
    }
}

/**
  \brief Starts a cheer: remembers the score (the previous one moves back) and triggers the
         behaviour's cheer at the score's intensity.
  \param score        The trick score.
  \param cheer        Not used.
  \param scaledScore  The score scaled to the cheer intensity (0..1000).
*/
// 0x82947190
void SFXObj_Crowd::PlayCheer(int score, int cheer, int scaledScore)
{
    if (mpCrowdBehaviour == NULL)
        return;

#line 597
    XCORE_PRINT("AudioCrowds", "[CROWDS] %.2f PlayCheer: skaterID=%d, score %d, scaledScore %d\n", (float)rw::audio::core::System::GetInstance()->GetTime(),
                mSkaterID, score, scaledScore);
    // Binary bug, kept: the crowd size is passed first, so the message shows it as the skater id.
    CrowdOverlayPrint3D(*mpCrowdState->GetPositionPtr(), kCrowdOverlayFrames, true, "Cheering! for skaterID %d, score %d (raw %d)", mpCrowdState->GetCrowdSize(),
                        mSkaterID, scaledScore, score);

    mPreviousScoreTime = mLastScoreTime;
    mPreviousScore = mLastScore;
    mPreviousWipedOutScore = mLastWipedOutScore;
    mLastScore = scaledScore;
    mQuiet = false;
    mLastWipedOutScore = 0;
    mLastScoreTime = rw::audio::core::System::GetInstance()->GetTime();

    mpCrowdBehaviour->SetIntensity(scaledScore);
    mpCrowdBehaviour->SetCheer(1);

    CSTATEMGR_Crowd *crowdManager = static_cast<CSTATEMGR_Crowd *>(AudioSystemSingleton::Get().GetStateManager(eMM_CROWD));
    mpCrowdBehaviour->SetSmall_cample_count(crowdManager->GetSmallCrowdCounter());
    mpCrowdBehaviour->SetLarge_sample_count(crowdManager->GetLargeCrowdCounter());
    mpCrowdBehaviour->CommitMemberData();
}

/**
  \brief Starts an ohh for a wipe-out.
  \param ohh            Not used.
  \param wipedOutScore  The score lost in the wipe-out.
*/
// 0x829473C8
void SFXObj_Crowd::PlayOhh(int ohh, int wipedOutScore)
{
    if (mpCrowdBehaviour == NULL)
        return;

#line 680
    XCORE_PRINT("AudioCrowds", "[CROWDS] %.2f:  PlayOhh skaterID=%d wipedOutScore=%d \n", (float)rw::audio::core::System::GetInstance()->GetTime(), mSkaterID,
                wipedOutScore);
    mQuiet = false;
    // Binary bug, kept: the crowd size is passed first, so the message shows it as the skater id.
    CrowdOverlayPrint3D(*mpCrowdState->GetPositionPtr(), kCrowdOverlayFrames, true, "Ohh! for skaterID %d, wipedOutScore %d", mpCrowdState->GetCrowdSize(),
                        mSkaterID, wipedOutScore);

    mLastWipedOutScore = wipedOutScore;
    mpCrowdBehaviour->SetOhh(1);

    CSTATEMGR_Crowd *crowdManager = static_cast<CSTATEMGR_Crowd *>(AudioSystemSingleton::Get().GetStateManager(eMM_CROWD));
    mpCrowdBehaviour->SetSmall_cample_count(crowdManager->GetSmallCrowdCounter());
    mpCrowdBehaviour->SetLarge_sample_count(crowdManager->GetLargeCrowdCounter());
    mpCrowdBehaviour->CommitMemberData();
}

/**
  \brief Starts a negative reaction (boos).
  \param reax  The reaction (only printed).
*/
// 0x82947590
void SFXObj_Crowd::PlayNegativeReax(int reax)
{
    static double sLastPrintTime;

    if (mpCrowdBehaviour == NULL)
        return;

    double now = rw::audio::core::System::GetInstance()->GetTime();
    if (sLastPrintTime + 0.5 < now)
    {
        sLastPrintTime = now;
#line 716
        XCORE_PRINT("AudioCrowds", "[CROWDS] %.2f:  PlayNegativeReax: skaterID=%d, reax=%d\n", (float)now, mSkaterID, reax);
    }

    // Binary bug, kept: the crowd size is passed first, so the message shows it as the skater id.
    CrowdOverlayPrint3D(*mpCrowdState->GetPositionPtr(), kCrowdOverlayFrames, true, "Boo! for skaterID %d", mpCrowdState->GetCrowdSize(), mSkaterID);

    mpCrowdBehaviour->SetNegative_reax(1);
    mpCrowdBehaviour->CommitMemberData();
}

// 0x82928AE0
EnvelopeInterpolator::EnvelopeInterpolator(Attrib::TAttrib<Sk8::PointNegGraphData4> envelopes)
    : mEnvelopes(envelopes)
{
}

/**
  \brief The intensity at time x after a score y: interpolates between the envelopes of the
         nearest lower and higher scores.
  \param y             The score.
  \param x             Time since the score.
  \param outIntensity  Receives the intensity.
  \return              Whether x lies inside either envelope.
*/
// 0x829476B0
bool EnvelopeInterpolator::GetInterpolatedValue(float y, float x, float &outIntensity)
{
    float skew = 0.0f;
    int lowerEnvelope = -1;
    int higherEnvelope = -1;
    FindNearestEnvelopes(y, lowerEnvelope, higherEnvelope, skew);

    Sk8::PointNegGraphData4 lowerEnvData = mEnvelopes.Get(lowerEnvelope);
    Sk8::PointNegGraphData4 higherEnvData = mEnvelopes.Get(higherEnvelope);

    float lowerIntensity = 0.0f;
    float higherIntensity = 0.0f;
    bool outOfRange = true;
    if (GetEnvelopeValue(lowerEnvData, x, lowerIntensity))
        outOfRange = false;
    if (GetEnvelopeValue(higherEnvData, x, higherIntensity))
        outOfRange = false;

    outIntensity = (higherIntensity - lowerIntensity) * skew + lowerIntensity;
    return !outOfRange;
}

/**
  \brief The value of an envelope (4 points) at a time.
  \param envData   The envelope.
  \param inTime    The time.
  \param outValue  Receives the value; the last point's value when inTime is outside the envelope.
  \return          Whether inTime is inside the envelope.
*/
// 0x82921B60
bool EnvelopeInterpolator::GetEnvelopeValue(Sk8::PointNegGraphData4 &envData, float inTime, float &outValue)
{
    for (int i = 0; i < Sk8::PointNegGraphData4::kNumPoints - 1; ++i)
    {
        float start = envData.x[i];
        float end = envData.x[i + 1];
        if (inTime >= start && inTime < end)
        {
            // Binary bug, kept: the segment's slope is multiplied by the normalised position in the
            // segment (not by the time since the segment's start).
            float position = (inTime - start) / (end - start);
            outValue = (envData.y[i + 1] - envData.y[i]) / (envData.x[i + 1] - envData.x[i]) * position + envData.y[i];
            return true;
        }
    }

    outValue = envData.y[Sk8::PointNegGraphData4::kNumPoints - 1];
    return false;
}

/**
  \brief Finds the envelopes of the nearest score below score and of the nearest one at or above
         it (each envelope's score is its max_y), and where score lies between them.
  \param score           The score.
  \param lowerEnvelope   Receives the lower envelope's index, or -1.
  \param higherEnvelope  Receives the higher envelope's index, or -1.
  \param skew            Receives the position of score between the two scores (0..1).
*/
// 0x82928B38
void EnvelopeInterpolator::FindNearestEnvelopes(float score, int &lowerEnvelope, int &higherEnvelope, float &skew)
{
    higherEnvelope = -1;
    lowerEnvelope = -1;
    skew = 1.0f;

    float lowerScore = 0.0f;
    float higherScore = 1000.0f;
    for (unsigned int i = 0; i < mEnvelopes.GetLength(); ++i)
    {
        Sk8::PointNegGraphData4 envelope = mEnvelopes.Get(i);
        if (envelope.max_y < score && envelope.max_y > lowerScore)
        {
            lowerScore = envelope.max_y;
            lowerEnvelope = i;
        }
        else if (envelope.max_y >= score && envelope.max_y < higherScore)
        {
            higherScore = envelope.max_y;
            higherEnvelope = i;
        }
    }

    skew = (score - lowerScore) / (higherScore - lowerScore);
}

/**
  \brief The ohh intensity at a time after a wipe-out (aud_crowds ohh_intensity_envelope).
  \param score      The score lost in the wipe-out.
  \param time       Time since the wipe-out.
  \param intensity  Receives the intensity.
  \return           Whether the time is inside the envelopes.
*/
// 0x829478A0
bool SFXObj_Crowd::CalcOhhIntensityForScore(float score, double time, float &intensity)
{
    Attrib::TAttrib<Sk8::PointNegGraphData4> envelopeData;
    mAttribCrowds.ohh_intensity_envelope(envelopeData);
    EnvelopeInterpolator interpolator(envelopeData);
    return interpolator.GetInterpolatedValue(score, (float)time, intensity);
}

/**
  \brief The cheer intensity at a time after a score (aud_crowds cheer_intensity_envelope).
  \param score      The scaled score.
  \param time       Time since the score.
  \param intensity  Receives the intensity.
  \return           Whether the time is inside the envelopes.
*/
// 0x82947978
bool SFXObj_Crowd::CalcCheerIntensityForScore(float score, double time, float &intensity)
{
    Attrib::TAttrib<Sk8::PointNegGraphData4> envelopeData;
    mAttribCrowds.cheer_intensity_envelope(envelopeData);
    EnvelopeInterpolator interpolator(envelopeData);
    return interpolator.GetInterpolatedValue(score, (float)time, intensity);
}

/**
  \brief The crowd intensity now: of the last wipe-out's ohh, else the larger of the previous and
         the last score's cheer. -1 when the reaction is over, 0 before it starts.
*/
// 0x82947A50
float SFXObj_Crowd::CalcIntensity()
{
    float currentIntensity = -1.0f;
    float previousIntensity = -1.0f;
    double now = rw::audio::core::System::GetInstance()->GetTime();

    if (mLastWipedOutScore > 0)
    {
        if (!CalcOhhIntensityForScore((float)mLastWipedOutScore, now - mLastScoreTime, currentIntensity))
        {
            if (now > mLastScoreTime)
                return -1.0f;
            return 0.0f;
        }
    }
    else
    {
        if (mLastScoreTime <= 0.0)
            return -1.0f;

        if (!CalcCheerIntensityForScore((float)mPreviousScore, now - mPreviousScoreTime, previousIntensity))
            previousIntensity = -1.0f;

        if (!CalcCheerIntensityForScore((float)mLastScore, now - mLastScoreTime, currentIntensity))
        {
            if (now > mLastScoreTime)
                currentIntensity = -1.0f;
            else
                currentIntensity = 0.0f;
        }
    }

    if (previousIntensity > currentIntensity)
        return previousIntensity;
    return currentIntensity;
}

} // namespace Audio
} // namespace Sk8
