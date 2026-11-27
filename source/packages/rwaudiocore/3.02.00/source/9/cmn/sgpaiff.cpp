// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AIFF format driver of the SND9 generic player: plays uncompressed 16- and 24-bit AIFF from memory or streamed
/// from a file, decoding packets into four decode buffers that feed a packet player.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary: the file name, function
/// order and parameter names come from the Skate 2 PDB (rwaudiocore 4.04.00, source\9\cmn\sgpaiff.cpp);
/// aiffGetStatus/aiffGetCurPosInTime (Skate 2 shows them in sgpwave.cpp only through /OPT:ICF folding),
/// aiffformatid and GenericPlayer::EnableAiff are placed here by emission order (UNPROVEN). Names of statics and
/// locals are reconstructions.

#include "rw/core/filesys/stream.h"
#include "snd/sndo.h"
#include "sndcmn.h"
#include "sgp.h"
#include "../../extern/endian.h"
#include "../extern/coda/cmn/codai.h"

namespace Snd9 {

/// State of one of the four decode buffers of a streamed AIFF player.
enum _AIFF_CODA_BUFFER_STATE
{
    AIFF_CODA_BUFFER_READY = 0,      ///< Free for the next packet.
    AIFF_CODA_BUFFER_PROCESSING = 1  ///< Holds a packet the packet player has not released.
};

enum
{
    kAiffNumCodaBuffers = 4,         ///< Decode buffers (and packets in flight) per player.
    kAiffDecodeBufferSize = 0x4000,  ///< Bytes of all decode buffers together.
    kAiffPacketPlayerMemory = 536,   ///< SNDPKTPLAY_overhead(12): the player's packet ring.
    kAiffPacketFramesShift = 11,     ///< Packets are 2048 bytes per sample byte (streamerChunkSize).
    kAiffSampleRepPcm16 = 7,         ///< Sample representation of the decoded 16-bit samples.
    kAiffLevelMax = 127,             ///< Full volume or send level.
    kAiffPitchUnity = 4096           ///< Pitch multiplier of 1.0.
};

/// Builds a four-character IFF chunk id from its characters, big-endian.
#define AIFF_CHUNKID(p) ((unsigned int)((((((p)[0] << 8) | (p)[1]) << 8) | (p)[2]) << 8 | (p)[3]))

/// State of one AIFF player (the format state the generic player passes back to the driver): positions, the
/// sound's play options, attributes and format, the source (memory or stream), the decoder and the decode buffers.
/// Up to pPreBufferChunk the Skate 2 PDB layout; 3.02.00 adds preBufferPackets and keeps the packet player's
/// memory at the end (788 bytes, as both play functions allocate).
struct AIFFSTATE
{
    int submitPosition;
    int playPosition;
    int playSamples;
    Status status;
    int playMode;
    PlayerState *pPlayerState;
    SNDPLAYOPTS spo;
    SNDSAMPLEATTR ssa;
    SNDSAMPLEFORMAT ssf;
    unsigned int fileSizeRemaining;
    rw::core::filesys::Stream *pStream;
    int bFirstFrame;
    int memSize;
    unsigned char *pMem;
    int packetHandle;
    int sHandle;
    Snd::CShortDestDecoder *pDecoder;
    unsigned int numSampleFrames;
    float sampleRate;
    short numChannels;
    short sampleSize;
    int submittedPackets;
    unsigned int streamerChunkSize;
    rw::core::filesys::Stream::ChunkInfo *pPreBufferChunk;
    int preBufferPackets;
    unsigned char *pCodaBuffer[4];
    rw::core::filesys::Stream::ChunkInfo *pChunkBeingProcessed[4];
    _AIFF_CODA_BUFFER_STATE codaBufferStatus[4];
    unsigned char packetPlayerMemory[536];
};

void *aiffPlayMem(PlayerState *pPlayerState, unsigned char *pMem, int memSize);
void *aiffPlayFile(PlayerState *pPlayerState, unsigned char *pMem, int memSize, char *, rw::core::filesys::Stream *pStream,
                   unsigned int *parsedSize, int fileSize);
Result aiffPause(void *pformatstate);
Result aiffResume(PlayerState *pPlayerState, void *pformatstate);
Result aiffStop(void *pformatstate);
Result aiffSetDry(PlayerState *pPlayerState, void *pformatstate);
Result aiffSetWet(PlayerState *pPlayerState, int bus, void *pformatstate);
Result aiffSetPitch(PlayerState *pPlayerState, void *pformatstate);
Result aiffSetVolume(PlayerState *pPlayerState, void *pformatstate);
Result aiffSetLowPass(PlayerState *pPlayerState, void *pformatstate);
Result aiffSetHighPass(PlayerState *pPlayerState, void *pformatstate);
Result aiffGetStatus(void *pformatstate, Status *pstatus);
Result aiffGetCurPosInTime(void *pformatstate, float *pseconds);
Result aiffGetLengthInTime(void *pformatstate, float *pseconds);
rw::core::filesys::Stream::ParseReturnValue aiffParseStreamerChunk(void *, unsigned int datasize, int, void *pDriverData,
                                                                   unsigned int *blocksize);
void aiffMemPacketRelease(void *pSamples, void *pClientData);
void aiffFilePacketRelease(void *pSamples, void *pClientData);
void GP_AIFF_streamManager(AIFFSTATE *pAiffState);

/**
  \brief Stream parse function of a streamed AIFF player: hands the stream one packet (streamerChunkSize bytes, or
         the rest of the sample data) at a time, and lets the stream manager use the chunk once prebuffering is over.
  \param datasize     Bytes the stream has buffered.
  \param pDriverData  The player (AIFFSTATE).
  \param blocksize    Receives the size of the chunk to cut, 0 when more data is needed.
  \return             PARSE_RETURN_CHUNK for a packet, PARSE_RETURN_CHUNK_END_REQ for the last one,
                      PARSE_RETURN_MORE_DATA_NEEDED while datasize is short of it.
*/
// 0x831866F8
rw::core::filesys::Stream::ParseReturnValue aiffParseStreamerChunk(void *, unsigned int datasize, int, void *pDriverData,
                                                                   unsigned int *blocksize)
{
    AIFFSTATE *pState = static_cast<AIFFSTATE *>(pDriverData);

    *blocksize = 0;
    if (pState->fileSizeRemaining > pState->streamerChunkSize)
    {
        if (datasize >= pState->streamerChunkSize)
        {
            *blocksize = pState->streamerChunkSize;
            pState->fileSizeRemaining -= pState->streamerChunkSize;
            if (!pState->bFirstFrame)
                GP_AIFF_streamManager(pState);
            return rw::core::filesys::Stream::PARSE_RETURN_CHUNK;
        }
    }
    else if (datasize >= pState->fileSizeRemaining)
    {
        *blocksize = pState->fileSizeRemaining;
        pState->fileSizeRemaining = 0;
        if (!pState->bFirstFrame)
            GP_AIFF_streamManager(pState);
        return rw::core::filesys::Stream::PARSE_RETURN_CHUNK_END_REQ;
    }

    return rw::core::filesys::Stream::PARSE_RETURN_MORE_DATA_NEEDED;
}

/**
  \brief Decodes one packet of AIFF data into a decode buffer and submits it to the packet player.
  \param pAiffState        The player.
  \param pData         The packet's AIFF sample data.
  \param size          Its size in bytes.
  \param codaBufferIndex   The decode buffer to use (it stays busy until the packet is released).
  \param continuation  Whether the packet continues the previous one.
*/
// 0x83179F10
void GP_AIFF_submitPacketData(AIFFSTATE *pAiffState, void *pData, unsigned int size, int codaBufferIndex, bool continuation)
{
    SNDPACKET sp;
    short *pDstBuf[6];

    sp.continuation = continuation;
    unsigned int frames = size / (pAiffState->numChannels * pAiffState->sampleSize);
    pAiffState->pDecoder->Feed(pData, size, frames);

    unsigned char *pDst = pAiffState->pCodaBuffer[codaBufferIndex];
    for (int chan = 0; chan < pAiffState->numChannels; ++chan)
    {
        // Each channel gets an equal share of the decode buffer.
        pDstBuf[chan] = reinterpret_cast<short *>(pDst);
        sp.psamples[chan] = pDst;
        pDst += kAiffDecodeBufferSize / (kAiffNumCodaBuffers * pAiffState->numChannels);
    }
    pAiffState->pDecoder->Decode(pDstBuf, frames);
    sp.numframes = frames;

    SNDSYS_entercritical();
    SNDPKTPLAY_submit(pAiffState->packetHandle, &sp);
    SNDSYS_leavecritical();

    pAiffState->codaBufferStatus[codaBufferIndex] = AIFF_CODA_BUFFER_PROCESSING;
    pAiffState->submitPosition += size;
    ++pAiffState->submittedPackets;
    pAiffState->playSamples += frames;
}

/**
  \brief Keeps a streamed AIFF player fed: releases the prebuffered first chunk once its packets are done, then
         submits a stream chunk into every free decode buffer.
  \param pAiffState  The player.
*/
// 0x8317A098
void GP_AIFF_streamManager(AIFFSTATE *pAiffState)
{
    int bufferIndex = 0;

    if (pAiffState->bFirstFrame)
    {
        if (pAiffState->pPreBufferChunk == NULL)
            pAiffState->pPreBufferChunk = pAiffState->pStream->GetChunk();
        if (--pAiffState->preBufferPackets <= 0)
        {
            if (pAiffState->pPreBufferChunk == NULL)
                return;
            pAiffState->pStream->ReleaseChunk(pAiffState->pPreBufferChunk);
            pAiffState->pPreBufferChunk = NULL;
            pAiffState->bFirstFrame = 0;
        }
    }

    do
    {
        if (pAiffState->codaBufferStatus[bufferIndex] == AIFF_CODA_BUFFER_READY)
        {
            rw::core::filesys::Stream::ChunkInfo *pChunk = pAiffState->pStream->GetChunk();
            if (pChunk == NULL)
                return;
            GP_AIFF_submitPacketData(pAiffState, pChunk->pData, pChunk->size, bufferIndex, true);
            pAiffState->pChunkBeingProcessed[bufferIndex] = pChunk;
        }
        ++bufferIndex;
    } while (bufferIndex < kAiffNumCodaBuffers);
}

/**
  \brief Packet release callback of a streamed AIFF player: frees the packet's decode buffer and stream chunk,
         marks the sound over after the last packet, and refills the buffers.
  \param pSamples     The released packet's first sample pointer (the start of its decode buffer).
  \param pClientData  The player.
*/
// 0x8317A158
void aiffFilePacketRelease(void *pSamples, void *pClientData)
{
    AIFFSTATE *pState = static_cast<AIFFSTATE *>(pClientData);

    int bufferIndex;
    for (bufferIndex = 0; bufferIndex < kAiffNumCodaBuffers; ++bufferIndex)
    {
        if (pSamples == pState->pCodaBuffer[bufferIndex])
            break;
    }

    --pState->submittedPackets;
    if (pState->pChunkBeingProcessed[bufferIndex] != NULL)
    {
        pState->pStream->ReleaseChunk(pState->pChunkBeingProcessed[bufferIndex]);
        pState->pChunkBeingProcessed[bufferIndex] = NULL;
    }
    pState->codaBufferStatus[bufferIndex] = AIFF_CODA_BUFFER_READY;

    if (pState->submittedPackets == 0 && pState->fileSizeRemaining <= 0)
        pState->status = STATUS_OVER;

    GP_AIFF_streamManager(pState);
}

/**
  \brief Starts streaming an AIFF file: reads the COMM chunk from the first block, sets up and starts the packet
         player, and submits the sample data already in memory as up to four packets (their stream chunk is held
         until they are played).
  \param pPlayerState  The generic player's settings.
  \param pMem          The first block of the file.
  \param memSize       Its size.
  \param pStream       The stream the rest of the file comes from.
  \param parsedSize    Receives how much of pMem was used.
  \param fileSize      Size of the file (unused).
  \return              The player (AIFFSTATE).
*/
// 0x8318E310
void *aiffPlayFile(PlayerState *pPlayerState, unsigned char *pMem, int memSize, char *, rw::core::filesys::Stream *pStream,
                   unsigned int *parsedSize, int fileSize)
{
    SNDSYS_entercritical();
    AIFFSTATE *pState =
        static_cast<AIFFSTATE *>(rw::audio::core::System::GetInstance()->Alloc(sizeof(AIFFSTATE), "AIFF Player Instance"));
    SNDSYS_leavecritical();

    pState->pStream = pStream;
    pState->memSize = memSize;
    pState->pPlayerState = pPlayerState;
    pState->pMem = pMem;
    pState->sampleRate = 0.0f;
    pState->submitPosition = 0;
    pState->playPosition = 0;
    pState->playSamples = 0;
    pState->submittedPackets = 0;
    pState->pPreBufferChunk = NULL;
    pState->status = STATUS_PLAYING;
    pState->numSampleFrames = 0;
    pState->numChannels = 0;
    pState->sampleSize = 0;
    pState->streamerChunkSize = 0;
    pState->preBufferPackets = 0;
    SNDplaysetdef(&pState->spo);
    SND_attrsetdef(&pState->ssa);

    SNDSYS_entercritical();
    pState->pCodaBuffer[0] = static_cast<unsigned char *>(
        rw::audio::core::System::GetInstance()->Alloc(kAiffDecodeBufferSize, "Aiff Player decode buffers"));
    SNDSYS_leavecritical();
    for (int i = 0; i < kAiffNumCodaBuffers; ++i)
    {
        pState->codaBufferStatus[i] = AIFF_CODA_BUFFER_READY;
        pState->pChunkBeingProcessed[i] = NULL;
        pState->pCodaBuffer[i] = pState->pCodaBuffer[0] + i * (kAiffDecodeBufferSize / kAiffNumCodaBuffers);
    }

    pState->packetHandle =
        SNDPKTPLAY_create(aiffFilePacketRelease, NULL, pState, pState->packetPlayerMemory, kAiffPacketPlayerMemory);

    // COMM chunk: channels, sample frames, bits per sample, sample rate (80-bit extended), all big-endian.
    char *pComm = findchunk(reinterpret_cast<char *>(pMem), 'COMM', memSize);
    ENDIAN::PutUB(pState->numChannels, *reinterpret_cast<short *>(pComm + 8));
    ENDIAN::PutUB(pState->numSampleFrames, *reinterpret_cast<unsigned int *>(pComm + 10));
    ENDIAN::PutUB(pState->sampleSize, *reinterpret_cast<short *>(pComm + 14));
    pState->sampleRate = ReadIeeeExtendedHighLow(pComm + 16);

    // Bits per sample to bytes per sample. Binary bug, kept: 1 to 8 bits stay unconverted.
    if (pState->sampleSize >= 1 && pState->sampleSize <= 8)
    {
    }
    else if (pState->sampleSize > 8 && pState->sampleSize <= 16)
        pState->sampleSize = 2;
    else if (pState->sampleSize > 16 && pState->sampleSize <= 24)
        pState->sampleSize = 3;
    else if (pState->sampleSize > 24 && pState->sampleSize <= 32)
        pState->sampleSize = 4;

    pState->ssa.fxlevel0 = kAiffLevelMax;
    pState->ssf.channels = static_cast<unsigned char>(pState->numChannels);
    pState->ssf.samplerep = kAiffSampleRepPcm16;
    pState->ssf.samplerate = static_cast<unsigned short>(pState->sampleRate);
    pState->fileSizeRemaining = pState->sampleSize * pState->numChannels * pState->numSampleFrames;

    PlayerState *pSettings = pState->pPlayerState;
    pState->spo.vol = static_cast<signed char>(RoundToInt(pSettings->volume * kAiffLevelMax));
    pState->spo.pitchmult = static_cast<unsigned short>(RoundToInt(pSettings->pitch * kAiffPitchUnity));
    pState->spo.drylevel = static_cast<signed char>(RoundToInt(pSettings->dry * kAiffLevelMax));
    pState->spo.lowpasscutoff = static_cast<unsigned short>(RoundToInt(pSettings->lowpass));
    pState->spo.highpasscutoff = static_cast<unsigned short>(RoundToInt(pSettings->highpass));
    pState->spo.fxlevel0 = static_cast<signed char>(RoundToInt(pSettings->wet[0] * kAiffLevelMax));

    for (int chan = 0; chan < pState->ssf.channels; ++chan)
        pState->ssa.azimuth[chan] = static_cast<unsigned short>(gAzimuthSpacingsLut[pState->numChannels - 1][chan] << 8);

    SNDSYS_entercritical();
    pState->sHandle = SNDPKTPLAY_start(pState->packetHandle, &pState->ssf, &pState->ssa, &pState->spo);
    SNDSYS_leavecritical();

    // The sample data starts after the SSND chunk header, its offset and its block size.
    pState->pMem = reinterpret_cast<unsigned char *>(findchunk(reinterpret_cast<char *>(pMem), 'SSND', memSize)) + 16;
    *parsedSize = pState->pMem - pMem;

    pState->streamerChunkSize = pState->sampleSize << kAiffPacketFramesShift;
    if (pState->sampleSize != 1)
    {
        SNDSYS_entercritical();
        if (pState->sampleSize == 2)
            pState->pDecoder = new Snd::CSign16BigIntDecS16;
        else if (pState->sampleSize == 3)
            pState->pDecoder = new Snd::CSign24bIntDecS16;
        SNDSYS_leavecritical();
    }
    // Binary bug, kept: 8-bit files get no decoder.
    pState->pDecoder->SetState(&pState->numChannels);

    pState->playMode = 1;
    pState->bFirstFrame = 1;

    // Submit what the first block already holds; the stream manager takes over once those packets are played.
    for (int bufferIndex = 0; bufferIndex < kAiffNumCodaBuffers; ++bufferIndex)
    {
        if (memSize - *parsedSize <= pState->streamerChunkSize)
            break;
        GP_AIFF_submitPacketData(pState, pState->pMem, pState->streamerChunkSize, bufferIndex, bufferIndex > 0);
        *parsedSize += pState->streamerChunkSize;
        ++pState->preBufferPackets;
        pState->pMem += pState->streamerChunkSize;
        pState->fileSizeRemaining -= pState->streamerChunkSize;
    }

    pState->status = STATUS_PLAYING;
    return pState;
}

/**
  \brief Stops an AIFF player and frees it: deletes the decoder, stops and destroys the packet player, gives back
         the stream chunks and frees the decode buffers.
  \param pformatstate  The player.
  \return              RESULT_OK.
*/
// 0x8318EA88
Result aiffStop(void *pformatstate)
{
    AIFFSTATE *pState = static_cast<AIFFSTATE *>(pformatstate);

    if (pState != NULL)
    {
        pState->bFirstFrame = 0;
        if (pState->status != STATUS_STOPPED)
        {
            if (pState->pDecoder != NULL)
            {
                // The decoder interface's destructor is protected: delete through the class created for the size.
                if (pState->sampleSize == 1)
                    delete static_cast<Snd::CSign8IntDecS16 *>(pState->pDecoder);
                if (pState->sampleSize == 2)
                    delete static_cast<Snd::CSign16BigIntDecS16 *>(pState->pDecoder);
                else if (pState->sampleSize == 3)
                    delete static_cast<Snd::CSign24bIntDecS16 *>(pState->pDecoder);
                pState->pDecoder = NULL;
            }

            SNDPKTPLAY_stop(pState->packetHandle);
            SNDPKTPLAY_destroy(pState->packetHandle);

            if (pState->pPreBufferChunk != NULL)
            {
                pState->pStream->ReleaseChunk(pState->pPreBufferChunk);
                pState->pPreBufferChunk = NULL;
            }

            for (int bufferIndex = 0; bufferIndex < kAiffNumCodaBuffers; ++bufferIndex)
            {
                if (pState->codaBufferStatus[bufferIndex] == AIFF_CODA_BUFFER_PROCESSING)
                {
                    aiffFilePacketRelease(pState->pCodaBuffer[bufferIndex], pState);
                    pState->codaBufferStatus[bufferIndex] = AIFF_CODA_BUFFER_READY;
                }
            }

            if (pState->pCodaBuffer[0] != NULL)
            {
                SNDMEMI_free(pState->pCodaBuffer[0]);
                pState->pCodaBuffer[0] = NULL;
                pState->pCodaBuffer[1] = NULL;
                pState->pCodaBuffer[2] = NULL;
                pState->pCodaBuffer[3] = NULL;
            }
            pState->status = STATUS_STOPPED;
        }
        SNDMEMI_free(pState);
    }

    return RESULT_OK;
}

/**
  \brief Starts playing an AIFF file from memory: reads the COMM chunk, sets up and starts the packet player and
         submits the first four packets; aiffMemPacketRelease submits the rest.
  \param pPlayerState  The generic player's settings.
  \param pMem          The whole file.
  \param memSize       Its size.
  \return              The player (AIFFSTATE).
*/
// 0x8318EBE8
void *aiffPlayMem(PlayerState *pPlayerState, unsigned char *pMem, int memSize)
{
    SNDPACKET sp;
    short *pDstBuf[6];

    AIFFSTATE *pState =
        static_cast<AIFFSTATE *>(rw::audio::core::System::GetInstance()->Alloc(sizeof(AIFFSTATE), "AIFF Player Instance"));

    pState->sampleRate = 0.0f;
    pState->submitPosition = 0;
    pState->status = STATUS_PLAYING;
    pState->playMode = 0;
    pState->bFirstFrame = 1;
    pState->pStream = NULL;
    pState->pPreBufferChunk = NULL;
    pState->preBufferPackets = 0;
    pState->pPlayerState = pPlayerState;
    pState->playPosition = 0;
    pState->playSamples = 0;
    pState->memSize = memSize;
    pState->numSampleFrames = 0;
    pState->numChannels = 0;
    pState->sampleSize = 0;
    pState->submittedPackets = 0;
    pState->fileSizeRemaining = memSize;
    pState->packetHandle =
        SNDPKTPLAY_create(aiffMemPacketRelease, NULL, pState, pState->packetPlayerMemory, kAiffPacketPlayerMemory);
    SNDplaysetdef(&pState->spo);
    SND_attrsetdef(&pState->ssa);

    char *pComm = findchunk(reinterpret_cast<char *>(pMem), 'COMM', memSize);
    ENDIAN::PutUB(pState->numChannels, *reinterpret_cast<short *>(pComm + 8));
    ENDIAN::PutUB(pState->numSampleFrames, *reinterpret_cast<unsigned int *>(pComm + 10));
    ENDIAN::PutUB(pState->sampleSize, *reinterpret_cast<short *>(pComm + 14));
    pState->sampleRate = ReadIeeeExtendedHighLow(pComm + 16);

    // Bits per sample to bytes per sample.
    if (pState->sampleSize >= 1 && pState->sampleSize <= 8)
        pState->sampleSize = 1;
    if (pState->sampleSize > 8 && pState->sampleSize <= 16)
        pState->sampleSize = 2;
    if (pState->sampleSize > 16 && pState->sampleSize <= 24)
        pState->sampleSize = 3;
    if (pState->sampleSize > 24 && pState->sampleSize <= 32)
        pState->sampleSize = 4;

    pState->ssa.fxlevel0 = kAiffLevelMax;
    pState->ssf.channels = static_cast<unsigned char>(pState->numChannels);
    pState->ssf.samplerep = kAiffSampleRepPcm16;
    pState->ssf.samplerate = static_cast<unsigned short>(pState->sampleRate);

    PlayerState *pSettings = pState->pPlayerState;
    pState->spo.vol = static_cast<signed char>(RoundToInt(pSettings->volume * kAiffLevelMax));
    pState->spo.pitchmult = static_cast<unsigned short>(RoundToInt(pSettings->pitch * kAiffPitchUnity));
    pState->spo.drylevel = static_cast<signed char>(RoundToInt(pSettings->dry * kAiffLevelMax));
    pState->spo.lowpasscutoff = static_cast<unsigned short>(RoundToInt(pSettings->lowpass));
    pState->spo.highpasscutoff = static_cast<unsigned short>(RoundToInt(pSettings->highpass));
    pState->spo.fxlevel0 = static_cast<signed char>(RoundToInt(pSettings->wet[0] * kAiffLevelMax));

    for (int chan = 0; chan < pState->ssf.channels; ++chan)
        pState->ssa.azimuth[chan] = static_cast<unsigned short>(gAzimuthSpacingsLut[pState->numChannels - 1][chan] << 8);

    pState->sHandle = SNDPKTPLAY_start(pState->packetHandle, &pState->ssf, &pState->ssa, &pState->spo);

    // The sample data starts after the SSND chunk header, its offset and its block size.
    pState->pMem = reinterpret_cast<unsigned char *>(findchunk(reinterpret_cast<char *>(pMem), 'SSND', memSize)) + 16;

    pState->pCodaBuffer[0] = static_cast<unsigned char *>(
        rw::audio::core::System::GetInstance()->Alloc(kAiffDecodeBufferSize, "Aiff Player decode buffers"));
    for (int i = 0; i < kAiffNumCodaBuffers; ++i)
    {
        pState->codaBufferStatus[i] = AIFF_CODA_BUFFER_READY;
        pState->pChunkBeingProcessed[i] = NULL;
        pState->pCodaBuffer[i] = pState->pCodaBuffer[0] + i * (kAiffDecodeBufferSize / kAiffNumCodaBuffers);
    }

    pState->streamerChunkSize = pState->sampleSize << kAiffPacketFramesShift;
    if (pState->sampleSize == 1)
        pState->pDecoder = new Snd::CSign8IntDecS16;
    if (pState->sampleSize == 2)
        pState->pDecoder = new Snd::CSign16BigIntDecS16;
    else if (pState->sampleSize == 3)
        pState->pDecoder = new Snd::CSign24bIntDecS16;
    pState->pDecoder->SetState(&pState->numChannels);

    pState->fileSizeRemaining = pState->numChannels * pState->sampleSize * pState->numSampleFrames;

    for (int bufferIndex = 0; bufferIndex < kAiffNumCodaBuffers; ++bufferIndex)
    {
        if (pState->submitPosition < pState->memSize)
        {
            unsigned int size;
            if (pState->sampleSize > 1)
                size = pState->streamerChunkSize;
            else
                size = pState->streamerChunkSize / pState->sampleSize;
            if (size > pState->fileSizeRemaining)
                size = pState->fileSizeRemaining;

            unsigned int frames = size / (pState->numChannels * pState->sampleSize);
            pState->pDecoder->Feed(pState->pMem, size, frames);
            for (int chan = 0; chan < pState->numChannels; ++chan)
            {
                // Each channel gets an equal share of the decode buffer.
                unsigned char *pDst = pState->pCodaBuffer[bufferIndex] +
                                      kAiffDecodeBufferSize / (kAiffNumCodaBuffers * pState->numChannels) * chan;
                pDstBuf[chan] = reinterpret_cast<short *>(pDst);
                sp.psamples[chan] = pDst;
            }
            pState->pDecoder->Decode(pDstBuf, frames);

            sp.numframes = frames;
            sp.continuation = bufferIndex > 0;
            SNDPKTPLAY_submit(pState->packetHandle, &sp);

            ++pState->submittedPackets;
            pState->playPosition += size;
            pState->playSamples += frames;
            pState->submitPosition += size;
            pState->pMem += size;
            pState->fileSizeRemaining -= size;
        }
    }

    return pState;
}

/**
  \brief Packet release callback of an AIFF player from memory: decodes and submits the next packet into the
         released decode buffer, or marks the sound over after the last one.
  \param pSamples     The released packet's first sample pointer (the start of its decode buffer).
  \param pClientData  The player.
*/
// 0x831667D8
void aiffMemPacketRelease(void *pSamples, void *pClientData)
{
    AIFFSTATE *pState = static_cast<AIFFSTATE *>(pClientData);
    SNDPACKET sp;
    short *pDstBuf[6];

    int bufferIndex;
    for (bufferIndex = 0; bufferIndex < kAiffNumCodaBuffers; ++bufferIndex)
    {
        if (pSamples == pState->pCodaBuffer[bufferIndex])
            break;
    }

    --pState->submittedPackets;
    if (pState->submitPosition < pState->memSize && pState->fileSizeRemaining != 0)
    {
        unsigned int size;
        if (pState->sampleSize > 1)
            size = pState->streamerChunkSize;
        else
            size = pState->streamerChunkSize / 2;
        if (size > pState->fileSizeRemaining)
            size = pState->fileSizeRemaining;

        unsigned int frames = size / (pState->numChannels * pState->sampleSize);
        pState->pDecoder->Feed(pState->pMem, size, frames);

        unsigned char *pDst = pState->pCodaBuffer[bufferIndex];
        for (int chan = 0; chan < pState->numChannels; ++chan)
        {
            // Each channel gets an equal share of the decode buffer.
            pDstBuf[chan] = reinterpret_cast<short *>(pDst);
            sp.psamples[chan] = pDst;
            pDst += kAiffDecodeBufferSize / (kAiffNumCodaBuffers * pState->numChannels);
        }
        pState->pDecoder->Decode(pDstBuf, frames);

        sp.numframes = frames;
        sp.continuation = 1;
        SNDPKTPLAY_submit(pState->packetHandle, &sp);

        pState->submitPosition += size;
        pState->pMem += size;
        ++pState->submittedPackets;
        pState->fileSizeRemaining -= size;
        pState->playPosition += size;
        pState->playSamples += frames;
    }
    else if (pState->submittedPackets == 0 && pState->fileSizeRemaining == 0)
    {
        pState->status = STATUS_OVER;
    }
}

/**
  \brief Applies the generic player's pitch to the sound.
  \param pPlayerState  The generic player's settings.
  \param pformatstate  The player.
  \return              RESULT_OK.
*/
// 0x831867A8
Result aiffSetPitch(PlayerState *pPlayerState, void *pformatstate)
{
    SNDpitchmult(static_cast<AIFFSTATE *>(pformatstate)->sHandle, RoundToInt(pPlayerState->pitch * kAiffPitchUnity));
    return RESULT_OK;
}

/**
  \brief Applies the generic player's dry level to the sound.
  \param pPlayerState  The generic player's settings.
  \param pformatstate  The player.
  \return              RESULT_OK.
*/
// 0x83186818
Result aiffSetDry(PlayerState *pPlayerState, void *pformatstate)
{
    SNDCTRL_drylevel(static_cast<AIFFSTATE *>(pformatstate)->sHandle, RoundToInt(pPlayerState->dry * kAiffLevelMax));
    return RESULT_OK;
}

/**
  \brief Applies the generic player's send level on one effect bus to the sound.
  \param pPlayerState  The generic player's settings.
  \param bus           The effect bus.
  \param pformatstate  The player.
  \return              RESULT_OK.
*/
// 0x831669A0
Result aiffSetWet(PlayerState *pPlayerState, int bus, void *pformatstate)
{
    SNDfxlevel(static_cast<AIFFSTATE *>(pformatstate)->sHandle, bus, RoundToInt(pPlayerState->wet[bus] * kAiffLevelMax));
    return RESULT_OK;
}

/**
  \brief Pauses the sound (pitch 0).
  \param pformatstate  The player.
  \return              RESULT_OK.
*/
// 0x83186888
Result aiffPause(void *pformatstate)
{
    AIFFSTATE *pState = static_cast<AIFFSTATE *>(pformatstate);

    SNDpitchmult(pState->sHandle, 0);
    pState->status = STATUS_PAUSED;
    return RESULT_OK;
}

/**
  \brief Resumes the sound at the generic player's pitch.
  \param pPlayerState  The generic player's settings.
  \param pformatstate  The player.
  \return              RESULT_OK.
*/
// 0x831868C8
Result aiffResume(PlayerState *pPlayerState, void *pformatstate)
{
    AIFFSTATE *pState = static_cast<AIFFSTATE *>(pformatstate);

    SNDpitchmult(pState->sHandle, RoundToInt(pPlayerState->pitch * kAiffPitchUnity));
    pState->status = STATUS_PLAYING;
    return RESULT_OK;
}

/**
  \brief Applies the generic player's volume to the sound.
  \param pPlayerState  The generic player's settings.
  \param pformatstate  The player.
  \return              RESULT_OK.
*/
// 0x83186948
Result aiffSetVolume(PlayerState *pPlayerState, void *pformatstate)
{
    SNDvol(static_cast<AIFFSTATE *>(pformatstate)->sHandle, RoundToInt(pPlayerState->volume * kAiffLevelMax));
    return RESULT_OK;
}

/**
  \brief Applies the generic player's low-pass cutoff (Hz) to the sound.
  \param pPlayerState  The generic player's settings.
  \param pformatstate  The player.
  \return              RESULT_OK.
*/
// 0x831869B8
Result aiffSetLowPass(PlayerState *pPlayerState, void *pformatstate)
{
    SNDCTRL_lowpass(static_cast<AIFFSTATE *>(pformatstate)->sHandle, RoundToInt(pPlayerState->lowpass));
    return RESULT_OK;
}

/**
  \brief Applies the generic player's high-pass cutoff (Hz) to the sound.
  \param pPlayerState  The generic player's settings.
  \param pformatstate  The player.
  \return              RESULT_OK.
*/
// 0x83186A20
Result aiffSetHighPass(PlayerState *pPlayerState, void *pformatstate)
{
    SNDCTRL_highpass(static_cast<AIFFSTATE *>(pformatstate)->sHandle, RoundToInt(pPlayerState->highpass));
    return RESULT_OK;
}

/**
  \brief Returns the player's status.
  \param pformatstate  The player.
  \param pstatus       Receives the status.
  \return              RESULT_OK.
*/
// 0x8312B948
Result aiffGetStatus(void *pformatstate, Status *pstatus)
{
    *pstatus = static_cast<AIFFSTATE *>(pformatstate)->status;
    return RESULT_OK;
}

/**
  \brief Returns how far the player has submitted, in seconds.
  \param pformatstate  The player.
  \param pseconds      Receives the time.
  \return              RESULT_OK.
*/
// 0x8312B958
Result aiffGetCurPosInTime(void *pformatstate, float *pseconds)
{
    AIFFSTATE *pState = static_cast<AIFFSTATE *>(pformatstate);

    *pseconds = static_cast<float>(pState->playSamples) / static_cast<float>(pState->ssf.samplerate);
    return RESULT_OK;
}

/**
  \brief Returns the length of the sound in seconds.
  \param pformatstate  The player.
  \param pseconds      Receives the length; -1 when unknown (no frame count, or a stopped streamed player).
  \return              RESULT_OK.
*/
// 0x8312B9A0
Result aiffGetLengthInTime(void *pformatstate, float *pseconds)
{
    AIFFSTATE *pState = static_cast<AIFFSTATE *>(pformatstate);

    // Unknown without a frame count, and for a streamed player that is stopped or over.
    if ((pState->playMode != 1 || pState->status == STATUS_PLAYING || pState->status == STATUS_PAUSED) &&
        pState->numSampleFrames != 0)
    {
        *pseconds = static_cast<float>(pState->numSampleFrames) / pState->sampleRate;
        return RESULT_OK;
    }

    *pseconds = -1.0f;
    return RESULT_OK;
}

/// Function table of the AIFF format driver.
PlayerDriver aiffdriver = {
    aiffPlayMem,
    aiffPlayFile,
    aiffPause,
    aiffResume,
    aiffStop,
    aiffSetDry,
    aiffSetWet,
    aiffSetPitch,
    aiffSetVolume,
    aiffSetLowPass,
    aiffSetHighPass,
    aiffGetStatus,
    aiffGetCurPosInTime,
    aiffGetLengthInTime,
    aiffParseStreamerChunk
};

/// The AIFF format identification handler (EnableAiff registers it).
FormatIDHandler aiffFormatIDHandler;

/**
  \brief Identifies AIFF data: a FORM chunk of form type AIFF.
  \param pData     The start of the data.
  \param size      Its size.
  \param ppDriver  Receives the AIFF driver.
  \param pFormat   Receives FILEFORMAT_AIFF.
  \return          100 (certain) for AIFF, else 0.
*/
// 0x83194060
int aiffformatid(void *pData, int size, PlayerDriver **ppDriver, int *pFormat)
{
    CHUNK chunk;

    if (pData == NULL || size <= 0)
        return 0;

    readchunktype(static_cast<unsigned char *>(pData), &chunk);
    if (AIFF_CHUNKID(chunk.id) != 'FORM')
        return 0;

    // The form type follows the FORM chunk header.
    ENDIAN::PutUB(chunk.id, *reinterpret_cast<int *>(static_cast<char *>(pData) + sizeof(CHUNK)));
    if (AIFF_CHUNKID(chunk.id) != 'AIFF')
        return 0;

    *pFormat = FILEFORMAT_AIFF;
    *ppDriver = &aiffdriver;
    return 100;
}

/// Whether EnableAiff has registered the AIFF handler.
static bool sAiffEnabled;

/**
  \brief Lets generic players play AIFF from memory and from files (once).
  \return  RESULT_OK.
*/
// 0x83194178
Result GenericPlayer::EnableAiff()
{
    if (!sAiffEnabled)
    {
        // Binary bug, kept: the one handler node is pushed on both lists, so the memory list runs on into the file
        // list.
        registerMemFormatHandler(&aiffFormatIDHandler);
        aiffFormatIDHandler.pidfn = aiffformatid;
        registerFileFormatHandler(&aiffFormatIDHandler);
        sAiffEnabled = true;
    }
    return RESULT_OK;
}

} // namespace Snd9
