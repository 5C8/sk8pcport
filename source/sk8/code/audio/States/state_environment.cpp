// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Audio::CSTATE_Environment: the audio state of the world environment (registration, construction).

#include "state_environment.hpp"

#include "coreallocator/icoreallocator.h"
#include "scaffold/core/memory/memcategories.h"
#include "xcore/impl/memory.h"

// The functions sit on their PDB lines (#line before each signature).

namespace Sk8 {
namespace Audio {

#line 10
CSTATE_Base::StateInfo CSTATE_Environment::s_StateInfo = { 131072, "CSTATE_Environment", &CSTATE_Base::s_StateInfo, CSTATE_Environment::CreateState };

// 0x829593A0
#line 9
CSTATE_Base::StateInfo *CSTATE_Environment::GetStateInfo() const
{
    return &CSTATE_Environment::s_StateInfo;
}

// 0x829593B0
#line 9
const char *CSTATE_Environment::GetStateName() const
{
    return CSTATE_Environment::s_StateInfo.stateName;
}

/**
  \brief Creates an environment audio state.
  \param allocator  Not used: the state comes from the audio memory category.
  \return           The new state, or NULL when out of memory.
*/
// 0x8295ECB8
#line 9
CSTATE_Base *CSTATE_Environment::CreateState(unsigned int allocator)
{
    return new (kMemCategory_Audio, CSTATE_Environment::s_StateInfo.stateName, EA::Allocator::MEM_PERM) CSTATE_Environment;
}

// 0x8295BE30
#line 12
CSTATE_Environment::CSTATE_Environment()
{
}

// 0x8295BE90
#line 16
CSTATE_Environment::~CSTATE_Environment()
{
}

} // namespace Audio
} // namespace Sk8
