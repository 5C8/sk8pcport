// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Internals of the SND9 generic player (Snd9::GenericPlayer): the player state the format drivers read, the
/// driver function tables, the format identification handlers and the private player record.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt: the file name comes from the Skate 2 PDB
/// module file lists (rwaudiocore 4.04.00, source\9\cmn\sgp.h), names and layouts from its types, checked against
/// the 3.02.00 code (sgp.cpp): GenericPlayerPrivate is 100 bytes here (Skate 2 adds a second timer client), and
/// PlayerDriver::PlayFile takes 7 parameters (gp_GenericParser passes nothing in r10) and PlayerDriver has no
/// StartTimerClient (60 bytes: aiffdriver, mp3Driver and wavedriver are 60 bytes apart in .data).

#ifndef SGP_H
#define SGP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/filesys/stream.h"
#include "snd/sndo.h"
#include "sndcmn.h"

namespace Snd9 {

/// Playback settings of a generic player, handed to its format driver: volume, pitch, dry and effect send levels
/// (wet points at one level per effect bus) and the filter cutoffs in Hz.
struct PlayerState
{
    float volume;
    float pitch;
    float dry;
    float *wet;
    float lowpass;
    float highpass;
};

/// Function table of one file format's player (sgpaiff.cpp, sgpmp3.cpp, sgpwave.cpp). The void * a driver's
/// PlayMem/PlayFile returns is its format state, passed back to every other function.
struct PlayerDriver
{
    void *(*PlayMem)(PlayerState *, unsigned char *, int);
    void *(*PlayFile)(PlayerState *, unsigned char *, int, char *, rw::core::filesys::Stream *, unsigned int *, int);
    Result (*Pause)(void *);
    Result (*Resume)(PlayerState *, void *);
    Result (*Stop)(void *);
    Result (*SetDry)(PlayerState *, void *);
    Result (*SetWet)(PlayerState *, int, void *);
    Result (*SetPitch)(PlayerState *, void *);
    Result (*SetVol)(PlayerState *, void *);
    Result (*SetLowPass)(PlayerState *, void *);
    Result (*SetHighPass)(PlayerState *, void *);
    Result (*GetPlayStatus)(void *, Status *);
    Result (*GetCurPosInTime)(void *, float *);
    Result (*GetLengthInTime)(void *, float *);
    rw::core::filesys::Stream::ParseReturnValue (*Parse)(void *, unsigned int, int, void *, unsigned int *);
};

/// A format identification function in memFormatHandlers or fileFormatHandlers: pidfn looks at the start of the
/// data and returns its confidence (percent) that the data is its format, with the format's driver and FileFormat.
struct FormatIDHandler
{
    CListDNode ln;
    int (*pidfn)(void *, int, PlayerDriver **, int *);
};

/// The record behind a Snd9::GenericPlayer handle. CreateInstance allocates gMaxFxBuses effect send levels right
/// after it; playerState.wet points at them.
class GenericPlayerPrivate
{
public:
    CListDStack formatIDHandlers;
    PlayerDriver *pDriver;
    void *pFormatState;
    PlayerState playerState;
    int fileFormat;
    char *file;
    VariableTimerClient variableTimerClient2;
    int autoVolActive;
    int autoVolPaused;
    float autoVolumeInc;
    int autoTimes;
    void *pMem;
    int size;
    int fileSize;
    Status status;
    int requestId;
    rw::core::filesys::Stream *pStream;
};

/// Identification handlers of the formats a generic player can play from memory (PlayMem).
extern CListDStack memFormatHandlers;

/// Identification handlers of the formats a generic player can stream from a file (PlayFile).
extern CListDStack fileFormatHandlers;

void registerMemFormatHandler(FormatIDHandler *pHandler);

void registerFileFormatHandler(FormatIDHandler *pHandler);

/// The header of an IFF/RIFF chunk as it is in the file: four-character id and the size, both big-endian bytes.
struct CHUNK
{
    char id[4];
    char size[4];
};

// Chunk and number helpers shared by the AIFF and WAVE players (sgpcmn.cpp).
char *findchunk(char *pMem, unsigned int findid, int memsize);
double ConvertFromIeeeExtended(char *bytes);
float ReadIeeeExtendedHighLow(char *pMem);
int readchunktype(unsigned char *pMem, CHUNK *pChunk);

rw::core::filesys::Stream::ParseReturnValue gp_GenericParser(void *pData, unsigned int dataSize, int requestId,
                                                             void *pParseContext, bool (*pFilterFunc)(void *, void *),
                                                             void *pFilterContext, unsigned int *pBlockSize);

} // namespace Snd9

#endif // SGP_H
