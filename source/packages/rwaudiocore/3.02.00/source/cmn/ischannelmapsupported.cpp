// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::PlugInRegistry::IsChannelMapSupported: checks an input/output channel count pair against a
/// plug-in's channel map list.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The address lies between iir2.cpp's and mixer.cpp's code, which fits the ALPHA slot of an
/// ischannelmapsupported.cpp (the EAAudioCore file name; UNPROVEN for 3.02). The body follows EAAudioCore's, which
/// later added 8 channels to the standard counts and the system's maximum to the "any" test.

#include "rw/audio/core/pluginregistry.h"
#include "rw/audio/core/system.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Checks whether a channel map list allows an input and output channel count. An entry's input is a count,
         CHANNELMAPVALUE_ANY (any count above 0) or CHANNELMAPVALUE_STANDARD (1, 2, 4 or 6); its output can also be
         CHANNELMAPVALUE_SAMEASINPUT.
  \param pChannelMap     The channel map list (ends with CHANNELMAPVALUE_TERMINATOR).
  \param inputChannels   The input channel count.
  \param outputChannels  The output channel count.
  \return                True when an entry allows the pair.
*/
// 0x831456E0
bool PlugInRegistry::IsChannelMapSupported(const ChannelMapPair *pChannelMap, int inputChannels, int outputChannels)
{
    int i = 0;

    while (pChannelMap[i].input != CHANNELMAPVALUE_TERMINATOR)
    {
        // First check if the input channels match this channel map...
        bool inputChannelsSupported = false;
        if (pChannelMap[i].input >= 0)
        {
            if (pChannelMap[i].input == inputChannels)
            {
                inputChannelsSupported = true;
            }
        }
        else if (pChannelMap[i].input == CHANNELMAPVALUE_ANY)
        {
            if (inputChannels > 0)
            {
                inputChannelsSupported = true;
            }
        }
        else if (pChannelMap[i].input == CHANNELMAPVALUE_STANDARD)
        {
            if (inputChannels == 1 || inputChannels == 2 || inputChannels == 4 || inputChannels == 6)
            {
                inputChannelsSupported = true;
            }
        }

        if (inputChannelsSupported)
        {
            // Input is valid for this channel map, now check the output...
            if (pChannelMap[i].output >= 0)
            {
                if (pChannelMap[i].output == outputChannels)
                {
                    return true;
                }
            }
            else if (pChannelMap[i].output == CHANNELMAPVALUE_ANY)
            {
                if (outputChannels > 0)
                {
                    return true;
                }
            }
            else if (pChannelMap[i].output == CHANNELMAPVALUE_SAMEASINPUT)
            {
                if (inputChannels == outputChannels)
                {
                    return true;
                }
            }
            else if (pChannelMap[i].output == CHANNELMAPVALUE_STANDARD)
            {
                if (outputChannels == 1 || outputChannels == 2 || outputChannels == 4 || outputChannels == 6)
                {
                    return true;
                }
            }
        }
        i++;
    }

    return false;
}

} // namespace core
} // namespace audio
} // namespace rw
