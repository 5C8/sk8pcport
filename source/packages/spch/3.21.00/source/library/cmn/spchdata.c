// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Global data of the speech library (spch): bank table, channel state, pending events, callbacks and hooks.
/// The library shipped without debug info, so this file was rebuilt from the binary (the linker map puts only
/// these 22 data symbols in spch:spchdata.obj; types from their mangled names, sizes from the map).

#include "Spchlib.h"

// Initialized data (.data): the sample cycle bits are cleared unless a caller turns it off.
int gClearCycle = 1;

// Zero-initialized data, in the binary's address order.
unsigned short gLastSubTick;
int gDataRate;
int gFilterSetting[SPCH_MAX_CHANNELS];
int gPreLoadTicks;
unsigned int gLastTick;
VOXINGAME gVoxInGame[SPCH_MAX_CHANNELS];
EventDatInfo gEventDats[SPCH_MAX_CHANNELS];
VoxPendingEvents gVoxEvents;
SPCH_Callbacks gCallbacks;
unsigned int gGameNum;
void *(*gMemAlloc)(unsigned int);
void (*gMemFree)(void *);
SPCHType_ExtVecs gExtVecs;
int gSPCH_Initialized;
VoxBankInfo *gVoxBanks;
int gUniqueBankHandle;
int gNumBanks;
int gBankCount;
int (*gSPCH_AddEvent)(int, int, ...);
char *gAbortFile;
int gAbortLine;
