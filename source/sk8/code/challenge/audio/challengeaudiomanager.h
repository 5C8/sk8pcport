// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The challenge system's audio: mission music triggers, mission sound effects and the speech of the challenge
/// characters.

#ifndef CHALLENGE_AUDIO_CHALLENGEAUDIOMANAGER_H
#define CHALLENGE_AUDIO_CHALLENGEAUDIOMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "audio/music/musictasks.h"

/// The characters that speak for the cameraman, the photographer and the announcer (defined in
/// challenge/progressionmanager.cpp; the speech functions below load them from memory).
extern const Sk8::Audio::eSk8Characters CAMERAMANCHARACTER;
extern const Sk8::Audio::eSk8Characters PHOTOGRAPHERCHARACTER;
extern const Sk8::Audio::eSk8Characters ANNOUNCERCHARACTER;

namespace Sk8 {
namespace Challenge {

/// The challenge system's audio (AudioManager): plays mission music and sound effects for a challenge and the
/// speech of the challenge characters, the skaters and the NPCs.
class ChallengeAudioManager
{
public:
    ChallengeAudioManager();

    // 0x829B2140
    ~ChallengeAudioManager()
    {
    }

    void TriggerMissionMusic(Sk8::Audio::eSk8MissionMusicTrigger trigger, unsigned __int64 challengeID) const;

    void PlaySFX(Sk8::Audio::eSk8MissionSFX sfx, unsigned __int64 challengeID) const;

    void PlaySpeech(Sk8::Audio::eSk8Characters character, int eventid, int param) const;

    void PlaySkaterSpeech(int playerIndex, int eventid) const;

    // 0x82F9A288
    void PlayNPCSpeech(Sk8::Audio::eSk8Characters character, int id) const
    {
        PlaySpeech(character, id, 0);
    }

    // 0x82F9A298
    void PlayCameramanSpeech(int id) const
    {
        PlaySpeech(CAMERAMANCHARACTER, id, 0);
    }

    // 0x82F9A2B8
    void PlayPhotographerSpeech(int id) const
    {
        PlaySpeech(PHOTOGRAPHERCHARACTER, id, 0);
    }

    // 0x82F9A2D8
    void PlayAnnouncerSpeech(int id) const
    {
        PlaySpeech(ANNOUNCERCHARACTER, id, 0);
    }

    // 0x82F9A2F8
    void PlayAnnouncerSpeech(int id, Sk8::Audio::eSk8Spch_Announcer_ID context) const
    {
        PlaySpeech(ANNOUNCERCHARACTER, id, context);
    }

    void Update(float dT);
};

} // namespace Challenge
} // namespace Sk8

#endif // CHALLENGE_AUDIO_CHALLENGEAUDIOMANAGER_H
