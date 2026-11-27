// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SPCH: EA's speech event library (event databases, sample banks, event queue, event log).
/// The library shipped without debug info; the declarations are rebuilt from the binary's mangled
/// names (C++ linkage), parameter names from the Skate 2 PDB where it has them.

#ifndef SPCH_SPCH_H
#define SPCH_SPCH_H

#if defined _MSC_VER
    #pragma once
#endif

/// Sample compression of a bank (SPCH_GetSampleDataRate).
enum CompressionType
{
    kSPCH_Compression_None = 0,
    kSPCH_Compression_MicroTalk = 1,
    kSPCH_Compression_XA = 2,
};

/// Names an event: its ID within an event database, and the database's dat and project IDs (SPCH_MakeEventSpec
/// packs the three).
struct EventSpec
{
    unsigned short eventID;
    unsigned char eventDatID;
    unsigned char projectID;
};

/// The game's hooks the library calls: abort message, debug print and tick source (SPCH_GetExtVecs).
struct SPCHType_ExtVecs
{
    void (*spchAbortMessage)(const char *, ...);
    int (*spchPrint)(const char *, ...);
    int (*spchGetTick)();
};

/// What the library asks the game's sample request callback to load and play: the bank, the sample's bytes, the
/// event it is for and the channel.
struct SPCHType_SampleRequestData
{
    int bankNum;
    int sampleOffset;
    int numBytes;
    EventSpec eventSpec;
    int channel;
    int subID;
    int datID;
    int interruptFlag;
};

/// What the game's event rule callback says of an event about to be chosen (enumerators from the Skate 2 PDB).
enum SPCHType_EventRuleResult
{
    kSPCH_EventRule_Delete = 0,     ///< Drop the event.
    kSPCH_EventRule_OK = 1          ///< The event may play.
};

// spchbank.c: sample banks.
int SPCH_GetBankPtrMemSize(int numBanks);
void SPCH_InitBankMem(int numBanks, char *bankMem);
void SPCH_FreeBank(int bankHandle);
int SPCH_AddBank(char *bankHdr);
void SPCH_ReinitBanks(unsigned int gameNum);
char *SPCH_GetBankPtr(int bankHandle);
void SPCH_InitSampleRepeat(int bankHandle);

// spchevnt.c: events and the event queue.
int SPCH_MakeEventSpec(int projID, int datID, int eventID);
void SPCH_ClearEventQueue();
int SPCH_CheckEventQueue(unsigned int inChannel);
void SPCH_PlayLastEvent(unsigned int inChannel);
void SPCH_SetFilter(int filter, unsigned int inChannel);
int SPCH_AddEventV(int eventID, int numArgs, ...);
int SPCH_AddEventVList(int eventID, int numArgs, char *parmlist);
int SPCH_Choose(unsigned int inChannel);
int SPCH_ChooseSpeech();
int SPCH_Play(unsigned int inChannel);
void SPCH_PlaySpeech();

// spchinit.c: set-up.
void SPCH_SetMemCallbacks(void *(*memAlloc)(unsigned int), void (*memFree)(void *));
int SPCH_GetSampleDataRate(int sampleRate, int sampleBits, CompressionType type);
void SPCH_InitRuleCallbacks(int (*ruleCallback)(EventSpec *, int, int, int), void (*ruleDoneCallback)(EventSpec *, int, int, int));
void SPCH_InitReparmCallback(int (*reparmCallback)(int, unsigned int *));
void SPCH_InitEventRuleCallback(SPCHType_EventRuleResult (*eventRuleCallback)(EventSpec *));
int SPCH_Init(int (*sampleRequest)(SPCHType_SampleRequestData *), unsigned int gameSeed, int sampleDataRate);
void SPCH_Deinit();

// spchlog.c: the event log.
void SPCH_DeinitEvlog();
int SPCH_InitEvlog(char *buf, int bufSize, void (*callback)(char *, int));
void SPCH_SaveEvlog();

// spchpick.c: event data.
void SPCH_GetEventDatInfo(char *eventData, int *projID, int *datID);
void SPCH_SetPreLoadTicks(int ticks);

// spchrslv.c: event databases.
void SPCH_ClearMatchParmSettings(unsigned long inChannel);
int SPCH_AddEventDB(char *dataFile, unsigned int channel);
int SPCH_RemoveEventDB(char *dataFile, unsigned int channel);
int SPCH_ResolveData(char *dataFile);

// sputil.c: the game's hooks (tick source).
SPCHType_ExtVecs *SPCH_GetExtVecs();

#endif // SPCH_SPCH_H
