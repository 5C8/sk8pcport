// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Challenge::ChallengeAudioManager: the challenge system's front to the audio system (mission
/// music triggers, mission sound effects and mission speech, a skater's speech in his character's
/// voice).

#include "challengeaudiomanager.h"

#include "audio/audiosystem.h"
#include "challenge/sk8challengesystem.h"
#include "challenge/ai/challengeaimanager.h"
#include "sim/sim.h"

namespace Sk8 {
namespace Challenge {

typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > SimulationSingleton;
typedef SingletonHolder<Sk8::Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Sk8::Audio::AudioSystem> > AudioSystemSingleton;

/**
  \brief Creates the audio manager (no state).
*/
// 0x829E7B48
ChallengeAudioManager::ChallengeAudioManager()
{
}

/**
  \brief Triggers the mission music.
  \param trigger      The music trigger.
  \param challengeID  The challenge it is for.
*/
// 0x829F1868
void ChallengeAudioManager::TriggerMissionMusic(Sk8::Audio::eSk8MissionMusicTrigger trigger, unsigned __int64 challengeID) const
{
    AudioSystemSingleton::Get().TriggerMissionMusic(trigger, challengeID);
}

/**
  \brief Plays a mission sound effect.
  \param sfx          The sound effect.
  \param challengeID  The challenge it is for.
*/
// 0x829F18D8
void ChallengeAudioManager::PlaySFX(Sk8::Audio::eSk8MissionSFX sfx, unsigned __int64 challengeID) const
{
    AudioSystemSingleton::Get().PlayMissionSFX(sfx, challengeID);
}

/**
  \brief Plays a mission speech event in a character's voice.
  \param character  The speaking character.
  \param eventid    The speech event.
  \param param      The event's parameter.
*/
// 0x829F1948
void ChallengeAudioManager::PlaySpeech(Sk8::Audio::eSk8Characters character, int eventid, int param) const
{
    AudioSystemSingleton::Get().PlayMissionSpeech(character, eventid, param);
}

/**
  \brief Plays a mission speech event in a skater's voice (his challenge character's; unknown for
         no skater).
  \param playerIndex  The skater's player index, negative for none.
  \param eventid      The speech event.
*/
// 0x829F19C0
void ChallengeAudioManager::PlaySkaterSpeech(int playerIndex, int eventid) const
{
    Sk8::Audio::eSk8Characters character;
    if (playerIndex >= 0)
        character = SimulationSingleton::Get().GetChallengeSys().GetAIManager().GetAudioCharacter(playerIndex);
    else
        character = Sk8::Audio::eSk8Character_Unknown;

    AudioSystemSingleton::Get().PlayMissionSpeech(character, eventid, 0);
}

/**
  \brief Per frame (nothing to do).
  \param dT  The frame time.
*/
// 0x829E7B50
void ChallengeAudioManager::Update(float dT)
{
}

} // namespace Challenge
} // namespace Sk8
