// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Internal state of SND9 streams: the per-stream channel record, its queued requests and the stream table.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt: the file name comes from the Skate 2 PDB
/// module file lists (rwaudiocore 4.04.00, source\9\cmn\sistream.h), the layouts from its types. The 3.02.00 code
/// uses the same SNDSTREAMCHANNEL: SNDSTRMI_create clears 520 bytes (0x208) and every offset the sndss users read
/// or write (_tests/strip44_sscan.py) is a member here (shandle +8, state +0x14, cursf +0x18, newsa +0x84,
/// po.pitchmult +0xF0, pFxVolume +0xF8, allocatedrequests +0x114, parsingrequest +0x12C, sourceChannelState
/// +0x130 with a 36-byte stride ...).

#ifndef SISTREAM_H
#define SISTREAM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "snd/sfilter.h"
#include "rw/core/filesys/stream.h"
#include "sndcmn.h"

/// Effect send level of a stream (SNDSTRM_fxlevel).
struct SNDSTREAMFXVOLUME
{
    float fxLevel;
};

/// One request queued on a stream (a file read the stream plays): its stream and sound request ids, data rate,
/// frame progress and hold time; linked in SNDSTREAMCHANNEL::allocatedrequests or freerequests.
struct SNDSTREAMREQUEST
{
    SNDLINKNODE node;
    volatile int streamrequestid;
    volatile int sndrequesthandle;
    volatile unsigned int avgdatarate;
    volatile unsigned int currentframe;
    volatile int totalframes;
    volatile unsigned int outstandingframes;
    volatile int holdtime;
    unsigned char continuation;
    volatile unsigned char isgeneric;
    char pad[2];
};

/// StreamSourceChannelState::azimuth of a channel that was given none (SNDSTRM_setazimuth): the default spacing.
#define SND_STREAM_AZIMUTH_UNSET -1000000.0f

namespace Snd9 {

/// Output state of one source channel of a stream: its azimuth (or direct output channel), volume and fade.
struct StreamSourceChannelState
{
    float azimuth;
    unsigned char isDirect;
    unsigned char sourceChannel;
    char pad[2];
    float vol;
    Fader fader;
};

} // namespace Snd9

/// A stream (SNDSTRM_create): its rwcore file stream and request, the sound and packet player handles, state,
/// current and next sample format and attributes, play options, effect level, filter, request lists and the
/// output state of each source channel (520 bytes).
struct SNDSTREAMCHANNEL
{
    int requestId;
    rw::core::filesys::Stream *pRwCoreStream;
    volatile int shandle;
    volatile int packetinstancehandle;
    volatile int lastsndrequesthandle;
    volatile signed char state;
    volatile signed char fromtap;
    unsigned char useOldAzimuthBehaviour;
    char pad;
    SNDSAMPLEFORMAT cursf;
    SNDSAMPLEFORMAT newsf;
    SNDSAMPLEATTR cursa;
    SNDSAMPLEATTR newsa;
    SNDPLAYOPTS po;
    SNDSTREAMFXVOLUME *pFxVolume;
    SNDFILTERDEF filter[1];
    SNDLINKLIST allocatedrequests;
    SNDLINKLIST freerequests;
    volatile SNDSTREAMREQUEST *parsingrequest;
    Snd9::StreamSourceChannelState sourceChannelState[6];
};

/// The streams by stream number (sndss.pssc[stream], NULL when not created; up to sndgs.sso.set.maxstreams).
struct SNDSTREAMSTATE
{
    SNDSTREAMCHANNEL *pssc[32];
};

extern SNDSTREAMSTATE sndss;

/// The stream with the given number, NULL when the number is out of range or the stream is not created (sst.cpp).
SNDSTREAMCHANNEL *SNDSTRMI_getstreamptr(int strmHandle);

/// The stream request with the given handle, NULL when there is none (sstgetrp.cpp).
SNDSTREAMREQUEST *SNDSTRMI_getrequestptr(int requestHandle);

// Stream internals (sst.cpp); names of the parameters are reconstructions.
int SNDSTRMI_calcdatarate(SNDSAMPLEFORMAT *pssf);
void SNDSTRMI_releasecallback(void *psamples, void *pclientdata);
int SNDSTRMI_isheld(SNDSTREAMCHANNEL *pStream);
int SNDSTRMI_numcreated();
void SNDSTRMI_removerequest(int requestHandle);
void SNDSTRMI_framescallback(int chan, int frames, void *pclientdata);
void SNDSTRMI_parsedata(SNDSTREAMCHANNEL *pStream, rw::core::filesys::Stream::ChunkInfo *pChunk);
void SNDSTRMI_startstream(SNDSTREAMCHANNEL *pStream);
int SNDSTRMI_parseheader(int strmHandle, rw::core::filesys::Stream::ChunkInfo *pChunk);
int SNDSTRMI_parsechunk(int strmHandle, rw::core::filesys::Stream::ChunkInfo *pChunk);
void SNDSTRMI_service();
rw::core::filesys::Stream::ParseReturnValue sndStreamChunkParser(void *pData, unsigned int size, int requestId,
                                                                 void *pContext, bool (*pFilter)(void *, void *),
                                                                 void *pFilterContext, unsigned int *pChunkSize);
int SNDSTRMI_queue(int strmHandle, int hold, char *pName, int offset, int type);
int SNDSTRMI_destroyall();
int SNDSTRMI_create(SNDPLAYOPTS *pOpts, int maxrequests, int maxpackets, void *pOverhead, int overheadSize,
                    rw::core::filesys::Stream *pTapStream, int fromtap, int readsize);

namespace Snd9 {

/// Stops the volume fades of a stream's source channels (sst.cpp).
void StreamRemoveFaders(SNDSTREAMCHANNEL *pStream);

/// Chunk id that ends a stream request ("SCEl", sst.cpp).
extern unsigned int gEndChunkId;

/// Variable timer client of a stream source channel's volume fade (pClientData: its StreamSourceChannelState;
/// sstautov.cpp).
void StreamFader(void *pClientData);

} // namespace Snd9

#endif // SISTREAM_H
