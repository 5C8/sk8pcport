// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::VisualDirector::VDManager: the visual director (camera direction of replays and NIS),
/// split into its presentation and simulation states.
#ifndef PRESENTATION_VISUALDIRECTOR_VISUALDIRECTOR_H
#define PRESENTATION_VISUALDIRECTOR_VISUALDIRECTOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "dataman/irestoreable.h"
#include "sim/sim.h"

namespace DataSystem {

class DataProvider;

} // namespace DataSystem

namespace Sk8 {

template <typename T>
class PresentationObj;

namespace VisualDirector {

class VDPresentationState;
class VDSimulationState;

/// The visual director: its presentation state and simulation state; its submitted data is
/// 1024 bytes.
class VDManager
{
    friend class PresentationObj<VDManager>;
    typedef Sk8::Simulation SourceObject;
    VDPresentationState *mpVDPresentationState;
    VDSimulationState *mpVDSimulationState;

    // 0x82E48150
    unsigned int GetMaxBufferSize() const
    {
        return 1024;
    }

    void DoSubmit(DataSystem::DataProvider *provider, const Sk8::Simulation *obj_) const;

    void DoRestore(const DataSystem::IRestoreable::RestoreData &restoredata, float percent);

public:
    VDManager();

    ~VDManager();

    // 0x828BD980
    VDPresentationState *GetPresState()
    {
        return mpVDPresentationState;
    }

    VDSimulationState *GetSimState();
};

} // namespace VisualDirector
} // namespace Sk8

#endif // PRESENTATION_VISUALDIRECTOR_VISUALDIRECTOR_H
