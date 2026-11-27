// (c) Electronic Arts. All Rights Reserved.
/// \file
/// SpliceManager: loads the splice banks (splice records, sample references and sample data per
/// splice type) and looks up the rw audio plug-ins splices play through.
#include "splicemanager.h"

#include <string.h>
#if defined(EA_SYSTEM_LITTLE_ENDIAN)
#include "sk8pc/log.h"
#endif

#include "rw/audio/core/pluginregistry.h"
#include "rw/audio/core/system.h"
#include "rw/audio/core/plugins/pan2d1.h"
#include "rw/audio/core/plugins/resample.h"
#include "rw/audio/core/plugins/send.h"
#include "rw/audio/core/plugins/sndplayer1.h"

/**
  \brief Makes the (only) splice manager with empty containers and looks up the plug-ins splices use.
*/
// 0x828C3078
SpliceManager::SpliceManager()
{
    g_pSpliceManager = this;

    rw::audio::core::System::GetInstance()->Lock();
    rw::audio::core::PlugInRegistry *registry = rw::audio::core::System::GetInstance()->GetPlugInRegistry();
    sndplayerHandle = registry->GetPlugInHandle(rw::audio::core::SndPlayer1::GUID);
    resampleHandle = registry->GetPlugInHandle(rw::audio::core::Resample::GUID);
    sendHandle = registry->GetPlugInHandle(rw::audio::core::Send::GUID);
    pannerHandle = registry->GetPlugInHandle(rw::audio::core::Pan2D1::GUID);
    rw::audio::core::System::GetInstance()->Unlock();
}

/**
  \brief Loads a splice bank the asset loader read into memory.
  \param tmpdata     The bank: its size, its splice count, then the splice data.
  \param splicetype  The bank's splice type.
*/
// 0x828D9AA8
void SpliceManager::SPLICE_Loader(void *tmpdata, SPLICE_TYPE splicetype)
{
    char *bank = (char *)tmpdata;
#if defined(EA_SYSTEM_LITTLE_ENDIAN)
    CheckConverted(bank);
#endif
    int sizedata = *(int *)bank;
    bank += 4;
    int numsplices = *(int *)bank;
    bank += 4;
    g_pSpliceManager->LoadSpliceData(bank, splicetype, sizedata, numsplices);
}

#if defined(EA_SYSTEM_LITTLE_ENDIAN)
/**
  \brief PC: the converter writes splice banks little-endian (port/converter/src/fmt_aud_misc.cpp) and sets the first
         splice's pSampleRefList (0 as shipped, set by LoadSpliceData) to 1; a bank where it is still 0 is a big-endian
         bank as shipped (stale data) and is logged.
*/
void SpliceManager::CheckConverted(const char *bank)
{
    int numSplices;
    memcpy(&numSplices, bank + 4, sizeof(numSplices));
    if (numSplices != 0 && reinterpret_cast<const SPLICE_Data *>(bank + 8)->pSampleRefList == NULL)
        sk8pc::Logf("SpliceManager: splice bank is not little-endian (%d splices): re-convert the data\n", numSplices);
}
#endif

// 0x828CF520
void SpliceManager::SPLICE_UnloadAll()
{
}

/**
  \brief Sets up a loaded splice bank in place: links each splice to its sample references and finds
         the bank's table of contents and sample data.
  \param pdata       The bank's splice records, followed by their sample references.
  \param type        The bank's splice type, stored in every splice and sample reference.
  \param sizedata    Size of the splice records and sample references; the sample count, table of
                     contents and sample data follow them.
  \param numsplices  Number of splice records.
  \return            Always true.
*/
// 0x828CF528
bool SpliceManager::LoadSpliceData(char *pdata, SPLICE_TYPE type, int sizedata, int numsplices)
{
    SpliceManager::SpliceContainer *container = &m_Splices[type];
    char *sampleBank = pdata + sizedata;

    container->Init((SPLICE_Data *)pdata, numsplices);

    // The sample references follow the splice records, each splice's in turn.
    char *sampleRefs = pdata + numsplices * sizeof(SPLICE_Data);
    for (int spliceIndex = 0; spliceIndex < numsplices; ++spliceIndex)
    {
        container->GetSplice(spliceIndex)->pSampleRefList = (SPLICE_SampleRef *)sampleRefs;
        sampleRefs += container->GetSplice(spliceIndex)->Num_SampleRefs * sizeof(SPLICE_SampleRef);
        container->GetSplice(spliceIndex)->eSpliceType = type;

        for (int refIndex = 0; refIndex < container->GetSplice(spliceIndex)->Num_SampleRefs; ++refIndex)
            container->GetSplice(spliceIndex)->pSampleRefList[refIndex].eSpliceType = type;
    }

    // Sample count, then one table-of-contents entry per sample, then the sample data.
    container->mNumSamples = *(unsigned int *)sampleBank;
    container->mpTableOfContents = (int *)(sampleBank + 4);
    container->mpSampleData = (char *)(container->mpTableOfContents + container->mNumSamples);
    return true;
}

// 0x828C3190
void SpliceManager::UnloadSpliceData(SPLICE_TYPE type)
{
}

/**
  \brief Returns a splice of a type; the index is clamped to the container (an index at or past the
         end gives the entry at the splice count).
*/
// 0x828CF668
SPLICE_Data *SpliceManager::FindSplice(SPLICE_TYPE type, int index)
{
    SpliceManager::SpliceContainer *container = &m_Splices[type];
    if (index >= container->Size())
        index = container->Size();
    if (index < 0)
        index = 0;
    return container->GetSplice(index);
}

// 0x828C3198
void SpliceManager::SpliceContainer::Init(SPLICE_Data *pHeadData, int numsplices)
{
    mNumSplices = numsplices;
    pHeadSplice = pHeadData;
}

// 0x828C31A8
void SpliceManager::SpliceContainer::Clear()
{
    mNumSplices = 0;
    pHeadSplice = NULL;
}

// 0x828C31C0
SPLICE_Data *SpliceManager::SpliceContainer::GetSplice(int index)
{
    return &pHeadSplice[index];
}

/**
  \brief Returns the handle of one of the plug-ins splices play through; any index other than the sound
         player, resampler and panner gives the send.
*/
// 0x828C31E0
rw::audio::core::PlugInDescRunTime *SpliceManager::GetPluginHandle(SpliceManager::PlugInIndex index)
{
    switch (index)
    {
        case SNDPLAYER_INDEX:
            return sndplayerHandle;
        case RESAMPLE_INDEX:
            return resampleHandle;
        case PANNER_INDEX:
            return pannerHandle;
        case SEND_WET_INDEX:
            return sendHandle;
        default:
            return sendHandle;
    }
}
