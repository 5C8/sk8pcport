// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8SpeechSystem: the game's speech system (main cast, living world, cameraman, announcer, NIS speech).

#ifndef AUDIO_SK8SPEECHSYSTEM_H
#define AUDIO_SK8SPEECHSYSTEM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "bufferutil.hpp"
#include "pedestrianaudio.hpp"
#include "speechsystem.h"
#include "audio/music/musictasks.h"
#include "generated/attribsys/classes/aud_an_speechtuning.h"
#include "generated/attribsys/classes/aud_cm_speechtuning.h"
#include "generated/attribsys/classes/aud_lw_speechtuning.h"
#include "generated/attribsys/classes/aud_mc_speechtuning.h"

namespace xcore {

class BigFile;

} // namespace xcore

namespace Sk8 {
namespace Audio {

class CSTATEMGR_Pedestrian;
class CSTATEMGR_Player;

/// A pedestrian's speech identity: pedestrian id plus the living world speech character type,
/// character id and pro id contexts (kept in SmallBuffer<PedestrianSpeechIdent> buffers).
class PedestrianSpeechIdent
{
public:
    unsigned int pedestrianId;
    SPCHLWType_CharType_Context charType;
    SPCHLWType_Char_ID_Context charId;
    SPCHLWType_Pro_ID_ proId;

    // The constructors and operator== overloads are in source order (PDB lines 191/199, 212).
    // 0x828B8FF8
    PedestrianSpeechIdent()
    : pedestrianId(0),
      charType(kSPCHLW_Invalid_CharType_Context),
      charId(kSPCHLW_Invalid_Char_ID_Context),
      proId(kSPCHLW_Invalid_Pro_ID_)
    {
    }

    // Assigned in the body: the binary stores charType, charId, pedestrianId, proId in that order.
    // 0x828B9018
    PedestrianSpeechIdent(unsigned int pedid, SPCHLWType_CharType_Context chartype, SPCHLWType_Char_ID_Context charid, SPCHLWType_Pro_ID_ proid)
    {
        charType = chartype;
        charId = charid;
        pedestrianId = pedid;
        proId = proid;
    }

    /// Two idents are equal when they belong to the same pedestrian.
    // 0x828C9468
    bool operator==(const PedestrianSpeechIdent &other) const
    {
        return pedestrianId == other.pedestrianId;
    }

    bool operator==(PedestrianSpeechIdent &) const;
};

/// The tuning of the speech event playing on a channel (Sk8SpeechSystem::mCurrentTuningParams), copied
/// from the channel's tuning table entry (main cast, living world, cameraman or announcer).
struct tGernericSpeechTuningSys
{
    unsigned short eventId;
    float Delay;
    bool Interruptable;
    bool Interrupt;
    int Priority;
    bool Pan;
    bool EnforceDeadAir;
    int Importance;
    unsigned short FollowUpEvent;
    int FollowUpEventDelay;
    unsigned short InterruptEvent;
    float Frequency;

    // 0x828B8E28
    void Init()
    {
        Delay = 0.0f;
        eventId = 0;
        Frequency = 0.0f;
        Interruptable = false;
        Interrupt = false;
        Priority = 0;
        Pan = false;
        EnforceDeadAir = false;
        Importance = 0;
        FollowUpEvent = 0;
        FollowUpEventDelay = 0;
        InterruptEvent = 0;
    }

    // Each operator= copies the delay, the interrupt flags, the priority and the frequency (both capped
    // at 100) of a tuning table entry; the other fields keep their values. Source order: PDB lines 129,
    // 148, 161, 174.
    // 0x828B8E78
    tGernericSpeechTuningSys &operator=(const tMCSpeechTuning &rhs)
    {
        Delay = rhs.Delay;
        Interruptable = rhs.Interruptable;
        Interrupt = rhs.Interrupt;
        Priority = rhs.Priority > 100 ? 100 : rhs.Priority;
        Frequency = rhs.Frequency > 100.0f ? 100.0f : rhs.Frequency;
        return *this;
    }

    // 0x828B8ED8
    tGernericSpeechTuningSys &operator=(const tLWSpeechTuning &rhs)
    {
        Delay = rhs.Delay;
        Interruptable = rhs.Interruptable;
        Interrupt = rhs.Interrupt;
        Priority = rhs.Priority > 100 ? 100 : rhs.Priority;
        Frequency = rhs.Frequency > 100.0f ? 100.0f : rhs.Frequency;
        return *this;
    }

    // 0x828B8F38
    tGernericSpeechTuningSys &operator=(const tCMSpeechTuning &rhs)
    {
        Delay = rhs.Delay;
        Interruptable = rhs.Interruptable;
        Interrupt = rhs.Interrupt;
        Priority = rhs.Priority > 100 ? 100 : rhs.Priority;
        Frequency = rhs.Frequency > 100.0f ? 100.0f : rhs.Frequency;
        return *this;
    }

    // 0x828B8F98
    tGernericSpeechTuningSys &operator=(const tANSpeechTuning &rhs)
    {
        Delay = rhs.Delay;
        Interruptable = rhs.Interruptable;
        Interrupt = rhs.Interrupt;
        Priority = rhs.Priority > 100 ? 100 : rhs.Priority;
        Frequency = rhs.Frequency > 100.0f ? 100.0f : rhs.Frequency;
        return *this;
    }
};

/// The NIS (scripted scene) speech sample playing on one of the two NIS speech slots.
struct tPlayingNISSample
{
    eSk8Characters character;
    int id;
    eSpeechInstances instance;

    // 0x828B8E00
    void Reset()
    {
        character = eSk8Character_Max;
        id = -1;
        instance = eSpeechInstance_Characters;
    }
};

/// The game's speech system: plays main cast, living world (pedestrian), cameraman, announcer and NIS
/// speech events on the SpeechSystem instances, with per-channel tuning from the attribute database
/// (priorities, interrupts, frequencies), mission and scripted speech, subtitles and the HAL data tables.
class Sk8SpeechSystem : public SpeechSystem
{   friend class AudioSystem;   // AudioSystem::GetVoiceInfo hands mSpeakingSkater to the player state manager (same line: keeps the line numbers)
public:
    /// The last speech event played on a speech instance (mCachedEvents), so that the same event is not
    /// started twice (SetCachedEvent).
    struct tCachedSpeechEvent
    {
        eSk8Characters character;
        int sedEventId;
        int param;

        // The constructors and operator== overloads are in source order (PDB lines 458/465, 476).
        // 0x828CCA90
        tCachedSpeechEvent()
        : character(eSk8Character_Unknown),
          sedEventId(0),
          param(0)
        {
        }

        // 0x828B90B0
        tCachedSpeechEvent(eSk8Characters charac, int event, int parm)
        : character(charac),
          sedEventId(event),
          param(parm)
        {
        }

        // 0x828B90C8
        void Reset()
        {
            sedEventId = 0;
            character = eSk8Character_Unknown;
            param = 0;
        }

        bool operator==(const Sk8SpeechSystem::tCachedSpeechEvent &) const;

        /// Same character and event (the parameter is not compared).
        // 0x828B90E8
        bool operator==(Sk8SpeechSystem::tCachedSpeechEvent &other) const
        {
            return character == other.character && sedEventId == other.sedEventId;
        }
    };

private:
    tGernericSpeechTuningSys mCurrentTuningParams[3];
    Attrib::Gen::aud_lw_speechtuning mLWSpeechAttrib;
    Attrib::Gen::aud_mc_speechtuning mMCSpeechAttrib;
    Attrib::Gen::aud_cm_speechtuning mCMSpeechAttrib;
    Attrib::Gen::aud_an_speechtuning mANSpeechAttrib;
    eMissionSpeechStatus mMissionSpeechStatus;
    eSk8Characters mMissionSpeechCharacter;
    int mMissionSpeechId;
    eSk8Characters mScriptedMissionSpeechCharacter;
    int mScriptedMissionSpeechId;
    unsigned int mPedestrianSpeechId;
    int mSpeakingPedestrianVolume;
    int mSpeakingSkater;
    xcore::BigFile *mpNISBigFile;
    NISSample *pNISSamples;
    int mNumNISSamples;
    char *pResidentData;
    bool mbError;
    bool mInterrupting;
    eSk8Characters mInterruptingCharacter;
    int mInterruptingId;
    bool mbPhotoChallengeTried;
    xcore::BigFile *mpMainCastBigFile;
    xcore::BigFile *mpLivingWorldBigFile;
    xcore::BigFile *mpCameraManBigFile;
    xcore::BigFile *mpAnnouncerBigFile;
    SmallBuffer<PedestrianSpeechIdent> mPedSpeechIdentBuffer[45];
    tPlayingNISSample playingNISSample[2];
    bool mbPlayingNISPost;
    float mSpeechDeltaTime;
    char *mpLWHALData;
    unsigned int mNumLWValues;
    unsigned int *mpLWHALArray;
    char *mpMCHALData;
    unsigned int mNumMCValues;
    unsigned int *mpMCHALArray;
    char *mpAnnHALData;
    unsigned int mNumAnnValues;
    unsigned int *mpAnnHALArray;
    char *mpCMHALData;
    unsigned int mNumCMValues;
    unsigned int *mpCMHALArray;
    bool mProximitySpeech[27];
    rw::audio::core::PlugIn **pAnnouncerVoicePlugInPtrs;
    rw::audio::core::Voice *pAnnouncerVoice;
    bool mbOverridingMusic;
    bool mbDisablingVolume;
    int mXMPCount;
    int mScriptedHash;
    Sk8SpeechSystem::tCachedSpeechEvent mCachedEvents[3];
    bool mbUsingProVO;
    bool mbShopTalkTriggered;
    int mTeenFemaleSkater;

public:
    Sk8SpeechSystem();

    virtual ~Sk8SpeechSystem();

    virtual void Update(float dt);

    bool PlayMissionSpeech(eSk8Characters character, int id, int param);

    void PlayCameraMissionSpeech(int id, int param);

    void PlayAnnouncerMissionSpeech(int id, int param);

    void PlayPhotographerMissionSpeech(eSk8Characters character, int id);

    void PlayMainCastMissionSpeech(eSk8Characters character, int id);

    SPCHSK8Type_Main_Cast_Context MainCastIDToSEDID(eSk8Characters character);

    int QueueNISSpeech(eSk8Characters character, int id);

    bool IsNISSpeechQueued(eSk8Characters character, int id);

    void PlayNISSpeech(eSk8Characters character, int id);

    void FinishNIS();

    SPCHType_LW_EventID PlayPedestrianSpeechSample(SPCHLWType_CharType_Context type, SPCHLWType_Pro_ID_ pro_context, SPCHLWType_Char_ID_Context context, ePedestrianAudioState pedstate, unsigned int pedId, bool fromidle, SPCHLWType_Distance distance, bool playercausedcollision);

    VoiceInfo *GetPedestrianVoiceInfo(SPCHType_LW_EventID eventid, SPCHLWType_CharType_Context char_type, SPCHLWType_Char_ID_Context char_id_context, CSTATEMGR_Pedestrian *stateptr, SPCHLWType_Pro_ID_ proid);

    VoiceInfo *GetPlayerVoiceInfo(SPCHType_SK8_EventID eventid, SPCHSK8Type_Main_Cast_Context char_type, SPCHSK8Type_Char_ID_Context char_id_context, CSTATEMGR_Player *stateptr);

    bool IsPlayingSpeechOnChannel(eSpeechChannels channel);

    /// The id of the pedestrian speaking on the character instance, or 0 when no living world speech plays.
    // 0x828CCA58
    unsigned int GetSpeakingPedestrian()
    {
        if (SpeechPlaying(eSpeechInstance_Characters) && GetPlayingChannel(eSpeechInstance_Characters) == eSpeechChannel_Living_World)
            return mPedestrianSpeechId;
        return 0;
    }

    // 0x82E8C7F0
    int GetSpeakingPedestrianVolume()
    {
        if (SpeechPlaying(eSpeechInstance_Characters) && GetPlayingChannel(eSpeechInstance_Characters) == eSpeechChannel_Living_World)
            return mSpeakingPedestrianVolume;
        return 0;
    }

    // 0x82907D28
    void SetSpeakingPedestrianVolume(int volume)
    {
        mSpeakingPedestrianVolume = volume;
    }

    /// The id of the skater speaking on the character instance, or -1 when no main cast speech plays.
    // 0x82907D38
    int GetSpeakingSkaterId()
    {
        if (SpeechPlaying(eSpeechInstance_Characters) && GetPlayingChannel(eSpeechInstance_Characters) == eSpeechChannel_Main_Cast)
            return mSpeakingSkater;
        return -1;
    }

    void PlayCameraManSpeech(SPCHType_2_EventID id, int param);

    void PlayAnnouncerSpeech(SPCHType_3_EventID id, SPCH3Type_Char_ID char_id);

    void PlayShopTalkSpeech(SPCHSK8Type_Main_Cast_Context main_Cast_Context, SPCHSK8Type_ShopTalklevel_Context shopTalklevel_Context);

    void PlayMainCastSpeech(SPCHType_SK8_EventID eventid, SPCHSK8Type_Main_Cast_Context char_type, SPCHSK8Type_Char_ID_Context char_id_context, SPCHSK8Type_ShopTalklevel_Context shopTalklevel_Context, bool mustPlaySpeech);

    void PlayPedestrianSpeech(unsigned int pedestrianId, SPCHType_LW_EventID eventid, SPCHLWType_CharType_Context char_type, SPCHLWType_Char_ID_Context id_context, SPCHLWType_Distance distance, SPCHLWType_Pro_ID_ pro_context);

    void DebugPlayMainCastSpeech();

    void DebugPlayLivingWorldSpeech();

    void DebugPlayCameraManSpeech();

    void DebugPlayAnnouncerSpeech();

    void DebugPlayNISSpeech();

    virtual float GetEventStartTime(int channel) const;

    virtual void UpdateTuningData(int channel, unsigned short eventid);

    void StopSpeechByChannel(eSpeechChannels channel) const;

    void StopAllSpeech();

    bool PlayingNISPost();

    virtual bool CheckForSubtitles(int channel, char *pFilename, int sampleIndex, unsigned int &subtitleID);

    virtual void ShowSubtitle(unsigned int subtitleID);

    virtual eVoiceStyle GetVoiceStyle(int instance);

    // 0x82907DC0
    bool GetPlayFirstProximitySpeech(int index)
    {
        if (index >= 0 && index < arraysize(mProximitySpeech))
            return mProximitySpeech[index];
        return false;
    }

    // 0x82907DE8
    void SetPlayFirstProximitySpeech(int index, bool val)
    {
        if (index >= 0 && index < arraysize(mProximitySpeech))
            mProximitySpeech[index] = val;
    }

    /// Whether a trick score is high enough for the main cast character's "big trick seen" speech: the
    /// minimum score is the GetMinTrickScore entry of the character (clamped to the table).
    // 0x82922848
    bool GetPlayBigTrickSeenSpeech(int score, SPCHSK8Type_Main_Cast_Context context)
    {
        return score >= mMCSpeechAttrib.GetMinTrickScore(Utils::ConvertSEDToIndex(context, mMCSpeechAttrib.Num_GetMinTrickScore() - 1));
    }

    /// Whether a line score is high enough for the main cast character's "big line seen" speech
    /// (GetMinLineScore entry of the character).
    // 0x82922918
    bool GetPlayBigLineSeenSpeech(int score, SPCHSK8Type_Main_Cast_Context context)
    {
        return score >= mMCSpeechAttrib.GetMinLineScore(Utils::ConvertSEDToIndex(context, mMCSpeechAttrib.Num_GetMinLineScore() - 1));
    }

    /// The cameraman's minimum score for a positive reaction at a rank.
    // 0x828B9038
    float GetCMMinReactionScore(int rank)
    {
        return mCMSpeechAttrib.CMPositiveReactionScore(rank);
    }

    virtual rw::audio::core::PlugIn *GetSpecialVoice(int channel);

    bool ScriptedSpeechPlaying();

    bool IsProVoPlaying();

    // 0x828B90A0
    void SetIsProVoPlaying(bool value)
    {
        mbUsingProVO = value;
    }

    bool PhotographerSpeaking();

    bool SecuritySpeaking();

    bool LWProSpeaking();

    bool IsShopTalkSpeech();

    void ResetAllCachedEvents();

    /// The player's teen female skater (mTeenFemaleSkater 1 or 2) speaks with the TeenFemale3 voice.
    // 0x829575F0
    eSk8Characters CheckForTeenFemaleSkater(eSk8Characters character)
    {
        if ((mTeenFemaleSkater == 2 && character == eSk8Character_TeenFemale2)
            || (mTeenFemaleSkater == 1 && character == eSk8Character_TeenFemale1))
        {
            return eSk8Character_TeenFemale3;
        }
        return character;
    }

    bool IsVoiceInfoWithIDPlaying(int id);

private:
    SPCHLWType_CharType_Context GetSpeakingLWCharacterType();

    void UpdateMissionSpeech();

    void LoadResidentData();

    void CleanUpResidentData();

    NISSample *GetNISSample(eSk8Characters character, int event, bool bCacheSubtitle);

    void ShowScriptedSubtitle(NISSample *pSample, bool bCacheSubtitle);

    bool InterruptSpeech(eSk8Characters character, int id);

    void NoteSpeech(eSk8Characters character, int id);

    void UpdatePlayingNISSpeech();

    virtual int GetEventPriority(SpeechInstance *pInstance, int channel, unsigned short eventID);

    void UpdateTuning(SPCHType_3_EventID eventid);

    void UpdateTuning(SPCHType_2_EventID eventid);

    void UpdateTuning(SPCHType_SK8_EventID eventid);

    void UpdateTuning(SPCHType_LW_EventID eventid);

    void CheckForInterrupt(eSpeechChannels channel, int eventid) const;

    void CheckForInterruptLW(bool &cur_interruptable, int &cur_priority, bool &new_interrupt, int &new_priority, int eventid) const;

    void CheckForInterruptMC(bool &cur_interruptable, int &cur_priority, bool &new_interrupt, int &new_priority, int eventid) const;

    static bool ShouldPlayEvent(float frequency);

    eSpeechChannels GetChannelFromCharacter(eSk8Characters character);

    virtual void EventFinished(unsigned short eventid, int instance);

    virtual void EventStopped(unsigned short eventid, int instance);

    void AnnouncerSpeechEventPlayed(SPCHType_3_EventID id);

    void CheckForTimedEvents(float dt);

    void LoadHALData();

    void UnloadHALData();

    void CreateSpecialAnnouncerVoice();

    void UpdateAnnouncerVoice();

    /**
      \brief Records the event about to play on a speech instance.
      \return true when the instance's last event was the same one (same character and event).
    */
    // 0x828B9128
    bool SetCachedEvent(Sk8SpeechSystem::tCachedSpeechEvent event, eSpeechInstances instance)
    {
        if (mCachedEvents[instance] == event)
            return true;
        mCachedEvents[instance] = event;
        return false;
    }

    void CheckForCachedEvent(eSpeechInstances instance, int finishedSedEvent);
};

void DebugMainCastSpeechCallback();

void DebugLivingWorldSpeechCallback();

void DebugCameraManSpeechCallback();

void DebugAnnouncerSpeechCallback();

void DebugNISSpeechCallback();

} // namespace Audio
} // namespace Sk8

extern int (*gSPCH_AddEvent)(int, int, ...);

#endif // AUDIO_SK8SPEECHSYSTEM_H
