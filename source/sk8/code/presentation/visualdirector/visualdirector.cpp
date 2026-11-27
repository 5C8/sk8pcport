// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::VisualDirector::VDManager: owns the visual director's simulation and presentation states and moves
/// their data through the data system.
#include "visualdirector.h"

#include "vdpresentationstate.h"
#include "vdsimulationstate.h"
#include "dataman/dataprovider.h"

namespace Sk8 {
namespace VisualDirector {

/// Allocates the presentation and simulation states in the render memory category.
// 0x82E8C100
#line 17
VDManager::VDManager()
{
    mpVDPresentationState = new (kMemCategory_Render, "VisualDirector::PresentationState", EA::Allocator::MEM_PERM) VDPresentationState();
    mpVDSimulationState = new (kMemCategory_Render, "VisualDirector::SimulationState", EA::Allocator::MEM_PERM) VDSimulationState();
}

/// Frees both states. Their implementations are never freed (neither state has a destructor): shipped leak, kept.
// 0x82E83FE0
#line 23
VDManager::~VDManager()
{
    delete mpVDPresentationState;
    delete mpVDSimulationState;
}

/**
  \brief Writes the simulation's visual director data to the frame.
  \param provider  The data provider of the frame.
  \param obj_      The simulation.
*/
// 0x82E8C200
#line 29
void VDManager::DoSubmit(DataSystem::DataProvider *provider, const Sk8::Simulation *obj_) const
{
    XCORE_ASSERT(obj_);
    mpVDSimulationState->WriteData(provider, *obj_);
}

/**
  \brief Reads a recorded frame's visual director data into the presentation state.
  \param restoredata  The restored frame data.
  \param percent      Interpolation position within the frame.
*/
// 0x82E89930
#line 36
void VDManager::DoRestore(const DataSystem::IRestoreable::RestoreData &restoredata, float percent)
{
    mpVDPresentationState->ReadData(restoredata, percent);
}

} // namespace VisualDirector
} // namespace Sk8
