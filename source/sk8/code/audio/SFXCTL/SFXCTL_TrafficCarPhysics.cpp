// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::SFXCTL_TrafficCarPhysics: the traffic car sound controller, which follows a car's
/// position, facing, velocity and audio data, and the run-time type info of the car's engine and
/// exhaust 3D position controllers.

#include "sfxctl_trafficcarphysics.hpp"

#include <new>

#include "sfxctl_3dtrafficcarpos.hpp"
#include "audio/StateManager/statemgr_trafficcar.hpp"
#include "audio/States/state_trafficcar.hpp"
#include "coreallocator/icoreallocator.h"
#include "presentation/livingworld/livingworldpresentitymanager.h"
#include "presentation/livingworld/vehicle/presvehicle.h"
#include "presentation/presentation.h"
#include "scaffold/core/memory/memcategories.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/memory.h"

// The functions sit on their PDB lines (#line before each signature) so the assert reports the
// original line.

namespace Sk8 {
namespace Audio {

enum
{
    // Controller slots of the traffic car controller, by SFX id (SndBase::GetSFX_ID).
    kTrafficCarPosSFXID = 1,    ///< SFXCTL_3DTrafficCarPos (type id 262160 = 0x40010)
    kTrafficEngPosSFXID = 2,    ///< SFXCTL_3DTrafficEngPos (type id 262176 = 0x40020)
    kTrafficExhPosSFXID = 3,    ///< SFXCTL_3DTrafficExhPos (type id 262192 = 0x40030)
    kTrafficCarNoController = -1
};

// The type infos and their three functions came from one macro line each in the original.
#line 18
SndBase::TypeInfo SFXCTL_3DTrafficEngPos::s_TypeInfo = { 262176, "SFXCTL_3DTrafficEngPos", &SFXCTL_3DObjPos::s_TypeInfo, SFXCTL_3DTrafficEngPos::CreateObject };

// 0x8290D328
#line 18
SndBase::TypeInfo *SFXCTL_3DTrafficEngPos::GetTypeInfo() const
{
    return &SFXCTL_3DTrafficEngPos::s_TypeInfo;
}

// 0x8290D338
#line 18
const char *SFXCTL_3DTrafficEngPos::GetTypeName() const
{
    return SFXCTL_3DTrafficEngPos::s_TypeInfo.typeName;
}

/**
  \brief Creates a traffic car engine 3D position controller.
  \param allocator  Non-zero: allocate from the default allocator; zero: from the audio memory category.
  \return           The new controller, or NULL when out of memory.
*/
// 0x82923970
#line 18
SndBase *SFXCTL_3DTrafficEngPos::CreateObject(unsigned int allocator)
{
    if (allocator == 0)
    {
        SFXCTL_3DTrafficEngPos *controller = new (kMemCategory_Audio, "SFXCTL_3DTrafficEngPos", EA::Allocator::MEM_PERM) SFXCTL_3DTrafficEngPos;
        if (controller != NULL)
            return controller;
    }
    else
    {
        const char *name = s_TypeInfo.typeName;
        void *memory = EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(sizeof(SFXCTL_3DTrafficEngPos), name, EA::Allocator::MEM_PERM);
        if (memory != NULL)
            return new (memory) SFXCTL_3DTrafficEngPos;
    }

    return NULL;
}

#line 19
SndBase::TypeInfo SFXCTL_3DTrafficExhPos::s_TypeInfo = { 262192, "SFXCTL_3DTrafficExhPos", &SFXCTL_3DObjPos::s_TypeInfo, SFXCTL_3DTrafficExhPos::CreateObject };

// 0x8290D350
#line 19
SndBase::TypeInfo *SFXCTL_3DTrafficExhPos::GetTypeInfo() const
{
    return &SFXCTL_3DTrafficExhPos::s_TypeInfo;
}

// 0x8290D360
#line 19
const char *SFXCTL_3DTrafficExhPos::GetTypeName() const
{
    return SFXCTL_3DTrafficExhPos::s_TypeInfo.typeName;
}

/**
  \brief Creates a traffic car exhaust 3D position controller.
  \param allocator  Non-zero: allocate from the default allocator; zero: from the audio memory category.
  \return           The new controller, or NULL when out of memory.
*/
// 0x82923A88
#line 19
SndBase *SFXCTL_3DTrafficExhPos::CreateObject(unsigned int allocator)
{
    if (allocator == 0)
    {
        SFXCTL_3DTrafficExhPos *controller = new (kMemCategory_Audio, "SFXCTL_3DTrafficExhPos", EA::Allocator::MEM_PERM) SFXCTL_3DTrafficExhPos;
        if (controller != NULL)
            return controller;
    }
    else
    {
        const char *name = s_TypeInfo.typeName;
        void *memory = EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(sizeof(SFXCTL_3DTrafficExhPos), name, EA::Allocator::MEM_PERM);
        if (memory != NULL)
            return new (memory) SFXCTL_3DTrafficExhPos;
    }

    return NULL;
}

#line 23
SndBase::TypeInfo SFXCTL_TrafficCarPhysics::s_TypeInfo = { 262144, "SFXCTL_TrafficCarPhysics", &SFXCTL::s_TypeInfo, SFXCTL_TrafficCarPhysics::CreateObject };

// 0x8290D378
#line 23
SndBase::TypeInfo *SFXCTL_TrafficCarPhysics::GetTypeInfo() const
{
    return &SFXCTL_TrafficCarPhysics::s_TypeInfo;
}

// 0x8290D388
#line 23
const char *SFXCTL_TrafficCarPhysics::GetTypeName() const
{
    return SFXCTL_TrafficCarPhysics::s_TypeInfo.typeName;
}

/**
  \brief Creates a traffic car sound controller.
  \param allocator  Non-zero: allocate from the default allocator; zero: from the audio memory category.
  \return           The new controller, or NULL when out of memory.
*/
// 0x82923BA0
#line 23
SndBase *SFXCTL_TrafficCarPhysics::CreateObject(unsigned int allocator)
{
    if (allocator == 0)
    {
        SFXCTL_TrafficCarPhysics *controller = new (kMemCategory_Audio, "SFXCTL_TrafficCarPhysics", EA::Allocator::MEM_PERM) SFXCTL_TrafficCarPhysics;
        if (controller != NULL)
            return controller;
    }
    else
    {
        const char *name = s_TypeInfo.typeName;
        void *memory = EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(sizeof(SFXCTL_TrafficCarPhysics), name, EA::Allocator::MEM_PERM);
        if (memory != NULL)
            return new (memory) SFXCTL_TrafficCarPhysics;
    }

    return NULL;
}

// 0x8290D3A0
#line 25
SFXCTL_TrafficCarPhysics::SFXCTL_TrafficCarPhysics()
    : mVehicleAcceleration(0.0f)
    , mVehicleSpeed(0.0f)
    , mVehicleHornState(0)
    , mVehicleDistanceToCamera(0.0f)
    , mVehicleIsSkidding(0)
{
    mpTrafficCarState = NULL;
}

// 0x8290D418
#line 35
SFXCTL_TrafficCarPhysics::~SFXCTL_TrafficCarPhysics()
{
}

/**
  \brief Binds the controller to its state object, which is a traffic car state.
*/
// 0x8290D430
#line 40
void SFXCTL_TrafficCarPhysics::SetupSFX(CSTATE_Base *StateBase)
{
    SndBase::SetupSFX(StateBase);
    mpTrafficCarState = (CSTATE_TrafficCar *)m_pStateBase;
}

/**
  \brief Switches the mixer output on, clears the tracked vectors and points the car, engine and
         exhaust position controllers at them.
*/
// 0x8290D478
#line 47
void SFXCTL_TrafficCarPhysics::InitSFX()
{
    SndBase::InitSFX();

    mvCarPos = mvPrevCarPos = mvEngPos = mvExhPos = mvForward = mvVelocity = rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);

    // The engine and exhaust controllers are only checked through the car position controller.
    if (mpSFXCTLTrafficCarPosition != NULL)
    {
        mpSFXCTLTrafficCarPosition->AssignPositionVector(&mvCarPos);
        mpSFXCTLTrafficCarPosition->AssignDirectionVector(&mvForward);
        mpSFXCTLTrafficCarPosition->AssignVelocityVector(&mvVelocity);
        mpSFXCTLTrafficEngPosition->AssignPositionVector(&mvEngPos);
        mpSFXCTLTrafficEngPosition->AssignDirectionVector(&mvForward);
        mpSFXCTLTrafficEngPosition->AssignVelocityVector(&mvVelocity);
        mpSFXCTLTrafficExhPosition->AssignPositionVector(&mvExhPos);
        mpSFXCTLTrafficExhPosition->AssignDirectionVector(&mvForward);
        mpSFXCTLTrafficExhPosition->AssignVelocityVector(&mvVelocity);
    }
}

/**
  \brief Reads the car's position and facing from its presentation entity, places the engine and
         exhaust from them and copies the car's audio data (speed, acceleration, horn, skid, engine).
  \param t  Frame time (unused).
*/
// 0x82923D00
#line 70
void SFXCTL_TrafficCarPhysics::UpdateParams(float t)
{
    if (mpTrafficCarState == NULL)
        return;

    CSTATEMGR_TrafficCar *stateManager = (CSTATEMGR_TrafficCar *)mpTrafficCarState->m_pStateMgr;
    const unsigned int vehicleID = mpTrafficCarState->GetTrafficCarStateID();
    if (stateManager == NULL)
        return;

    const AudioPresentation::VehicleData *pTrafficCarPhysicsData = stateManager->FindVehicleByID(vehicleID);
    if (pTrafficCarPhysicsData == NULL)
        return;

#line 91
    XCORE_ASSERT(pTrafficCarPhysicsData->vehicleID == vehicleID);

    const LivingWorldPresentation &livingWorld = Presentation::Get()->GetLivingWorldPresentation();
    const cPresVehicle *vehicle = livingWorld.GetEntityManager().GetPresVehicle(pTrafficCarPhysicsData->vehicleID);
    if (vehicle == NULL)
        return;

    const rw::math::vpu::Matrix44 &localToWorld = vehicle->GetLocalToWorldMatrix();

    mvPrevCarPos = mvCarPos;
    mvForward = localToWorld.GetZ();
    mvForward = Normalize(mvForward);
    mvCarPos = localToWorld.GetW();

    // The engine sits 1 m in front of the car's origin.
    mvEngPos = mvCarPos + mvForward * 1.0f;
    // Binary bug, kept: meant as 1 m behind the car (mvCarPos - mvForward), but the terms are
    // mixed up: this is mvForward * mvCarPos - 1 per component.
    mvExhPos = mvForward * mvCarPos + -1.0f;

    mvVelocity = mvForward * pTrafficCarPhysicsData->speed;
    mVehicleSpeed = pTrafficCarPhysicsData->speed;
    mVehicleAcceleration = pTrafficCarPhysicsData->acceleration;
    mVehicleDistanceToCamera = pTrafficCarPhysicsData->distanceToCamera;
    mVehicleHornState = pTrafficCarPhysicsData->hornState;
    mVehicleIsSkidding = pTrafficCarPhysicsData->isSkidding;
    mVehicleEngineAttribKey = pTrafficCarPhysicsData->engineKey;
}

/**
  \brief The controllers this one needs attached: the car, engine and exhaust 3D position controllers.
  \param Index  Controller slot.
  \return       The SFX id of the controller wanted in that slot, or -1 for none.
*/
// 0x8290D648
#line 129
int SFXCTL_TrafficCarPhysics::GetController(int Index)
{
    switch (Index)
    {
    case 0:
        return kTrafficCarPosSFXID;
    case 1:
        return kTrafficEngPosSFXID;
    case 2:
        return kTrafficExhPosSFXID;
    default:
        return kTrafficCarNoController;
    }
}

/**
  \brief Keeps the controller if it is the car, engine or exhaust 3D position controller.
*/
// 0x8290D690
#line 143
void SFXCTL_TrafficCarPhysics::AttachController(SFXCTL *psfxctl)
{
    // Binary bug, kept: the cases have no breaks, so a controller is also stored in every slot after
    // its own (until the later controllers attach and overwrite them).
    switch (psfxctl->GetSFX_ID())
    {
    case kTrafficCarPosSFXID:
        mpSFXCTLTrafficCarPosition = (SFXCTL_3DTrafficCarPos *)psfxctl;
    case kTrafficEngPosSFXID:
        mpSFXCTLTrafficEngPosition = (SFXCTL_3DTrafficEngPos *)psfxctl;
    case kTrafficExhPosSFXID:
        mpSFXCTLTrafficExhPosition = (SFXCTL_3DTrafficExhPos *)psfxctl;
        break;
    }
}

} // namespace Audio
} // namespace Sk8
