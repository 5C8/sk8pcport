// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::SFXCTL_PedestrianPhysics: the pedestrian sound controller, which follows a pedestrian's
/// position, facing and velocity, and the run-time type info of the pedestrian 3D position controller.

#include "sfxctl_pedestrianphysics.hpp"

#include <new>

#include "audio/States/state_pedestrian.hpp"
#include "coreallocator/icoreallocator.h"
#include "presentation/livingworld/livingworldpresentitymanager.h"
#include "presentation/livingworld/pedestrian/prespedestrian.h"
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
    kPedestrianPosSFXID = 1,    ///< SFX id (SndBase::GetSFX_ID) of SFXCTL_3DPedestrianPos (type id 327696 = 0x50010)
    kPedestrianNoController = -1
};

// The type info and its three functions came from one macro line of the original.
#line 15
SndBase::TypeInfo SFXCTL_3DPedestrianPos::s_TypeInfo = { 327696, "SFXCTL_3DPedestrianPos", &SFXCTL_3DObjPos::s_TypeInfo, SFXCTL_3DPedestrianPos::CreateObject };

// 0x8290D970
#line 15
SndBase::TypeInfo *SFXCTL_3DPedestrianPos::GetTypeInfo() const
{
    return &SFXCTL_3DPedestrianPos::s_TypeInfo;
}

// 0x8290D980
#line 15
const char *SFXCTL_3DPedestrianPos::GetTypeName() const
{
    return SFXCTL_3DPedestrianPos::s_TypeInfo.typeName;
}

/**
  \brief Creates a pedestrian 3D position controller.
  \param allocator  Non-zero: allocate from the default allocator; zero: from the audio memory category.
  \return           The new controller, or NULL when out of memory.
*/
// 0x8292BA10
#line 15
SndBase *SFXCTL_3DPedestrianPos::CreateObject(unsigned int allocator)
{
    if (allocator == 0)
    {
        SFXCTL_3DPedestrianPos *controller = new (kMemCategory_Audio, "SFXCTL_3DPedestrianPos", EA::Allocator::MEM_PERM) SFXCTL_3DPedestrianPos;
        if (controller != NULL)
            return controller;
    }
    else
    {
        const char *name = s_TypeInfo.typeName;
        void *memory = EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(sizeof(SFXCTL_3DPedestrianPos), name, EA::Allocator::MEM_PERM);
        if (memory != NULL)
            return new (memory) SFXCTL_3DPedestrianPos;
    }

    return NULL;
}

#line 19
SndBase::TypeInfo SFXCTL_PedestrianPhysics::s_TypeInfo = { 327680, "SFXCTL_PedestrianPhysics", &SFXCTL::s_TypeInfo, SFXCTL_PedestrianPhysics::CreateObject };

// 0x8290D998
#line 19
SndBase::TypeInfo *SFXCTL_PedestrianPhysics::GetTypeInfo() const
{
    return &SFXCTL_PedestrianPhysics::s_TypeInfo;
}

// 0x8290D9A8
#line 19
const char *SFXCTL_PedestrianPhysics::GetTypeName() const
{
    return SFXCTL_PedestrianPhysics::s_TypeInfo.typeName;
}

/**
  \brief Creates a pedestrian sound controller.
  \param allocator  Non-zero: allocate from the default allocator; zero: from the audio memory category.
  \return           The new controller, or NULL when out of memory.
*/
// 0x829240F8
#line 19
SndBase *SFXCTL_PedestrianPhysics::CreateObject(unsigned int allocator)
{
    if (allocator == 0)
    {
        SFXCTL_PedestrianPhysics *controller = new (kMemCategory_Audio, "SFXCTL_PedestrianPhysics", EA::Allocator::MEM_PERM) SFXCTL_PedestrianPhysics;
        if (controller != NULL)
            return controller;
    }
    else
    {
        const char *name = s_TypeInfo.typeName;
        void *memory = EA::Allocator::ICoreAllocator::GetDefaultAllocator()->Alloc(sizeof(SFXCTL_PedestrianPhysics), name, EA::Allocator::MEM_PERM);
        if (memory != NULL)
            return new (memory) SFXCTL_PedestrianPhysics;
    }

    return NULL;
}

// 0x8290D9C0
#line 22
SFXCTL_PedestrianPhysics::SFXCTL_PedestrianPhysics()
    : mpSFXCTLPedestrianPosition(NULL)
    , mpPedestrianState(NULL)
{
}

// 0x8290DA20
#line 26
SFXCTL_PedestrianPhysics::~SFXCTL_PedestrianPhysics()
{
}

/**
  \brief Binds the controller to its state object, which is a pedestrian state.
*/
// 0x8290DA38
#line 30
void SFXCTL_PedestrianPhysics::SetupSFX(CSTATE_Base *StateBase)
{
    SndBase::SetupSFX(StateBase);
    mpPedestrianState = (CSTATE_Pedestrian *)m_pStateBase;
}

/**
  \brief The controllers this one needs attached: only the pedestrian 3D position controller.
  \param Index  Controller slot.
  \return       The SFX id of the controller wanted in that slot, or -1 for none.
*/
// 0x8290DA80
#line 37
int SFXCTL_PedestrianPhysics::GetController(int Index)
{
    return Index == 0 ? kPedestrianPosSFXID : kPedestrianNoController;
}

/**
  \brief Keeps the controller if it is the pedestrian 3D position controller.
*/
// 0x8290DAA0
#line 47
void SFXCTL_PedestrianPhysics::AttachController(SFXCTL *psfxctl)
{
    if (psfxctl->GetSFX_ID() == kPedestrianPosSFXID)
        mpSFXCTLPedestrianPosition = (SFXCTL_3DPedestrianPos *)psfxctl;
}

/**
  \brief Switches the mixer output on, clears the tracked vectors and points the position
         controller at them.
*/
// 0x8290DAC0
#line 58
void SFXCTL_PedestrianPhysics::InitSFX()
{
    SndBase::InitSFX();

    mvPedestrianPos = mvPrevPedestrianPos = mvForward = mvVelocity = rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);

    if (mpSFXCTLPedestrianPosition != NULL)
    {
        mpSFXCTLPedestrianPosition->AssignPositionVector(&mvPedestrianPos);
        mpSFXCTLPedestrianPosition->AssignDirectionVector(&mvForward);
        mpSFXCTLPedestrianPosition->AssignVelocityVector(&mvVelocity);
    }
}

/**
  \brief Reads the pedestrian's position and facing from its presentation entity and derives its
         velocity from the facing and the speed its state reports.
  \param t  Frame time (unused).
*/
// 0x829242A8
#line 76
void SFXCTL_PedestrianPhysics::UpdateParams(float t)
{
    unsigned int pedestrianId = 0;
    if (mpPedestrianState != NULL)
        pedestrianId = mpPedestrianState->GetPedestrianID();

#line 87
    XCORE_ASSERT(pedestrianId != 0);

    const LivingWorldPresentation &livingWorld = Presentation::Get()->GetLivingWorldPresentation();
    const cPresPedestrian *pedestrian = livingWorld.GetEntityManager().GetPresPedestrian(pedestrianId);
    if (pedestrian != NULL)
    {
        const rw::math::vpu::Matrix44 &localToWorld = pedestrian->GetLocalToWorldMatrix();

        mvPrevPedestrianPos = mvPedestrianPos;
        mvForward = localToWorld.GetZ();
        mvForward = Normalize(mvForward);
        mvPedestrianPos = localToWorld.GetW();
        mvVelocity = mvForward * mpPedestrianState->GetPedestrianSpeed();
    }
}

} // namespace Audio
} // namespace Sk8
