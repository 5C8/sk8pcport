// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Hilbert: the Hilbert transform plug-in's run-time description and creation (the processing is in
/// hilbertprocess.cpp, the tool-side description in hilberttoolside.cpp).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// the file name comes from the Skate 2 PDB (rwaudiocore 4.04.00, hilbert.cpp:77 for CreateInstance). The
/// descriptions are the binary's data (.data 0x8447A5C4-0x8447A5FB, in this order).

#include "rw/audio/core/plugins/hilbert.h"
#include "rw/audio/core/pluginregistry.h"
#include "rw/audio/core/voice.h"

namespace rw {
namespace audio {
namespace core {

/// Samples the filters keep ringing after their input stops (PlugIn::SetDecay).
#define HILBERT_DECAY_SAMPLES 450.0f

/// Channel configurations: mono in, stereo out (the two phase-shifted copies).
ChannelMapPair Hilbert::sChannelMaps[] =
{
    { 1, 2 },
    { CHANNELMAPVALUE_TERMINATOR, CHANNELMAPVALUE_TERMINATOR }
};

/// Run-time description of the plug-in type.
PlugInDescRunTime Hilbert::sPlugInDescRunTime =
{
    "Hilbert",
    Hilbert::GetSize,
    Hilbert::CreateInstance,
    NULL,                   // no pre-process
    Hilbert::Process,
    Hilbert::sChannelMaps,
    NULL,                   // no parameters
    NULL,                   // no events
    NULL,                   // set by GetPlugInDescToolSide
    NULL,
    Hilbert::GUID,
    PLUGINTYPE_STANDARD,
    0,                      // constructor parameters
    0,                      // attributes
    0,                      // events
    0,
    0,
    0
};

/**
  \brief Gives the run-time description of the plug-in type (for PlugInRegistry::RegisterPlugIn).
  \return  The description.
*/
// 0x8315D1B0
PlugInDescRunTime *Hilbert::GetPlugInDescRunTime()
{
    return &sPlugInDescRunTime;
}

/**
  \brief Constructs a Hilbert plug-in (cleared filter histories).
  \param pPlugIn  The plug-in's memory.
  \return         True.
*/
// 0x8318B910
bool Hilbert::CreateInstance(PlugIn *pPlugIn, void *)
{
    Hilbert *pThis = static_cast<Hilbert *>(pPlugIn);
    Initialize(pThis, 0);

    pThis->SetDecay(HILBERT_DECAY_SAMPLES);
    return true;
}

} // namespace core
} // namespace audio
} // namespace rw
