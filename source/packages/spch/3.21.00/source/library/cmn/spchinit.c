// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SPCH set-up: the game's memory and rule callbacks, the sample data rate, and the library's init and deinit.
/// The library shipped without debug info, so this file was rebuilt from the binary (built as C++; parameter
/// names from the Skate 2 PDB, spch 3.21.00; the static iSPCH_InitCallbacks from the Skate It DWARF).

#include "Spchlib.h"

/**
  \brief Sets the allocator the library uses (required before SPCH_Init).
*/
// 0x831B4038
void SPCH_SetMemCallbacks(void *(*memAlloc)(unsigned int), void (*memFree)(void *))
{
    gMemAlloc = memAlloc;
    gMemFree = memFree;
}

/**
  \brief Allocates through the game's allocator.
  \return  The memory, or NULL when no allocator is set.
*/
// 0x831B4050
void *iSPCH_MemAlloc(unsigned int numBytes)
{
    void *data = NULL;

    if (gMemAlloc)
    {
        data = gMemAlloc(numBytes);
    }
    else
    {
        SPCHDBG_abortmessage("SPCH Mem allocator callback is not set - use SPCH_SetMemCallbacks().");
    }

    return data;
}

/**
  \brief Frees through the game's allocator.
*/
// 0x831B40B8
void iSPCH_MemFree(void *data)
{
    if (gMemFree)
    {
        gMemFree(data);
    }
    else
    {
        SPCHDBG_abortmessage("SPCH Mem Free callback is not set - use SPCH_SetMemCallbacks().");
    }
}

/**
  \brief Forgets the last event of each channel.
*/
// 0x831B40E0
void iSPCH_InitInGame()
{
    int channel;

    for (channel = 0; channel < SPCH_MAX_CHANNELS; channel++)
    {
        gVoxInGame[channel].lastEventSpec.eventID = 0xFFFF;
        gVoxInGame[channel].numEventTimes = 0;
    }
}

/**
  \brief The data rate (bytes per second) of samples of a rate, bit count and compression.
*/
// 0x831B4118
int SPCH_GetSampleDataRate(int sampleRate, int sampleBits, CompressionType type)
{
    int bytesPerSec = sampleRate * sampleBits / 8;

    switch (type)
    {
    case kSPCH_Compression_MicroTalk:
        bytesPerSec /= 10;
        break;

    case kSPCH_Compression_XA:
        bytesPerSec = bytesPerSec * 2 / 7;
        break;
    }

    return bytesPerSec;
}

/**
  \brief Sets the game's event rule callbacks: the rule test and the rule setting of a played sentence.
*/
// 0x831B4178
void SPCH_InitRuleCallbacks(int (*ruleCallback)(EventSpec *, int, int, int), void (*ruleDoneCallback)(EventSpec *, int, int, int))
{
    if (gSPCH_Initialized != SPCH_INITIALIZED)
    {
        SPCHDBG_abortmessage("SPCH_InitRuleCallbacks - call SPCH_Init first.\n");
    }
    else
    {
        gCallbacks.testRule = ruleCallback;
        gCallbacks.setRule = ruleDoneCallback;
    }
}

/**
  \brief Clears the game's callbacks.
*/
// 0x831B41B0
static void iSPCH_InitCallbacks()
{
    gCallbacks.request = NULL;
    gCallbacks.testRule = NULL;
    gCallbacks.setRule = NULL;
    gCallbacks.eventRule = NULL;
    gCallbacks.reparm = NULL;
}

/**
  \brief Sets the game's re-parameterize callback (iSPCH_ChooseSingleSentence).
*/
// 0x831B41D8
void SPCH_InitReparmCallback(int (*reparmCallback)(int, unsigned int *))
{
    if (gSPCH_Initialized != SPCH_INITIALIZED)
    {
        SPCHDBG_abortmessage("SPCH_InitReparmCallback - call SPCH_Init first.\n");
    }
    else
    {
        gCallbacks.reparm = reparmCallback;
    }
}

/**
  \brief Sets the game's event rule callback.
*/
// 0x831B4210
void SPCH_InitEventRuleCallback(SPCHType_EventRuleResult (*eventRuleCallback)(EventSpec *))
{
    if (gSPCH_Initialized != SPCH_INITIALIZED)
    {
        SPCHDBG_abortmessage("SPCH_InitEventRuleCallback - call SPCH_Init first.\n");
    }
    else
    {
        gCallbacks.eventRule = eventRuleCallback;
    }
}

/**
  \brief Initializes the library (the memory callbacks must be set).
  \param sampleRequest   The game's sample request callback.
  \param gameSeed        The game number and random seed.
  \param sampleDataRate  Bytes per second of the sample data (SPCH_GetSampleDataRate).
  \return                1, or 0 without memory callbacks.
*/
// 0x831B4248
int SPCH_Init(int (*sampleRequest)(SPCHType_SampleRequestData *), unsigned int gameSeed, int sampleDataRate)
{
    int channel;

    if (!gMemAlloc || !gMemFree)
    {
        SPCHDBG_abortmessage("Have to set memory alloc and free callbacks SPCH_SetMemCallbacks() before calling SPCH_Init().");
        return 0;
    }

    iSPCH_InitCallbacks();
    gCallbacks.request = sampleRequest;
    gGameNum = gameSeed;
    gDataRate = sampleDataRate;
    gSPCH_AddEvent = SPCH_AddEventV;
    iSPCH_InitRandom(gameSeed);
    iSPCH_InitSentenceChoice();
    SPCH_SetPreLoadTicks(0);

    for (channel = 0; channel < SPCH_MAX_CHANNELS; channel++)
    {
        gFilterSetting[channel] = 0;
    }

    iSPCH_InitEventDat();
    iSPCH_InitInGame();
    iSPCH_InitBanks();
    iSPCH_InitEventQueue();
    gSPCH_Initialized = SPCH_INITIALIZED;
    return 1;
}

/**
  \brief Shuts the library down: clears the choices, callbacks, banks and event databases and saves the event log.
*/
// 0x831B4378
void SPCH_Deinit()
{
    unsigned int channel;

    if (gSPCH_Initialized != SPCH_INITIALIZED)
    {
        SPCHDBG_abortmessage("SPCH_Deinit - not initialized.");
    }
    else
    {
        for (channel = 0; channel < SPCH_MAX_CHANNELS; channel++)
        {
            iSPCH_ClearSentenceChoiceChannel(channel);
        }

        gSPCH_Initialized = 0;
        iSPCH_InitCallbacks();
        iSPCH_DisposeBanks();
        iSPCH_InitEventDat();
        SPCH_SaveEvlog();
        SPCH_DeinitEvlog();
    }
}
