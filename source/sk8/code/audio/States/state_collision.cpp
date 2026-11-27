// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Audio::CSTATE_Collision: the audio state of one collision sound, which owns the collision's
/// tCollisionInfo while attached.

#include "state_collision.hpp"

#include "audio/music/musictasks.h"
#include "coreallocator/icoreallocator.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/util/singletonholder.h"
#include "sim/sim.h"
#include "xcore/impl/memory.h"

// The functions sit on their PDB lines (#line before each signature).

namespace Sk8 {
namespace Audio {

#line 11
CSTATE_Base::StateInfo CSTATE_Collision::s_StateInfo = { 196608, "CSTATE_Collision", &CSTATE_Base::s_StateInfo, CSTATE_Collision::CreateState };

// 0x82959310
#line 10
CSTATE_Base::StateInfo *CSTATE_Collision::GetStateInfo() const
{
    return &CSTATE_Collision::s_StateInfo;
}

// 0x82959320
#line 10
const char *CSTATE_Collision::GetStateName() const
{
    return CSTATE_Collision::s_StateInfo.stateName;
}

/**
  \brief Creates a collision audio state.
  \param allocator  Not used: the state comes from the audio memory category.
  \return           The new state, or NULL when out of memory.
*/
// 0x8295EAC8
#line 10
CSTATE_Base *CSTATE_Collision::CreateState(unsigned int allocator)
{
    return new (kMemCategory_Audio, CSTATE_Collision::s_StateInfo.stateName, EA::Allocator::MEM_PERM) CSTATE_Collision;
}

// 0x8295BD58
#line 14
CSTATE_Collision::CSTATE_Collision()
    : mpCollisionInfo(NULL)
{
}

// 0x8295BDB8
#line 18
CSTATE_Collision::~CSTATE_Collision()
{
    if (mpCollisionInfo != NULL)
    {
        delete mpCollisionInfo;
        mpCollisionInfo = NULL;
    }
}

// 0x82959338
#line 27
void CSTATE_Collision::UpdateParams(float t)
{
    CSTATE_Base::UpdateParams(t);
}

/**
  \brief Attaches the state to a collision: takes ownership of its tCollisionInfo and notes the
         simulation tick it happened on.
  \param pAttachment  The collision's tCollisionInfo.
*/
// 0x8295EC38
#line 32
void CSTATE_Collision::Attach(void *pAttachment)
{
    mTick = TheSimulation::Get().GetGameTick();
    mpCollisionInfo = static_cast<tCollisionInfo *>(pAttachment);
    CSTATE_Base::Attach(pAttachment);
}

/**
  \brief Detaches the state and frees the collision's tCollisionInfo.
  \return  Always true.
*/
// 0x82959340
#line 40
bool CSTATE_Collision::Detach()
{
    CSTATE_Base::Detach();

    if (mpCollisionInfo != NULL)
    {
        delete mpCollisionInfo;
        mpCollisionInfo = NULL;
    }

    return true;
}

} // namespace Audio
} // namespace Sk8
