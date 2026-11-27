// (c) Electronic Arts. All Rights Reserved.

/// \file
/// WAVE format driver of the SND9 generic player: plays uncompressed 8-, 16- and 24-bit PCM RIFF WAVE files from
/// memory or streamed from a file, decoding packets into four decode buffers that feed a packet player.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary: the file name, function
/// order, parameter and local names and WAVESTATE come from the Skate 2 PDB (rwaudiocore 4.04.00,
/// source\9\cmn\sgpwave.cpp); 3.02.00 adds preBufferPackets and keeps the packet player's memory at the end of
/// WAVESTATE (788 bytes, as both play functions allocate). waveformatid and GenericPlayer::EnableWave are placed
/// here by emission order (UNPROVEN). Names of statics are reconstructions.

#include <string.h>
#include "rw/core/filesys/stream.h"
#include "snd/sndo.h"
#include "sndcmn.h"
#include "sgp.h"
#include "../../extern/endian.h"
#include "../extern/coda/cmn/codai.h"

namespace Snd9 {

/// State of one of the four decode buffers of a streamed WAVE player.
enum _CODA_BUFFER_STATE
{
    CODA_BUFFER_READY = 0,      ///< Free for the next packet.
    CODA_BUFFER_PROCESSING = 1  ///< Holds a packet the packet player has not released.
};

enum
{
    kWaveNumCodaBuffers = 4,         ///< Decode buffers (and packets in flight) per player.
    kWaveDecodeBufferSize = 0x4000,  ///< Bytes of all decode buffers together.
    kWavePacketPlayerMemory = 536,   ///< SNDPKTPLAY_overhead(12): the player's packet ring.
    kWavePacketFramesShift = 11,     ///< Packets are 2048 bytes per sample byte (streamerChunkSize).
    kWaveSampleRepPcm16 = 7,         ///< Sample representation of the decoded 16-bit samples.
    kWaveFormatPcm = 1,              ///< WAVE AudioFormat of uncompressed PCM.
    kWaveLevelMax = 127,             ///< Full volume or send level.
    kWavePitchUnity = 4096           ///< Pitch multiplier of 1.0.
};

/// Builds a four-character RIFF chunk id from its characters, big-endian.
#define WAVE_CHUNKID(p) ((unsigned int)((((((p)[0] << 8) | (p)[1]) << 8) | (p)[2]) << 8 | (p)[3]))

/// The start of a RIFF WAVE file as it is in the file: the RIFF header, the form type and the fmt chunk up to
/// BlockAlign (all little-endian byte arrays).
struct WAVECCHUNK
{
    char chunkID[4];
    char chunkSize[4];
    char format[4];
    char Subchunk1ID[4];
    char Subchunk1Size[4];
    char AudioFormat[2];
    char NumChannels[2];
    char SampleRate[4];
    char ByteRate[4];
    char BlockAlign[2];
};

/// State of one WAVE player (the format state the generic player passes back to the driver): positions, the
/// sound's play options, attributes and format, the source (memory or stream), the decoder and the decode buffers.
struct WAVESTATE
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
    int memSize;
    unsigned char *pMem;
    int packetHandle;
    int sHandle;
    unsigned int streamerChunkSize;
    Snd::CShortDestDecoder *pDecoder;
    int firstFrame;
    int preBufferPackets;
    rw::core::filesys::Stream::ChunkInfo *pPreBufferChunk;
    unsigned long numSampleFrames;
    unsigned long sampleRate;
    short numChannels;
    short sampleSize;
    int submittedPackets;
    unsigned char *pCodaBuffer[4];
    rw::core::filesys::Stream::ChunkInfo *pChunkBeingProcessed[4];
    _CODA_BUFFER_STATE codaBufferStatus[4];
    unsigned char packetPlayerMemory[536];
};

void *wavePlayMem(PlayerState *pPlayerState, unsigned char *pMem, int memSize);
void *wavePlayFile(PlayerState *pPlayerState, unsigned char *pMem, int memSize, char *, rw::core::filesys::Stream *pStream,
                   unsigned int *parsedSize, int fileSize);
Result wavePause(void *pformatstate);
Result waveResume(PlayerState *pPlayerState, void *pformatstate);
Result waveStop(void *pformatstate);
Result waveSetDry(PlayerState *pPlayerState, void *pformatstate);
Result waveSetWet(PlayerState *pPlayerState, int bus, void *pformatstate);
Result waveSetPitch(PlayerState *pPlayerState, void *pformatstate);
Result waveSetVolume(PlayerState *pPlayerState, void *pformatstate);
Result waveSetLowPass(PlayerState *pPlayerState, void *pformatstate);
Result waveSetHighPass(PlayerState *pPlayerState, void *pformatstate);
Result waveGetStatus(void *pformatstate, Status *pstatus);
Result waveGetCurPosInTime(void *pformatstate, float *pseconds);
Result waveGetLengthInTime(void *pformatstate, float *pseconds);
rw::core::filesys::Stream::ParseReturnValue waveParseStreamerChunk(void *, unsigned int datasize, int, void *pDriverData,
                                                                   unsigned int *blocksize);
void waveMemPacketRelease(void *pSamples, void *pClientData);
void waveFilePacketRelease(void *pSamples, void *pClientData);
void GP_WAVE_getStreamerChunk(WAVESTATE *pWaveState);

/**
  \brief Stream parse function of a streamed WAVE player: hands the stream one packet (streamerChunkSize bytes, or
         the rest of the sample data) at a time, and lets the stream manager use the chunk once prebuffering is over.
  \param datasize     Bytes the stream has buffered.
  \param pDriverData  The player (WAVESTATE).
  \param blocksize    Receives the size of the chunk to cut.
  \return             PARSE_RETURN_CHUNK for a packet, PARSE_RETURN_CHUNK_END_REQ for the last one,
                      PARSE_RETURN_MORE_DATA_NEEDED while datasize is short of it.
*/
// 0x831871F8
rw::core::filesys::Stream::ParseReturnValue waveParseStreamerChunk(void *, unsigned int datasize, int, void *pDriverData,
                                                                   unsigned int *blocksize)
{
    WAVESTATE *pState = static_cast<WAVESTATE *>(pDriverData);

    if (pState->fileSizeRemaining > pState->streamerChunkSize)
    {
        if (datasize >= pState->streamerChunkSize)
        {
            *blocksize = pState->streamerChunkSize;
            pState->fileSizeRemaining -= pState->streamerChunkSize;
            if (!pState->firstFrame)
                GP_WAVE_getStreamerChunk(pState);
            return rw::core::filesys::Stream::PARSE_RETURN_CHUNK;
        }
    }
    else if (datasize >= pState->fileSizeRemaining)
    {
        *blocksize = pState->fileSizeRemaining;
        pState->fileSizeRemaining = 0;
        if (!pState->firstFrame)
            GP_WAVE_getStreamerChunk(pState);
        return rw::core::filesys::Stream::PARSE_RETURN_CHUNK_END_REQ;
    }

    return rw::core::filesys::Stream::PARSE_RETURN_MORE_DATA_NEEDED;
}

/**
  \brief Decodes one packet of WAVE data into a decode buffer and submits it to the packet player.
  \param pWaveState       The player.
  \param pData            The packet's sample data.
  \param size             Its size in bytes.
  \param codaBufferIndex  The decode buffer to use (it stays busy until the packet is released).
  \param continuation     Whether the packet continues the previous one.
*/
// 0x8317A1F8
void GP_WAVE_submitPacketData(WAVESTATE *pWaveState, void *pData, unsigned int size, int codaBufferIndex, bool continuation)
{
    SNDPACKET sp;
    short *pDstBuf[6];

    sp.continuation = continuation;
    unsigned int frames = size / (pWaveState->sampleSize * pWaveState->numChannels);
    pWaveState->pDecoder->Feed(pData, size, frames);

    unsigned char *pDst = pWaveState->pCodaBuffer[codaBufferIndex];
    for (int chan = 0; chan < pWaveState->numChannels; ++chan)
    {
        // Each channel gets an equal share of the decode buffer.
        pDstBuf[chan] = reinterpret_cast<short *>(pDst);
        sp.psamples[chan] = pDst;
        pDst += kWaveDecodeBufferSize / (kWaveNumCodaBuffers * pWaveState->numChannels);
    }
    pWaveState->pDecoder->Decode(pDstBuf, frames);
    sp.numframes = frames;

    SNDSYS_entercritical();
    SNDPKTPLAY_submit(pWaveState->packetHandle, &sp);
    SNDSYS_leavecritical();

    pWaveState->codaBufferStatus[codaBufferIndex] = CODA_BUFFER_PROCESSING;
    pWaveState->submitPosition += size;
    ++pWaveState->submittedPackets;
    pWaveState->playSamples += frames;
}

/**
  \brief Keeps a streamed WAVE player fed: releases the prebuffered first chunk once its packets are done, then
         submits a stream chunk into every free decode buffer.
  \param pWaveState  The player.
*/
// 0x8317A380
void GP_WAVE_getStreamerChunk(WAVESTATE *pWaveState)
{
    int bufferIndex = 0;

    if (pWaveState->firstFrame)
    {
        if (pWaveState->pPreBufferChunk == NULL)
            pWaveState->pPreBufferChunk = pWaveState->pStream->GetChunk();
        if (--pWaveState->preBufferPackets <= 0)
        {
            if (pWaveState->pPreBufferChunk == NULL)
                return;
            pWaveState->pStream->ReleaseChunk(pWaveState->pPreBufferChunk);
            pWaveState->pPreBufferChunk = NULL;
            pWaveState->firstFrame = 0;
        }
    }

    do
    {
        if (pWaveState->codaBufferStatus[bufferIndex] == CODA_BUFFER_READY)
        {
            rw::core::filesys::Stream::ChunkInfo *pChunk = pWaveState->pStream->GetChunk();
            if (pChunk == NULL)
                return;
            GP_WAVE_submitPacketData(pWaveState, pChunk->pData, pChunk->size, bufferIndex, true);
            pWaveState->pChunkBeingProcessed[bufferIndex] = pChunk;
        }
        ++bufferIndex;
    } while (bufferIndex < kWaveNumCodaBuffers);
}

/**
  \brief Packet release callback of a streamed WAVE player: frees the packet's decode buffer and stream chunk,
         marks the sound over after the last packet, and refills the buffers.
  \param pSamples     The released packet's first sample pointer (the start of its decode buffer).
  \param pClientData  The player.
*/
// 0x8317A440
void waveFilePacketRelease(void *pSamples, void *pClientData)
{
    WAVESTATE *pState = static_cast<WAVESTATE *>(pClientData);

    int bufferIndex;
    for (bufferIndex = 0; bufferIndex < kWaveNumCodaBuffers; ++bufferIndex)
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
    pState->codaBufferStatus[bufferIndex] = CODA_BUFFER_READY;

    if (pState->submittedPackets == 0 && pState->fileSizeRemaining == 0)
        pState->status = STATUS_OVER;

    GP_WAVE_getStreamerChunk(pState);
}

/**
  \brief Starts streaming a WAVE file: reads the fmt and data chunks from the first block, sets up and starts the
         packet player, and submits the sample data already in memory as up to four packets (their stream chunk is
         held until they are played).
  \param pPlayerState  The generic player's settings.
  \param pMem          The first block of the file.
  \param memSize       Its size.
  \param pStream       The stream the rest of the file comes from.
  \param parsedSize    Receives how much of pMem was used.
  \param fileSize      Size of the file (unused).
  \return              The player (WAVESTATE).
*/
// 0x83190078
void *wavePlayFile(PlayerState *pPlayerState, unsigned char *pMem, int memSize, char *, rw::core::filesys::Stream *pStream,
                   unsigned int *parsedSize, int fileSize)
{
    SNDSYS_entercritical();
    WAVESTATE *pState =
        static_cast<WAVESTATE *>(rw::audio::core::System::GetInstance()->Alloc(sizeof(WAVESTATE), "WAVE Player Instance"));
    SNDSYS_leavecritical();

    pState->pStream = pStream;
    pState->memSize = memSize;
    pState->pPlayerState = pPlayerState;
    pState->pMem = pMem;
    pState->submitPosition = 0;
    pState->playPosition = 0;
    pState->playSamples = 0;
    pState->submittedPackets = 0;
    pState->pPreBufferChunk = NULL;
    pState->status = STATUS_PLAYING;
    pState->numSampleFrames = 0;
    pState->sampleRate = 0;
    pState->numChannels = 0;
    pState->sampleSize = 0;
    pState->preBufferPackets = 0;
    pState->streamerChunkSize = 0;
    SNDplaysetdef(&pState->spo);
    SND_attrsetdef(&pState->ssa);

    SNDSYS_entercritical();
    pState->pCodaBuffer[0] = static_cast<unsigned char *>(
        rw::audio::core::System::GetInstance()->Alloc(kWaveDecodeBufferSize, "Wave Player decode buffers"));
    SNDSYS_leavecritical();
    for (int i = 0; i < kWaveNumCodaBuffers; ++i)
    {
        pState->codaBufferStatus[i] = CODA_BUFFER_READY;
        pState->pChunkBeingProcessed[i] = NULL;
        pState->pCodaBuffer[i] = pState->pCodaBuffer[0] + i * (kWaveDecodeBufferSize / kWaveNumCodaBuffers);
    }

    pState->packetHandle =
        SNDPKTPLAY_create(waveFilePacketRelease, NULL, pState, pState->packetPlayerMemory, kWavePacketPlayerMemory);

    // fmt chunk: channels, sample rate and block align (bytes per frame), all little-endian.
    char *pFmt = findchunk(reinterpret_cast<char *>(pMem), 'fmt ', memSize);
    ENDIAN::PutUL(pState->numChannels, *reinterpret_cast<short *>(pFmt + 10));
    ENDIAN::PutUL(pState->sampleRate, *reinterpret_cast<unsigned long *>(pFmt + 12));
    ENDIAN::PutUL(pState->sampleSize, *reinterpret_cast<short *>(pFmt + 20));

    pState->ssf.samplerep = kWaveSampleRepPcm16;
    pState->ssa.fxlevel0 = kWaveLevelMax;
    pState->ssf.samplerate = static_cast<unsigned short>(pState->sampleRate);
    pState->ssf.channels = static_cast<unsigned char>(pState->numChannels);
    // Bytes per frame to bytes per sample.
    pState->sampleSize = pState->sampleSize / pState->numChannels;

    PlayerState *pSettings = pState->pPlayerState;
    pState->spo.vol = static_cast<signed char>(RoundToInt(pSettings->volume * kWaveLevelMax));
    pState->spo.pitchmult = static_cast<unsigned short>(RoundToInt(pSettings->pitch * kWavePitchUnity));
    pState->spo.drylevel = static_cast<signed char>(RoundToInt(pSettings->dry * kWaveLevelMax));
    pState->spo.lowpasscutoff = static_cast<unsigned short>(RoundToInt(pSettings->lowpass));
    pState->spo.highpasscutoff = static_cast<unsigned short>(RoundToInt(pSettings->highpass));
    pState->spo.fxlevel0 = static_cast<signed char>(RoundToInt(pSettings->wet[0] * kWaveLevelMax));

    for (int chan = 0; chan < pState->ssf.channels; ++chan)
        pState->ssa.azimuth[chan] = static_cast<unsigned short>(gAzimuthSpacingsLut[pState->numChannels - 1][chan] << 8);

    SNDSYS_entercritical();
    pState->sHandle = SNDPKTPLAY_start(pState->packetHandle, &pState->ssf, &pState->ssa, &pState->spo);
    SNDSYS_leavecritical();

    // data chunk: its size (little-endian), then the sample data.
    char *pData = findchunk(reinterpret_cast<char *>(pMem), 'data', memSize);
    ENDIAN::PutUL(pState->fileSizeRemaining, *reinterpret_cast<unsigned int *>(pData + 4));
    pState->pMem = reinterpret_cast<unsigned char *>(pData + 8);
    pState->numSampleFrames = pState->fileSizeRemaining / (pState->sampleSize * pState->numChannels);
    *parsedSize = pState->pMem - pMem;

    pState->streamerChunkSize = pState->sampleSize << kWavePacketFramesShift;
    if (pState->sampleSize != 1)
    {
        SNDSYS_entercritical();
        if (pState->sampleSize == 2)
            pState->pDecoder = new Snd::CSign16IntDecS16;
        else if (pState->sampleSize == 3)
            pState->pDecoder = new Snd::CSign24IntDecS16;
        SNDSYS_leavecritical();
    }
    // Binary bug, kept: 8-bit files get no decoder.
    pState->pDecoder->SetState(&pState->numChannels);

    pState->playMode = 1;
    pState->firstFrame = 1;

    // Submit what the first block already holds; the stream manager takes over once those packets are played.
    for (int bufferIndex = 0; bufferIndex < kWaveNumCodaBuffers; ++bufferIndex)
    {
        if (memSize - *parsedSize <= pState->streamerChunkSize)
            break;
        GP_WAVE_submitPacketData(pState, pState->pMem, pState->streamerChunkSize, bufferIndex, bufferIndex > 0);
        *parsedSize += pState->streamerChunkSize;
        ++pState->preBufferPackets;
        pState->pMem += pState->streamerChunkSize;
        pState->fileSizeRemaining -= pState->streamerChunkSize;
    }

    pState->status = STATUS_PLAYING;
    return pState;
}

/**
  \brief Starts playing a WAVE file from memory: reads the fmt and data chunks, sets up and starts the packet player
         and submits the first four packets; waveMemPacketRelease submits the rest.
  \param pPlayerState  The generic player's settings.
  \param pMem          The whole file.
  \param memSize       Its size.
  \return              The player (WAVESTATE).
*/
// 0x83190798
void *wavePlayMem(PlayerState *pPlayerState, unsigned char *pMem, int memSize)
{
    SNDPACKET sp;
    short *pDstBuf[6];

    WAVESTATE *pState =
        static_cast<WAVESTATE *>(rw::audio::core::System::GetInstance()->Alloc(sizeof(WAVESTATE), "WAVE Player Instance"));

    pState->pPlayerState = pPlayerState;
    pState->submitPosition = 0;
    pState->status = STATUS_PLAYING;
    pState->playMode = 0;
    pState->preBufferPackets = 0;
    pState->pPreBufferChunk = NULL;
    pState->firstFrame = 1;
    pState->pStream = NULL;
    pState->playPosition = 0;
    pState->playSamples = 0;
    pState->memSize = memSize;
    pState->numSampleFrames = 0;
    pState->sampleRate = 0;
    pState->numChannels = 0;
    pState->sampleSize = 0;
    pState->submittedPackets = 0;
    pState->fileSizeRemaining = memSize;
    pState->packetHandle =
        SNDPKTPLAY_create(waveMemPacketRelease, NULL, pState, pState->packetPlayerMemory, kWavePacketPlayerMemory);
    SNDplaysetdef(&pState->spo);
    SND_attrsetdef(&pState->ssa);

    char *pFmt = findchunk(reinterpret_cast<char *>(pMem), 'fmt ', memSize);
    ENDIAN::PutUL(pState->numChannels, *reinterpret_cast<short *>(pFmt + 10));
    ENDIAN::PutUL(pState->sampleRate, *reinterpret_cast<unsigned long *>(pFmt + 12));
    ENDIAN::PutUL(pState->sampleSize, *reinterpret_cast<short *>(pFmt + 20));

    pState->ssf.samplerep = kWaveSampleRepPcm16;
    pState->ssa.fxlevel0 = kWaveLevelMax;
    pState->ssf.samplerate = static_cast<unsigned short>(pState->sampleRate);
    pState->ssf.channels = static_cast<unsigned char>(pState->numChannels);
    pState->sampleSize = pState->sampleSize / pState->numChannels;

    PlayerState *pSettings = pState->pPlayerState;
    pState->spo.vol = static_cast<signed char>(RoundToInt(pSettings->volume * kWaveLevelMax));
    pState->spo.pitchmult = static_cast<unsigned short>(RoundToInt(pSettings->pitch * kWavePitchUnity));
    pState->spo.drylevel = static_cast<signed char>(RoundToInt(pSettings->dry * kWaveLevelMax));
    pState->spo.lowpasscutoff = static_cast<unsigned short>(RoundToInt(pSettings->lowpass));
    pState->spo.highpasscutoff = static_cast<unsigned short>(RoundToInt(pSettings->highpass));
    pState->spo.fxlevel0 = static_cast<signed char>(RoundToInt(pSettings->wet[0] * kWaveLevelMax));

    for (int chan = 0; chan < pState->ssf.channels; ++chan)
        pState->ssa.azimuth[chan] = static_cast<unsigned short>(gAzimuthSpacingsLut[pState->numChannels - 1][chan] << 8);

    pState->sHandle = SNDPKTPLAY_start(pState->packetHandle, &pState->ssf, &pState->ssa, &pState->spo);

    char *pData = findchunk(reinterpret_cast<char *>(pMem), 'data', memSize);
    ENDIAN::PutUL(pState->numSampleFrames, *reinterpret_cast<unsigned long *>(pData + 4));
    pState->pMem = reinterpret_cast<unsigned char *>(pData + 8);
    // The data chunk's size in bytes to sample frames.
    pState->numSampleFrames = pState->numSampleFrames / (pState->numChannels * pState->sampleSize);

    pState->pCodaBuffer[0] = static_cast<unsigned char *>(
        rw::audio::core::System::GetInstance()->Alloc(kWaveDecodeBufferSize, "Wave Player decode buffers"));
    for (int i = 0; i < kWaveNumCodaBuffers; ++i)
    {
        pState->codaBufferStatus[i] = CODA_BUFFER_READY;
        pState->pChunkBeingProcessed[i] = NULL;
        pState->pCodaBuffer[i] = pState->pCodaBuffer[0] + i * (kWaveDecodeBufferSize / kWaveNumCodaBuffers);
    }

    pState->streamerChunkSize = pState->sampleSize << kWavePacketFramesShift;
    switch (pState->sampleSize)
    {
    case 1:
        pState->pDecoder = new Snd::CUnSign8IntDecS16;
        break;
    case 2:
        pState->pDecoder = new Snd::CSign16IntDecS16;
        break;
    case 3:
        pState->pDecoder = new Snd::CSign24IntDecS16;
        break;
    }
    pState->pDecoder->SetState(&pState->numChannels);

    pState->fileSizeRemaining = pState->numChannels * pState->sampleSize * pState->numSampleFrames;

    for (int bufferIndex = 0; bufferIndex < kWaveNumCodaBuffers; ++bufferIndex)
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
                                      kWaveDecodeBufferSize / (kWaveNumCodaBuffers * pState->numChannels) * chan;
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
  \brief Packet release callback of a WAVE player from memory: decodes and submits the next packet into the
         released decode buffer, or marks the sound over after the last one.
  \param pSamples     The released packet's first sample pointer (the start of its decode buffer).
  \param pClientData  The player.
*/
// 0x83166B90
void waveMemPacketRelease(void *pSamples, void *pClientData)
{
    WAVESTATE *pState = static_cast<WAVESTATE *>(pClientData);
    SNDPACKET sp;
    short *pDstBuf[6];

    int bufferIndex;
    for (bufferIndex = 0; bufferIndex < kWaveNumCodaBuffers; ++bufferIndex)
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
            pDst += kWaveDecodeBufferSize / (kWaveNumCodaBuffers * pState->numChannels);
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
// 0x831872A8
Result waveSetPitch(PlayerState *pPlayerState, void *pformatstate)
{
    SNDpitchmult(static_cast<WAVESTATE *>(pformatstate)->sHandle, RoundToInt(pPlayerState->pitch * kWavePitchUnity));
    return RESULT_OK;
}

/**
  \brief Applies the generic player's dry level to the sound.
  \param pPlayerState  The generic player's settings.
  \param pformatstate  The player.
  \return              RESULT_OK.
*/
// 0x83187318
Result waveSetDry(PlayerState *pPlayerState, void *pformatstate)
{
    SNDCTRL_drylevel(static_cast<WAVESTATE *>(pformatstate)->sHandle, RoundToInt(pPlayerState->dry * kWaveLevelMax));
    return RESULT_OK;
}

/**
  \brief Applies the generic player's send level on one effect bus to the sound.
  \param pPlayerState  The generic player's settings.
  \param bus           The effect bus.
  \param pformatstate  The player.
  \return              RESULT_OK.
*/
// 0x83166D58
Result waveSetWet(PlayerState *pPlayerState, int bus, void *pformatstate)
{
    SNDfxlevel(static_cast<WAVESTATE *>(pformatstate)->sHandle, bus, RoundToInt(pPlayerState->wet[bus] * kWaveLevelMax));
    return RESULT_OK;
}

/**
  \brief Pauses the sound (pitch 0).
  \param pformatstate  The player.
  \return              RESULT_OK.
*/
// 0x83187388
Result wavePause(void *pformatstate)
{
    WAVESTATE *pState = static_cast<WAVESTATE *>(pformatstate);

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
// 0x831873C8
Result waveResume(PlayerState *pPlayerState, void *pformatstate)
{
    WAVESTATE *pState = static_cast<WAVESTATE *>(pformatstate);

    SNDpitchmult(pState->sHandle, RoundToInt(pPlayerState->pitch * kWavePitchUnity));
    pState->status = STATUS_PLAYING;
    return RESULT_OK;
}

/**
  \brief Stops a WAVE player and frees it: deletes the decoder, stops and destroys the packet player, gives back
         the stream chunks and frees the decode buffers.
  \param pformatstate  The player.
  \return              RESULT_OK.
*/
// 0x83190ED8
Result waveStop(void *pformatstate)
{
    WAVESTATE *pState = static_cast<WAVESTATE *>(pformatstate);

    if (pState != NULL)
    {
        pState->firstFrame = 0;
        if (pState->status != STATUS_STOPPED)
        {
            if (pState->pDecoder != NULL)
            {
                // The decoder interface's destructor is protected: delete through the class created for the size.
                // Binary bug, kept: the 8-bit decoder of a player from memory is never deleted.
                if (pState->sampleSize == 2)
                    delete static_cast<Snd::CSign16IntDecS16 *>(pState->pDecoder);
                else if (pState->sampleSize == 3)
                    delete static_cast<Snd::CSign24IntDecS16 *>(pState->pDecoder);
                pState->pDecoder = NULL;
            }

            SNDPKTPLAY_stop(pState->packetHandle);
            SNDPKTPLAY_destroy(pState->packetHandle);

            if (pState->pPreBufferChunk != NULL)
            {
                pState->pStream->ReleaseChunk(pState->pPreBufferChunk);
                pState->pPreBufferChunk = NULL;
            }

            for (int bufferIndex = 0; bufferIndex < kWaveNumCodaBuffers; ++bufferIndex)
            {
                if (pState->codaBufferStatus[bufferIndex] == CODA_BUFFER_PROCESSING)
                {
                    waveFilePacketRelease(pState->pCodaBuffer[bufferIndex], pState);
                    pState->codaBufferStatus[bufferIndex] = CODA_BUFFER_READY;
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
  \brief Applies the generic player's volume to the sound.
  \param pPlayerState  The generic player's settings.
  \param pformatstate  The player.
  \return              RESULT_OK.
*/
// 0x83187448
Result waveSetVolume(PlayerState *pPlayerState, void *pformatstate)
{
    SNDvol(static_cast<WAVESTATE *>(pformatstate)->sHandle, RoundToInt(pPlayerState->volume * kWaveLevelMax));
    return RESULT_OK;
}

/**
  \brief Applies the generic player's low-pass cutoff (Hz) to the sound.
  \param pPlayerState  The generic player's settings.
  \param pformatstate  The player.
  \return              RESULT_OK.
*/
// 0x831874B8
Result waveSetLowPass(PlayerState *pPlayerState, void *pformatstate)
{
    SNDCTRL_lowpass(static_cast<WAVESTATE *>(pformatstate)->sHandle, RoundToInt(pPlayerState->lowpass));
    return RESULT_OK;
}

/**
  \brief Applies the generic player's high-pass cutoff (Hz) to the sound.
  \param pPlayerState  The generic player's settings.
  \param pformatstate  The player.
  \return              RESULT_OK.
*/
// 0x83187520
Result waveSetHighPass(PlayerState *pPlayerState, void *pformatstate)
{
    SNDCTRL_highpass(static_cast<WAVESTATE *>(pformatstate)->sHandle, RoundToInt(pPlayerState->highpass));
    return RESULT_OK;
}

/**
  \brief Returns the player's status.
  \param pformatstate  The player.
  \param pstatus       Receives the status.
  \return              RESULT_OK.
*/
// 0x8312C3B8
Result waveGetStatus(void *pformatstate, Status *pstatus)
{
    *pstatus = static_cast<WAVESTATE *>(pformatstate)->status;
    return RESULT_OK;
}

/**
  \brief Returns how far the player has submitted, in seconds.
  \param pformatstate  The player.
  \param pseconds      Receives the time.
  \return              RESULT_OK.
*/
// 0x8312C3C8
Result waveGetCurPosInTime(void *pformatstate, float *pseconds)
{
    WAVESTATE *pState = static_cast<WAVESTATE *>(pformatstate);

    *pseconds = static_cast<float>(pState->playSamples) / static_cast<float>(pState->ssf.samplerate);
    return RESULT_OK;
}

/**
  \brief Returns the length of the sound in whole seconds.
  \param pformatstate  The player.
  \param pseconds      Receives the length; -1 when unknown (no frame count, or a stopped streamed player).
  \return              RESULT_OK.
*/
// 0x8312C410
Result waveGetLengthInTime(void *pformatstate, float *pseconds)
{
    WAVESTATE *pState = static_cast<WAVESTATE *>(pformatstate);

    // Unknown without a frame count, and for a streamed player that is stopped or over.
    if ((pState->playMode != 1 || pState->status == STATUS_PLAYING || pState->status == STATUS_PAUSED) &&
        pState->numSampleFrames != 0)
    {
        // Binary bug, kept: integer division, the length is truncated to whole seconds.
        *pseconds = static_cast<float>(pState->numSampleFrames / pState->sampleRate);
        return RESULT_OK;
    }

    *pseconds = -1.0f;
    return RESULT_OK;
}

/// Function table of the WAVE format driver.
PlayerDriver wavedriver = {
    wavePlayMem,
    wavePlayFile,
    wavePause,
    waveResume,
    waveStop,
    waveSetDry,
    waveSetWet,
    waveSetPitch,
    waveSetVolume,
    waveSetLowPass,
    waveSetHighPass,
    waveGetStatus,
    waveGetCurPosInTime,
    waveGetLengthInTime,
    waveParseStreamerChunk
};

/// The WAVE format identification handler (EnableWave registers it).
FormatIDHandler waveFormatIDHandler;

/**
  \brief Identifies WAVE data: a RIFF chunk of form type WAVE holding uncompressed PCM.
  \param pData     The start of the data.
  \param size      Its size.
  \param ppDriver  Receives the WAVE driver.
  \param pFormat   Receives FILEFORMAT_WAVE.
  \return          100 (certain) for PCM WAVE, else 0.
*/
// 0x83191010
int waveformatid(void *pData, int size, PlayerDriver **ppDriver, int *pFormat)
{
    CHUNK chunk;
    WAVECCHUNK header;

    if (pData == NULL || size <= 0)
        return 0;

    readchunktype(static_cast<unsigned char *>(pData), &chunk);
    if (WAVE_CHUNKID(chunk.id) != 'RIFF')
        return 0;

    memcpy(&header, pData, sizeof(header));
    if (WAVE_CHUNKID(header.format) != 'WAVE' ||
        static_cast<unsigned short>((header.AudioFormat[1] << 8) | header.AudioFormat[0]) != kWaveFormatPcm)
        return 0;

    *pFormat = FILEFORMAT_WAVE;
    *ppDriver = &wavedriver;
    return 100;
}

/// Whether EnableWave has registered the WAVE handler.
static bool sWaveEnabled;

/**
  \brief Lets generic players play WAVE from memory and from files (once).
  \return  RESULT_OK.
*/
// 0x83191148
Result GenericPlayer::EnableWave()
{
    if (!sWaveEnabled)
    {
        // Binary bug, kept: the one handler node is pushed on both lists, so the memory list runs on into the file
        // list.
        registerMemFormatHandler(&waveFormatIDHandler);
        waveFormatIDHandler.pidfn = waveformatid;
        registerFileFormatHandler(&waveFormatIDHandler);
        sWaveEnabled = true;
    }
    return RESULT_OK;
}

} // namespace Snd9
