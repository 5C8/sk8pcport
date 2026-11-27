// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SPCH library internals: the layouts of event databases (VoxData, VoxEvent, VoxSentence, VoxPhrase) and sample
/// bank headers, their accessors, the event queue, the library's globals and its internal functions.
/// The library shipped without debug info, so this header was rebuilt from the binary (layouts from the code that
/// uses them, names from the Skate 2 PDB, spch 3.21.00; Skate 1's event items have no callback data). The
/// sources are .c files built as C++ (the functions have C++-mangled names), except the event log's SPCHLOG_Save*
/// records, which have C linkage.

#ifndef SPCH_SPCHLIB_H
#define SPCH_SPCHLIB_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eabase/eabase.h"   // EA_SYSTEM_LITTLE_ENDIAN (PC host-order branches)
#include <stdlib.h>  // NULL (every spch module's Skate 2 file list opens stdlib.h)

#include "spch/spch.h"
#include "spchlog.h"

/// Channels the library keeps event queues, filters and event databases for (reconstructed name).
#define SPCH_MAX_CHANNELS 8

/// Entries of the event queue (reconstructed name).
#define SPCH_MAX_EVENTS 16

/// gSPCH_Initialized once SPCH_Init has run (reconstructed name).
#define SPCH_INITIALIZED 24681012

/// Rounds a byte count up to a multiple of four (the event data aligns each table).
#define SPCH_ALIGN4(x) (((x) + 3) & ~3)


/******************************************************************************/
/* Sample banks                                                               */
/******************************************************************************/

/// Header of a sample bank: type and sub ID, samples (each with parmFlags & 0x7F match parameters), and the
/// optional tables after the sample entries (valid parameter mask, cycle bits, sample repeat, array bank bits).
struct VOXBANKHDR
{
    unsigned short type;
    unsigned char parmFlags;
    unsigned char numSamples;
    unsigned int subID;
    unsigned char sampleRepeat;
    unsigned char blockSize;
    unsigned short bankBlocks;
    unsigned short numSubBanks;
    unsigned char pad1;
    unsigned char pad2;
};

/// Kind of bank a phrase plays from.
enum BankType
{
    kBankType_Single = 0,
    kBankType_Multi = 1,
    kBankType_Array = 2,
};

/// A bank the game added (SPCH_AddBank): its handle and header.
struct VoxBankInfo
{
    int bankHandle;
    VOXBANKHDR *voxHdr;
};

/// Bit 7 of parmFlags: the bank has cycle bits (one per sample) after its parameter masks.
#define BANKHDR_CYCLEBITS_FLAG 0x80

/// Number of match parameters of each sample of a bank.
#define BANKHDR_NUMPARMS(hdr) ((hdr)->parmFlags & 0x7F)

/**
  \brief The bank's valid parameter masks: after the header and the sample entries (two bytes plus one per
         parameter each), aligned to four bytes.
*/
// 0x831B1A38
inline unsigned char *BANKHDR_GetValidParmMask(VOXBANKHDR *hdr)
{
    return (unsigned char *)hdr + SPCH_ALIGN4(sizeof(VOXBANKHDR) + (BANKHDR_NUMPARMS(hdr) + 2) * hdr->numSamples);
}

/**
  \brief The bank's cycle bits: after the valid parameter masks (one int per parameter).
*/
// 0x831B1A60
inline unsigned char *BANKHDR_GetCycleBitsAddr(VOXBANKHDR *hdr)
{
    return BANKHDR_GetValidParmMask(hdr) + BANKHDR_NUMPARMS(hdr) * sizeof(int);
}

/**
  \brief The bank's sample repeat table: after the cycle bits (one bit per sample and a byte), if it has them.
*/
// 0x831B1A90
inline unsigned char *BANKHDR_GetSampleRepeatAddr(VOXBANKHDR *hdr)
{
    unsigned char *addr = BANKHDR_GetCycleBitsAddr(hdr);
    int cycleBytes = 0;

    if (hdr->parmFlags & BANKHDR_CYCLEBITS_FLAG)
    {
        cycleBytes = (hdr->numSamples + 7) / 8 + 1;
    }

    return addr + cycleBytes;
}

/**
  \brief The array bank bits: after the sample repeat table (sampleRepeat entries and a byte), if it has one.
*/
// 0x831B4F10
inline unsigned char *BANKHDR_GetArrayBankBitsAddr(VOXBANKHDR *hdr)
{
    unsigned char *addr = BANKHDR_GetSampleRepeatAddr(hdr);

    if (hdr->sampleRepeat)
    {
        addr += hdr->sampleRepeat + 1;
    }

    return addr;
}


/******************************************************************************/
/* Event databases                                                            */
/******************************************************************************/

/// Header of an event database (.evt file): versions, project and dat IDs, the CSIS subscriptions, and the
/// events (a table of numEvents 16-bit offsets in words follows the header, then the global match parameters).
struct VoxData
{
    char majorRev;
    char minorRev;
    char release;
    char prerelease;
    int csisOffset;
    unsigned char projectID;
    unsigned char datID;
    unsigned char bolloRev;
    unsigned char csisResolved;
    unsigned short saveIncrement;
    unsigned short generateID;
    unsigned short numEvents;
    unsigned char numGlobalMatchParms;
    unsigned char pad1;
    unsigned short eventFilterLength;
    unsigned short eventFilterPriority;
};

/// An event of a database. After it: the sentence offset table (16-bit, in words), the rule data (rule IDs, three
/// bytes per rule and one), the sentence rules (two bits per rule and sentence), the row contexts, the exact match
/// table, the follow events, the parameter types mask and the per-sentence parameter masks.
struct VoxEvent
{
    unsigned short ID;
    unsigned short expiryTime;
    unsigned short priority;
    unsigned char numSentences;
    unsigned char numRules;
    unsigned char numRowContexts;
    signed char frequency;
    unsigned char flags;
    signed char numParms;
};

/// VoxEvent::flags bits (reconstructed names, from the accessors).
enum
{
    kVoxEventFlag_FilterLength = 0x01,
    kVoxEventFlag_FilterPriority = 0x02,
    kVoxEventFlag_KeepTillExpires = 0x04,
    kVoxEventFlag_ExactParmMatch = 0x08,
    kVoxEventFlag_FollowGroup = 0x10,
    kVoxEventFlag_Interrupt = 0x20
};

/// A sentence of an event: weight, frequency, phrase count and short rule (bitField), match parameters and
/// contexts. The phrase offsets (one byte each), context flags and match parameter IO follow it.
struct VoxSentence
{
    unsigned char expWeight;
    unsigned char frequency;
    unsigned char bitField;
    unsigned char numMatchParms;
    unsigned char numContexts;
    unsigned char pad0;
    unsigned char pad1;
    unsigned char pad2;
};

/// A phrase of a sentence: the bank it plays from and its filters (a PhraseParmInfo per filter follows it).
struct VoxPhrase
{
    unsigned short bankID;
    unsigned char bankIDIndex;
    unsigned char bankType;
    signed char numFilters;
    unsigned char pad1;
    unsigned char pad2;
    unsigned char pad3;
};

/// A filter of a phrase: the match values and which event parameter, rule and match parameter it tests.
struct PhraseParmInfo
{
    unsigned int matchValues;
    unsigned char eventParmIndex;
    unsigned char ruleIndex;
    unsigned char matchParmIndex;
    unsigned char pad;
};

/// How a rule decides a sentence.
enum RuleStatus
{
    kRuleState_Ignore = 0,
    kRuleState_IfTrue = 1,
    kRuleState_IfFalse = 2,
};

/// The events a follow-group event may be followed by.
struct SPCHType_FollowData
{
    int numEvents;
    unsigned short *ID;
};

/// An event database the game added, and the channel it plays on.
struct EventDatInfo
{
    VoxData *eventDat;
    unsigned int channel;
};

/**
  \brief Bytes of an event's exact match table: an int and a 16-bit mask per sentence, aligned to four bytes.
*/
// 0x831B2770
inline unsigned int ExactMatch_NumBytes(int numSentences)
{
    return SPCH_ALIGN4(sizeof(int) + numSentences * sizeof(unsigned short));
}

// 0x831B2780
inline unsigned char VoxEvent_GetNumRules(VoxEvent *event)
{
    return event->numRules;
}

/// The row contexts are the high nibble of numRowContexts.
// 0x831B2788
inline unsigned char VoxEvent_GetNumContexts(VoxEvent *event)
{
    return event->numRowContexts >> 4;
}

/**
  \brief The event's flags (VoxEvent::flags), each as 0 or 1.
*/
// 0x831B4FE8
inline unsigned char VoxEvent_GetFilterLengthFlag(VoxEvent *event)
{
    return event->flags & kVoxEventFlag_FilterLength;
}

// 0x831B2798
inline unsigned char VoxEvent_GetFilterPriorityFlag(VoxEvent *event)
{
    return (event->flags & kVoxEventFlag_FilterPriority) != 0;
}

// 0x831B27A8
inline unsigned char VoxEvent_GetKeepTillExpiresFlag(VoxEvent *event)
{
    return (event->flags & kVoxEventFlag_KeepTillExpires) != 0;
}

// 0x831B27B8
inline unsigned char VoxEvent_GetExactParmMatchFlag(VoxEvent *event)
{
    return (event->flags & kVoxEventFlag_ExactParmMatch) != 0;
}

// 0x831B27C8
inline unsigned char VoxEvent_GetFollowGroupFlag(VoxEvent *event)
{
    return (event->flags & kVoxEventFlag_FollowGroup) != 0;
}

// 0x831B27D8
inline unsigned char VoxEvent_GetInterruptFlag(VoxEvent *event)
{
    return (event->flags & kVoxEventFlag_Interrupt) != 0;
}

/// The phrase count is bits 2-7 of VoxSentence::bitField.
// 0x831B4420
inline int VoxSentence_GetNumPhrases(VoxSentence *sentence)
{
    return sentence->bitField >> 2;
}

/// The short rule is bits 0-1 of VoxSentence::bitField.
// 0x831B4F88
inline RuleStatus VoxSentence_GetShortRule(VoxSentence *sentence)
{
    return (RuleStatus)(sentence->bitField & 3);
}

/**
  \brief A sentence's context flags: after the sentence and its phrase offsets (one byte each), aligned.
*/
// 0x831B4F98
inline int *VoxSentence_GetContextFlagsAddr(VoxSentence *sentence)
{
    return (int *)((unsigned char *)(sentence + 1) + SPCH_ALIGN4(VoxSentence_GetNumPhrases(sentence)));
}

/**
  \brief A sentence's match parameter IO: after its context flags (an int per context).
*/
// 0x831B4FB8
inline int *VoxSentence_GetMatchParmIO(VoxSentence *sentence)
{
    return (int *)((unsigned char *)(sentence + 1) + SPCH_ALIGN4(VoxSentence_GetNumPhrases(sentence)) +
                   SPCH_ALIGN4(sentence->numContexts * sizeof(int)));
}

/**
  \brief A filter of a phrase (the filters follow the phrase).
*/
// 0x831B4F78
inline PhraseParmInfo *iSPCH_GetPhraseParmInfo(VoxPhrase *phrase, int index)
{
    return (PhraseParmInfo *)(phrase + 1) + index;
}

/**
  \brief A database's global match parameters: after the header and its event offset table.
*/
// 0x831B27E8
inline unsigned char *iSPCH_GetGlobalMatchParmAddr(VoxData *eventDat)
{
    return (unsigned char *)eventDat + sizeof(VoxData) + SPCH_ALIGN4(eventDat->numEvents * sizeof(unsigned short));
}

/**
  \brief An entry of a table of offsets in words.
  \param base     What the offsets count from.
  \param offsets  The table (16 or 8 bits per entry).
  \param index    The entry.
*/
// 0x831B2808
inline unsigned char *iSPCH_GetOffset16(unsigned char *base, unsigned short *offsets, int index)
{
    return base + offsets[index] * 4;
}

// 0x831B4430
inline unsigned char *iSPCH_GetOffset8(unsigned char *base, unsigned char *offsets, int index)
{
    return base + offsets[index] * 4;
}

/**
  \brief An event's rule data: after the event and its sentence offset table.
*/
// 0x831B2820
inline unsigned char *iSPCH_GetRuleDataAddr(VoxEvent *event)
{
    return (unsigned char *)event + sizeof(VoxEvent) + SPCH_ALIGN4(event->numSentences * sizeof(unsigned short));
}

/**
  \brief An event's sentence rules: after its rule data (three bytes per rule and one more, aligned down).
*/
// 0x831B2840
inline unsigned char *iSPCH_GetSentenceRulesAddr(VoxEvent *event)
{
    return iSPCH_GetRuleDataAddr(event) + (((event->numRules + 1) * 3) & ~3);
}

/**
  \brief An event's row contexts: after its sentence rules (two bits per rule, in bytes, per sentence).
*/
// 0x831B2878
inline unsigned char *iSPCH_GetContextDataAddr(VoxEvent *event)
{
    return iSPCH_GetSentenceRulesAddr(event) + SPCH_ALIGN4((event->numRules + 7) / 8 * event->numSentences * 2);
}

/**
  \brief The parameter mask of one sentence of an event: after the row contexts (three bytes each and one more)
         and the parameter types mask.
*/
// 0x831B4FF8
inline unsigned short VoxEvent_GetSentenceParmMask(VoxEvent *event, int sentenceNum)
{
    unsigned char *addr = iSPCH_GetContextDataAddr(event) + (((VoxEvent_GetNumContexts(event) + 1) * 3) & ~3);
    return ((unsigned short *)(addr + sizeof(unsigned int)))[sentenceNum];
}

/**
  \brief The types mask of an event's parameters: after its row contexts.
*/
// 0x831B5070
inline unsigned int VoxEvent_GetParmTypesMask(VoxEvent *event)
{
    unsigned char *addr = iSPCH_GetContextDataAddr(event) + (((VoxEvent_GetNumContexts(event) + 1) * 3) & ~3);
    return *(unsigned int *)addr;
}

/**
  \brief The events a follow-group event may be followed by: a count byte and 16-bit event IDs after the row
         contexts and, for an exact parameter match event, its exact match table.
  \return  1 for a follow-group event (followData filled), else 0.
*/
// 0x831B28D0
inline int VoxEvent_GetFollowEventData(VoxEvent *event, SPCHType_FollowData *followData)
{
    int bfollow = 0;

    if (VoxEvent_GetFollowGroupFlag(event))
    {
        bfollow = 1;
        unsigned char *addr = iSPCH_GetContextDataAddr(event) + (((VoxEvent_GetNumContexts(event) + 1) * 3) & ~3);

        if (VoxEvent_GetExactParmMatchFlag(event))
        {
            addr += ExactMatch_NumBytes(event->numSentences);
        }

        followData->numEvents = addr[0];
        followData->ID = (unsigned short *)(addr + 2);
    }

    return bfollow;
}


/******************************************************************************/
/* Event queue, callbacks and log                                             */
/******************************************************************************/

/// An event the game added: when, its channel, the event and a copy of its parameters.
struct VoxEventItem
{
    unsigned int entryTime;
    unsigned short subTicks;
    unsigned char pending;
    unsigned char channel;
    VoxEvent *event;
    unsigned int *memParms;
};

/// The event queue: pending events and the last event added per channel, and the events.
struct VoxPendingEvents
{
    int numPending[SPCH_MAX_CHANNELS];
    int lastAddedEvent[SPCH_MAX_CHANNELS];
    VoxEventItem events[SPCH_MAX_EVENTS];
};

/// Per channel: the last event chosen and how many event times are kept.
struct VOXINGAME
{
    EventSpec lastEventSpec;
    int numEventTimes;
};

/// The game's callbacks: sample requests, event rule tests and settings, event filtering and re-parameterizing.
struct SPCH_Callbacks
{
    int (*request)(SPCHType_SampleRequestData *);
    int (*testRule)(EventSpec *, int, int, int);
    void (*setRule)(EventSpec *, int, int, int);
    SPCHType_EventRuleResult (*eventRule)(EventSpec *);
    int (*reparm)(int, unsigned int *);
};

/// A sample of a chosen sentence: its bank and sample.
struct PhraseChoice
{
    int bankHandle;
    unsigned int subBankIndex;
    short bankIndex;
    unsigned short sampleIndex;
};


/******************************************************************************/
/* Globals (spchdata.c)                                                       */
/******************************************************************************/

extern int gClearCycle;
extern unsigned short gLastSubTick;
extern int gDataRate;
extern int gFilterSetting[SPCH_MAX_CHANNELS];
extern int gPreLoadTicks;
extern unsigned int gLastTick;
extern VOXINGAME gVoxInGame[SPCH_MAX_CHANNELS];
extern EventDatInfo gEventDats[SPCH_MAX_CHANNELS];
extern VoxPendingEvents gVoxEvents;
extern SPCH_Callbacks gCallbacks;
extern unsigned int gGameNum;
extern void *(*gMemAlloc)(unsigned int);
extern void (*gMemFree)(void *);
extern SPCHType_ExtVecs gExtVecs;
extern int gSPCH_Initialized;
extern VoxBankInfo *gVoxBanks;
extern int gUniqueBankHandle;
extern int gNumBanks;
extern int gBankCount;
extern int (*gSPCH_AddEvent)(int, int, ...);
extern char *gAbortFile;
extern int gAbortLine;


/******************************************************************************/
/* Internal functions                                                         */
/******************************************************************************/

// spabort.c, spdprint.c, sptick.c: debug output and the tick source.
void SPCHDBG_abortmessage(char *format, ...);
void SPCHDBG_print(char *format, ...);
unsigned int SPCHEXT_gettick();

// spchbank.c: sample banks.
void iSPCH_InitBanks();
void iSPCH_DisposeBanks();
short iSPCH_FindBank(unsigned short bankType, int &bankHandle);
short iSPCH_FindSubBank(unsigned short bankID, unsigned int subBankID, int &bankHandle);
int iSPCH_TestSubBankBounds(int bankIndex, int subBankIndex);
int iSPCH_FindBankIndexFromHandle(int bankHandle);
void iSPCHBank_AddToQueue(VOXBANKHDR *hdr, int sampleIndex);
int iSPCHBank_GetSampleTimeInQueue(VOXBANKHDR *hdr, int sampleIndex);
void iSPCH_ClearCycleBits(VOXBANKHDR *bank);
unsigned int iSPCH_GetStartSample(unsigned int cycle, int numSamples, int numCycles);
void iSPCH_SetCycleBits(VOXBANKHDR *bank);

// spchcsis.cpp: CSIS events.
void iSPCH_InitCsis(void *evtFile);

// spchevnt.c: event databases and the event queue.
int iSPCH_FindEventDatInfo(EventSpec *eventSpec, EventDatInfo **datInfo);
VoxEvent *iSPCH_FindEvent(EventSpec *eventSpec);
int iSPCH_FindEventChannel(EventSpec *eventSpec, unsigned int *channel);
int iSPCH_GetDatID(EventSpec *eventSpec, unsigned int *datID);
int iSPCH_GetGlobalMatchParmsArray(EventSpec *eventSpec, unsigned char **matchParmArray);
void iSPCH_InitEventDat();
int iSPCH_GetFilterLength(EventSpec *eventSpec);
int iSPCH_TestEventPriority(EventSpec *eventSpec, VoxEvent *event);
void iSPCH_InitEventQueue();
void iSPCH_ClearEvent(int eventIndex);
int iSPCH_AddEvent(unsigned int *parms);

// spchinit.c: memory.
void *iSPCH_MemAlloc(unsigned int numBytes);
void iSPCH_MemFree(void *data);
void iSPCH_InitInGame();

// spchlog.c: the event log (spchlog.h).

// spchpick.c: choosing sentences and samples.
unsigned int iSPCH_DecodeWeight(unsigned char weight);
unsigned int VOXSENTENCE_GetWeight(VoxSentence *sentence);
void iSPCH_ClearSentenceChoiceChannel(unsigned int channel);
void iSPCH_InitSentenceChoice();
int iSPCH_OneChosen(unsigned int inChannel);
int iSPCH_PlayChosen(unsigned int inChannel);
unsigned short iSPCH_MakeValidParmsMask(VoxEvent *event, unsigned int *parms);
int iSPCH_ChooseSentence(unsigned int *parms);
int iSPCH_ChooseSingleSentence(int choice);

// spchrand.c: random numbers.
unsigned int iSPCH_EACrandom();
unsigned short iSPCH_Rand(int max, int randHandle);
void iSPCH_InitRandom(unsigned int gameSeed);

// spchrule.c: event rules.
int iSPCH_GetRuleID(VoxEvent *event, int ruleIndex);
void iSPCH_RuleSet(EventSpec *eventSpec, VoxEvent *event, int sentenceNum, unsigned int *parms);
unsigned int iSPCH_GetRuleSettings(EventSpec *eventSpec, VoxEvent *event, unsigned int *parms, unsigned int *userSettingsMask);
int iSPCH_CheckSentenceRules(VoxEvent *event, int sentenceNum, unsigned int eventSettings, unsigned int userSettingsMask);

// spchsamp.c: sample data.
unsigned char *iSPCH_GetSampleParmAddr(VOXBANKHDR *hdr, int sampleIndex);
int iSPCH_GetSampleSizeData(VOXBANKHDR *hdr, int sampleIndex, unsigned int *sampleOffset, unsigned int *dataBytes);

#endif // SPCH_SPCHLIB_H
