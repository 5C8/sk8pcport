// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SpliceManager: the loaded splice banks (sample data and table of contents per splice type) and the
/// rw audio plug-ins splices play through.

#ifndef AUDIO_SPLICER_SPLICEMANAGER_H
#define AUDIO_SPLICER_SPLICEMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stddef.h>
#include "eabase/eabase.h"   // EA_SYSTEM_LITTLE_ENDIAN

#include "spliceobjects.h"

namespace rw {
namespace audio {
namespace core {

struct PlugInDescRunTime;

} // namespace core
} // namespace audio
} // namespace rw

/// The splice manager (one instance, g_pSpliceManager): a container of splices per SPLICE_TYPE and the
/// handles of the sound player, resampler, panner and send plug-ins.
class SpliceManager
{
public:
    /// The plug-ins GetPluginHandle returns.
    enum PlugInIndex
    {
        SNDPLAYER_INDEX = 0,
        RESAMPLE_INDEX = 1,
        SEND_WET_INDEX = 2,
        PANNER_INDEX = 3,
        SEND_INDEX = 4,
        MAX_INDEX = 5,
    };

    /// The splices of one type: their sample data, table of contents and the first splice.
    class SpliceContainer
    {
    public:
        char *mpSampleData;
        int *mpTableOfContents;
        int mNumSplices;
        int mNumSamples;
    private:
        SPLICE_Data *pHeadSplice;

    public:
        // 0x828B7510 (the binary stores in this order)
        SpliceContainer()
        {
            mNumSplices = 0;
            mNumSamples = 0;
            pHeadSplice = NULL;
            mpSampleData = NULL;
            mpTableOfContents = NULL;
        }

        void Init(SPLICE_Data *pHeadData, int numsplices);

        void Clear();

        // 0x828B7538
        int Size()
        {
            return mNumSplices;
        }

        SPLICE_Data *GetSplice(int index);
    };

private:
    SpliceManager::SpliceContainer m_Splices[27];
    rw::audio::core::PlugInDescRunTime *sndplayerHandle;
    rw::audio::core::PlugInDescRunTime *resampleHandle;
    rw::audio::core::PlugInDescRunTime *pannerHandle;
    rw::audio::core::PlugInDescRunTime *sendHandle;

public:
    SpliceManager();

    // 0x828B74E8
    ~SpliceManager()
    {
        g_pSpliceManager = NULL;
    }

    // 0x828B7500
    static SpliceManager *Get()
    {
        return g_pSpliceManager;
    }

    SPLICE_Data *FindSplice(SPLICE_TYPE type, int index);

    static void SPLICE_Loader(void *tmpdata, SPLICE_TYPE splicetype);
#if defined(EA_SYSTEM_LITTLE_ENDIAN)
    /// PC: logs a splice bank the converter has not made little-endian (stale data); see splicemanager.cpp.
    static void CheckConverted(const char *bank);
#endif

    static void SPLICE_UnloadAll();

    rw::audio::core::PlugInDescRunTime *GetPluginHandle(SpliceManager::PlugInIndex index);

    // 0x828B7548
    SpliceManager::SpliceContainer *GetSpliceContainer(SPLICE_TYPE type)
    {
        return &m_Splices[type];
    }

    bool LoadSpliceData(char *pdata, SPLICE_TYPE type, int sizedata, int numsplices);

private:
    void UnloadSpliceData(SPLICE_TYPE type);

    bool AddSplice(char *);
};

#endif // AUDIO_SPLICER_SPLICEMANAGER_H
