// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::VisualDirector::VDSimulationState: writes the simulation state into the visual director data.

#ifndef PRESENTATION_VISUALDIRECTOR_VDSIMULATIONSTATE_H
#define PRESENTATION_VISUALDIRECTOR_VDSIMULATIONSTATE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "vdwriter.h"
#include "singletons/theprintchannelmanager.h"

namespace DataSystem {

class DataProvider;

} // namespace DataSystem

namespace Sk8 {

class Simulation;

namespace VisualDirector {

/// Handle to the visual director's simulation writer: the constructor allocates the Implementation (a VDWriter,
/// 464 bytes, in the render memory category) and WriteData forwards to VDWriter::WriteData, which publishes the
/// simulation's visual director data to the data provider.
class VDSimulationState
{
public:
    /// The private part of VDSimulationState: holds the VDWriter.
    class Implementation
    {
    public:
        VDWriter mWriter;

        void WriteData(DataSystem::DataProvider *provider, const Sk8::Simulation &sim);
    };

private:
    VDSimulationState::Implementation *mpImpl;

public:
    VDSimulationState();

    void WriteData(DataSystem::DataProvider *provider, const Sk8::Simulation &sim);
};

} // namespace VisualDirector
} // namespace Sk8

#endif // PRESENTATION_VISUALDIRECTOR_VDSIMULATIONSTATE_H
