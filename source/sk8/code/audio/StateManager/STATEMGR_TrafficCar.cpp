// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Audio::CSTATEMGR_TrafficCar: the audio state manager of the traffic cars. It keeps a pool of
/// traffic car states attached to the cars nearest to the listener the presentation reports.

#include "statemgr_trafficcar.hpp"

#include "audio/sndutils.h"
#include "audio/States/state_trafficcar.hpp"
#include "coreallocator/icoreallocator.h"
#include "presentation/presentation.h"
#include "scaffold/core/memory/memcategories.h"
#include "xcore/impl/memory.h"
#include "xcore/impl/print.h"

// The functions sit on their PDB lines (#line before each signature) so the prints report the
// original lines.

namespace Sk8 {
namespace Audio {

enum
{
    kNumTrafficCarStates = 6,           ///< size of the traffic car state pool (= cars heard at once)
    /// SFX objects of a traffic car state: SFXObj_TrafficEngine, Skids, Horn and Woosh.
    kTrafficCarStateSFXFlags = 0xF
};

/// Seconds of gameplay before the cars are first attached (the buffer is never reset: from then on
/// they are reattached every update).
#define STATEMGR_TRAFFICCAR_LOAD_DELAY 4.0f

#line 25
CSTATEMGR_Base::StateInfo CSTATEMGR_TrafficCar::s_StateInfo = { 4, "CSTATEMGR_TrafficCar", CSTATEMGR_TrafficCar::CreateStateMan };

/// Debug switch: print the car each traffic state is attached to on the next update.
bool DEBUG_TRAFFIC_CAR_CONNECTIONS;

// 0x82957B80
#line 24
CSTATEMGR_Base::StateInfo *CSTATEMGR_TrafficCar::GetStateInfo() const
{
    return &CSTATEMGR_TrafficCar::s_StateInfo;
}

// 0x82957B90
#line 24
const char *CSTATEMGR_TrafficCar::GetStateManName() const
{
    return CSTATEMGR_TrafficCar::s_StateInfo.stateManName;
}

/**
  \brief Creates the traffic car state manager.
  \param allocator  Zero: from the audio memory category; non-zero: from the default allocator.
  \return           The new manager, or NULL when out of memory.
*/
// 0x8295AEB8
#line 24
CSTATEMGR_Base *CSTATEMGR_TrafficCar::CreateStateMan(unsigned int allocator)
{
    if (allocator == 0)
    {
        CSTATEMGR_TrafficCar *stateManager = new (kMemCategory_Audio, "CSTATEMGR_TrafficCar", EA::Allocator::MEM_PERM) CSTATEMGR_TrafficCar;
        if (stateManager != NULL)
            return stateManager;
    }
    else
    {
        const char *name = s_StateInfo.stateManName;
        void *memory = EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(sizeof(CSTATEMGR_TrafficCar), name, EA::Allocator::MEM_PERM);
        if (memory != NULL)
            return new (memory) CSTATEMGR_TrafficCar;
    }

    return NULL;
}

// 0x82957BA8
#line 28
CSTATEMGR_TrafficCar::CSTATEMGR_TrafficCar()
    : mNumVehiclesAround(0),
      mNumWhooshes(0),
      mLoadBuffer(0.0f)
{
}

// 0x82957BF8
#line 36
CSTATEMGR_TrafficCar::~CSTATEMGR_TrafficCar()
{
}

/**
  \brief Starts gameplay: creates the pool of traffic car states.
*/
// 0x8295B090
#line 40
void CSTATEMGR_TrafficCar::EnterGamePlay()
{
    for (int i = 0; i < kNumTrafficCarStates; ++i)
    {
        CSTATE_Base *state = CreateState(0);
        state->Setup(kTrafficCarStateSFXFlags);
    }

    mLoadBuffer = 0.0f;
    bIsInitialized = true;
}

/**
  \brief Finds a car the presentation reports around the listener.
  \param vehicleID  The car's ID.
  \return           Its presentation data, or NULL.
*/
// 0x8295B128
#line 53
const AudioPresentation::VehicleData *CSTATEMGR_TrafficCar::FindVehicleByID(unsigned int vehicleID)
{
    const AudioPresentation &audio = Presentation::Get()->GetAudioPresentation();
    for (int i = 0; i < mNumVehiclesAround; ++i)
    {
        const AudioPresentation::VehicleData *vehicle = audio.GetVehicle(i);
        if (vehicle != NULL && vehicleID == vehicle->vehicleID)
            return vehicle;
    }

    return NULL;
}

/**
  \brief Once the load delay has passed: detaches the states whose car is no longer among the
         nearest kNumTrafficCarStates, attaches free states to the new ones, then updates the states.
  \param t  Frame time step.
*/
// 0x8295B1F0
#line 68
void CSTATEMGR_TrafficCar::UpdateParams(float t)
{
    mLoadBuffer += t;
    if (mLoadBuffer >= STATEMGR_TRAFFICCAR_LOAD_DELAY)
    {
        const AudioPresentation &audio = Presentation::Get()->GetAudioPresentation();

        unsigned int vehicleIDsToAttach[kNumTrafficCarStates];
        for (int i = 0; i < kNumTrafficCarStates; ++i)
            vehicleIDsToAttach[i] = 0;

        mNumVehiclesAround = audio.GetVehicleCount();
        const int numVehicles = Utils::IntClamp(mNumVehiclesAround, 0, kNumTrafficCarStates);
        for (int i = 0; i < numVehicles; ++i)
        {
            const AudioPresentation::VehicleData *vehicle = audio.GetVehicle(i);
            if (vehicle != NULL)
                vehicleIDsToAttach[i] = vehicle->vehicleID;
        }

        // Keep the states whose car is still near (its ID is then taken off the list), detach the rest.
        for (CSTATE_Base *state = m_pHeadStateObj; state != NULL; state = state->m_pNextState)
        {
            if (state->IsAttached())
            {
                CSTATE_TrafficCar *trafficCarState = static_cast<CSTATE_TrafficCar *>(state);
                bool stillNear = false;
                for (int i = 0; i < numVehicles; ++i)
                {
                    if (trafficCarState->GetTrafficCarStateID() == vehicleIDsToAttach[i])
                    {
                        stillNear = true;
                        vehicleIDsToAttach[i] = 0;
                        break;
                    }
                }

                if (!stillNear)
                    state->Detach();
            }
        }

        // Attach free states to the cars left on the list.
        if (mNumVehiclesAround > 0)
        {
            for (int i = 0; i < numVehicles; ++i)
            {
                if (vehicleIDsToAttach[i] != 0)
                {
                    CSTATE_Base *state = GetFreeState(NULL);
                    if (state != NULL)
                        state->Attach(&vehicleIDsToAttach[i]);
                }
            }
        }

        CSTATEMGR_Base::UpdateParams(t);

        if (DEBUG_TRAFFIC_CAR_CONNECTIONS)
        {
            DebugDisplayTrafficConnections();
            DEBUG_TRAFFIC_CAR_CONNECTIONS = false;
        }
    }
}

/**
  \brief Debug: prints the number of cars around and the car each state is attached to.
*/
// 0x82957C10
#line 145
void CSTATEMGR_TrafficCar::DebugDisplayTrafficConnections()
{
    CSTATE_Base *state = m_pHeadStateObj;
    int stateIndex = 0;
#line 149
    XCORE_PRINT("Audio", "numVehiclesAround %d\n", mNumVehiclesAround);

    while (state != NULL)
    {
        if (state->IsAttached())
        {
#line 155
            XCORE_PRINT("Audio", "%d Attached : %d\n", stateIndex, static_cast<CSTATE_TrafficCar *>(state)->GetTrafficCarStateID());
        }
        else
        {
#line 159
            XCORE_PRINT("Audio", "%d Not Attached\n", stateIndex);
        }

        state = state->m_pNextState;
        ++stateIndex;
    }
}

/**
  \brief The first traffic car state not attached to a car.
  \param ObjectPtr  Not used.
*/
// 0x82957D08
#line 167
CSTATE_Base *CSTATEMGR_TrafficCar::GetFreeState(void *ObjectPtr)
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
