// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Audio::CSTATEMGR_Collision: the audio state manager of the collision sounds, a fixed pool of
/// collision states of which the oldest is reused when all are playing.

#include "statemgr_collision.hpp"

#include "audio/States/state_collision.hpp"
#include "coreallocator/icoreallocator.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/util/ucrc.h"
#include "xcore/impl/memory.h"

// The functions sit on their PDB lines (#line before each signature).

namespace Sk8 {
namespace Audio {

enum
{
    kNumCollisionStates = 10,           ///< size of the collision state pool
    kCollisionStateSFXFlags = 1 << 0    ///< SFX objects of a collision state: SFXObj_Collision
};

#line 14
CSTATEMGR_Base::StateInfo CSTATEMGR_Collision::s_StateInfo = { 3, "CSTATEMGR_Collision", CSTATEMGR_Collision::CreateStateMan };

// 0x82957300
#line 13
CSTATEMGR_Base::StateInfo *CSTATEMGR_Collision::GetStateInfo() const
{
    return &CSTATEMGR_Collision::s_StateInfo;
}

// 0x82957310
#line 13
const char *CSTATEMGR_Collision::GetStateManName() const
{
    return CSTATEMGR_Collision::s_StateInfo.stateManName;
}

/**
  \brief Creates the collision state manager.
  \param allocator  Zero: from the audio memory category; non-zero: from the memory category named
                    after the class.
  \return           The new manager, or NULL when out of memory.
*/
// 0x8295A568
#line 13
CSTATEMGR_Base *CSTATEMGR_Collision::CreateStateMan(unsigned int allocator)
{
    if (allocator == 0)
        return new (kMemCategory_Audio, "CSTATEMGR_Collision", EA::Allocator::MEM_PERM) CSTATEMGR_Collision;
    else
        return new (xcore::MemCategoryID(s_StateInfo.stateManName), EA::Allocator::MEM_PERM) CSTATEMGR_Collision;
}

// 0x82957328
#line 17
CSTATEMGR_Collision::CSTATEMGR_Collision()
{
}

// 0x82957370
#line 22
CSTATEMGR_Collision::~CSTATEMGR_Collision()
{
}

/**
  \brief Starts gameplay: creates the pool of collision states.
*/
// 0x8295A718
#line 26
void CSTATEMGR_Collision::EnterGamePlay()
{
    for (int i = 0; i < kNumCollisionStates; ++i)
    {
        CSTATE_Base *state = CreateState(0);
        state->Setup(kCollisionStateSFXFlags);
    }

    bIsInitialized = true;
}

/**
  \brief A state for a new collision: a free one, else the one whose collision is the oldest
         (detached first).
  \param ObjectPtr  The collision to attach (not used here).
  \return           The state, or NULL when the manager has none.
*/
// 0x82957388
#line 37
CSTATE_Base *CSTATEMGR_Collision::GetFreeState(void *ObjectPtr)
{
    for (CSTATE_Base *state = m_pHeadStateObj; state != NULL; state = state->m_pNextState)
    {
        if (!state->IsAttached())
            return state;
    }

    // All states are playing: reuse the oldest collision's.
    unsigned int oldestTick = 0xFFFFFFFF;
    CSTATE_Collision *oldestState = NULL;
    for (CSTATE_Base *state = m_pHeadStateObj; state != NULL; state = state->m_pNextState)
    {
        CSTATE_Collision *collisionState = static_cast<CSTATE_Collision *>(state);
        if (collisionState->GetTick() < oldestTick)
        {
            oldestTick = collisionState->GetTick();
            oldestState = collisionState;
        }
    }

    if (oldestState != NULL)
    {
        oldestState->Detach();
        return oldestState;
    }

    return NULL;
}

} // namespace Audio
} // namespace Sk8
