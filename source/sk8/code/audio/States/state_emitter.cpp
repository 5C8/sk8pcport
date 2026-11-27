// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Audio::CSTATE_Emitter: the audio state of one world sound emitter, which owns the emitter's
/// tEmitterInfo while attached.

#include "state_emitter.hpp"

#include "coreallocator/icoreallocator.h"
#include "scaffold/core/memory/memcategories.h"
#include "xcore/impl/memory.h"

// The functions sit on their PDB lines (#line before each signature).

namespace Sk8 {
namespace Audio {

#line 10
CSTATE_Base::StateInfo CSTATE_Emitter::s_StateInfo = { 393216, "CSTATE_Emitter", &CSTATE_Base::s_StateInfo, CSTATE_Emitter::CreateState };

// 0x82959620
#line 9
CSTATE_Base::StateInfo *CSTATE_Emitter::GetStateInfo() const
{
    return &CSTATE_Emitter::s_StateInfo;
}

// 0x82959630
#line 9
const char *CSTATE_Emitter::GetStateName() const
{
    return CSTATE_Emitter::s_StateInfo.stateName;
}

/**
  \brief Creates an emitter audio state.
  \param allocator  Not used: the state comes from the audio memory category.
  \return           The new state, or NULL when out of memory.
*/
// 0x8295F3D0
#line 9
CSTATE_Base *CSTATE_Emitter::CreateState(unsigned int allocator)
{
    return new (kMemCategory_Audio, CSTATE_Emitter::s_StateInfo.stateName, EA::Allocator::MEM_PERM) CSTATE_Emitter;
}

// 0x8295C180
#line 13
CSTATE_Emitter::CSTATE_Emitter()
    : mpEmitterInfo(NULL)
{
}

// 0x8295C1E0
#line 17
CSTATE_Emitter::~CSTATE_Emitter()
{
    if (mpEmitterInfo != NULL)
    {
        delete mpEmitterInfo;
        mpEmitterInfo = NULL;
    }
}

/**
  \brief Attaches the state to an emitter and takes ownership of its tEmitterInfo.
  \param pAttachment  The emitter's tEmitterInfo.
*/
// 0x82959648
#line 26
void CSTATE_Emitter::Attach(void *pAttachment)
{
    mpEmitterInfo = static_cast<tEmitterInfo *>(pAttachment);
    CSTATE_Base::Attach(pAttachment);
}

/**
  \brief Detaches the state and frees the emitter's tEmitterInfo.
  \return  Always true.
*/
// 0x82959658
#line 33
bool CSTATE_Emitter::Detach()
{
    CSTATE_Base::Detach();

    if (mpEmitterInfo != NULL)
    {
        delete mpEmitterInfo;
        mpEmitterInfo = NULL;
    }

    return true;
}

} // namespace Audio
} // namespace Sk8
