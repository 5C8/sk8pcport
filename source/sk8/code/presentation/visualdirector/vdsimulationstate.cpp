// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::VisualDirector::VDSimulationState: owns the VDWriter that publishes the simulation's visual director data.
#include "vdsimulationstate.h"

#include "dataman/dataprovider.h"
#include "sim/sim.h"

namespace Sk8 {
namespace VisualDirector {

/**
  \brief Writes the simulation's visual director data.
  \param provider  The data provider to write to.
  \param sim       The simulation to read.
*/
// 0x82E8C1E8
#line 20
void VDSimulationState::Implementation::WriteData(DataSystem::DataProvider *provider, const Sk8::Simulation &sim)
{
    mWriter.WriteData(provider, sim);
}

/// Allocates the implementation (the VDWriter) in the render memory category.
// 0x82E8AF98
#line 28
VDSimulationState::VDSimulationState()
{
    mpImpl = new (kMemCategory_Render, "VisualDirector::VDSimulationState::Implementation", EA::Allocator::MEM_PERM) VDSimulationState::Implementation;
}

/**
  \brief Writes the simulation's visual director data.
  \param provider  The data provider to write to.
  \param sim       The simulation to read.
*/
// 0x82E8C1F0
#line 33
void VDSimulationState::WriteData(DataSystem::DataProvider *provider, const Sk8::Simulation &sim)
{
    // Calls the writer directly, not Implementation::WriteData.
    mpImpl->mWriter.WriteData(provider, sim);
}

} // namespace VisualDirector
} // namespace Sk8
