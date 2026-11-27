// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SPCH event log: records of what the library adds, tries, chooses and rejects, written as chunks into a buffer
/// the game gives it and handed to the game's callback when full or saved.
/// The library shipped without debug info, so this file was rebuilt from the binary (built as C++; names, local
/// buffer sizes and source order from the Skate 2 PDB, spch 3.21.00; the two statics and SPCHLOG_SaveFilter are
/// Skate 1's own, their names reconstructions).

#include <stdio.h>

#include "Spchlib.h"

/// Library version written into the start record: 3.21.00 (reconstructed name).
#define SPCHLOG_LIB_VERSION 0x00031500

/// Version of the event log format, written into the start record (reconstructed name).
#define SPCHLOG_FORMAT_VERSION 9

/// Event parameters (with the event spec) a record can hold: what fits in a 512-byte record after the header and
/// the event (reconstructed name).
#define SPCHLOG_MAX_PARMS 122

/// Bytes of a chunk header, as the signed int the size checks use.
#define SPCHLOG_HDR_BYTES ((int)sizeof(LogChunkHdr))

/// Whether the log is on (SPCH_InitEvlog), the buffer, the bytes written and the buffer's size.
int gSaveBufEnabled;
char *gSaveBuf;
int gSaveBufIndex;
int gEvlogBytes;

/// The game's callback that saves a full buffer.
void (*gSaveEvlogCallback)(char *, int);

/**
  \brief Turns the event log on, writing into the game's buffer (SPCH_Init must have run).
  \param buf       The buffer.
  \param bufSize   Its size in bytes.
  \param callback  Called with the buffer and the bytes written when it is full or saved.
  \return          1 if the log is on, else 0.
*/
// 0x831B4618
int SPCH_InitEvlog(char *buf, int bufSize, void (*callback)(char *, int))
{
    int initialized = 0;

    if (gSPCH_Initialized != SPCH_INITIALIZED)
    {
        SPCHDBG_abortmessage("SPCH_Init must be called before SPCH_InitEvlog\n");
    }
    else
    {
        gSaveBuf = buf;
        gEvlogBytes = bufSize;
        gSaveEvlogCallback = callback;
        gSaveBufEnabled = 1;
        gSaveBufIndex = 0;
        SPCHLOG_SaveBufClear();
        initialized = 1;
    }

    return initialized;
}

/**
  \brief Turns the event log off.
*/
// 0x831B4440
void SPCH_DeinitEvlog()
{
    gSaveBuf = NULL;
    gSaveBufEnabled = 0;
}

/**
  \brief Ends the buffer's records and hands it to the game's callback, then starts it again.
*/
// 0x831B46B8
void SPCH_SaveEvlog()
{
    if (gSaveBufEnabled)
    {
        if (gSaveBuf)
        {
            SPCHLOG_SaveEnd();
        }

        if (gSaveEvlogCallback)
        {
            gSaveEvlogCallback(gSaveBuf, gSaveBufIndex);
        }

        gSaveBufIndex = 0;
        SPCHLOG_SaveBufClear();
    }
}

/**
  \brief Copies bytes into a record (the buffer has no alignment).
*/
// 0x831B4458
static void iSPCHLOG_Copy(char *src, char *dst, int numBytes)
{
    int byteNum;

    for (byteNum = 0; byteNum < numBytes; byteNum++)
    {
        dst[byteNum] = src[byteNum];
    }
}

/**
  \brief Writes the start record: library and log versions and the game number.
*/
// 0x831B4488
void SPCHLOG_SaveStart()
{
    char buf[256];
    LogChunkHdr *chunk = (LogChunkHdr *)buf;
    int *data = (int *)(chunk + 1);

    if (gSaveBufEnabled && gSaveBuf)
    {
        chunk->type = 'Dstt';
        chunk->time = SPCHEXT_gettick();
        chunk->size = 3 * sizeof(int);
        data[0] = SPCHLOG_LIB_VERSION;
        data[1] = gGameNum;
        data[2] = SPCHLOG_FORMAT_VERSION;
        SPCHLOG_SaveChunk(chunk);
    }
}

/**
  \brief Clears the buffer and writes the start record.
*/
// 0x831B4508
void SPCHLOG_SaveBufClear()
{
    int byteNum;

    if (gSaveBufEnabled && gSaveBuf)
    {
        gSaveBufIndex = 0;

        for (byteNum = 0; byteNum < gEvlogBytes; byteNum++)
        {
            gSaveBuf[byteNum] = 0;
        }

        SPCHLOG_SaveStart();
    }
}

/**
  \brief An empty static between SPCHLOG_SaveBufClear and SPCHLOG_SaveEnd (name and purpose not recoverable). The
         binary emits it, which the compiler does only for a static it inlined somewhere; the call from
         SPCHLOG_SaveEnd is a reconstruction (UNPROVEN: an empty body leaves no trace in its caller).
*/
// 0x831B4568
static void iSPCHLOG_Unused()
{
}

/**
  \brief Writes the end record (a header only; SPCHLOG_SaveChunk always leaves room for it).
*/
// 0x831B4570
void SPCHLOG_SaveEnd()
{
    if (gSaveBufEnabled)
    {
        LogChunkHdr *chunk = (LogChunkHdr *)(gSaveBuf + gSaveBufIndex);

        iSPCHLOG_Unused();
        chunk->type = 'Dend';
        chunk->time = SPCHEXT_gettick();
        chunk->size = 0;
        gSaveBufIndex += sizeof(LogChunkHdr);
    }
}

/**
  \brief Appends a record (header and chunk->size bytes of data) to the buffer, first saving the buffer if the
         record and an end record would not fit.
*/
// 0x831B4738
void SPCHLOG_SaveChunk(LogChunkHdr *chunk)
{
    if (gSaveBufEnabled)
    {
        int chunkBytes = chunk->size + SPCHLOG_HDR_BYTES;

        if (gSaveBufIndex + chunkBytes + SPCHLOG_HDR_BYTES >= gEvlogBytes)
        {
            SPCH_SaveEvlog();
        }

        iSPCHLOG_Copy((char *)chunk, gSaveBuf + gSaveBufIndex, chunkBytes);
        gSaveBufIndex += chunkBytes;
    }
}

/**
  \brief Records an added event: the event and its parameters (the event spec first).
*/
// 0x831B4AF8
void SPCHLOG_SaveAddEvent(VoxEvent *event, unsigned int *parms)
{
    char buf[512];
    LogChunkHdr *chunk = (LogChunkHdr *)buf;

    if (gSaveBufEnabled && gSaveBuf)
    {
        int numParms = event->numParms + 1;
        int parmBytes;

        if (numParms > SPCHLOG_MAX_PARMS)
        {
            sprintf(buf, "WARNING: Evlog can only log %d parms per event.", SPCHLOG_MAX_PARMS);
            SPCHLOG_SaveMessage(buf);
            numParms = SPCHLOG_MAX_PARMS;
        }

        parmBytes = numParms * sizeof(unsigned int);
        chunk->type = 'Dgev';
        chunk->size = sizeof(VoxEvent) + parmBytes;
        chunk->time = SPCHEXT_gettick();
        iSPCHLOG_Copy((char *)event, buf + sizeof(LogChunkHdr), sizeof(VoxEvent));
        iSPCHLOG_Copy((char *)parms, buf + sizeof(LogChunkHdr) + sizeof(VoxEvent), parmBytes);
        SPCHLOG_SaveChunk(chunk);
    }
}

/**
  \brief Records a sample request: the bank header, the chosen sample and the request.
*/
// 0x831B47D0
void SPCHLOG_SaveSampleRequest(VOXBANKHDR *bank, PhraseChoice *choice, SPCHType_SampleRequestData *srData)
{
    char buf[256];
    LogChunkHdr *chunk = (LogChunkHdr *)buf;

    if (gSaveBufEnabled && gSaveBuf)
    {
        char *data = buf + sizeof(LogChunkHdr);

        iSPCHLOG_Copy((char *)bank, data, sizeof(VOXBANKHDR));
        iSPCHLOG_Copy((char *)choice, data + sizeof(VOXBANKHDR), sizeof(PhraseChoice));
        iSPCHLOG_Copy((char *)srData, data + sizeof(VOXBANKHDR) + sizeof(PhraseChoice),
                      sizeof(SPCHType_SampleRequestData));
        chunk->type = 'Dsrq';
        chunk->size = sizeof(VOXBANKHDR) + sizeof(PhraseChoice) + sizeof(SPCHType_SampleRequestData);
        chunk->time = SPCHEXT_gettick();
        SPCHLOG_SaveChunk(chunk);
    }
}

/**
  \brief Records a filter setting.
*/
// 0x831B4878
void SPCHLOG_SaveFilter(int filter)
{
    char buf[256];
    LogChunkHdr *chunk = (LogChunkHdr *)buf;

    if (gSaveBufEnabled && gSaveBuf)
    {
        *(int *)(chunk + 1) = filter;
        chunk->type = 'Dflt';
        chunk->size = sizeof(int);
        chunk->time = SPCHEXT_gettick();
        SPCHLOG_SaveChunk(chunk);
    }
}

/**
  \brief Records an event tried for choosing: the event, its parameters and the rule flags.
*/
// 0x831B4BB8
void SPCHLOG_SaveTryEvent(VoxEvent *event, unsigned int *parms, unsigned int ruleFlags)
{
    char buf[512];
    LogChunkHdr *chunk = (LogChunkHdr *)buf;

    if (gSaveBufEnabled && gSaveBuf)
    {
        int numParms = event->numParms + 1;
        int parmBytes;
        char *data;

        if (numParms > SPCHLOG_MAX_PARMS)
        {
            sprintf(buf, "WARNING: Evlog can only log %d parms per event.", SPCHLOG_MAX_PARMS);
            SPCHLOG_SaveMessage(buf);
            numParms = SPCHLOG_MAX_PARMS;
        }

        parmBytes = numParms * sizeof(unsigned int);
        chunk->type = 'Dtev';
        chunk->size = sizeof(VoxEvent) + parmBytes + sizeof(ruleFlags);
        chunk->time = SPCHEXT_gettick();
        iSPCHLOG_Copy((char *)event, buf + sizeof(LogChunkHdr), sizeof(VoxEvent));
        data = buf + sizeof(LogChunkHdr) + sizeof(VoxEvent);
        iSPCHLOG_Copy((char *)parms, data, parmBytes);
        iSPCHLOG_Copy((char *)&ruleFlags, data + parmBytes, sizeof(ruleFlags));
        SPCHLOG_SaveChunk(chunk);
    }
}

/**
  \brief Records an event's rule settings.
*/
// 0x831B48E0
void SPCHLOG_SaveRuleSettings(unsigned int inEventSettings)
{
    char buf[256];
    LogChunkHdr *chunk = (LogChunkHdr *)buf;

    if (gSaveBufEnabled && gSaveBuf)
    {
        iSPCHLOG_Copy((char *)&inEventSettings, buf + sizeof(LogChunkHdr), sizeof(inEventSettings));
        chunk->type = 'Drls';
        chunk->size = sizeof(unsigned int);
        chunk->time = SPCHEXT_gettick();
        SPCHLOG_SaveChunk(chunk);
    }
}

/**
  \brief Records a chosen sentence: the event, the sentence, each of its phrases and the event's parameters.
*/
// 0x831B4CA8
void SPCHLOG_SaveSentenceChoice(VoxEvent *event, VoxSentence *sentence, unsigned int *parms)
{
    char buf[1024];
    LogChunkHdr *chunk = (LogChunkHdr *)buf;

    if (gSaveBufEnabled && gSaveBuf)
    {
        int numParms = event->numParms + 1;
        int parmBytes;
        int numPhrases;
        int phraseNum;
        char *data;

        if (numParms > SPCHLOG_MAX_PARMS)
        {
            sprintf(buf, "WARNING: Evlog can only log %d parms per event.", SPCHLOG_MAX_PARMS);
            SPCHLOG_SaveMessage(buf);
            numParms = SPCHLOG_MAX_PARMS;
        }

        parmBytes = numParms * sizeof(unsigned int);
        numPhrases = VoxSentence_GetNumPhrases(sentence);
        chunk->type = 'Dsen';
        chunk->size = sizeof(VoxEvent) + sizeof(VoxSentence) + numPhrases * sizeof(VoxPhrase) + parmBytes;
        chunk->time = SPCHEXT_gettick();
        data = buf + sizeof(LogChunkHdr);
        iSPCHLOG_Copy((char *)event, data, sizeof(VoxEvent));
        data += sizeof(VoxEvent);
        iSPCHLOG_Copy((char *)sentence, data, sizeof(VoxSentence));
        data += sizeof(VoxSentence);

        for (phraseNum = 0; phraseNum < numPhrases; phraseNum++)
        {
            VoxPhrase *phrase = (VoxPhrase *)iSPCH_GetOffset8((unsigned char *)sentence, (unsigned char *)(sentence + 1),
                                                              phraseNum);

            iSPCHLOG_Copy((char *)phrase, data, sizeof(VoxPhrase));
            data += sizeof(VoxPhrase);
        }

        iSPCHLOG_Copy((char *)parms, data, parmBytes);
        SPCHLOG_SaveChunk(chunk);
    }
}

/**
  \brief Records the sentence chosen for an event.
*/
// 0x831B4970
void SPCHLOG_SaveEventChoice(VoxEvent *event, int sentenceNum, int validSentence)
{
    char buf[256];
    LogChunkHdr *chunk = (LogChunkHdr *)buf;

    if (gSaveBufEnabled && gSaveBuf)
    {
        int *data = (int *)(chunk + 1);

        chunk->type = 'Dech';
        chunk->size = 3 * sizeof(int) + sizeof(VoxEvent);
        chunk->time = SPCHEXT_gettick();
        data[0] = sentenceNum;
        data[1] = validSentence;
        data[2] = 0;
        iSPCHLOG_Copy((char *)event, (char *)&data[3], sizeof(VoxEvent));
        SPCHLOG_SaveChunk(chunk);
    }
}

/**
  \brief Records the library has no record for: kept as empty functions in this build.
*/
// 0x831B45E8
void SPCHLOG_SaveEventAttempt(VoxEventItem *event)
{
}

// 0x831B45F0
void SPCHLOG_SaveSentenceAttempt(VoxSentence *sentence, int inNum)
{
}

// 0x831B45F8
void SPCHLOG_SaveSentenceFailRule(VoxSentence *sentence, unsigned int eventSettings, unsigned int userSettingsMask)
{
}

// 0x831B4600
void SPCHLOG_SaveSentenceBadFilter(VoxSentence *inSentence, int inSetting)
{
}

// 0x831B4608
void SPCHLOG_SaveSentenceLength(VoxSentence *sentence, int sentenceLength)
{
}

// 0x831B4610
void SPCHLOG_SaveSampleRejected()
{
}

/**
  \brief Records why an event was not played: the reason, its entry time and the event.
*/
// 0x831B49F8
void SPCHLOG_SaveEventRejected(VoxEvent *event, int entryTime, SPCHType_EventRejected whyFlag)
{
    char buf[256];
    LogChunkHdr *chunk = (LogChunkHdr *)buf;

    if (gSaveBufEnabled && gSaveBuf)
    {
        int *data = (int *)(chunk + 1);

        chunk->type = 'Drej';
        chunk->size = 2 * sizeof(int) + sizeof(VoxEvent);
        chunk->time = SPCHEXT_gettick();
        data[0] = whyFlag;
        data[1] = entryTime;
        iSPCHLOG_Copy((char *)event, (char *)&data[2], sizeof(VoxEvent));
        SPCHLOG_SaveChunk(chunk);
    }
}

/**
  \brief Records a message (always 256 bytes of it).
*/
// 0x831B4A78
void SPCHLOG_SaveMessage(char *message)
{
    char buf[512];
    LogChunkHdr *chunk = (LogChunkHdr *)buf;

    if (gSaveBufEnabled && gSaveBuf)
    {
        chunk->type = 'Dmsg';
        chunk->size = 256;
        chunk->time = SPCHEXT_gettick();
        iSPCHLOG_Copy(message, buf + sizeof(LogChunkHdr), 256);
        SPCHLOG_SaveChunk(chunk);
    }
}
