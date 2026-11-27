// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Audio::CSTATE_Main: the audio state of the game as a whole (registration, construction).

#include "state_main.hpp"

#include "coreallocator/icoreallocator.h"
#include "scaffold/core/memory/memcategories.h"
#include "xcore/impl/memory.h"

// The functions sit on their PDB lines (#line before each signature).

namespace Sk8 {
namespace Audio {

#line 10
CSTATE_Base::StateInfo CSTATE_Main::s_StateInfo = { 0, "CSTATE_Main", &CSTATE_Base::s_StateInfo, CSTATE_Main::CreateState };

// 0x829593C8
#line 9
CSTATE_Base::StateInfo *CSTATE_Main::GetStateInfo() const
{
    return &CSTATE_Main::s_StateInfo;
}

// 0x829593D8
#line 9
const char *CSTATE_Main::GetStateName() const
{
    return CSTATE_Main::s_StateInfo.stateName;
}

/**
  \brief Creates a main audio state.
  \param allocator  Not used: the state comes from the audio memory category.
  \return           The new state, or NULL when out of memory.
*/
// 0x8295EDF8
#line 9
CSTATE_Base *CSTATE_Main::CreateState(unsigned int allocator)
{
    return new (kMemCategory_Audio, CSTATE_Main::s_StateInfo.stateName, EA::Allocator::MEM_PERM) CSTATE_Main;
}

// 0x8295BEA8
#line 12
CSTATE_Main::CSTATE_Main()
{
}

// 0x8295BF08
#line 16
CSTATE_Main::~CSTATE_Main()
{
}

} // namespace Audio
} // namespace Sk8
