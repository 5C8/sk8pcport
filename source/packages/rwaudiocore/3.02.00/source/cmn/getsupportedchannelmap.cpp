// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::PlugInRegistry::GetSupportedChannelMaps: the channel map list of a plug-in type.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The address lies between gainvectorsine.cpp's code and the next files', which fits the ALPHA slot of a
/// getsupportedchannelmap.cpp (UNPROVEN: no reference names this file).

#include "rw/audio/core/pluginregistry.h"
#include "rw/audio/core/system.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Gets the input/output channel count pairs a plug-in type supports.
  \param plugInHandle  The plug-in type.
  \return              Its channel map list (ends with CHANNELMAPVALUE_TERMINATOR).
*/
// 0x83145530
const ChannelMapPair *PlugInRegistry::GetSupportedChannelMaps(PlugInDescRunTime *plugInHandle)
{
    return plugInHandle->pChannelMaps;
}

} // namespace core
} // namespace audio
} // namespace rw
