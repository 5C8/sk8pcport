// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SPCH event log (spchlog.c): the record header, why events are rejected, and the functions the library calls
/// to save log records.
/// The library shipped without debug info; the Skate 2 PDB (spch 3.21.00, the same version) names this header in
/// every spch module's file list. Its contents were moved here from Spchlib.h (which ones it held is UNPROVEN).

#ifndef SPCH_SPCHLOG_H
#define SPCH_SPCHLOG_H

#if defined _MSC_VER
    #pragma once
#endif

#include "spch/spch.h"

struct VOXBANKHDR;
struct VoxEvent;
struct VoxEventItem;
struct VoxSentence;
struct PhraseChoice;

/// Why an event was not played (event log).
enum SPCHType_EventRejected
{
    kSPCH_EventRejected_Expired = 0,
    kSPCH_EventRejected_PriorityFiltered = 1,
    kSPCH_EventRejected_EventRule = 2,
    kSPCH_EventRejected_OlderThanSelected = 3,
    kSPCH_EventRejected_NotInFollowGroup = 4,
    kSPCH_EventRejected_NoSentenceChosen = 5,
};

/// Header of a record of the event log.
struct LogChunkHdr
{
    int type;
    int size;
    unsigned int time;
};

void SPCHLOG_SaveBufClear();
void SPCHLOG_SaveEnd();
void SPCHLOG_SaveChunk(LogChunkHdr *chunk);
void SPCHLOG_SaveMessage(char *message);

// The event log's records have C linkage in the binary (plain public names).
extern "C"
{
    void SPCHLOG_SaveStart();
    void SPCHLOG_SaveEventAttempt(VoxEventItem *event);
    void SPCHLOG_SaveSentenceAttempt(VoxSentence *sentence, int inNum);
    void SPCHLOG_SaveSentenceFailRule(VoxSentence *sentence, unsigned int eventSettings, unsigned int userSettingsMask);
    void SPCHLOG_SaveSentenceBadFilter(VoxSentence *inSentence, int inSetting);
    void SPCHLOG_SaveSentenceLength(VoxSentence *sentence, int sentenceLength);
    void SPCHLOG_SaveSampleRejected();
    void SPCHLOG_SaveSampleRequest(VOXBANKHDR *bank, PhraseChoice *choice, SPCHType_SampleRequestData *srData);
    void SPCHLOG_SaveFilter(int filter);
    void SPCHLOG_SaveRuleSettings(unsigned int inEventSettings);
    void SPCHLOG_SaveEventChoice(VoxEvent *event, int sentenceNum, int validSentence);
    void SPCHLOG_SaveEventRejected(VoxEvent *event, int entryTime, SPCHType_EventRejected whyFlag);
    void SPCHLOG_SaveAddEvent(VoxEvent *event, unsigned int *parms);
    void SPCHLOG_SaveTryEvent(VoxEvent *event, unsigned int *parms, unsigned int ruleFlags);
    void SPCHLOG_SaveSentenceChoice(VoxEvent *event, VoxSentence *sentence, unsigned int *parms);
}

#endif // SPCH_SPCHLOG_H
