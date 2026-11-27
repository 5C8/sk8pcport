// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SND9 streams: creating and destroying a stream, queueing file or memory requests on it, parsing the stream's
/// SCHl (header) and SCDl (data) chunks into a packet player, and the stream service the sound server runs.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists sst.cpp; Skate 2 dropped the
/// code). Its functions sit in six emission runs of the bulk unit (after ssine.cpp, sreallocbuf.cpp, spktplay.cpp,
/// sserver.cpp, sgpwave.cpp and sndplayer1.cpp), each of which fits the ALPHA order (UNPROVEN); sndss and gEndChunkId
/// are placed here by the same order (the map names only BB_runtime.rwaudiocore.obj). Names of parameters and locals
/// are reconstructions.

#include <string.h>
#include "rw/core/filesys/stream.h"
#include "snd/sndo.h"
#include "sndcmn.h"
#include "sistream.h"
#include "../../extern/endian.h"

/// SNDSTREAMCHANNEL::state.
enum
{
    kStreamStateIdle = 0,       ///< No header parsed yet (or purged).
    kStreamStatePlaying = 1,    ///< The packet player plays the current format.
    kStreamStateNewFormat = 2   ///< A header with a new format arrived: restart once the queued frames played.
};

/// Sample representations (SNDSAMPLEFORMAT::samplerep) the data rate estimate knows.
enum
{
    kSampleRepMicroTalk10 = 4,  ///< MicroTalk (sndmix unpack row 2).
    kSampleRepPcm16 = 7,
    kSampleRepXa = 10,          ///< EA XA ADPCM.
    kSampleRepMpeg = 16,
    kSampleRepMicroTalk5 = 22,  ///< MicroTalk (sndmix unpack row 3).
    kSampleRepEaLayer3 = 23
};

/// Chunk ids of a stream (stored big-endian: "SCHl" header, "SCDl" data, "SCEl" end).
enum
{
    kChunkIdHeader = 0x5343486C,
    kChunkIdData = 0x5343446C,
    kChunkIdEnd = 0x5343456C
};

/// Bytes a buffered-time estimate counts at most (Stream::Gettable).
#define SND_STREAM_MAX_GETTABLE 4000000

/// Requests a stream needs beyond its own for its rwcore stream (Stream::Create).
enum
{
    kStreamExtraRequests = 2
};

/// Chunks the stream service takes per stream and call while the packet player is not playing.
enum
{
    kServiceChunksIdle = 8
};

/// Times SNDSTRMI_framescallback moves on to the next request before it gives up.
enum
{
    kMaxFramesCallbackRequests = 200
};

/// SNDUSERDATACBINFO::type of the user data of a stream header (SNDSTRMI_parseheader).
enum
{
    kUserDataStreamHeader = 3
};

/// The streams by stream number.
SNDSTREAMSTATE sndss;

/// Chunk id that ends a request (sndStreamChunkParser).
unsigned int Snd9::gEndChunkId = kChunkIdEnd;

/**
  \brief Stops the volume fades of a stream's source channels (removes their variable timer clients).
  \param pStream  The stream.
*/
// 0x8312D520
void Snd9::StreamRemoveFaders(SNDSTREAMCHANNEL *pStream)
{
    for (int channel = 0; channel < 6; ++channel)
    {
        StreamSourceChannelState *pState = &pStream->sourceChannelState[channel];
        if (pState->fader.incrementPerUpdate != 0.0f)
            Util::RemoveVariableTimerClient(&pState->fader.variableTimerClient);
    }
}

/**
  \brief Estimates the data rate of a sample format.
  \param pssf  The format.
  \return      Bytes per second, 0 for a representation it does not know.
*/
// 0x8312D728
int SNDSTRMI_calcdatarate(SNDSAMPLEFORMAT *pssf)
{
    // Bytes per 256 samples.
    int bytesPer256 = 0;
    int samples = pssf->samplerate * pssf->channels;
    if (pssf->samplerep == kSampleRepXa)
        bytesPer256 = 136;
    else if (pssf->samplerep == kSampleRepMicroTalk10)
        bytesPer256 = 51;
    else if (pssf->samplerep == kSampleRepMicroTalk5)
        bytesPer256 = 102;
    else if (pssf->samplerep == kSampleRepPcm16)
        bytesPer256 = 512;
    else if (pssf->samplerep == kSampleRepMpeg || pssf->samplerep == kSampleRepEaLayer3)
        return pssf->channels * 8;
    return (samples * bytesPer256) >> 8;
}

/**
  \brief The stream with the given number.
  \param strmHandle  The stream number.
  \return            The stream, NULL when the number is out of range or the stream is not created.
*/
// 0x8312D7C0
SNDSTREAMCHANNEL *SNDSTRMI_getstreamptr(int strmHandle)
{
    if (strmHandle >= sndgs.sso.set.maxstreams || strmHandle < 0)
        return 0;
    return sndss.pssc[strmHandle];
}

/**
  \brief Packet player release callback: gives a data chunk back to the stream once its samples played.
         SNDSTRMI_parsedata keeps the chunk and the request handle (whose low byte is the stream) in front of the
         first channel's samples.
  \param psamples     The first channel's samples of the packet.
  \param pclientdata  The stream (unused).
*/
// 0x8312D7F8
void SNDSTRMI_releasecallback(void *psamples, void *pclientdata)
{
    int requestHandle = ((int *)psamples)[-1];
    rw::core::filesys::Stream::ChunkInfo *pChunk = ((rw::core::filesys::Stream::ChunkInfo **)psamples)[-2];
    sndss.pssc[requestHandle & 0xFF]->pRwCoreStream->ReleaseChunk(pChunk);
}

/**
  \brief Whether a stream holds back its data: while the request being parsed has a hold time (in milliseconds of
         buffered data; negative holds forever) and less than that is buffered while the stream is still reading.
         A satisfied hold time is cleared.
  \param pStream  The stream.
  \return         1 while held, else 0.
*/
// 0x8312D818
int SNDSTRMI_isheld(SNDSTREAMCHANNEL *pStream)
{
    volatile SNDSTREAMREQUEST *pRequest = pStream->parsingrequest;
    if (pRequest && pRequest->avgdatarate)
    {
        if (pRequest->holdtime < 0)
            return 1;

        if (pRequest->holdtime)
        {
            unsigned int gettable = pStream->pRwCoreStream->Gettable();
            if (gettable > SND_STREAM_MAX_GETTABLE)
                gettable = SND_STREAM_MAX_GETTABLE;
            if (1000 * gettable / pRequest->avgdatarate < (unsigned int)pRequest->holdtime &&
                pStream->pRwCoreStream->GetState() != rw::core::filesys::Stream::STATE_STOPPED &&
                (pStream->freerequests.items > 0 ||
                 pStream->pRwCoreStream->GetState() != rw::core::filesys::Stream::STATE_IDLE))
            {
                return 1;
            }
            pRequest->holdtime = 0;
        }
    }
    return 0;
}

/**
  \brief The number of created streams.
  \return  The count.
*/
// 0x8312D8F8
int SNDSTRMI_numcreated()
{
    int count = 0;
    for (int strm = 0; strm < sndgs.sso.set.maxstreams; ++strm)
    {
        if (sndss.pssc[strm])
            ++count;
    }
    return count;
}

/**
  \brief Moves a finished request from its stream's allocated list to the free list.
  \param requestHandle  The request (its low byte is the stream).
*/
// 0x831674E8
void SNDSTRMI_removerequest(int requestHandle)
{
    SNDSTREAMCHANNEL *pStream = sndss.pssc[requestHandle & 0xFF];
    SNDSTREAMREQUEST *pRequest = SNDSTRMI_getrequestptr(requestHandle);
    SNDLINKI_remove(&pStream->allocatedrequests, &pRequest->node);
    SNDLINKI_push(&pStream->freerequests, &pRequest->node);
    if (pStream->parsingrequest == pRequest)
        pStream->parsingrequest = 0;
}

/**
  \brief Packet player frames callback: counts played frames against the stream's requests, oldest first, and
         removes each request whose frames all played.
  \param chan         The voice (unused).
  \param frames       Frames played.
  \param pclientdata  The stream.
*/
// 0x831675C8
void SNDSTRMI_framescallback(int chan, int frames, void *pclientdata)
{
    SNDSTREAMCHANNEL *pStream = (SNDSTREAMCHANNEL *)pclientdata;
    SNDSTREAMREQUEST *pRequest = (SNDSTREAMREQUEST *)pStream->allocatedrequests.phead;
    int framesLeft = 0;
    int requests = 1;

    for (;;)
    {
        // Frames beyond this request's outstanding ones belong to the next request.
        if ((unsigned int)frames > pRequest->outstandingframes)
        {
            framesLeft = frames - pRequest->outstandingframes;
            frames -= framesLeft;
        }
        pRequest->currentframe += frames;
        pRequest->outstandingframes -= frames;
        if (pRequest->currentframe >= (unsigned int)pRequest->totalframes)
            SNDSTRMI_removerequest(pRequest->sndrequesthandle);
        if (!framesLeft)
            break;

        ++requests;
        pRequest = (SNDSTREAMREQUEST *)pStream->allocatedrequests.phead;
        frames = framesLeft;
        framesLeft = 0;
        if (requests > kMaxFramesCallbackRequests)
        {
            SNDSTRMI_removerequest(pRequest->sndrequesthandle);
            return;
        }
    }
}

/**
  \brief Submits a data chunk (SCDl: id, size, frame count, one sample offset per channel, then the samples) to the
         stream's packet player; an empty chunk is given back at once. The chunk and the request handle are kept
         in front of the first channel's samples for SNDSTRMI_releasecallback.
  \param pStream  The stream.
  \param pChunk   The chunk.
*/
// 0x8317AC90
void SNDSTRMI_parsedata(SNDSTREAMCHANNEL *pStream, rw::core::filesys::Stream::ChunkInfo *pChunk)
{
    volatile SNDSTREAMREQUEST *pRequest = pStream->parsingrequest;
    int *pData = (int *)pChunk->pData;
    SNDPACKET packet;

    // The frame count and the sample offsets are in the platform's order (the chunk size is little-endian): the
    // converter makes them little-endian in the PC movies (port/converter/src/fmt_aud_misc.cpp).
    packet.numframes = pData[2];
    int *pOffsets = pData + 3;
    char *pSamples = (char *)(pOffsets + pStream->cursf.channels);
    for (int channel = 0; channel < pStream->cursf.channels; ++channel)
    {
        packet.psamples[channel] = pSamples + pOffsets[channel];
    }

    if (packet.numframes)
    {
        ((rw::core::filesys::Stream::ChunkInfo **)packet.psamples[0])[-2] = pChunk;
        ((int *)packet.psamples[0])[-1] = pRequest->sndrequesthandle;
        packet.continuation = pRequest->continuation;
        pRequest->outstandingframes += packet.numframes;
        SNDPKTPLAY_submit(pStream->packetinstancehandle, &packet);
        pRequest->continuation = 1;
    }
    else
    {
        pStream->pRwCoreStream->ReleaseChunk(pChunk);
    }
}

/**
  \brief Starts the stream's packet player with the current format: copies the stream's effect levels and source
         channel volumes to the new sound's voices, pans them (unless the old azimuth behaviour is set), adds the
         stream's filter and marks the stream playing.
  \param pStream  The stream.
*/
// 0x83187E80
void SNDSTRMI_startstream(SNDSTREAMCHANNEL *pStream)
{
    pStream->shandle = SNDPKTPLAY_start(pStream->packetinstancehandle, &pStream->cursf, &pStream->cursa, &pStream->po);
    int chan = SNDVOICEI_get(pStream->shandle);

    for (unsigned int channel = 0; channel < pStream->cursf.channels; ++channel)
    {
        int voice = sndgs.chan[chan].voices[channel];
        CHANPUB *pVoice = &sndgs.chan[voice];
        Snd9::StreamSourceChannelState *pState =
            &pStream->sourceChannelState[Snd9::gVoiceIndexToChannelLut[pStream->cursf.channels - 1][channel]];
        for (int bus = 0; bus < Snd9::gMaxFxBuses; ++bus)
        {
            pVoice->pFxVolume[bus].fxLevel = pStream->pFxVolume[bus].fxLevel;
        }
        pVoice->programmedVol = pState->vol;
        Snd9::Util::FastVol(pVoice);
        Snd9::Hal::SetVol(voice);
    }

    if (!pStream->useOldAzimuthBehaviour)
    {
        const unsigned char *pSpacing = Snd9::gAzimuthSpacingsLut[pStream->cursf.channels - 1];
        for (unsigned int channel = 0; channel < pStream->cursf.channels; ++channel)
        {
            int voice = sndgs.chan[chan].voices[channel];
            CHANPUB *pVoice = &sndgs.chan[voice];
            Snd9::StreamSourceChannelState *pState =
                &pStream->sourceChannelState[Snd9::gVoiceIndexToChannelLut[pStream->cursf.channels - 1][channel]];
            if (pState->azimuth == SND_STREAM_AZIMUTH_UNSET)
            {
                pVoice->azimuth = (unsigned short)(pSpacing[channel] << 8);
            }
            else
            {
                // Degrees to 16-bit azimuth units; a direct channel keeps it, others add the default spacing.
                int azimuth = RoundToInt(pState->azimuth * (65536.0f / 360.0f));
                pVoice->azimuth = (unsigned short)azimuth;
                if (!pState->isDirect)
                    pVoice->azimuth = (unsigned short)((pSpacing[channel] << 8) + azimuth);
            }
            Snd9::Hal::SetPan(voice);
        }
    }

    if (pStream->filter[0].filter)
        SNDCTRL_filteradd(pStream->shandle, pStream->filter);
    pStream->state = kStreamStatePlaying;
}

/**
  \brief Parses a header chunk (SCHl) for the next request: reads the new format and attributes, passes their user
         data to the user data clients, gives the chunk back and, when the format changed, either restarts the
         packet player at once (nothing played yet) or marks the stream to restart once the queued frames played.
  \param strmHandle  The stream.
  \param pChunk      The chunk (the patch follows the chunk id and size).
  \return            0.
*/
// 0x83188120
int SNDSTRMI_parseheader(int strmHandle, rw::core::filesys::Stream::ChunkInfo *pChunk)
{
    SNDSTREAMCHANNEL *pStream = sndss.pssc[strmHandle];
    SNDSTREAMREQUEST *pRequest = pStream->parsingrequest ? (SNDSTREAMREQUEST *)pStream->parsingrequest->node.pnext
                                                         : (SNDSTREAMREQUEST *)pStream->allocatedrequests.phead;
    pStream->parsingrequest = pRequest;

    SNDSAMPLEDESC desc;
    SNDI_patchtohdr(0, (TAGGEDPATCH *)((char *)pChunk->pData + 8), &pStream->newsf, &pStream->newsa, &desc,
                    (unsigned char *)&pRequest->isgeneric);
    pRequest->totalframes = desc.totalframes;
    pRequest->continuation = 0;

    void **ppUserData = pStream->newsa.puserdata;
    while (*ppUserData)
    {
        SNDUSERDATACBINFO info;
        info.type = kUserDataStreamHeader;
        info.pdata = ppUserData[0];
        info.size = ((int *)ppUserData)[4];     // newsa.userdatasize[] follows puserdata[]
        info.sndstrmrequest = pRequest->sndrequesthandle;
        ppUserData[0] = 0;
        ((int *)ppUserData)[4] = 0;
        ++ppUserData;
        for (int client = 0; client < sndgs.numuserdataclients; ++client)
        {
            sndgs.userdataclient[client](&info);
        }
    }

    pStream->pRwCoreStream->ReleaseChunk(pChunk);
    pRequest->avgdatarate = SNDSTRMI_calcdatarate(&pStream->newsf);

    if (memcmp(&pStream->cursf, &pStream->newsf, sizeof(SNDSAMPLEFORMAT)) ||
        memcmp(&pStream->cursa, &pStream->newsa, sizeof(SNDSAMPLEATTR)) || pStream->newsa.ptsdata[0])
    {
        if (pStream->cursf.samplerate)
        {
            pStream->state = kStreamStateNewFormat;
            return 0;
        }
        pStream->cursf = pStream->newsf;
        pStream->cursa = pStream->newsa;
        pStream->newsa.ptsdata[0] = 0;
    }

    if (pStream->state != kStreamStatePlaying)
    {
        SNDSTRMI_startstream(pStream);
        pStream->state = kStreamStatePlaying;
    }
    return 0;
}

/**
  \brief Parses one chunk of a stream: data and header chunks go to their parsers, others are given back.
  \param strmHandle  The stream.
  \param pChunk      The chunk.
  \return            0 after a header (stop taking chunks this time), else 1.
*/
// 0x83188328
int SNDSTRMI_parsechunk(int strmHandle, rw::core::filesys::Stream::ChunkInfo *pChunk)
{
    SNDSTREAMCHANNEL *pStream = sndss.pssc[strmHandle];
#if defined(EA_SYSTEM_LITTLE_ENDIAN)
    // The chunk ids are four characters, compared as big-endian words.
    unsigned int chunkId;
    ENDIAN::PutUB(chunkId, *(unsigned int *)pChunk->pData);
#else
    unsigned int chunkId = *(unsigned int *)pChunk->pData;
#endif
    if (chunkId == kChunkIdData)
    {
        SNDSTRMI_parsedata(pStream, pChunk);
        return 1;
    }
    if (chunkId == kChunkIdHeader)
    {
        SNDSTRMI_parseheader(strmHandle, pChunk);
        return 0;
    }
    pStream->pRwCoreStream->ReleaseChunk(pChunk);
    return 1;
}

/**
  \brief The stream service (a sound server client): for every stream with requests, restarts the packet player
         on a pending format change once its frames played, then feeds it chunks (as many as it has room for while
         playing, else up to kServiceChunksIdle) unless the stream is held. Runs under the sound system's lock.
*/
// 0x831883C0
void SNDSTRMI_service()
{
    rw::audio::core::System::GetInstance()->Lock();
    for (int strm = 0; strm < sndgs.sso.set.maxstreams; ++strm)
    {
        SNDSTREAMCHANNEL *pStream = sndss.pssc[strm];
        if (!pStream || !pStream->allocatedrequests.items)
            continue;

        if (pStream->state == kStreamStateNewFormat)
        {
            SNDPACKETCHAN *pPacketChan = sndpps.ppc[pStream->packetinstancehandle];
            if (pPacketChan->outstandingplatformframes + pPacketChan->outstandingframes > 0)
                continue;
            pStream->cursf = pStream->newsf;
            pStream->cursa = pStream->newsa;
            pStream->newsa.ptsdata[0] = 0;
            SNDPKTPLAY_stop(pStream->packetinstancehandle);
            SNDSTRMI_startstream(pStream);
        }

        if (SNDSTRMI_isheld(pStream))
            continue;

        int chunks;
        if (pStream->state == kStreamStatePlaying)
        {
            chunks = SNDPKTPLAY_submitspace(pStream->packetinstancehandle);
            if (chunks <= 0)
                continue;
        }
        else
        {
            chunks = kServiceChunksIdle;
        }

        int more = 0;
        do
        {
            --chunks;
            rw::core::filesys::Stream::ChunkInfo *pChunk = pStream->pRwCoreStream->GetChunk();
            if (pChunk)
                more = SNDSTRMI_parsechunk(strm, pChunk);
        } while (more && chunks > 0);
    }
    rw::audio::core::System::GetInstance()->Unlock();
}

/**
  \brief Empties a stream (under the sound system's lock): stops its sound, kills its rwcore stream (not a tap's),
         frees the pending header's time-stretch data, moves every request to the free list and clears the formats.
  \param strmHandle  The stream.
  \return            0, or kSndErrorParam for a stream that does not exist.
*/
// 0x83188560
int SNDSTRM_purge(int strmHandle)
{
    rw::audio::core::System::GetInstance()->Lock();
    SNDSTREAMCHANNEL *pStream = SNDSTRMI_getstreamptr(strmHandle);
    if (!pStream)
    {
        rw::audio::core::System::GetInstance()->Unlock();
        return kSndErrorParam;
    }

    if (pStream->shandle >= 0)
        SNDPKTPLAY_stop(pStream->packetinstancehandle);
    pStream->shandle = -1;
    if (!pStream->fromtap)
        pStream->pRwCoreStream->Kill();

    if (pStream->newsa.ptsdata[0])
    {
        for (int channel = 0; channel < pStream->newsf.channels; ++channel)
        {
            SNDMEMI_free(pStream->newsa.ptsdata[channel]);
        }
    }

    for (;;)
    {
        SNDLINKNODE *pNode = (SNDLINKNODE *)SNDLINKI_pop(&pStream->allocatedrequests);
        if (!pNode)
            break;
        SNDLINKI_push(&pStream->freerequests, pNode);
    }

    pStream->parsingrequest = 0;
    pStream->state = kStreamStateIdle;
    memset(&pStream->cursf, 0, sizeof(pStream->cursf));
    memset(&pStream->newsf, 0, sizeof(pStream->newsf));
    memset(&pStream->cursa, 0, sizeof(pStream->cursa));
    memset(&pStream->newsa, 0, sizeof(pStream->newsa));
    rw::audio::core::System::GetInstance()->Unlock();
    return kSndErrorNone;
}

/**
  \brief The rwcore stream's parse function: splits the read data into chunks (id, little-endian size, data).
  \param pData           The data read so far.
  \param size            Its size.
  \param requestId       The rwcore request (unused).
  \param pContext        The parse context (unused).
  \param pFilter         Optional filter: a chunk it rejects waits for more data.
  \param pFilterContext  The filter's context.
  \param pChunkSize      Receives the chunk's size.
  \return                PARSE_RETURN_MORE_DATA_NEEDED, PARSE_RETURN_CHUNK, or PARSE_RETURN_CHUNK_END_REQ for the
                         chunk that ends the request (gEndChunkId).
*/
// 0x831911E0
rw::core::filesys::Stream::ParseReturnValue sndStreamChunkParser(void *pData, unsigned int size, int requestId,
                                                                 void *pContext, bool (*pFilter)(void *, void *),
                                                                 void *pFilterContext, unsigned int *pChunkSize)
{
    if (size < 8)
        return rw::core::filesys::Stream::PARSE_RETURN_MORE_DATA_NEEDED;
    if (pFilter && !pFilter(pData, pFilterContext))
        return rw::core::filesys::Stream::PARSE_RETURN_MORE_DATA_NEEDED;

    // The chunk size is little-endian.
    unsigned int chunkSize;
    ENDIAN::PutUL(chunkSize, ((unsigned int *)pData)[1]);
    if (chunkSize > size)
        return rw::core::filesys::Stream::PARSE_RETURN_MORE_DATA_NEEDED;

    *pChunkSize = chunkSize;
#if defined(EA_SYSTEM_LITTLE_ENDIAN)
    unsigned int chunkId;
    ENDIAN::PutUB(chunkId, *(unsigned int *)pData);
    return chunkId == Snd9::gEndChunkId ? rw::core::filesys::Stream::PARSE_RETURN_CHUNK_END_REQ
                                        : rw::core::filesys::Stream::PARSE_RETURN_CHUNK;
#else
    return *(unsigned int *)pData == Snd9::gEndChunkId ? rw::core::filesys::Stream::PARSE_RETURN_CHUNK_END_REQ
                                                       : rw::core::filesys::Stream::PARSE_RETURN_CHUNK;
#endif
}

/**
  \brief Queues a request on a stream (under the sound system's lock): a file, a block of memory, or a request id
         of a tap's source.
  \param strmHandle  The stream.
  \param hold        Hold time of the request (SNDSTRMI_isheld).
  \param pName       File name (type 0) or memory (type 1).
  \param offset      File offset (type 0), memory size (type 1) or the request id (type 2).
  \param type        0 file, 1 memory, 2 request id.
  \return            The request handle, kSndErrorParam for a stream that does not exist, kSndErrorFull without a
                     free request, -1 when the rwcore stream refused it.
*/
// 0x83191288
int SNDSTRMI_queue(int strmHandle, int hold, char *pName, int offset, int type)
{
    rw::audio::core::System::GetInstance()->Lock();
    SNDSTREAMCHANNEL *pStream = SNDSTRMI_getstreamptr(strmHandle);
    if (!pStream)
    {
        rw::audio::core::System::GetInstance()->Unlock();
        return kSndErrorParam;
    }
    if (!pStream->freerequests.items)
    {
        rw::audio::core::System::GetInstance()->Unlock();
        return kSndErrorFull;
    }

    if (type == 0)
        pStream->requestId = pStream->pRwCoreStream->QueueFile(pName, offset, sndStreamChunkParser, 0);
    else if (type == 1)
        pStream->requestId = pStream->pRwCoreStream->QueueMem(pName, offset, sndStreamChunkParser, 0);
    else
        pStream->requestId = offset;
    if (!pStream->requestId)
    {
        rw::audio::core::System::GetInstance()->Unlock();
        return -1;
    }

    SNDSTREAMREQUEST *pRequest = (SNDSTREAMREQUEST *)SNDLINKI_pop(&pStream->freerequests);
    memset(pRequest, 0, sizeof(SNDSTREAMREQUEST));
    SNDLINKI_pushtail(&pStream->allocatedrequests, &pRequest->node);
    pRequest->streamrequestid = pStream->requestId;
    // Request handles: a running count above the stream number in the low byte.
    pStream->lastsndrequesthandle += 0x100;
    if (pStream->lastsndrequesthandle < 0)
        pStream->lastsndrequesthandle = 0;
    pRequest->sndrequesthandle = pStream->lastsndrequesthandle | strmHandle;
    pRequest->holdtime = hold;
    int requestHandle = pRequest->sndrequesthandle;
    rw::audio::core::System::GetInstance()->Unlock();
    return requestHandle;
}

/**
  \brief Destroys a stream (under the sound system's lock): purges it, stops its faders, frees its packet player
         and, for the last stream, removes the stream service; then destroys its rwcore stream (not a tap's).
  \param strmHandle  The stream.
  \return            0, or kSndErrorParam for a stream that does not exist.
*/
// 0x831914C8
int SNDSTRM_destroy(int strmHandle)
{
    rw::audio::core::System::GetInstance()->Lock();
    SNDSTREAMCHANNEL *pStream = SNDSTRMI_getstreamptr(strmHandle);
    if (!pStream)
    {
        rw::audio::core::System::GetInstance()->Unlock();
        return kSndErrorParam;
    }

    SNDSTRM_purge(strmHandle);
    Snd9::StreamRemoveFaders(pStream);
    if (SNDSTRMI_numcreated() == 1)
    {
        iSNDserverremoveclient(SNDSTRMI_service);
        sndgs.streamrestore = 0;
    }
    SNDPKTPLAY_destroy(pStream->packetinstancehandle);
    sndss.pssc[strmHandle] = 0;
    rw::audio::core::System::GetInstance()->Unlock();

    if (!pStream->fromtap)
        pStream->pRwCoreStream->Destroy();
    return kSndErrorNone;
}

/**
  \brief Queues a file on a stream.
  \param strmHandle  The stream.
  \param hold        Hold time of the request.
  \param pName       The file.
  \param offset      Offset of the stream data in the file.
  \return            The request handle or an error (SNDSTRMI_queue).
*/
// 0x831915F8
int SNDSTRM_queuefile(int strmHandle, int hold, char *pName, int offset)
{
    return SNDSTRMI_queue(strmHandle, hold, pName, offset, 0);
}

/**
  \brief Destroys every stream (sndgs.streamrestore, called by SNDSYS_restore).
  \return  0.
*/
// 0x83194278
int SNDSTRMI_destroyall()
{
    for (int strm = 0; strm < sndgs.sso.set.maxstreams; ++strm)
    {
        SNDSTRM_destroy(strm);
    }
    return kSndErrorNone;
}

/**
  \brief Creates a stream in the caller's memory (under the sound system's lock): the stream record and its effect
         levels, the requests, the packet player and (unless it reads a tap) a 16-byte aligned rwcore stream in the
         rest. The first stream installs the stream service.
  \param pOpts         Play options of the stream.
  \param maxrequests   Requests the stream can queue.
  \param maxpackets    Packets its packet player can hold.
  \param pOverhead     The memory (SNDSTRM_overhead or SNDSTRM_overheadtap bytes, plus the stream buffer).
  \param overheadSize  Its size.
  \param pTapStream    The tap to read (fromtap only).
  \param fromtap       Non-zero to read pTapStream instead of an own rwcore stream.
  \param readsize      Read block size of the own rwcore stream.
  \return              The stream number, kSndErrorNoMemory when every stream is in use or the rwcore stream could
                       not be made, or the packet player's error.
*/
// 0x831942D8
int SNDSTRMI_create(SNDPLAYOPTS *pOpts, int maxrequests, int maxpackets, void *pOverhead, int overheadSize,
                    rw::core::filesys::Stream *pTapStream, int fromtap, int readsize)
{
    rw::audio::core::System::GetInstance()->Lock();
    int strm;
    for (strm = 0; strm < sndgs.sso.set.maxstreams; ++strm)
    {
        if (!sndss.pssc[strm])
            break;
    }
    if (strm >= sndgs.sso.set.maxstreams)
    {
        rw::audio::core::System::GetInstance()->Unlock();
        return kSndErrorNoMemory;
    }

    SNDSTREAMCHANNEL *pStream = (SNDSTREAMCHANNEL *)pOverhead;
    int headerSize = sizeof(SNDSTREAMCHANNEL) + Snd9::gMaxFxBuses * sizeof(SNDSTREAMFXVOLUME);
    SNDSTREAMREQUEST *pRequests = (SNDSTREAMREQUEST *)((char *)pOverhead + headerSize);
    int sizeLeft = overheadSize - headerSize;
    memset(pStream, 0, sizeof(SNDSTREAMCHANNEL));
    SNDLINKI_init(&pStream->allocatedrequests);
    SNDLINKI_init(&pStream->freerequests);
    int packetSize = SNDPKTPLAY_overhead(maxpackets);
    char *pPacketMemory = (char *)(pRequests + maxrequests);
    sizeLeft -= maxrequests * sizeof(SNDSTREAMREQUEST);
    for (int request = 0; request < maxrequests; ++request)
    {
        SNDLINKI_push(&pStream->freerequests, &pRequests[request].node);
    }

    pStream->packetinstancehandle = SNDPKTPLAY_create(SNDSTRMI_releasecallback, SNDSTRMI_framescallback, pStream,
                                                      pPacketMemory, packetSize);
    if (pStream->packetinstancehandle < 0)
    {
        rw::audio::core::System::GetInstance()->Unlock();
        return pStream->packetinstancehandle;
    }

    if (fromtap)
    {
        pStream->fromtap = 1;
        pStream->pRwCoreStream = pTapStream;
    }
    else
    {
        // The rwcore stream's buffer follows the packet player, 16-byte aligned.
        if ((packetSize + (int)pPacketMemory) & 0xF)
            packetSize = packetSize - ((packetSize + (int)pPacketMemory) & 0xF) + 16;
        pStream->pRwCoreStream = rw::core::filesys::Stream::Create(maxrequests + kStreamExtraRequests,
                                                                   pPacketMemory + packetSize, sizeLeft - packetSize,
                                                                   readsize, 0, 0);
        if (!pStream->pRwCoreStream)
        {
            SNDPKTPLAY_destroy(pStream->packetinstancehandle);
            rw::audio::core::System::GetInstance()->Unlock();
            return kSndErrorNoMemory;
        }
        pStream->fromtap = 0;
    }

    pStream->lastsndrequesthandle = 0;
    pStream->shandle = -1;
    pStream->po = *pOpts;
    pStream->pFxVolume = (SNDSTREAMFXVOLUME *)(pStream + 1);
    for (int bus = 0; bus < Snd9::gMaxFxBuses; ++bus)
    {
        pStream->pFxVolume[bus].fxLevel = pStream->po.fxlevel0 * (1.0f / 127.0f);
    }
    for (int channel = 0; channel < 6; ++channel)
    {
        pStream->sourceChannelState[channel].azimuth = SND_STREAM_AZIMUTH_UNSET;
        pStream->sourceChannelState[channel].isDirect = 0;
        pStream->sourceChannelState[channel].sourceChannel = (unsigned char)channel;
        pStream->sourceChannelState[channel].vol = pOpts->vol * (1.0f / 127.0f);
    }
    pStream->useOldAzimuthBehaviour = 1;

    if (SNDSTRMI_numcreated() == 0)
    {
        iSNDserveraddclient(SNDSTRMI_service);
        sndgs.streamrestore = (void (*)())SNDSTRMI_destroyall;
    }
    sndss.pssc[strm] = pStream;
    if (!fromtap)
        SNDSTRM_setgreedylevel(strm, pStream->pRwCoreStream->BufferSize() / 3);
    pStream->newsa.ptsdata[0] = 0;
    SNDSTRM_purge(strm);
    rw::audio::core::System::GetInstance()->Unlock();
    return strm;
}

/**
  \brief Creates a stream with its own rwcore stream (SNDSTRMI_create).
  \param pOpts         Play options of the stream.
  \param maxrequests   Requests the stream can queue.
  \param maxpackets    Packets its packet player can hold.
  \param pOverhead     The memory.
  \param overheadSize  Its size.
  \param readsize      Read block size of the rwcore stream.
  \return              The stream number or an error.
*/
// 0x83194770
int SNDSTRM_create(SNDPLAYOPTS *pOpts, int maxrequests, int maxpackets, void *pOverhead, int overheadSize,
                   int readsize)
{
    return SNDSTRMI_create(pOpts, maxrequests, maxpackets, pOverhead, overheadSize, 0, 0, readsize);
}
