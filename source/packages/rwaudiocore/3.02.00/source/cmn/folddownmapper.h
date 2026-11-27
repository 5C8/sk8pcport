// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::FoldDownMapper: the tables that say how to fold a submix of one channel count down (or up) to
/// another: per source/destination channel count a group of channel-to-channel mappings, each with a gain.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The Skate 2 PDB file list names source\cmn\folddownmapper.h; the class follows EAAudioCore's folddownmapper.h
/// (a later version with a second, speaker table set) with this binary's names (GetFoldDownGroup, GetFoldDownMap,
/// GetFoldDownGain) and sizes (two gains, 46 mappings). The map flags the three getters inline; the bulk unit emits
/// them out of line at 0x83145030, in the folddownmapper.cpp slot after floatsto32.cpp.

#ifndef RW_AUDIO_CORE_FOLDDOWNMAPPER_H
#define RW_AUDIO_CORE_FOLDDOWNMAPPER_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace audio {
namespace core {

/// Fold-down tables of the submix rechannel functions (ReChannelGainMix, ReChannelGainMixRamp): which source
/// channel goes to which destination channel, at which gain, for each pair of channel counts.
class FoldDownMapper
{
public:
    /// Most channels a submix has (5.1).
    enum { MAX_CHANNELS = 6 };

    /// Gain of one mapping, stored as a 2-bit index into sFoldDownGains (this version has two gains: the table
    /// holds 8 bytes; 4.04.00 adds FOLDDOWNGAIN_HALFPOWER).
    enum FOLDDOWNGAIN
    {
        FOLDDOWNGAIN_PASSTHROUGH = 0,
        FOLDDOWNGAIN_EQUALPOWER = 1,
        FOLDDOWNGAIN_MAX = 2
    };

    /// Where the mappings of one channel-count pair start and end in sFoldDownMaps (both inclusive; 255 when the
    /// pair is not supported).
    struct FoldDownGroup
    {
        unsigned char mappingStartIndex;
        unsigned char mappingEndIndex;
    };

    /// One source channel to destination channel mapping, packed into a byte.
    struct FoldDownMap
    {
        // Which gain (FOLDDOWNGAIN) the mapping uses.
        unsigned char foldDownGain:2;

        // Mix from the source channel to the destination channel.
        unsigned char sourceChannel:3;
        unsigned char destinationChannel:3;
    };

    /**
      \brief Gets the group of mappings that folds a number of source channels to a number of destination channels.
      \param numSourceChannels       Source channel count (1 to MAX_CHANNELS).
      \param numDestinationChannels  Destination channel count (1 to MAX_CHANNELS).
      \return                        The group.
    */
    // 0x83145030
    static const FoldDownGroup *GetFoldDownGroup(unsigned int numSourceChannels, unsigned int numDestinationChannels)
    {
        return &sFoldDownGroups[numSourceChannels - 1][numDestinationChannels - 1];
    }

    /**
      \brief Gets one mapping.
      \param index  Index of the mapping (from a FoldDownGroup).
      \return       The mapping.
    */
    // 0x83145058
    static const FoldDownMap *GetFoldDownMap(unsigned int index)
    {
        return &sFoldDownMaps[index];
    }

    /**
      \brief Gets the linear gain of a mapping's gain index.
      \param foldDownGain  The gain index.
      \return              The gain.
    */
    // 0x83145068
    static const float GetFoldDownGain(FOLDDOWNGAIN foldDownGain)
    {
        return sFoldDownGains[foldDownGain];
    }

private:
    static const float sFoldDownGains[FOLDDOWNGAIN_MAX];
    static const FoldDownGroup sFoldDownGroups[MAX_CHANNELS][MAX_CHANNELS];
    static const FoldDownMap sFoldDownMaps[46];
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_FOLDDOWNMAPPER_H
