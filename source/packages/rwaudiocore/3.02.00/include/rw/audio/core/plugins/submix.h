// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::SubMix, the sub mix bus plug-in.

#ifndef RW_AUDIO_CORE_PLUGINS_SUBMIX_H
#define RW_AUDIO_CORE_PLUGINS_SUBMIX_H

#if defined _MSC_VER
    #pragma once
#endif

#include "packetplayer.h"
#include "rw/audio/core/plugin.h"

namespace rw {
namespace audio {
namespace core {

class Mixer;

/// Sub mix bus: Send plug-ins add their signal into its buffer (mpSubMixBuffer) and it outputs the sum. Every sub mix
/// is on the static sSubMixList, which EnumerateSubMixReset/EnumerateSubMix walk (Send finds a sub mix by name).
class SubMix : public PlugIn
{
public:
    struct ConstructorParams
    {
        const char *pName;
    };

    static const unsigned int GUID = ((static_cast<int>('S') << 24) | (static_cast<int>('u') << 16) | (static_cast<int>('b') << 8) | static_cast<int>('0'));
private:
    static PlugInDescRunTime sPlugInDescRunTime;
    static ChannelMapPair sChannelMaps[];
    static PlugInDescToolSide sPlugInDescToolSide;
    static ParameterDescRunTime sParameterDescRunTime[];
    static ParameterDescToolSide sParameterDescToolSide[];
    static ListDStack sSubMixList;
    static ListDNode *spSubMixNextNode;
    float *mpSubMixBuffer;
    ListDStack mSendList;
    ListDNode mSubMixListNode;
    float mDeClickValueTotal[6];
    char mName[64];
    unsigned char mSubMixAdded;
    unsigned char mDeClickRequired;

public:
    static PlugInDescRunTime *GetPlugInDescRunTime();

    static const PlugInDescToolSide *GetPlugInDescToolSide();

private:
    // 0x83128808
    float *GetBuffer()
    {
        return mpSubMixBuffer;
    }

    // 0x83128810
    static void EnumerateSubMixReset()
    {
        spSubMixNextNode = sSubMixList.GetHead();
    }

    static SubMix *EnumerateSubMix();

    // 0x83128828
    const char *GetName()
    {
        return mName;
    }

    // 0x83128830
    static unsigned int GetSize(PlugInConfig *)
    {
        return sizeof(SubMix);
    }

    static bool CreateInstance(PlugIn *pPlugIn, void *pConstructorParams);

    static int CreateInstanceHandler(Command *pCommand);

public:
    static BufferStatus Process(PlugIn *pPlugIn, Mixer *pMixer, bool discontinuity);

private:
    virtual void ReleaseEvent();

    // As the 2.11.00 reference: the connectors and the plug-ins feeding a submix use its buffer, send list and
    // declick values.
    friend class SubMixConnector;
    friend class Send;
    friend class Route;
    friend class System;
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PLUGINS_SUBMIX_H
