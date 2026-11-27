// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Audio::CSTATEMGR_Environment: the audio state manager of the world environment, which owns
/// the one always-attached environment (ambience) state.

#include "statemgr_environment.hpp"

#include "coreallocator/icoreallocator.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/util/ucrc.h"
#include "xcore/impl/memory.h"

// The functions sit on their PDB lines (#line before each signature).

namespace Sk8 {
namespace Audio {

enum
{
    kEnvironmentStateSFXFlags = 1 << 0  ///< SFX objects of the environment state: SFXObj_Ambience
};

#line 13
CSTATEMGR_Base::StateInfo CSTATEMGR_Environment::s_StateInfo = { 2, "CSTATEMGR_Environment", CSTATEMGR_Environment::CreateStateMan };

// 0x829574E0
#line 12
CSTATEMGR_Base::StateInfo *CSTATEMGR_Environment::GetStateInfo() const
{
    return &CSTATEMGR_Environment::s_StateInfo;
}

// 0x829574F0
#line 12
const char *CSTATEMGR_Environment::GetStateManName() const
{
    return CSTATEMGR_Environment::s_StateInfo.stateManName;
}

/**
  \brief Creates the environment state manager.
  \param allocator  Zero: from the audio memory category; non-zero: from the memory category named
                    after the class.
  \return           The new manager, or NULL when out of memory.
*/
// 0x8295A800
#line 12
CSTATEMGR_Base *CSTATEMGR_Environment::CreateStateMan(unsigned int allocator)
{
    if (allocator == 0)
        return new (kMemCategory_Audio, "CSTATEMGR_Environment", EA::Allocator::MEM_PERM) CSTATEMGR_Environment;
    else
        return new (xcore::MemCategoryID(s_StateInfo.stateManName), EA::Allocator::MEM_PERM) CSTATEMGR_Environment;
}

// 0x82957508
#line 16
CSTATEMGR_Environment::CSTATEMGR_Environment()
{
}

// 0x82957550
#line 21
CSTATEMGR_Environment::~CSTATEMGR_Environment()
{
}

/**
  \brief Starts gameplay: creates the environment state and attaches it (to nothing: it is global).
*/
// 0x8295A9B0
#line 25
void CSTATEMGR_Environment::EnterGamePlay()
{
    CSTATE_Base *state = CreateState(0);
    state->Setup(kEnvironmentStateSFXFlags);
    state->Attach(NULL);
    bIsInitialized = true;
}

} // namespace Audio
} // namespace Sk8
