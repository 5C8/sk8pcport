// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Rechannel: the rechannel plug-in's run-time description and creation (the processing is in
/// rechannelprocess.cpp, the tool-side description in rechanneltoolside.cpp).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// the file name comes from the Skate 2 PDB (rwaudiocore 4.04.00), the code follows EAAudioCore's rechannel.cpp.
/// CreateInstance sits between RawPuller2's and Resample's in the alphabetical CreateInstance run (Skate 2's line
/// for it in usermusicarbiter.cpp is an /OPT:ICF fold). The descriptions are the binary's data (.data 0x8447B8A8..).

#include "rw/audio/core/plugins/rechannel.h"
#include "rw/audio/core/pluginregistry.h"

namespace rw {
namespace audio {
namespace core {

/// Channel configurations: any input, any number of output channels.
ChannelMapPair Rechannel::sChannelMaps[] =
{
    { CHANNELMAPVALUE_ANY, CHANNELMAPVALUE_ANY },
    { CHANNELMAPVALUE_TERMINATOR, CHANNELMAPVALUE_TERMINATOR }
};

/// Run-time description of the plug-in type (variable input channels).
PlugInDescRunTime Rechannel::sPlugInDescRunTime =
{
    "Rechannel",
    Rechannel::GetSize,
    Rechannel::CreateInstance,
    Rechannel::PreProcess,
    Rechannel::Process,
    Rechannel::sChannelMaps,
    NULL,                   // no parameters
    NULL,                   // no events
    NULL,                   // set by GetPlugInDescToolSide
    NULL,
    Rechannel::GUID,
    PLUGINTYPE_INPUT_RECHANNEL,
    0,                      // constructor parameters
    0,                      // attributes
    0,                      // events
    1,                      // variable input channels
    0,
    0
};

/**
  \brief Gives the run-time description of the plug-in type (for PlugInRegistry::RegisterPlugIn).
  \return  The description.
*/
// 0x83160818
PlugInDescRunTime *Rechannel::GetPlugInDescRunTime()
{
    return &sPlugInDescRunTime;
}

/**
  \brief Constructs a rechannel plug-in (no state of its own).
  \param pPlugIn  The plug-in's memory.
  \return         True.
*/
// 0x83182610
bool Rechannel::CreateInstance(PlugIn *pPlugIn, void *)
{
    Rechannel *pThis = static_cast<Rechannel *>(pPlugIn);
    Initialize(pThis, 0);
    return true;
}

} // namespace core
} // namespace audio
} // namespace rw
