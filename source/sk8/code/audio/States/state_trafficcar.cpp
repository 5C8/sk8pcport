// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Audio::CSTATE_TrafficCar: the audio state of one traffic car.

#include "state_trafficcar.hpp"

#include "coreallocator/icoreallocator.h"
#include "scaffold/core/memory/memcategories.h"
#include "xcore/impl/memory.h"

// The functions sit on their PDB lines (#line before each signature).

namespace Sk8 {
namespace Audio {

#line 12
CSTATE_Base::StateInfo CSTATE_TrafficCar::s_StateInfo = { 262144, "CSTATE_TrafficCar", &CSTATE_Base::s_StateInfo, CSTATE_TrafficCar::CreateState };

// 0x829594E0
#line 11
CSTATE_Base::StateInfo *CSTATE_TrafficCar::GetStateInfo() const
{
    return &CSTATE_TrafficCar::s_StateInfo;
}

// 0x829594F0
#line 11
const char *CSTATE_TrafficCar::GetStateName() const
{
    return CSTATE_TrafficCar::s_StateInfo.stateName;
}

/**
  \brief Creates a traffic car audio state.
  \param allocator  Not used: the state comes from the audio memory category.
  \return           The new state, or NULL when out of memory.
*/
// 0x8295F1A0
#line 11
CSTATE_Base *CSTATE_TrafficCar::CreateState(unsigned int allocator)
{
    return new (kMemCategory_Audio, CSTATE_TrafficCar::s_StateInfo.stateName, EA::Allocator::MEM_PERM) CSTATE_TrafficCar;
}

// 0x8295C030
#line 14
CSTATE_TrafficCar::CSTATE_TrafficCar()
    : mTrafficCarStateID(0)
{
}

// 0x8295C090
#line 19
CSTATE_TrafficCar::~CSTATE_TrafficCar()
{
}

// 0x82959508
#line 23
void CSTATE_TrafficCar::UpdateParams(float t)
{
    CSTATE_Base::UpdateParams(t);
}

/**
  \brief Attaches the state to a traffic car.
  \param pAttachment  Points at the car's traffic car state ID.
*/
// 0x82959510
#line 30
void CSTATE_TrafficCar::Attach(void *pAttachment)
{
    mTrafficCarStateID = *static_cast<unsigned int *>(pAttachment);
    CSTATE_Base::Attach(pAttachment);
}

/**
  \brief Detaches the state.
  \return  Always true.
*/
// 0x82959520
#line 36
bool CSTATE_TrafficCar::Detach()
{
    CSTATE_Base::Detach();
    return true;
}

} // namespace Audio
} // namespace Sk8
