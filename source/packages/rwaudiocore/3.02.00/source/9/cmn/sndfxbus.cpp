// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Snd9::GlobalFxProcessor: an effect bus of the SND9 mixer (a reverb instance on one bus and its output level).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists sndfxbus.cpp; UNPROVEN for
/// 3.02.00), its position checked against the bulk unit's alphabetical emission order. Names of parameters and
/// locals are reconstructions.

#include <string.h>
#include "snd/sndo.h"
#include "sndcmn.h"

/// GlobalFxProcessorData::fxBusTag of a live processor ('FXBS').
enum
{
    kFxBusTag = 0x46584253
};

namespace Snd9 {

/**
  \brief Not used: processors are made by CreateInstance.
*/
// 0x8312C6F8
GlobalFxProcessor::GlobalFxProcessor()
{
}

/**
  \brief Reads the number of effect buses.
  \param pMaxBuses  Receives the number.
  \return           RESULT_OK.
*/
// 0x8312C700
Result GlobalFxProcessor::GetMaxBuses(int *pMaxBuses)
{
    *pMaxBuses = gMaxFxBuses;
    return RESULT_OK;
}

/**
  \brief Sets the number of effect buses; ignored once the sound system is installed.
  \param maxBuses  The number.
  \return          RESULT_OK.
*/
// 0x8312C718
Result GlobalFxProcessor::SetMaxBuses(int maxBuses)
{
    if (!sndgs.installed)
    {
        gMaxFxBuses = maxBuses;
    }
    return RESULT_OK;
}

/**
  \brief Sets the output level of the bus on every output channel (Hal::SetFxOutputLevel).
  \param level  The level, clamped to 0..1.
  \return       RESULT_OK.
*/
// 0x83166DD0
Result GlobalFxProcessor::SetOutputLevel(float level)
{
    GlobalFxProcessorData *pData = reinterpret_cast<GlobalFxProcessorData *>(this);
    if (level > 1.0f)
    {
        level = 1.0f;
    }
    else if (level < 0.0f)
    {
        level = 0.0f;
    }

    pData->fxBusOutputLevel[0] = level;
    for (int channel = 1; channel < CHANNEL_MAX; ++channel)
    {
        pData->fxBusOutputLevel[channel] = pData->fxBusOutputLevel[channel - 1];
    }
    Hal::SetFxOutputLevel(pData, CHANNEL_ALL);
    return RESULT_OK;
}

/**
  \brief Creates a processor for an effect bus: full output level on every channel, no effect yet (reset).
  \param busId         The effect bus.
  \param ppProcessor   Receives the processor.
  \return              RESULT_OK, RESULT_ERR_MEMERROR when out of memory.
*/
// 0x8317A680
Result GlobalFxProcessor::CreateInstance(int busId, GlobalFxProcessor **ppProcessor)
{
    SNDSYS_entercritical();
    GlobalFxProcessorData *pData = static_cast<GlobalFxProcessorData *>(
        SNDMEMI_alloc("GlobalFxProcessorData Instance", sizeof(GlobalFxProcessorData)));
    SNDSYS_leavecritical();
    // Binary order: the record is cleared before the allocation is checked.
    memset(pData, 0, sizeof(GlobalFxProcessorData));
    if (!pData)
    {
        return RESULT_ERR_MEMERROR;
    }

    pData->busId = busId;
    pData->fxBusTag = kFxBusTag;
    for (int channel = 0; channel < CHANNEL_MAX; ++channel)
    {
        pData->fxBusOutputLevel[channel] = 1.0f;
    }
    pData->isReset = 1;
    *ppProcessor = reinterpret_cast<GlobalFxProcessor *>(pData);
    return RESULT_OK;
}

/**
  \brief Removes the bus's effect (the mixer's reverb instance), if it has one.
  \return  RESULT_OK.
*/
// 0x8317A790
Result GlobalFxProcessor::Reset()
{
    GlobalFxProcessorData *pData = reinterpret_cast<GlobalFxProcessorData *>(this);
    if (pData->fxBusTag == kFxBusTag)
    {
        if (!pData->isReset)
        {
            Hal::Reset(pData);
            pData->instanceHandle = 0;
        }
        pData->isReset = 1;
    }
    return RESULT_OK;
}

/**
  \brief Resets the processor, clears its record and frees it (called by Release; never through delete).
*/
// 0x83187588
GlobalFxProcessor::~GlobalFxProcessor()
{
    GlobalFxProcessorData *pData = reinterpret_cast<GlobalFxProcessorData *>(this);
    if (pData && pData->fxBusTag == kFxBusTag)
    {
        if (!pData->isReset)
        {
            Reset();
        }
        memset(pData, 0, sizeof(GlobalFxProcessorData));
        SNDSYS_entercritical();
        SNDMEMI_free(pData);
        SNDSYS_leavecritical();
    }
}

/**
  \brief Gives the bus an effect: replaces its reverb instance by one made from custom parameters.
  \param pCustom  The reverb's parameters (an effect description, MIX_initreverb).
  \return         RESULT_OK.
*/
// 0x831876C8
Result GlobalFxProcessor::SetCustom(void *pCustom)
{
    GlobalFxProcessorData *pData = reinterpret_cast<GlobalFxProcessorData *>(this);
    if (!pData->isReset)
    {
        Reset();
    }
    pData->instanceHandle = Hal::SetCustomFx(pData, pCustom);
    pData->isReset = 0;
    return RESULT_OK;
}

/**
  \brief Destroys the processor.
  \return  RESULT_OK.
*/
// 0x831911B8
Result GlobalFxProcessor::Release()
{
    this->~GlobalFxProcessor();
    return RESULT_OK;
}

} // namespace Snd9
