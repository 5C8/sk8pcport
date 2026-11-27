// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Audio::CSTATEMGR_Emitter: the audio state manager of the world sound emitters, a fixed pool
/// of emitter states.

#include "statemgr_emitters.hpp"

#include "coreallocator/icoreallocator.h"
#include "scaffold/core/memory/memcategories.h"
#include "xcore/impl/memory.h"

// The functions sit on their PDB lines (#line before each signature).

namespace Sk8 {
namespace Audio {

enum
{
    kNumEmitterStates = 5,              ///< size of the emitter state pool
    kEmitterStateSFXFlags = 1 << 0      ///< SFX objects of an emitter state: SFXObj_Emitter
};

#line 13
CSTATEMGR_Base::StateInfo CSTATEMGR_Emitter::s_StateInfo = { 6, "CSTATEMGR_Emitter", CSTATEMGR_Emitter::CreateStateMan };

// 0x829582F0
#line 12
CSTATEMGR_Base::StateInfo *CSTATEMGR_Emitter::GetStateInfo() const
{
    return &CSTATEMGR_Emitter::s_StateInfo;
}

// 0x82958300
#line 12
const char *CSTATEMGR_Emitter::GetStateManName() const
{
    return CSTATEMGR_Emitter::s_StateInfo.stateManName;
}

/**
  \brief Creates the emitter state manager.
  \param allocator  Zero: from the audio memory category; non-zero: from the default allocator.
  \return           The new manager, or NULL when out of memory.
*/
// 0x8295B578
#line 12
CSTATEMGR_Base *CSTATEMGR_Emitter::CreateStateMan(unsigned int allocator)
{
    if (allocator == 0)
    {
        CSTATEMGR_Emitter *stateManager = new (kMemCategory_Audio, "CSTATEMGR_Emitter", EA::Allocator::MEM_PERM) CSTATEMGR_Emitter;
        if (stateManager != NULL)
            return stateManager;
    }
    else
    {
        const char *name = s_StateInfo.stateManName;
        void *memory = EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(sizeof(CSTATEMGR_Emitter), name, EA::Allocator::MEM_PERM);
        if (memory != NULL)
            return new (memory) CSTATEMGR_Emitter;
    }

    return NULL;
}

// 0x82958318
#line 16
CSTATEMGR_Emitter::CSTATEMGR_Emitter()
{
}

// 0x82958360
#line 21
CSTATEMGR_Emitter::~CSTATEMGR_Emitter()
{
}

/**
  \brief Starts gameplay: creates the pool of emitter states.
*/
// 0x8295B730
#line 25
void CSTATEMGR_Emitter::EnterGamePlay()
{
    for (int i = 0; i < kNumEmitterStates; ++i)
    {
        CSTATE_Base *state = CreateState(0);
        state->Setup(kEmitterStateSFXFlags);
    }

    bIsInitialized = true;
}

/**
  \brief The first emitter state not attached to an emitter.
  \param ObjectPtr  Not used.
*/
// 0x82958378
#line 36
CSTATE_Base *CSTATEMGR_Emitter::GetFreeState(void *ObjectPtr)
{
    for (CSTATE_Base *state = m_pHeadStateObj; state != NULL; state = state->m_pNextState)
    {
        if (!state->IsAttached())
            return state;
    }

    return NULL;
}

} // namespace Audio
} // namespace Sk8
