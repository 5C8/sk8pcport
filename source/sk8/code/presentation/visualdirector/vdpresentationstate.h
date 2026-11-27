// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::VisualDirector::VDPresentationState: reads the visual director state back from recorded frames for presentation.

#ifndef PRESENTATION_VISUALDIRECTOR_VDPRESENTATIONSTATE_H
#define PRESENTATION_VISUALDIRECTOR_VDPRESENTATIONSTATE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "vdreader.h"

namespace Sk8 {
namespace VisualDirector {

/// Presentation side of the visual director: reads (and interpolates) the recorded VDReaderData of a frame.
class VDPresentationState
{
public:
    /// Private part: the VDReader that decodes the restored frame data.
    class Implementation
    {
    public:
        VDReader mReader;

        Implementation();

        void ReadData(const DataSystem::IRestoreable::RestoreData &data, float percent, VDReaderData &outData);
    };

private:
    VDPresentationState::Implementation *mpImpl;
    VDReaderData mOutData;

public:
    VDPresentationState();

    void ReadData(const DataSystem::IRestoreable::RestoreData &data, float percent);

    void Flush();

    // 0x828C3F58
    const VDReaderData &GetVDReaderData()
    {
        return mOutData;
    }

    void DebugDraw();
};

} // namespace VisualDirector
} // namespace Sk8

#endif // PRESENTATION_VISUALDIRECTOR_VDPRESENTATIONSTATE_H
