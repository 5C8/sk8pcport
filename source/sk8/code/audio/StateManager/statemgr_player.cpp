// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Audio::CSTATEMGR_Player: the audio state manager of the skaters. It attaches a player state
/// to each skater that is local or in range of the camera microphone, gives it the skater's main cast
/// speech identity, and picks which skater speaks for a speech event.

#include "statemgr_player.hpp"

#include "audio/audiosystem.h"
#include "audio/pedestrianaudio.hpp"
#include "audio/sk8_spch_debug.hpp"
#include "audio/sk8speechsystem.h"
#include "audio/SFXObj/sfxobj_playerspeech.hpp"
#include "audio/States/state_player.hpp"
#include "coreallocator/icoreallocator.h"
#include "presentation/presentation.h"
#include "rw/math/random.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/memory.h"

// The functions sit on their PDB lines (#line before each signature).

namespace Sk8 {
namespace Audio {

typedef SingletonHolder<AudioSystem, DynamicMemorySingletonTypeTraits<AudioSystem> > AudioSystemSingleton;
typedef SingletonHolder<Sk8SpeechSystem, DynamicMemorySingletonTypeTraits<Sk8SpeechSystem> > Sk8SpeechSystemSingleton;

enum
{
    kNumPlayerStates = 3,               ///< size of the player state pool (= skaters heard at once)
    /// SFX objects of a player state: SFXObj_SkateBoard .. SFXObj_Treatments (indices 0-8).
    kPlayerStateSFXFlags = 0x1FF,
    kPlayerSpeechSFXID = 7,             ///< SFX ID of SFXObj_PlayerSpeech in a player state
    kMaxSpeakers = 10,                  ///< FindCharacterToSpeak: candidates kept per group
    kProSpeakPercent = 74               ///< chance (%) a pro (or IP) speaks when lesser groups could too
};

#line 23
static cVarEnumRef kForceMCType("Audio_MainCast", "kForceMCType", "Force MC Character Type", 32, "Invalid,01_Ladd,02_Prod,03_Duff,04_Cole,05_Dill,06_Mcar,07_Gonz,08_Dway,09_Chas,10_Alex,11_Gall,12_Cmac,13_Smit,14_T" "ken,15_Jhsu,16_Dyrd,17_Big,18_Ratt,19_Ali,20_Buse,IP30_Joel,IP31_Fabio,IP32_eric,IP33_Shingo,IP35_Slappy,IP36_Freewa" "y,IP37_Sammi,IP38_Mike,IP39_Photg1,SkaterFemale,SkaterMale,Nothing", NULL);
#line 27
static cVarEnumRef kForceMCId("Audio_MainCast", "kForceMCId", "Force MC Character Id", 8, "Invalid_Context,Char_ID_Context_1,Char_ID_Context_2,Char_ID_Context_3,Char_ID_Context_4,Char_ID_Context_5,Char_ID_Co" "ntext_6,Char_ID_Context_7,Nothing", NULL);

#line 37
CSTATEMGR_Base::StateInfo CSTATEMGR_Player::s_StateInfo = { 1, "CSTATEMGR_Player", CSTATEMGR_Player::CreateStateMan };

// 0x829578C8
#line 36
CSTATEMGR_Base::StateInfo *CSTATEMGR_Player::GetStateInfo() const
{
    return &CSTATEMGR_Player::s_StateInfo;
}

// 0x829578D8
#line 36
const char *CSTATEMGR_Player::GetStateManName() const
{
    return CSTATEMGR_Player::s_StateInfo.stateManName;
}

/**
  \brief Creates the player state manager.
  \param allocator  Zero: from the audio memory category; non-zero: from the default allocator.
  \return           The new manager, or NULL when out of memory.
*/
// 0x8295AC60
#line 36
CSTATEMGR_Base *CSTATEMGR_Player::CreateStateMan(unsigned int allocator)
{
    if (allocator == 0)
    {
        CSTATEMGR_Player *stateManager = new (kMemCategory_Audio, "CSTATEMGR_Player", EA::Allocator::MEM_PERM) CSTATEMGR_Player;
        if (stateManager != NULL)
            return stateManager;
    }
    else
    {
        const char *name = s_StateInfo.stateManName;
        void *memory = EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(sizeof(CSTATEMGR_Player), name, EA::Allocator::MEM_PERM);
        if (memory != NULL)
            return new (memory) CSTATEMGR_Player;
    }

    return NULL;
}

// 0x829578F0
#line 44
CSTATEMGR_Player::CSTATEMGR_Player()
    : mPreviousLocal(-1),
      mIdCount(1)
{
}

// 0x82957948
#line 49
CSTATEMGR_Player::~CSTATEMGR_Player()
{
}

/**
  \brief Starts gameplay: creates the pool of player states.
*/
// 0x8295AE40
#line 53
void CSTATEMGR_Player::EnterGamePlay()
{
    mPreviousLocal = -1;
    mIdCount = 1;

    for (int i = 0; i < kNumPlayerStates; ++i)
    {
        CSTATE_Base *state = CreateState(0);
        state->Setup(kPlayerStateSFXFlags SK8_MOD_offboard(| Mods::OffBoard::PlayerSFXFlags()));  // MOD(offboard): SFXObj_OffBoard (index 9)
    }

    bIsInitialized = true;
}

/**
  \brief Updates the states, then (re)attaches the skaters: all states are detached when the local
         skater changes; a skater that is not ghosted, is local or in microphone range and has no
         state gets a free one with its main cast speech identity.
  \param t  Frame time step.
*/
// 0x8295F870
#line 67
void CSTATEMGR_Player::UpdateParams(float t)
{
    CSTATEMGR_Base::UpdateParams(t);

    const AudioPresentation &audio = Presentation::Get()->GetAudioPresentation();
    const int numSkaters = audio.GetSkaterCount();

    int localIndex = -1;
    for (int i = 0; i < numSkaters; ++i)
    {
        AudioPresentation::SkaterData skaterData(audio.GetSkater(i));
        if (skaterData.local)
            localIndex = i;
    }

    if (localIndex != mPreviousLocal)
    {
        for (CSTATE_Base *state = m_pHeadStateObj; state != NULL; state = state->m_pNextState)
        {
            if (state->IsAttached())
                state->Detach();
        }

        mPreviousLocal = localIndex;
    }

    for (int i = 0; i < numSkaters; ++i)
    {
        AudioPresentation::SkaterData skaterData(audio.GetSkater(i));
        if (skaterData.ghosted)
            continue;
        if (!skaterData.local && !CSTATE_Player::IsInRange(skaterData.skaterPos))
            continue;
        if (IsAttached(&skaterData))
            continue;

        CSTATE_Base *state = GetFreeState(&skaterData);
        if (state == NULL)
            continue;

        SkaterAudioStateData data;
        data.Init();
        data.skaterID = skaterData.playerIndex;

        eSk8Characters character = skaterData.character;
        if (character < eSk8Character_Max)
        {
            character = Sk8SpeechSystemSingleton::Get().CheckForTeenFemaleSkater(character);
            data.characterType = character;
            if (character < eSk8Character_Max)
            {
                const int mcSpeechIndex = AudioSystemSingleton::Get().FindMCSpeechIndex((eMCSpeechCharacter)gSk8CharactersSedIDArray[character]);
                if (mcSpeechIndex >= 0)
                {
                    data.main_Cast_Context = AudioSystemSingleton::Get().GetMCCharType(mcSpeechIndex);
                    data.char_ID_Context = AudioSystemSingleton::Get().GetMCCharID(mcSpeechIndex);

                    // Debug overrides (Audio_MainCast): index 1.. of the console list = context bit 0..
                    const int forcedType = Utils::ConvertIndexToSedEnum(kForceMCType - 1);
                    if (forcedType >= 1 && forcedType <= kSPCHSK8_Main_Cast_Context_IP39_Photg1)
                        data.main_Cast_Context = (SPCHSK8Type_Main_Cast_Context)Utils::ConvertIndexToSedEnum(kForceMCType - 1);
                    const int forcedId = Utils::ConvertIndexToSedEnum(kForceMCId - 1);
                    if (forcedId >= 1 && forcedId <= kSPCHSK8_Char_ID_Context_7)
                        data.char_ID_Context = (SPCHSK8Type_Char_ID_Context)Utils::ConvertIndexToSedEnum(kForceMCId - 1);
                }
            }
        }

        state->Attach(&data);
    }
}

/**
  \brief Whether an attached state belongs to a skater.
  \param skaterData  The skater.
*/
// 0x82957960
#line 161
bool CSTATEMGR_Player::IsAttached(Sk8::AudioPresentation::SkaterData *skaterData)
{
    for (CSTATE_Base *state = m_pHeadStateObj; state != NULL; state = state->m_pNextState)
    {
        if (state->IsAttached() && static_cast<CSTATE_Player *>(state)->GetSkaterId() == skaterData->playerIndex)
            return true;
    }

    return false;
}

/**
  \brief The first state not attached to a skater; when all are in use the local skater takes the
         first state (detached first).
  \param ObjectPtr  The skater (AudioPresentation::SkaterData), or NULL.
  \return           The state, or NULL.
*/
// 0x829579B8
#line 178
CSTATE_Base *CSTATEMGR_Player::GetFreeState(void *ObjectPtr)
{
    CSTATE_Base *headState = m_pHeadStateObj;
    for (CSTATE_Base *state = headState; state != NULL; state = state->m_pNextState)
    {
        if (!state->IsAttached())
            return state;
    }

    if (ObjectPtr != NULL && static_cast<AudioPresentation::SkaterData *>(ObjectPtr)->local && headState != NULL)
    {
        headState->Detach();
        return headState;
    }

    return NULL;
}

/**
  \brief The wheel type of the non-player skaters: the other one than the local skater's.
  \return  eWheelType_Soft when there is no local skater.
*/
// 0x8295CA10
#line 201
eWheelType CSTATEMGR_Player::GetNPCWheelType()
{
    for (CSTATE_Base *state = m_pHeadStateObj; state != NULL; state = state->m_pNextState)
    {
        CSTATE_Player *playerState = static_cast<CSTATE_Player *>(state);
        if (playerState->IsLocalSkater())
            return playerState->GetWheelType() == eWheelType_Hard ? eWheelType_Soft : eWheelType_Hard;
    }

    return eWheelType_Soft;
}

/**
  \brief The voice of the skater speaking as a main cast character.
  \param eventid          Not used.
  \param char_type        Main cast character.
  \param char_id_context  Character ID (checked only for the created skaters, SkaterFemale/SkaterMale).
  \param playerIndex      Out: the skater, -1 when none is found.
  \return                 The voice info of its SFXObj_PlayerSpeech, or NULL.
*/
// 0x82957A78
#line 224
VoiceInfo *CSTATEMGR_Player::GetPlayerVoiceInfoFromState(SPCHType_SK8_EventID eventid, SPCHSK8Type_Main_Cast_Context char_type, SPCHSK8Type_Char_ID_Context char_id_context, int &playerIndex)
{
    CSTATE_Base *state = m_pHeadStateObj;
    playerIndex = -1;
    for (; state != NULL; state = state->m_pNextState)
    {
        CSTATE_Player *playerState = static_cast<CSTATE_Player *>(state);
        if (playerState->GetSkaterMainCastContext() == char_type)
        {
            bool createdSkater = false;
            bool idMatches = false;
            if (char_type == kSPCHSK8_Main_Cast_Context_SkaterFemale || char_type == kSPCHSK8_Main_Cast_Context_SkaterMale)
            {
                createdSkater = true;
                if (playerState->GetSkaterCharIDContext() == char_id_context)
                    idMatches = true;
            }

            if (!createdSkater || idMatches)
            {
                for (SndBase *sfxObj = state->GetHeadSFXOBJ(); sfxObj != NULL; sfxObj = sfxObj->m_pNextSFX)
                {
                    if (sfxObj->GetSFX_ID() == kPlayerSpeechSFXID)
                    {
                        playerIndex = playerState->GetSkaterId();
                        return const_cast<VoiceInfo *>(static_cast<SFXObj_PlayerSpeech *>(sfxObj)->GetPlayerVoiceInfoFromSfxObj());
                    }
                }
            }
        }
    }

    return NULL;
}

/**
  \brief Picks a non-local skater to speak: a pro (74% when IPs or NPCs could too), else an IP (74%
         when NPCs could too), else an NPC, at random within the group.
  \param char_type        Out: its main cast character (unchanged when none is picked).
  \param char_id_context  Out: its character ID.
  \return                 Its character, or eSk8Character_Unknown.
*/
// 0x8295CB08
#line 269
eSk8Characters CSTATEMGR_Player::FindCharacterToSpeak(SPCHSK8Type_Main_Cast_Context &char_type, SPCHSK8Type_Char_ID_Context &char_id_context)
{
    bool picked = false;
    eSk8Characters character = eSk8Character_Unknown;

    SkaterAudioStateData proArray[kMaxSpeakers];
    SkaterAudioStateData ipArray[kMaxSpeakers];
    SkaterAudioStateData npcArray[kMaxSpeakers];
    for (int i = 0; i < kMaxSpeakers; ++i)
    {
        proArray[i].Init();
        ipArray[i].Init();
        npcArray[i].Init();
    }

    // Sort the non-local skaters into pros, IPs and NPCs (photographers and the rest are left out).
    int numPros = 0;
    int numIPs = 0;
    int numNPCs = 0;
    for (CSTATE_Base *state = m_pHeadStateObj; state != NULL; state = state->m_pNextState)
    {
        CSTATE_Player *playerState = static_cast<CSTATE_Player *>(state);
        if (playerState->IsLocalSkater())
            continue;

        const eSk8Characters skaterCharacter = playerState->GetSkaterCharacterType();
        if (skaterCharacter < eSk8Character_Joel)
        {
            if (numPros < kMaxSpeakers)
            {
                proArray[numPros].characterType = skaterCharacter;
                proArray[numPros].main_Cast_Context = playerState->GetSkaterMainCastContext();
                proArray[numPros].char_ID_Context = playerState->GetSkaterCharIDContext();
                ++numPros;
            }
        }
        else if (skaterCharacter < eSk8Character_Photographer1)
        {
            if (numIPs < kMaxSpeakers)
            {
                ipArray[numIPs].characterType = skaterCharacter;
                ipArray[numIPs].main_Cast_Context = playerState->GetSkaterMainCastContext();
                ipArray[numIPs].char_ID_Context = playerState->GetSkaterCharIDContext();
                ++numIPs;
            }
        }
        else if (skaterCharacter >= eSk8Character_TeenMale1 && numNPCs < kMaxSpeakers)
        {
            npcArray[numNPCs].characterType = skaterCharacter;
            npcArray[numNPCs].main_Cast_Context = playerState->GetSkaterMainCastContext();
            npcArray[numNPCs].char_ID_Context = playerState->GetSkaterCharIDContext();
            ++numNPCs;
        }
    }

    if (numPros > 0 && ((numIPs <= 0 && numNPCs <= 0) || rw::math::Random() % 100 < kProSpeakPercent))
    {
        const SkaterAudioStateData &speaker = proArray[rw::math::Random() % numPros];
        if (speaker.characterType != eSk8Character_Unknown)
        {
            character = speaker.characterType;
            char_type = speaker.main_Cast_Context;
            char_id_context = speaker.char_ID_Context;
        }
        picked = true;
    }

    if (!picked && numIPs > 0 && (numNPCs <= 0 || rw::math::Random() % 100 < kProSpeakPercent))
    {
        const SkaterAudioStateData &speaker = ipArray[rw::math::Random() % numIPs];
        if (speaker.characterType != eSk8Character_Unknown)
        {
            character = speaker.characterType;
            char_type = speaker.main_Cast_Context;
            char_id_context = speaker.char_ID_Context;
        }
        picked = true;
    }

    if (!picked && numNPCs > 0)
    {
        const SkaterAudioStateData &speaker = npcArray[rw::math::Random() % numNPCs];
        if (speaker.characterType != eSk8Character_Unknown)
        {
            char_type = speaker.main_Cast_Context;
            char_id_context = speaker.char_ID_Context;
            return speaker.characterType;
        }
    }

    return character;
}

/**
  \brief Returns the next ID (1, 2, ...).
*/
// 0x82957B60
#line 402
int CSTATEMGR_Player::GetIDCount()
{
    return mIdCount++;
}

} // namespace Audio
} // namespace Sk8
