// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Audio::CSTATEMGR_Pedestrian: the audio state manager of the pedestrians. Each update it
/// rebuilds the audio state of the pedestrians around the listener from the presentation and their
/// aud_pedestrian attributes, keeps the states attached to them up to date, and gives new
/// pedestrians a pool state and a speech character (remembered per pedestrian in mBuffer).

#include "statemgr_pedestrian.hpp"

#include "audio/pedestrianaudio.hpp"
#include "audio/sndutils.h"
#include "audio/speechsystem.h"
#include "audio/SFXObj/sfxobj_pedestrianspeech.hpp"
#include "audio/States/state_pedestrian.hpp"
#include "coreallocator/icoreallocator.h"
#include "generated/attribsys/classes/aud_pedestrian.h"
#include "presentation/presentation.h"
#include "rw/math/random.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/util/singletonholder.h"
#include "util/globalattributecollection.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/memory.h"
#include "xcore/impl/print.h"

// The functions sit on their PDB lines (#line before each signature) so the asserts and the prints
// report the original lines.

namespace Sk8 {
namespace Audio {

typedef SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> > GlobalAttributesSingleton;

enum
{
    kMaxPedestrians = 30,               ///< size of the pedestrian state pool (= pedestrians heard at once)
    /// SFX objects of a pedestrian state: SFXObj_PedestrianSpeech and SFXObj_PedestrianSFX.
    kPedestrianStateSFXFlags = 0x3,
    kPedestrianSpeechSFXID = 0,         ///< SFX ID of SFXObj_PedestrianSpeech in a pedestrian state
    kMaxPedestrianCharTypeIndex = 16,   ///< highest speech character type index (mCharIDsInUse rows - 1)
    kMaxPedestrianCharIDs = 8           ///< speech characters per type (mCharIDsInUse columns)
};

#line 18
static cVarIntRef kNumPedestrians("Audio_Pedestrian", "kNumPedestrians", "Number of Pedestrains", -1, -1, 30, NULL);

#line 22
CSTATEMGR_Base::StateInfo CSTATEMGR_Pedestrian::s_StateInfo = { 5, "CSTATEMGR_Pedestrian", CSTATEMGR_Pedestrian::CreateStateMan };

// 0x82958218
#line 21
CSTATEMGR_Base::StateInfo *CSTATEMGR_Pedestrian::GetStateInfo() const
{
    return &CSTATEMGR_Pedestrian::s_StateInfo;
}

// 0x82958228
#line 21
const char *CSTATEMGR_Pedestrian::GetStateManName() const
{
    return CSTATEMGR_Pedestrian::s_StateInfo.stateManName;
}

/**
  \brief Creates the pedestrian state manager.
  \param allocator  Zero: from the audio memory category; non-zero: from the default allocator.
  \return           The new manager, or NULL when out of memory.
*/
// 0x8295FCD0
#line 21
CSTATEMGR_Base *CSTATEMGR_Pedestrian::CreateStateMan(unsigned int allocator)
{
    if (allocator == 0)
    {
        CSTATEMGR_Pedestrian *stateManager = new (kMemCategory_Audio, "CSTATEMGR_Pedestrian", EA::Allocator::MEM_PERM) CSTATEMGR_Pedestrian;
        if (stateManager != NULL)
            return stateManager;
    }
    else
    {
        const char *name = s_StateInfo.stateManName;
        void *memory = EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(sizeof(CSTATEMGR_Pedestrian), name, EA::Allocator::MEM_PERM);
        if (memory != NULL)
            return new (memory) CSTATEMGR_Pedestrian;
    }

    return NULL;
}

// 0x8295D0E0
#line 26
CSTATEMGR_Pedestrian::CSTATEMGR_Pedestrian()
    : mNumPedestriansAround(0)
{
    for (int typeIndex = 0; typeIndex <= kMaxPedestrianCharTypeIndex; ++typeIndex)
    {
        for (int idIndex = 0; idIndex < kMaxPedestrianCharIDs; ++idIndex)
            mCharIDsInUse[typeIndex][idIndex] = false;
    }

    mNumWhooshes = 0;
}

// 0x8295D1F0
#line 39
CSTATEMGR_Pedestrian::~CSTATEMGR_Pedestrian()
{
}

/**
  \brief Starts gameplay: creates the pool of pedestrian states.
*/
// 0x8295B4F0
#line 43
void CSTATEMGR_Pedestrian::EnterGamePlay()
{
    for (int i = 0; i < kMaxPedestrians; ++i)
    {
        CSTATE_Base *state = CreateState(0);
        state->Setup(kPedestrianStateSFXFlags);
    }

    bIsInitialized = true;
}

/**
  \brief Rebuilds the audio state of the pedestrians around the listener, updates the states still
         attached to one of them, detaches the others (freeing their speech character), attaches
         free states to the new pedestrians, then updates the states.
  \param t  Frame time step.
*/
// 0x8295D260
#line 54
void CSTATEMGR_Pedestrian::UpdateParams(float t)
{
    const AudioPresentation &audio = Presentation::Get()->GetAudioPresentation();

    PedAudioState pedestriansCurrentlyAround[kMaxPedestrians];
    for (int i = 0; i < kMaxPedestrians; ++i)
        pedestriansCurrentlyAround[i].PedAudioStateInit();

    // kNumPedestrians -1: as many as the presentation reports.
    int numPedestrians = kNumPedestrians;
    if (numPedestrians <= -1)
        numPedestrians = audio.GetPedestrianCount();
    mNumPedestriansAround = numPedestrians;
    const int numAround = Utils::IntClamp(numPedestrians, 0, kMaxPedestrians);

    const int maxSFXPedestrians = GlobalAttributesSingleton::Get().aud_pedestrian_default->Num_Simultaneous_Ped_SFX();
    const float maxSpeechDistance = GlobalAttributesSingleton::Get().aud_pedestrian_default->Max_Speech_Distance();

    // The audio state of each pedestrian around, from the presentation and its attributes. Only the
    // first maxSFXPedestrians may play sound effects, only those nearer than maxSpeechDistance speak.
    for (int i = 0; i < numAround; ++i)
    {
        const AudioPresentation::PedestrianData *pedestrian = audio.GetPedestrian(i);
        if (pedestrian != NULL)
        {
            PedAudioState &pedState = pedestriansCurrentlyAround[i];
            if (pedestrian->pedestrianID != 0)
            {
                pedState.pedestrianID = pedestrian->pedestrianID;
                pedState.state = pedestrian->state;
                mPedestrianAttrib.Change(pedestrian->pedestrianKey);
                pedState.numRandoms = mPedestrianAttrib.Speech_Num_Types();
                pedState.proID = mPedestrianAttrib.Marquee_Speech_Type();
                pedState.shoetype = mPedestrianAttrib.Shoe_Type();
                pedState.clothtype = mPedestrianAttrib.Clothing_Type();
                pedState.type = mPedestrianAttrib.Speech_Type();
                pedState.charSpchId = mPedestrianAttrib.Context();
                pedState.isLeftFootTouching = pedestrian->isLeftFootInContact != 0;
                pedState.isRightFootTouching = pedestrian->isRightFootInContact != 0;
                pedState.isJog = pedestrian->isJog != 0;
                pedState.wasPlayerCollision = pedestrian->wasPlayerCollision != 0;
                pedState.playSfx = i < maxSFXPedestrians;
                pedState.playSpeech = pedestrian->distance < maxSpeechDistance;
                pedState.speed = pedestrian->speed;
                pedState.distance = pedestrian->distance;
            }
            else
            {
                pedState.attatch = false;
            }
        }
    }

    // Update the attached states whose pedestrian is still around (it then needs no new state);
    // detach the others and free their speech character.
    for (CSTATE_Base *state = m_pHeadStateObj; state != NULL; state = state->m_pNextState)
    {
        if (state->IsAttached())
        {
            CSTATE_Pedestrian *pedestrianState = static_cast<CSTATE_Pedestrian *>(state);
            bool stillAround = false;
            for (int i = 0; i < numAround; ++i)
            {
                PedAudioState &pedState = pedestriansCurrentlyAround[i];
                if (pedestrianState->GetPedestrianID() == pedState.pedestrianID)
                {
                    pedState.attatch = false;
                    stillAround = true;
                    pedestrianState->SetAudioState(pedState.state);
                    pedestrianState->SetSpeed(pedState.speed);
                    pedestrianState->SetDistance(pedState.distance);
                    pedestrianState->SetLeftFootTouching(pedState.isLeftFootTouching);
                    pedestrianState->SetRightFootTouching(pedState.isRightFootTouching);
                    pedestrianState->SetIsJogging(pedState.isJog);
                    pedestrianState->SetWasInCollisionWithPlayer(pedState.wasPlayerCollision);
                    pedestrianState->SetAllowedToPlaySFX(i < maxSFXPedestrians);
                    pedestrianState->SetAllowedToPlaySpeech(pedState.distance < maxSpeechDistance);
                    break;
                }
            }

            if (!stillAround)
            {
                const SPCHLWType_CharType_Context charType = pedestrianState->GetPedestrianType();
                if (charType != kSPCHLW_CharType_Context_Crowd)
                    mCharIDsInUse[Utils::ConvertSEDToIndex(charType, kMaxPedestrianCharTypeIndex)][Utils::ConvertSEDToIndex(pedestrianState->GetSpeechId(), kMaxPedestrianCharIDs)] = false;
                state->Detach();
            }
        }
    }

    // Attach free states to the new pedestrians, choosing a speech character for each (crowd
    // pedestrians do not speak): the one remembered for the pedestrian, else its attribute's, else a
    // free one of its type, else a random one.
    if (mNumPedestriansAround > 0)
    {
        for (int i = 0; i < numAround; ++i)
        {
            PedAudioState &pedState = pedestriansCurrentlyAround[i];
            if (!pedState.attatch)
                continue;

            CSTATE_Base *state = GetFreeState(NULL);
            if (state == NULL)
                continue;

            if (pedState.type != kSPCHLW_CharType_Context_Crowd)
            {
                bool remembered = true;
                PedIdPair temp(pedState.pedestrianID, kSPCHLW_Invalid_Char_ID_Context);
                temp = mBuffer.Find(temp);

                if (temp.charSpchId == kSPCHLW_Invalid_Char_ID_Context)
                {
                    remembered = false;
                    temp.charSpchId = pedState.charSpchId;
                    if (pedState.charSpchId == kSPCHLW_Invalid_Char_ID_Context)
                    {
                        int numRandoms = pedState.numRandoms;
                        if (numRandoms <= 0)
                        {
#line 217
                            XCORE_PRINT("Audio", "Warning!! Got %d for numRandoms in pedestrian data\n", numRandoms);
                            numRandoms = 1;
                        }
                        else if (numRandoms > kMaxPedestrianCharIDs)
                        {
#line 222
                            XCORE_PRINT("Audio", "Warning!! Got %d for numRandoms in pedestrian data\n", numRandoms);
                            numRandoms = kMaxPedestrianCharIDs;
                        }

                        bool foundFree = false;
                        for (int idIndex = 0; idIndex < numRandoms; ++idIndex)
                        {
                            if (!mCharIDsInUse[Utils::ConvertSEDToIndex(pedState.type, kMaxPedestrianCharTypeIndex)][idIndex])
                            {
                                foundFree = true;
                                temp.charSpchId = (SPCHLWType_Char_ID_Context)(1 << idIndex);
                                break;
                            }
                        }

                        if (!foundFree)
                            temp.charSpchId = (SPCHLWType_Char_ID_Context)(1 << (rw::math::Random() % numRandoms));
                    }

#line 244
                    XCORE_ASSERT(kSPCHLW_Invalid_Char_ID_Context != temp.charSpchId);
                }

                pedState.charSpchId = temp.charSpchId;
                if (!remembered)
                    mBuffer.Add(temp);
                mCharIDsInUse[Utils::ConvertSEDToIndex(pedState.type, kMaxPedestrianCharTypeIndex)][Utils::ConvertSEDToIndex(temp.charSpchId, kMaxPedestrianCharIDs)] = true;
            }

            state->Attach(&pedState);
        }
    }

    CSTATEMGR_Base::UpdateParams(t);
}

/**
  \brief The first pedestrian state not attached to a pedestrian.
  \param ObjectPtr  Not used.
*/
// 0x82958240
#line 268
CSTATE_Base *CSTATEMGR_Pedestrian::GetFreeState(void *ObjectPtr)
{
    for (CSTATE_Base *state = m_pHeadStateObj; state != NULL; state = state->m_pNextState)
    {
        if (!state->IsAttached())
            return state;
    }

    return NULL;
}

/**
  \brief Finds the pedestrian that speaks as a speech character.
  \param chartype  Speech character type.
  \param charId    Speech character.
  \param distance  Out: its speech distance class (kSPCHLW_Invalid_Distance when none is found).
  \return          The pedestrian's ID, or 0.
*/
// 0x8295DC28
#line 279
unsigned int CSTATEMGR_Pedestrian::GetAttatchedPedestrianID(SPCHLWType_CharType_Context chartype, SPCHLWType_Char_ID_Context charId, SPCHLWType_Distance &distance)
{
    distance = kSPCHLW_Invalid_Distance;
    for (CSTATE_Base *state = m_pHeadStateObj; state != NULL; state = state->m_pNextState)
    {
        CSTATE_Pedestrian *pedestrianState = static_cast<CSTATE_Pedestrian *>(state);
        if (pedestrianState->GetPedestrianType() == chartype && pedestrianState->GetSpeechId() == charId)
        {
            distance = pedestrianState->GetSEDDistance();
            return pedestrianState->GetPedestrianID();
        }
    }

    return 0;
}

/**
  \brief The voice of a pedestrian's speech object.
  \param eventId       Not used.
  \param pedestrianId  The pedestrian.
  \param chartype      Not used.
  \param charId        Not used.
  \param proid         Not used.
  \return              The voice info of its SFXObj_PedestrianSpeech, or NULL.
*/
// 0x82958278
#line 306
VoiceInfo *CSTATEMGR_Pedestrian::GetPedestrianVoiceInfoFromState(SPCHType_LW_EventID eventId, unsigned int pedestrianId, SPCHLWType_CharType_Context chartype, SPCHLWType_Char_ID_Context charId, SPCHLWType_Pro_ID_ proid)
{
    for (CSTATE_Base *state = m_pHeadStateObj; state != NULL; state = state->m_pNextState)
    {
        CSTATE_Pedestrian *pedestrianState = static_cast<CSTATE_Pedestrian *>(state);
        for (SndBase *sfxObj = state->GetHeadSFXOBJ(); sfxObj != NULL; sfxObj = sfxObj->m_pNextSFX)
        {
            if (sfxObj->GetSFX_ID() == kPedestrianSpeechSFXID && pedestrianState->GetPedestrianID() == pedestrianId)
                return const_cast<VoiceInfo *>(static_cast<SFXObj_PedestrianSpeech *>(sfxObj)->GetPedestrianVoiceInfoFromSfxObj());
        }
    }

    return NULL;
}

} // namespace Audio
} // namespace Sk8
