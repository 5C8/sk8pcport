// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Audio::CSTATEMGR_Main: the audio state manager of the game as a whole, which owns the one
/// always-attached main state with the global SFX objects.

#include "statemgr_main.hpp"

#include "coreallocator/icoreallocator.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/util/ucrc.h"
#include "xcore/impl/memory.h"

// The functions sit on their PDB lines (#line before each signature).

namespace Sk8 {
namespace Audio {

enum
{
    /// SFX objects of the main state: indices 1-9 (announcer, music, master, camera man, 5 = no
    /// class, reverb, NIS, pause, speech); 0 (SFXObj_PlugInTest) is left out.
    kMainStateSFXFlags = 0x3FE
};

#line 13
CSTATEMGR_Base::StateInfo CSTATEMGR_Main::s_StateInfo = { 0, "CSTATEMGR_Main", CSTATEMGR_Main::CreateStateMan };

// 0x82957568
#line 12
CSTATEMGR_Base::StateInfo *CSTATEMGR_Main::GetStateInfo() const
{
    return &CSTATEMGR_Main::s_StateInfo;
}

// 0x82957578
#line 12
const char *CSTATEMGR_Main::GetStateManName() const
{
    return CSTATEMGR_Main::s_StateInfo.stateManName;
}

/**
  \brief Creates the main state manager.
  \param allocator  Zero: from the audio memory category; non-zero: from the memory category named
                    after the class.
  \return           The new manager, or NULL when out of memory.
*/
// 0x8295AA40
#line 12
CSTATEMGR_Base *CSTATEMGR_Main::CreateStateMan(unsigned int allocator)
{
    if (allocator == 0)
        return new (kMemCategory_Audio, "CSTATEMGR_Main", EA::Allocator::MEM_PERM) CSTATEMGR_Main;
    else
        return new (xcore::MemCategoryID(s_StateInfo.stateManName), EA::Allocator::MEM_PERM) CSTATEMGR_Main;
}

// 0x82957590
#line 16
CSTATEMGR_Main::CSTATEMGR_Main()
{
}

// 0x829575D8
#line 21
CSTATEMGR_Main::~CSTATEMGR_Main()
{
}

/**
  \brief Creates and attaches the main state, then sets the main map state type.
  \param m_eStateType  The main map state type (the state is created before it is set, with the
                       constructor's eMM_MAIN).
*/
// 0x8295ABF0
#line 25
void CSTATEMGR_Main::Initialize(eMAINMAPSTATES m_eStateType)
{
    CSTATE_Base *state = CreateState(0);
    state->Setup(kMainStateSFXFlags);
    state->Attach(NULL);
    this->m_eStateType = m_eStateType;
}

} // namespace Audio
} // namespace Sk8
