// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Audio::CSTATE_Pedestrian: the audio state of one pedestrian, a copy of its PedAudioState.

#include "state_pedestrian.hpp"

#include <string.h>

#include "coreallocator/icoreallocator.h"
#include "scaffold/core/memory/memcategories.h"
#include "xcore/impl/memory.h"

// The functions sit on their PDB lines (#line before each signature).

namespace Sk8 {
namespace Audio {

#line 10
CSTATE_Base::StateInfo CSTATE_Pedestrian::s_StateInfo = { 327680, "CSTATE_Pedestrian", &CSTATE_Base::s_StateInfo, CSTATE_Pedestrian::CreateState };

// 0x82959550
#line 9
CSTATE_Base::StateInfo *CSTATE_Pedestrian::GetStateInfo() const
{
    return &CSTATE_Pedestrian::s_StateInfo;
}

// 0x82959560
#line 9
const char *CSTATE_Pedestrian::GetStateName() const
{
    return CSTATE_Pedestrian::s_StateInfo.stateName;
}

/**
  \brief Creates a pedestrian audio state.
  \param allocator  Not used: the state comes from the audio memory category.
  \return           The new state, or NULL when out of memory.
*/
// 0x8295F2E0
#line 9
CSTATE_Base *CSTATE_Pedestrian::CreateState(unsigned int allocator)
{
    return new (kMemCategory_Audio, CSTATE_Pedestrian::s_StateInfo.stateName, EA::Allocator::MEM_PERM) CSTATE_Pedestrian;
}

// 0x8295C0A8
#line 12
CSTATE_Pedestrian::CSTATE_Pedestrian()
{
    // The same values as PedAudioState::PedAudioStateInit, but attatch is set before playSpeech
    // (the binary's store order; the inline sets playSpeech first). Written through a pointer as an
    // inlined member function would be: the direct mState stores schedule differently.
    PedAudioState *pedState = &mState;
    pedState->speed = 0.0f;
    pedState->pedestrianID = 0;
    pedState->distance = 0.0f;
    pedState->numRandoms = 0;
    pedState->playSfx = false;
    pedState->attatch = true;
    pedState->playSpeech = false;
    pedState->wasPlayerCollision = false;
    pedState->isStopped = false;
    pedState->isLeftFootTouching = false;
    pedState->isRightFootTouching = false;
    pedState->isJog = false;
    pedState->charSpchId = kSPCHLW_Invalid_Char_ID_Context;
    pedState->proID = kSPCHLW_Invalid_Pro_ID_;
    pedState->type = kSPCHLW_Invalid_CharType_Context;
    pedState->shoetype = eShoeType_MaleSoftOne;
    pedState->clothtype = ePedestrianClothType_Skin;
    pedState->state = ePedestrianAudioState_Max;
}

// 0x8295C168
#line 17
CSTATE_Pedestrian::~CSTATE_Pedestrian()
{
}

// 0x82959578
#line 20
void CSTATE_Pedestrian::UpdateParams(float t)
{
    CSTATE_Base::UpdateParams(t);
}

/**
  \brief Attaches the state to a pedestrian: copies the pedestrian's audio state.
  \param pAttachment  The pedestrian's PedAudioState (copied, not kept).
*/
// 0x82959580
#line 26
void CSTATE_Pedestrian::Attach(void *pAttachment)
{
    memcpy(&mState, pAttachment, sizeof(PedAudioState));
    CSTATE_Base::Attach(pAttachment);
}

// 0x829595E0
#line 32
bool CSTATE_Pedestrian::Detach()
{
    return CSTATE_Base::Detach() ? true : false;
}

} // namespace Audio
} // namespace Sk8
