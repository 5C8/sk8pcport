// (c) Electronic Arts. All Rights Reserved.

/// \file
/// MP3 format driver of the SND9 generic player: plays MPEG audio layer 3 (raw, after an ID3v2 tag, or in a RIFF WAVE
/// file of format 0x55) from memory or streamed from a file, one MP3 frame per packet of a packet player.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary: the file name, function
/// order, parameter and local names and MP3STATE come from the Skate 2 PDB (rwaudiocore 4.04.00,
/// source\9\cmn\sgpmp3.cpp; 260 bytes, as mp3FormatIdFunc clears it). The packet player's memory follows the state in
/// the same allocation. skipID3Tag, VariableTimerServer (Skate 2: VariableTimerServerMp3), mp3FormatIdFunc and
/// GenericPlayer::EnableMP3 are placed by emission order; mp3FormatIdFunc and EnableMP3 UNPROVEN. Names of constants
/// and statics are reconstructions.

#include <string.h>
#include "rw/core/filesys/stream.h"
#include "snd/sndo.h"
#include "sndcmn.h"
#include "sgp.h"
#include "../../extern/endian.h"

namespace Snd9 {

enum
{
    kMp3MaxChunks = 10,          ///< Stream chunks (packets) a streamed player keeps in flight.
    kMp3MemPackets = 10,         ///< Packets a player from memory submits at the start.
    kMp3SampleRepMpeg = 16,      ///< Sample representation of MPEG frames (the mixer decodes them).
    kMp3LevelMax = 127,          ///< Full volume or send level.
    kMp3PitchUnity = 4096,       ///< Pitch multiplier of 1.0.
    kMp3FormatConfidence = 99,   ///< mp3FormatIdFunc's confidence for MP3 data.
    kMp3FramesToIdentify = 3,    ///< Consecutive frames mp3FormatIdFunc wants to see.
    kWaveFormatMpegLayer3 = 0x55 ///< WAVE AudioFormat of MPEG layer 3.
};

/// What ValidateChunkHeader finds at the start of a block (a valid MPEG frame header returns the header itself,
/// which is negative since it starts with the sync bits).
enum
{
    kMp3HeaderNone = 0,  ///< Neither a frame header nor a known tag.
    kMp3HeaderTag = -1,  ///< An ID3v1 tag ("TAG"), the end of the MP3 data.
    kMp3HeaderId3 = -2,  ///< An ID3v2 tag ("ID3") before the frames.
    kMp3HeaderRiff = -3  ///< A RIFF file, possibly a WAVE holding MP3 data.
};

/// MPEG version field of a frame header (bits 19-20).
enum
{
    kMpegVersion25 = 0,      ///< MPEG 2.5.
    kMpegVersionReserved = 1,
    kMpegVersion2 = 2,       ///< MPEG 2.
    kMpegVersion1 = 3        ///< MPEG 1.
};

/// Frame header fields: sync (11 bits), the free/invalid bit rate index and the reserved sample rate index.
#define MP3_SYNC_MASK 0xFFE00000
#define MP3_BITRATE_MASK 0xF000
#define MP3_SAMPLERATE_MASK 0xC00
#define MP3_CHANNELMODE_MASK 0xC0
#define MP3_CHANNELMODE_MONO 0xC0

/// The 32-bit big-endian word at p.
/// The same word summed instead of or-ed (SubmitAllPendingChunks).
#define MP3_SUM_BE32(p) (((((((p)[0] << 8) + (p)[1]) << 8) + (p)[2]) << 8) + (p)[3])

#define MP3_READ_BE32(p) ((((((p)[0] << 8) | (p)[1]) << 8) | (p)[2]) << 8 | (p)[3])

/// State of one MP3 player (the format state the generic player passes back to the driver): positions, the current
/// frame's format, the sound's play options, attributes and format, the source (memory or stream), the stream chunks in
/// flight and the variable timer client that keeps a streamed player fed. The packet player's memory follows it.
struct MP3STATE
{
    int submitPosition;
    int playSamples;
    Status status;
    int playMode;
    int bitRate;
    int version;
    int frameBytes;
    int numframes;
    PlayerState *pPlayerState;
    SNDPLAYOPTS spo;
    SNDSAMPLEATTR ssa;
    SNDSAMPLEFORMAT ssf;
    int fileSize;
    volatile int fileSizeRemaining;
    int fileOffset;
    int memSize;
    const unsigned char *pMem;
    int packetHandle;
    int sHandle;
    rw::core::filesys::Stream::ChunkInfo *chunksBeingProcessed[10];
    rw::core::filesys::Stream *pStream;
    int resyncAttempts;
    volatile int submittedPackets;
    int numPrebuffered;
    rw::core::filesys::Stream::ChunkInfo *pPreBufferChunk;
    VariableTimerClient variableTimerClient;
};

/// Bit rates in kbit/s by bit rate index: MPEG 2 and 2.5 layer 3, then MPEG 1 layer 3.
unsigned short layer3bitRate[2][15] = {
    { 0, 8, 16, 24, 32, 40, 48, 56, 64, 80, 96, 112, 128, 144, 160 },
    { 0, 32, 40, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320 }
};

/// MPEG 1 sample rates by sample rate index (MPEG 2 halves them, MPEG 2.5 quarters them).
unsigned short layer3samplerate[3] = { 44100, 48000, 32000 };

void *mp3PlayMem(PlayerState *pPlayerState, unsigned char *pMem, int memSize);
void *mp3PlayFile(PlayerState *pPlayerState, unsigned char *pMem, int memSize, char *, rw::core::filesys::Stream *pStream,
                  unsigned int *pSizeParsed, int fileSize);
Result mp3Pause(void *pformatstate);
Result mp3Resume(PlayerState *pPlayerState, void *pformatstate);
Result mp3Stop(void *pformatstate);
Result mp3SetDry(PlayerState *pPlayerState, void *pformatstate);
Result mp3SetWet(PlayerState *pPlayerState, int bus, void *pformatstate);
Result mp3SetPitch(PlayerState *pPlayerState, void *pformatstate);
Result mp3SetVolume(PlayerState *pPlayerState, void *pformatstate);
Result mp3SetLowPass(PlayerState *pPlayerState, void *pformatstate);
Result mp3SetHighPass(PlayerState *pPlayerState, void *pformatstate);
Result mp3GetStatus(void *pformatstate, Status *pstatus);
Result mp3GetCurPosInTime(void *pformatstate, float *pseconds);
Result mp3GetLengthInTime(void *pformatstate, float *pseconds);
rw::core::filesys::Stream::ParseReturnValue mp3ParseStreamerChunk(void *pData, unsigned int datasize, int, void *pDriverData,
                                                                  unsigned int *blocksize);

/**
  \brief Classifies the first word of a block: an MPEG audio frame header, an ID3v1 or ID3v2 tag or a RIFF file.
  \param hdr  The block's first four bytes, big-endian.
  \return     hdr for a valid frame header (sync bits set, bit rate and sample rate indexes not reserved), else one
              of kMp3HeaderTag, kMp3HeaderId3, kMp3HeaderRiff or kMp3HeaderNone.
*/
// 0x8312BDE8
inline int ValidateChunkHeader(int hdr)
{
    if ((hdr & ~0xFF) == ('TAG' << 8))
        return kMp3HeaderTag;
    if ((hdr & ~0xFF) == ('ID3' << 8))
        return kMp3HeaderId3;
    if (hdr == 'RIFF')
        return kMp3HeaderRiff;
    if ((hdr & MP3_SYNC_MASK) != MP3_SYNC_MASK || (hdr & MP3_BITRATE_MASK) == MP3_BITRATE_MASK ||
        (hdr & MP3_SAMPLERATE_MASK) == MP3_SAMPLERATE_MASK)
        return kMp3HeaderNone;
    return hdr;
}

/**
  \brief Reads the MPEG frame header at pHdr into the player: version, sample rate, channels, bit rate, frame size
         and samples per frame.
  \param pHdr       The frame (or tag) to look at.
  \param pMp3State  The player.
  \return           The frame's size in bytes; 0 when it is no usable layer 3 frame; kMp3HeaderTag, kMp3HeaderId3
                    or kMp3HeaderRiff when a tag or a RIFF file starts there.
*/
// 0x8312BE68
int parseLayer3(const unsigned char *pHdr, MP3STATE *pMp3State)
{
    int hdr = ValidateChunkHeader(MP3_READ_BE32(pHdr));
    if (hdr >= kMp3HeaderRiff && hdr <= kMp3HeaderNone)
        return hdr;

    unsigned int bitRateIndex = (hdr >> 12) & 0xF;
    int padding = (hdr >> 9) & 1;
    int version = (hdr >> 19) & 3;
    unsigned int sampleRateIndex = (hdr >> 10) & 3;
    unsigned int layer = 4 - ((hdr >> 17) & 3);

    pMp3State->version = version;
    if (layer == 4 || bitRateIndex == 15 || version == kMpegVersionReserved || sampleRateIndex == 3 || bitRateIndex == 0)
        return 0;

    pMp3State->ssf.channels = (hdr & MP3_CHANNELMODE_MASK) == MP3_CHANNELMODE_MONO ? 1 : 2;
    pMp3State->ssf.samplerate = layer3samplerate[sampleRateIndex];

    // Frame bytes: 144 * bit rate (bit/s) / sample rate for MPEG 1 (1152 samples), half that for MPEG 2 and 2.5
    // (576 samples), plus the padding byte.
    switch (version)
    {
    case kMpegVersion1:
    {
        int bitRate = layer3bitRate[1][bitRateIndex];
        pMp3State->frameBytes = 144000 * bitRate / pMp3State->ssf.samplerate;
        pMp3State->numframes = 1152;
        pMp3State->bitRate = bitRate;
        break;
    }
    case kMpegVersion2:
    {
        pMp3State->ssf.samplerate = pMp3State->ssf.samplerate >> 1;
        int bitRate = layer3bitRate[0][bitRateIndex];
        pMp3State->frameBytes = (144000 * bitRate / pMp3State->ssf.samplerate) >> 1;
        pMp3State->numframes = 576;
        pMp3State->bitRate = bitRate;
        break;
    }
    case kMpegVersion25:
    {
        pMp3State->ssf.samplerate = pMp3State->ssf.samplerate >> 2;
        int bitRate = layer3bitRate[0][bitRateIndex];
        pMp3State->frameBytes = (144000 * bitRate / pMp3State->ssf.samplerate) >> 1;
        pMp3State->numframes = 576;
        pMp3State->bitRate = bitRate;
        break;
    }
    }

    pMp3State->frameBytes += padding;
    return pMp3State->frameBytes;
}

/**
  \brief Size of an ID3v2 tag: its 28-bit synchsafe size (seven bits per byte) plus the 10-byte header.
  \param pHdr  The tag ("ID3").
  \return      Bytes to skip.
*/
// 0x8312C030
int skipID3Tag(const unsigned char *pHdr)
{
    return (((((((pHdr[6] & 0x7F) << 7) | (pHdr[7] & 0x7F)) << 7) | (pHdr[8] & 0x7F)) << 7) | (pHdr[9] & 0x7F)) + 10;
}

/**
  \brief Looks for the next frame header or tag, skipping garbage byte by byte.
  \param data             Where to start (the bytes at data itself are skipped).
  \param numBytesToCheck  Bytes from data that may be looked at.
  \return                 The frame header or tag found, NULL when there is none.
*/
// 0x8312C058
const unsigned char *FindSyncHeader(const unsigned char *data, unsigned int numBytesToCheck)
{
    const unsigned char *pEnd = data + numBytesToCheck - 4;
    bool found = false;

    if (data < pEnd)
    {
        int hdr = MP3_READ_BE32(data);
        data += 4;
        while (data < pEnd)
        {
            if (ValidateChunkHeader(hdr) != kMp3HeaderNone)
            {
                data -= 4;
                found = true;
                break;
            }
            hdr = (hdr << 8) | *data++;
        }
    }

    if (!found)
        return NULL;
    return data;
}

/**
  \brief Packet release callback of an MP3 player from memory: submits the next frame (resynchronizing over
         garbage once), or marks the sound over when there is none.
  \param pSamples     The released packet's frame.
  \param pClientData  The player.
*/
// 0x83166A18
void mp3MemPacketRelease(void *pSamples, void *pClientData)
{
    MP3STATE *pMp3State = static_cast<MP3STATE *>(pClientData);
    // memset, not "= { 0 }": the binary clears the whole packet with inline stores.
    SNDPACKET sp;
    memset(&sp, 0, sizeof(sp));
    bool submitted = false;

    // The released frame's header is read again (the result is not used).
    parseLayer3(static_cast<const unsigned char *>(pSamples), pMp3State);
    pMp3State->playSamples += pMp3State->numframes;

    if (pMp3State->submitPosition < pMp3State->memSize)
    {
        const unsigned char *pFrame = pMp3State->pMem + pMp3State->submitPosition;
        int frameBytes = parseLayer3(pFrame, pMp3State);
        sp.numframes = pMp3State->numframes;
        // A frame, or garbage followed by one.
        if (frameBytes > 0 ||
            (frameBytes == 0 &&
             (pFrame = FindSyncHeader(pFrame, pMp3State->memSize - (pFrame - pMp3State->pMem))) != NULL &&
             (frameBytes = parseLayer3(pFrame, pMp3State)) > 0))
        {
            sp.continuation = 1;
            sp.psamples[0] = const_cast<unsigned char *>(pFrame);
            SNDPKTPLAY_submit(pMp3State->packetHandle, &sp);
            submitted = true;
            pMp3State->submitPosition += frameBytes;
        }
    }

    if (!submitted)
        pMp3State->status = STATUS_OVER;
}

/**
  \brief Starts playing MP3 data from memory: skips an ID3v2 tag or a WAVE header (or garbage up to the first frame),
         sets up and starts the packet player and submits the first ten frames; mp3MemPacketRelease submits the rest.
  \param pPlayerState  The generic player's settings.
  \param pMem          The data.
  \param memSize       Its size.
  \return              The player (MP3STATE); its status is STATUS_OVER when no MP3 data was found.
*/
// 0x8318F3F0
void *mp3PlayMem(PlayerState *pPlayerState, unsigned char *pMem, int memSize)
{
    SNDPACKET sp;
    memset(&sp, 0, sizeof(sp));

    MP3STATE *pMp3State = static_cast<MP3STATE *>(rw::audio::core::System::GetInstance()->Alloc(
        sizeof(MP3STATE) + SNDPKTPLAY_overhead(kMp3MemPackets), "MP3 Player Instance"));
    pMp3State->packetHandle = SNDPKTPLAY_create(mp3MemPacketRelease, NULL, pMp3State, pMp3State + 1,
                                                SNDPKTPLAY_overhead(kMp3MemPackets));
    SNDplaysetdef(&pMp3State->spo);
    SND_attrsetdef(&pMp3State->ssa);

    pMp3State->submitPosition = 0;
    pMp3State->playSamples = 0;
    pMp3State->playMode = 0;
    pMp3State->pPreBufferChunk = NULL;
    pMp3State->pPlayerState = pPlayerState;
    pMp3State->pMem = pMem;
    pMp3State->memSize = memSize;
    pMp3State->status = STATUS_PLAYING;
    pMp3State->numPrebuffered = 0;
    for (int i = 0; i < kMp3MaxChunks; ++i)
        pMp3State->chunksBeingProcessed[i] = NULL;
    pMp3State->variableTimerClient.pClientFunc = NULL;

    // Find the first frame: skip an ID3v2 tag, the header chunks of a WAVE file of MP3 data, or garbage.
    const unsigned char *pData = pMem;
    int frameBytes = parseLayer3(pData, pMp3State);
    bool foundFrame = false;
    do
    {
        switch (frameBytes)
        {
        case kMp3HeaderRiff:
        {
            int riffType;
            ENDIAN::PutUB(riffType, *reinterpret_cast<const int *>(pData + 8));
            if (riffType != 'WAVE')
            {
                pMp3State->submitPosition = pMp3State->memSize;
                pMp3State->status = STATUS_OVER;
                return pMp3State;
            }
            pData += 12;
            while (pData < pMem + memSize)
            {
                int chunkId;
                unsigned int chunkSize;
                ENDIAN::PutUB(chunkId, *reinterpret_cast<const int *>(pData));
                ENDIAN::PutUL(chunkSize, *reinterpret_cast<const unsigned int *>(pData + 4));
                if (chunkId == 'fmt ')
                {
                    if (chunkSize < 16)
                        break;
                    unsigned short formatTag;
                    ENDIAN::PutUL(formatTag, *reinterpret_cast<const unsigned short *>(pData + 8));
                    if (formatTag != kWaveFormatMpegLayer3)
                    {
                        pMp3State->submitPosition = pMp3State->memSize;
                        pMp3State->status = STATUS_OVER;
                        return pMp3State;
                    }
                }
                else if (chunkId == 'data')
                {
                    pData += 8;
                    break;
                }
                pData += chunkSize + 8;
            }
            pMp3State->submitPosition += pData - pMem;
            parseLayer3(pData, pMp3State);
            break;
        }
        case kMp3HeaderId3:
        {
            int tagSize = skipID3Tag(pData);
            pData += tagSize;
            pMp3State->submitPosition += tagSize;
            parseLayer3(pData, pMp3State);
            break;
        }
        case kMp3HeaderTag:
            pMp3State->submitPosition = pMp3State->memSize;
            pMp3State->status = STATUS_OVER;
            return pMp3State;
        case kMp3HeaderNone:
        {
            const unsigned char *pStart = pMp3State->pMem;
            pData = FindSyncHeader(pData, pMp3State->memSize - (pData - pStart));
            if (pData == NULL)
            {
                pMp3State->submitPosition = pMp3State->memSize;
                pMp3State->status = STATUS_OVER;
                return pMp3State;
            }
            pMp3State->submitPosition = pData - pStart;
            foundFrame = true;
            break;
        }
        default:
            foundFrame = true;
            break;
        }
        frameBytes = parseLayer3(pData, pMp3State);
    } while (!foundFrame);

    pMp3State->ssa.fxlevel0 = kMp3LevelMax;
    pMp3State->ssf.samplerep = kMp3SampleRepMpeg;

    PlayerState *pSettings = pMp3State->pPlayerState;
    pMp3State->spo.vol = static_cast<signed char>(RoundToInt(pSettings->volume * kMp3LevelMax));
    pMp3State->spo.pitchmult = static_cast<unsigned short>(RoundToInt(pSettings->pitch * kMp3PitchUnity));
    pMp3State->spo.drylevel = static_cast<signed char>(RoundToInt(pSettings->dry * kMp3LevelMax));
    pMp3State->spo.lowpasscutoff = static_cast<unsigned short>(RoundToInt(pSettings->lowpass));
    pMp3State->spo.highpasscutoff = static_cast<unsigned short>(RoundToInt(pSettings->highpass));
    pMp3State->spo.fxlevel0 = static_cast<signed char>(RoundToInt(pSettings->wet[0] * kMp3LevelMax));

    const unsigned char *pSpacings = gAzimuthSpacingsLut[pMp3State->ssf.channels - 1];
    for (int chan = 0; chan < pMp3State->ssf.channels; ++chan)
        pMp3State->ssa.azimuth[chan] = static_cast<unsigned short>(pSpacings[chan] << 8);

    pMp3State->sHandle = SNDPKTPLAY_start(pMp3State->packetHandle, &pMp3State->ssf, &pMp3State->ssa, &pMp3State->spo);

    // Binary bug, kept: the frames are submitted without checking that they are valid or inside the data.
    for (int packet = 0; packet < kMp3MemPackets; ++packet)
    {
        const unsigned char *pFrame = pMem + pMp3State->submitPosition;
        int size = parseLayer3(pFrame, pMp3State);
        sp.numframes = pMp3State->numframes;
        sp.continuation = packet > 0;
        sp.psamples[0] = const_cast<unsigned char *>(pFrame);
        SNDPKTPLAY_submit(pMp3State->packetHandle, &sp);
        pMp3State->submitPosition += size;
    }

    return pMp3State;
}

/**
  \brief Submits one stream chunk (one frame) to the packet player; the first one also starts the sound.
  \param pChunk     The chunk.
  \param pMp3State  The player.
*/
// 0x8318F930
void mp3FileSubmitChunk(rw::core::filesys::Stream::ChunkInfo *pChunk, MP3STATE *pMp3State)
{
    SNDPACKET sp;
    memset(&sp, 0, sizeof(sp));

    void *pData = pChunk->pData;
    unsigned int size = pChunk->size;
    sp.continuation = 1;
    sp.psamples[0] = pData;
    sp.numframes = pMp3State->numframes;
    if (pMp3State->sHandle == -1)
    {
        const unsigned char *pSpacings = gAzimuthSpacingsLut[pMp3State->ssf.channels - 1];
        for (int chan = 0; chan < pMp3State->ssf.channels; ++chan)
            pMp3State->ssa.azimuth[chan] = static_cast<unsigned short>(pSpacings[chan] << 8);
        pMp3State->sHandle = SNDPKTPLAY_start(pMp3State->packetHandle, &pMp3State->ssf, &pMp3State->ssa, &pMp3State->spo);
        sp.continuation = 0;
    }
    SNDPKTPLAY_submit(pMp3State->packetHandle, &sp);

    pMp3State->submitPosition += size;
    ++pMp3State->submittedPackets;
    pMp3State->playSamples += sp.numframes;
}

/**
  \brief Takes the stream's ready chunks into the free slots and submits them (up to kMp3MaxChunks in flight);
         chunks that do not start with a frame are given back.
  \param pMp3State  The player.
*/
// 0x8318FA38
void SubmitAllPendingChunks(MP3STATE *pMp3State)
{
    for (int i = 0; i < kMp3MaxChunks; ++i)
    {
        if (!pMp3State->pStream->Gettable() || pMp3State->submittedPackets >= kMp3MaxChunks)
            break;
        if (pMp3State->chunksBeingProcessed[i] == NULL)
        {
            rw::core::filesys::Stream::ChunkInfo *pChunk = pMp3State->pStream->GetChunk();
            int hdr = ValidateChunkHeader(MP3_SUM_BE32(static_cast<const unsigned char *>(pChunk->pData)));
            if (hdr < kMp3HeaderRiff || hdr > kMp3HeaderNone)
            {
                // A chunk that is not exactly one frame can only be the stream's last (the check's result is not
                // used).
                if (parseLayer3(static_cast<const unsigned char *>(pChunk->pData), pMp3State) !=
                    static_cast<int>(pChunk->size))
                    pMp3State->pStream->IsEndOfStream();
                pMp3State->chunksBeingProcessed[i] = pChunk;
                SNDSYS_entercritical();
                mp3FileSubmitChunk(pMp3State->chunksBeingProcessed[i], pMp3State);
                SNDSYS_leavecritical();
            }
            else
            {
                pMp3State->pStream->ReleaseChunk(pChunk);
            }
        }
    }
}

/**
  \brief Stream parse function of a streamed MP3 player: cuts the stream into one chunk per frame, skipping an
         ID3v2 tag, a WAVE file's header chunks and garbage, and ends at an ID3v1 tag or the end of the file.
  \param pData        The buffered data.
  \param datasize     Its size.
  \param pDriverData  The player (MP3STATE).
  \param blocksize    Receives the size of the chunk to cut (0: none).
  \return             PARSE_RETURN_CHUNK for a frame or skipped data, PARSE_RETURN_CHUNK_END_REQ for the last
                      frame or the end of the MP3 data, PARSE_RETURN_MORE_DATA_NEEDED while the data is short.
*/
// 0x83186A88
rw::core::filesys::Stream::ParseReturnValue mp3ParseStreamerChunk(void *pData, unsigned int datasize, int, void *pDriverData,
                                                                  unsigned int *blocksize)
{
    const unsigned char *pBytes = static_cast<const unsigned char *>(pData);
    MP3STATE *pMp3State = static_cast<MP3STATE *>(pDriverData);

    if (datasize < 4)
    {
        *blocksize = 0;
        return rw::core::filesys::Stream::PARSE_RETURN_MORE_DATA_NEEDED;
    }

    int frameBytes = parseLayer3(pBytes, pMp3State);
    if (frameBytes > 0 && frameBytes <= static_cast<int>(datasize))
    {
        pMp3State->fileSizeRemaining -= frameBytes;
        *blocksize = frameBytes;
        if (pMp3State->fileSizeRemaining <= 0)
        {
            // The last frame ran past the file size: drop it.
            if (pMp3State->fileSizeRemaining < 0)
            {
                *blocksize = 0;
                pMp3State->fileSizeRemaining = 0;
            }
            return rw::core::filesys::Stream::PARSE_RETURN_CHUNK_END_REQ;
        }
        return rw::core::filesys::Stream::PARSE_RETURN_CHUNK;
    }

    if (frameBytes == kMp3HeaderId3)
    {
        unsigned int tagSize = skipID3Tag(pBytes);
        if (tagSize < datasize)
        {
            pMp3State->fileSizeRemaining -= tagSize;
            *blocksize = tagSize;
            return rw::core::filesys::Stream::PARSE_RETURN_CHUNK;
        }
    }
    else if (frameBytes == kMp3HeaderRiff)
    {
        if (datasize < 20)
            return rw::core::filesys::Stream::PARSE_RETURN_MORE_DATA_NEEDED;

        int riffType;
        ENDIAN::PutUB(riffType, *reinterpret_cast<const int *>(pBytes + 8));
        if (riffType != 'WAVE')
        {
            // Not MP3 data: end the stream.
            *blocksize = 0;
            pMp3State->fileSizeRemaining = 0;
            return rw::core::filesys::Stream::PARSE_RETURN_CHUNK_END_REQ;
        }

        // Cut the header chunks up to the data chunk's samples.
        const unsigned char *pChunk = pBytes + 12;
        const unsigned char *pEnd = pBytes + datasize;
        while (pChunk < pEnd)
        {
            int chunkId;
            unsigned int chunkSize;
            ENDIAN::PutUB(chunkId, *reinterpret_cast<const int *>(pChunk));
            ENDIAN::PutUL(chunkSize, *reinterpret_cast<const unsigned int *>(pChunk + 4));
            if (chunkId == 'fmt ')
            {
                if (chunkSize < 16)
                    break;
                unsigned short formatTag;
                ENDIAN::PutUL(formatTag, *reinterpret_cast<const unsigned short *>(pChunk + 8));
                if (formatTag != kWaveFormatMpegLayer3)
                {
                    *blocksize = 0;
                    pMp3State->fileSizeRemaining = 0;
                    return rw::core::filesys::Stream::PARSE_RETURN_CHUNK_END_REQ;
                }
            }
            else if (chunkId == 'data')
            {
                pChunk += 8;
                break;
            }
            pChunk += chunkSize + 8;
        }
        if (pChunk < pEnd)
        {
            *blocksize = pChunk - pBytes;
            return rw::core::filesys::Stream::PARSE_RETURN_CHUNK;
        }
    }
    else if (frameBytes == kMp3HeaderTag)
    {
        pMp3State->fileSizeRemaining = 0;
        *blocksize = 0;
        return rw::core::filesys::Stream::PARSE_RETURN_CHUNK_END_REQ;
    }
    else if (frameBytes == kMp3HeaderNone)
    {
        const unsigned char *pSync = FindSyncHeader(pBytes, datasize);
        if (pSync != NULL)
        {
            unsigned int skip = pSync - pBytes;
            if (skip < datasize)
            {
                pMp3State->resyncAttempts = 0;
                pMp3State->fileSizeRemaining -= skip;
                *blocksize = skip;
                return rw::core::filesys::Stream::PARSE_RETURN_CHUNK;
            }
        }
        else
        {
            // Nothing in this data: cut nothing and count it into the file size (UNPROVEN why 3).
            pMp3State->fileSizeRemaining += 3;
            *blocksize = 0;
            return rw::core::filesys::Stream::PARSE_RETURN_CHUNK;
        }
    }

    *blocksize = 0;
    return rw::core::filesys::Stream::PARSE_RETURN_MORE_DATA_NEEDED;
}

/**
  \brief Packet release callback of a streamed MP3 player: gives the frame's stream chunk back and marks the sound
         over after the last packet at the end of the stream.
  \param pSamples     The released packet's frame (the chunk's data).
  \param pClientData  The player.
*/
// 0x8312C138
void mp3FilePacketRelease(void *pSamples, void *pClientData)
{
    MP3STATE *pMp3State = static_cast<MP3STATE *>(pClientData);

    for (int i = 0; i < kMp3MaxChunks; ++i)
    {
        if (pMp3State->chunksBeingProcessed[i] != NULL && pMp3State->chunksBeingProcessed[i]->pData == pSamples)
        {
            pMp3State->pStream->ReleaseChunk(pMp3State->chunksBeingProcessed[i]);
            pMp3State->chunksBeingProcessed[i] = NULL;
            break;
        }
    }

    --pMp3State->submittedPackets;
    if (pMp3State->submittedPackets == 0 && pMp3State->pStream->IsEndOfStream())
        pMp3State->status = STATUS_OVER;
    if (pMp3State->submittedPackets == 0 && pMp3State->fileSizeRemaining <= 0 && pMp3State->pStream->IsEndOfStream())
        pMp3State->status = STATUS_OVER;
}

/**
  \brief Variable timer client of a streamed MP3 player: submits the stream's ready chunks.
  \param pdata  The player.
*/
// 0x8318FB70
void VariableTimerServer(void *pdata)
{
    MP3STATE *pMp3State = static_cast<MP3STATE *>(pdata);

    if (pMp3State != NULL && pMp3State->pStream->Gettable() && pMp3State->submittedPackets < kMp3MaxChunks)
        SubmitAllPendingChunks(pMp3State);
}

/**
  \brief Starts streaming an MP3 file: sets up the player, its variable timer client and packet player; the sound
         starts with the first chunk mp3FileSubmitChunk submits.
  \param pPlayerState  The generic player's settings.
  \param pMem          The first block of the file.
  \param memSize       Its size.
  \param pStream       The stream the file comes from.
  \param pSizeParsed   Receives how much of pMem was used (none: the parse function cuts every frame).
  \param fileSize      Size of the file, -1 to ask the stream.
  \return              The player (MP3STATE).
*/
// 0x8318FBC8
void *mp3PlayFile(PlayerState *pPlayerState, unsigned char *pMem, int memSize, char *, rw::core::filesys::Stream *pStream,
                  unsigned int *pSizeParsed, int fileSize)
{
    SNDSYS_entercritical();
    MP3STATE *pFormatState = static_cast<MP3STATE *>(rw::audio::core::System::GetInstance()->Alloc(
        sizeof(MP3STATE) + SNDPKTPLAY_overhead(kMp3MaxChunks + 1), "MP3 Player Instance"));
    SNDSYS_leavecritical();

    pFormatState->pMem = pMem;
    pFormatState->memSize = memSize;
    pFormatState->pStream = pStream;
    pFormatState->pPlayerState = pPlayerState;
    pFormatState->fileSize = fileSize;
    pFormatState->submitPosition = 0;
    pFormatState->submittedPackets = 0;
    pFormatState->numPrebuffered = 0;
    pFormatState->pPreBufferChunk = NULL;
    pFormatState->playSamples = 0;
    pFormatState->status = STATUS_PLAYING;
    pFormatState->resyncAttempts = 0;
    for (int i = 0; i < kMp3MaxChunks; ++i)
        pFormatState->chunksBeingProcessed[i] = NULL;

    pFormatState->variableTimerClient.pClientData = pFormatState;
    pFormatState->variableTimerClient.pClientFunc = VariableTimerServer;
    Util::AddVariableTimerClient(&pFormatState->variableTimerClient);

    pFormatState->packetHandle = SNDPKTPLAY_create(mp3FilePacketRelease, NULL, pFormatState, pFormatState + 1,
                                                   SNDPKTPLAY_overhead(kMp3MaxChunks + 1));
    pFormatState->playMode = 1;
    if (pFormatState->fileSize == -1)
        pFormatState->fileSize = static_cast<int>(pStream->GetFileSize());
    pFormatState->fileSizeRemaining = pFormatState->fileSize;

    SNDplaysetdef(&pFormatState->spo);
    SND_attrsetdef(&pFormatState->ssa);
    pFormatState->ssa.fxlevel0 = kMp3LevelMax;
    pFormatState->ssf.samplerep = kMp3SampleRepMpeg;

    PlayerState *pSettings = pFormatState->pPlayerState;
    pFormatState->spo.vol = static_cast<signed char>(RoundToInt(pSettings->volume * kMp3LevelMax));
    pFormatState->spo.pitchmult = static_cast<unsigned short>(RoundToInt(pSettings->pitch * kMp3PitchUnity));
    pFormatState->spo.drylevel = static_cast<signed char>(RoundToInt(pSettings->dry * kMp3LevelMax));
    pFormatState->spo.lowpasscutoff = static_cast<unsigned short>(RoundToInt(pSettings->lowpass));
    pFormatState->spo.highpasscutoff = static_cast<unsigned short>(RoundToInt(pSettings->highpass));
    pFormatState->spo.fxlevel0 = static_cast<signed char>(RoundToInt(pSettings->wet[0] * kMp3LevelMax));

    // Not started yet: mp3FileSubmitChunk starts the sound with the first frame's format.
    pFormatState->sHandle = -1;
    pFormatState->fileOffset = pFormatState->submitPosition;
    pFormatState->fileSizeRemaining = pFormatState->fileSize - pFormatState->submitPosition;
    *pSizeParsed = pFormatState->submitPosition;
    return pFormatState;
}

/**
  \brief Applies the generic player's pitch to the sound.
  \param pPlayerState  The generic player's settings.
  \param pformatstate  The player.
  \return              RESULT_OK.
*/
// 0x83186D38
Result mp3SetPitch(PlayerState *pPlayerState, void *pformatstate)
{
    SNDpitchmult(static_cast<MP3STATE *>(pformatstate)->sHandle, RoundToInt(pPlayerState->pitch * kMp3PitchUnity));
    return RESULT_OK;
}

/**
  \brief Applies the generic player's dry level to the sound.
  \param pPlayerState  The generic player's settings.
  \param pformatstate  The player.
  \return              RESULT_OK.
*/
// 0x83186DA8
Result mp3SetDry(PlayerState *pPlayerState, void *pformatstate)
{
    SNDCTRL_drylevel(static_cast<MP3STATE *>(pformatstate)->sHandle, RoundToInt(pPlayerState->dry * kMp3LevelMax));
    return RESULT_OK;
}

/**
  \brief Applies the generic player's send level on one effect bus to the sound.
  \param pPlayerState  The generic player's settings.
  \param bus           The effect bus.
  \param pformatstate  The player.
  \return              RESULT_OK.
*/
// 0x83166B18
Result mp3SetWet(PlayerState *pPlayerState, int bus, void *pformatstate)
{
    SNDfxlevel(static_cast<MP3STATE *>(pformatstate)->sHandle, bus, RoundToInt(pPlayerState->wet[bus] * kMp3LevelMax));
    return RESULT_OK;
}

/**
  \brief Pauses the sound (pitch 0).
  \param pformatstate  The player.
  \return              RESULT_OK.
*/
// 0x83186E18
Result mp3Pause(void *pformatstate)
{
    MP3STATE *pMp3State = static_cast<MP3STATE *>(pformatstate);

    SNDpitchmult(pMp3State->sHandle, 0);
    pMp3State->status = STATUS_PAUSED;
    return RESULT_OK;
}

/**
  \brief Resumes the sound at the generic player's pitch.
  \param pPlayerState  The generic player's settings.
  \param pformatstate  The player.
  \return              RESULT_OK.
*/
// 0x83186E58
Result mp3Resume(PlayerState *pPlayerState, void *pformatstate)
{
    MP3STATE *pMp3State = static_cast<MP3STATE *>(pformatstate);

    SNDpitchmult(pMp3State->sHandle, RoundToInt(pPlayerState->pitch * kMp3PitchUnity));
    pMp3State->status = STATUS_PLAYING;
    return RESULT_OK;
}

/**
  \brief Stops an MP3 player and frees it: stops and destroys the packet player, gives back the stream chunks and
         removes the variable timer client. A player already stopped is left alone.
  \param pformatstate  The player.
  \return              RESULT_OK.
*/
// 0x8318FF60
Result mp3Stop(void *pformatstate)
{
    MP3STATE *pMp3State = static_cast<MP3STATE *>(pformatstate);

    if (pMp3State != NULL && pMp3State->status != STATUS_STOPPED)
    {
        SNDPKTPLAY_stop(pMp3State->packetHandle);
        SNDPKTPLAY_destroy(pMp3State->packetHandle);

        if (pMp3State->pPreBufferChunk != NULL)
        {
            pMp3State->pStream->ReleaseChunk(pMp3State->pPreBufferChunk);
            pMp3State->pPreBufferChunk = NULL;
        }
        for (int i = 0; i < kMp3MaxChunks; ++i)
        {
            if (pMp3State->chunksBeingProcessed[i] != NULL)
            {
                pMp3State->pStream->ReleaseChunk(pMp3State->chunksBeingProcessed[i]);
                pMp3State->chunksBeingProcessed[i] = NULL;
            }
        }
        pMp3State->status = STATUS_STOPPED;

        if (pMp3State->variableTimerClient.pClientFunc != NULL)
        {
            VariableTimerClient *pClient = &pMp3State->variableTimerClient;
            Util::RemoveVariableTimerClient(pClient);
            pClient->ln.SetNext(NULL);
            pClient->ln.SetPrev(NULL);
            pClient->pClientFunc = NULL;
            pClient->pClientData = NULL;
        }

        SNDMEMI_free(pMp3State);
    }

    return RESULT_OK;
}

/**
  \brief Applies the generic player's volume to the sound.
  \param pPlayerState  The generic player's settings.
  \param pformatstate  The player.
  \return              RESULT_OK.
*/
// 0x83186ED8
Result mp3SetVolume(PlayerState *pPlayerState, void *pformatstate)
{
    SNDvol(static_cast<MP3STATE *>(pformatstate)->sHandle, RoundToInt(pPlayerState->volume * kMp3LevelMax));
    return RESULT_OK;
}

/**
  \brief Applies the generic player's low-pass cutoff (Hz) to the sound.
  \param pPlayerState  The generic player's settings.
  \param pformatstate  The player.
  \return              RESULT_OK.
*/
// 0x83186F48
Result mp3SetLowPass(PlayerState *pPlayerState, void *pformatstate)
{
    SNDCTRL_lowpass(static_cast<MP3STATE *>(pformatstate)->sHandle, RoundToInt(pPlayerState->lowpass));
    return RESULT_OK;
}

/**
  \brief Applies the generic player's high-pass cutoff (Hz) to the sound.
  \param pPlayerState  The generic player's settings.
  \param pformatstate  The player.
  \return              RESULT_OK.
*/
// 0x83186FB0
Result mp3SetHighPass(PlayerState *pPlayerState, void *pformatstate)
{
    SNDCTRL_highpass(static_cast<MP3STATE *>(pformatstate)->sHandle, RoundToInt(pPlayerState->highpass));
    return RESULT_OK;
}

/**
  \brief Returns the player's status.
  \param pformatstate  The player.
  \param pstatus       Receives the status.
  \return              RESULT_OK.
*/
// 0x8312C220
Result mp3GetStatus(void *pformatstate, Status *pstatus)
{
    *pstatus = static_cast<MP3STATE *>(pformatstate)->status;
    return RESULT_OK;
}

/**
  \brief Returns how far the player has played, in seconds (0 before the first frame).
  \param pformatstate  The player.
  \param pseconds      Receives the time.
  \return              RESULT_OK.
*/
// 0x8312C230
Result mp3GetCurPosInTime(void *pformatstate, float *pseconds)
{
    MP3STATE *pMp3State = static_cast<MP3STATE *>(pformatstate);

    if (pMp3State->ssf.samplerate == 0)
        *pseconds = 0.0f;
    else
        *pseconds = static_cast<float>(pMp3State->playSamples) / static_cast<float>(pMp3State->ssf.samplerate);
    return RESULT_OK;
}

/**
  \brief Estimates the length of the sound in seconds from the data size and the frame format.
  \param pformatstate  The player.
  \param pseconds      Receives the length; -1 when unknown (no frame read yet, or a stopped streamed player).
  \return              RESULT_ERR_NOTINIT before the first frame, else RESULT_OK.
*/
// 0x8312C290
Result mp3GetLengthInTime(void *pformatstate, float *pseconds)
{
    MP3STATE *pMp3State = static_cast<MP3STATE *>(pformatstate);

    if (pMp3State->ssf.samplerate == 0)
    {
        *pseconds = -1.0f;
        return RESULT_ERR_NOTINIT;
    }
    if (pMp3State->playMode == 1 && pMp3State->status != STATUS_PLAYING && pMp3State->status != STATUS_PAUSED)
    {
        *pseconds = -1.0f;
        return RESULT_OK;
    }

    // Binary bug, kept: frames are counted at half their size and the result halved again, and MPEG 2.5 and other
    // versions get 384 samples per frame.
    float halfFrameBytes = static_cast<float>(pMp3State->frameBytes) * 0.5f;
    float numFrames;
    if (pMp3State->playMode == 1)
        numFrames = static_cast<float>(pMp3State->fileSize) / halfFrameBytes;
    else
        numFrames = static_cast<float>(pMp3State->memSize) / halfFrameBytes;
    if (pMp3State->version == kMpegVersion1)
        *pseconds = numFrames * 1152.0f / static_cast<float>(pMp3State->ssf.samplerate) * 0.5f;
    else if (pMp3State->version == kMpegVersion2)
        *pseconds = numFrames * 576.0f / static_cast<float>(pMp3State->ssf.samplerate) * 0.5f;
    else
        *pseconds = numFrames * 384.0f / static_cast<float>(pMp3State->ssf.samplerate) * 0.5f;
    return RESULT_OK;
}

/// Function table of the MP3 format driver.
PlayerDriver mp3Driver = {
    mp3PlayMem,
    mp3PlayFile,
    mp3Pause,
    mp3Resume,
    mp3Stop,
    mp3SetDry,
    mp3SetWet,
    mp3SetPitch,
    mp3SetVolume,
    mp3SetLowPass,
    mp3SetHighPass,
    mp3GetStatus,
    mp3GetCurPosInTime,
    mp3GetLengthInTime,
    mp3ParseStreamerChunk
};

/// The MP3 format identification handler (EnableMP3 registers it).
FormatIDHandler mp3FormatIdFuncHandler;

/**
  \brief Identifies MP3 data: three frames in a row (or one after an ID3v2 tag), or a WAVE file of format 0x55.
  \param pData     The start of the data.
  \param size      Its size.
  \param ppDriver  Receives the MP3 driver.
  \param pFormat   Receives FILEFORMAT_MP3.
  \return          99 for MP3 data, else 0.
*/
// 0x83187018
int mp3FormatIdFunc(void *pData, int size, PlayerDriver **ppDriver, int *pFormat)
{
    if (pData == NULL || size <= 0)
        return 0;

    MP3STATE mp3State;
    memset(&mp3State, 0, sizeof(mp3State));

    const unsigned char *pBytes = static_cast<const unsigned char *>(pData);
    const unsigned char *pEnd = pBytes + size;
    int validFrames = 0;
    while (pBytes < pEnd)
    {
        if (validFrames >= kMp3FramesToIdentify)
            break;

        int frameBytes = parseLayer3(pBytes, &mp3State);
        if (frameBytes > 0)
        {
            ++validFrames;
            pBytes += frameBytes;
        }
        else if (frameBytes == kMp3HeaderRiff)
        {
            int riffType;
            ENDIAN::PutUB(riffType, *reinterpret_cast<const int *>(pBytes + 8));
            bool isWave = pEnd - pBytes >= 12 && riffType == 'WAVE';
            if (!isWave)
                return 0;

            // A WAVE file is MP3 data when its fmt chunk (before the data chunk) has format 0x55.
            const unsigned char *pChunk = pBytes + 12;
            while (pChunk + 8 < pEnd)
            {
                int chunkId;
                unsigned int chunkSize;
                ENDIAN::PutUB(chunkId, *reinterpret_cast<const int *>(pChunk));
                ENDIAN::PutUL(chunkSize, *reinterpret_cast<const unsigned int *>(pChunk + 4));
                if (chunkId == 'fmt ')
                {
                    if (chunkSize < 16)
                        return 0;
                    unsigned short formatTag;
                    ENDIAN::PutUL(formatTag, *reinterpret_cast<const unsigned short *>(pChunk + 8));
                    if (formatTag == kWaveFormatMpegLayer3)
                    {
                        *pFormat = FILEFORMAT_MP3;
                        *ppDriver = &mp3Driver;
                        return kMp3FormatConfidence;
                    }
                }
                else if (chunkId == 'data')
                {
                    return 0;
                }
                pChunk += chunkSize + 8;
            }
            return 0;
        }
        else if (frameBytes == kMp3HeaderId3)
        {
            // An ID3v2 tag is taken as MP3 data at once.
            validFrames = kMp3FramesToIdentify;
        }
        else
        {
            ++pBytes;
        }
    }

    if (validFrames < kMp3FramesToIdentify)
        return 0;

    *pFormat = FILEFORMAT_MP3;
    *ppDriver = &mp3Driver;
    return kMp3FormatConfidence;
}

/// Whether EnableMP3 has registered the MP3 handler.
static bool sMp3Enabled;

/**
  \brief Lets generic players play MP3 from memory and from files (once): links the mixer's MPEG unpacker and
         registers the identification handler.
  \return  RESULT_OK.
*/
// 0x831941E8
Result GenericPlayer::EnableMP3()
{
    if (!sMp3Enabled)
    {
        SNDSYS_linklayer3();
        // Binary bug, kept: the one handler node is pushed on both lists, so the memory list runs on into the file
        // list.
        registerMemFormatHandler(&mp3FormatIdFuncHandler);
        mp3FormatIdFuncHandler.pidfn = mp3FormatIdFunc;
        registerFileFormatHandler(&mp3FormatIdFuncHandler);
        sMp3Enabled = true;
    }
    return RESULT_OK;
}

} // namespace Snd9
