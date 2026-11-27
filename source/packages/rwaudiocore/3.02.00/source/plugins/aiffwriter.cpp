// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::AiffWriter: the AIFF writer plug-in's descriptions, creation and release, its events and their
/// command handlers, and the timer client that appends the samples to the file (the sample conversion is in
/// aiffwriterprocess.cpp).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj),
/// so the definition order follows the rwaudiocore 4.04.00 line numbers of the Skate 2 PDB and the EAAudioCore
/// reference (aiffwriter.cpp), and the names of the locals are reconstructions (the reference's where it has them).
/// The descriptions are the binary's data; the tool-side ones (their literals follow StopHandler's in .rdata,
/// 0x8227E568-0x8227EBC3) are in aiffwritertoolside.cpp.

#include <stdio.h>
#include <string.h>
#include "rw/audio/core/plugins/aiffwriter.h"
#include "rw/audio/core/pluginregistry.h"
#include "rw/audio/core/system.h"
#include "../cmn/ibase.h"
#include "../extern/endian.h"

namespace rw {
namespace audio {
namespace core {

// AIFF chunk sizes (the chunk data, without the 8-byte chunk header).
#define AIFC_CHUNK_SIZE 4
#define CMN_CHUNK_SIZE  18
#define INST_CHUNK_SIZE 20
#define SND_CHUNK_SIZE  8

/// AIFF chunk header: the chunk ID and the size of its data, big-endian.
typedef struct
{
    char id[4];
    char size[4];
} AIFCCHUNKHDR;

/// Form type of the FORM chunk (AIFF).
typedef struct
{
    char form[4];
} AIFCCHUNK;

/// COMM chunk: channels, sample frames, bits per sample and the sample rate as an 80-bit extended float.
typedef struct
{
    char numchannels[2];
    char numframes[4];
    char bitspersample[2];
    unsigned char samplerate[10];
} AIFCCOMMONCHUNK;

/// SSND chunk header: offset and block size of the sample data (both 0).
typedef struct
{
    char offset[4];
    char blocksize[4];
} AIFCSOUNDCHUNK;

/// A loop of the INST chunk.
typedef struct
{
    char playmode[2];
    char beginloop[2];
    char endloop[2];
} AIFCLOOP;

/// INST chunk: base note, key and velocity range, gain and the sustain and release loops.
typedef struct InstrumentChunkStruct
{
    signed char basenote[1];
    signed char detune[1];
    signed char lownote[1];
    signed char highnote[1];
    signed char lowvelocity[1];
    signed char highvelocity[1];
    char gain[2];
    AIFCLOOP sustainloop;
    AIFCLOOP releaseloop;
} AIFCINSTRUMENTCHUNK;

/**
  \brief Converts an integer to the 80-bit IEEE extended float of the AIFF COMM chunk (big-endian).
  \param x    The 10 bytes to write.
  \param num  The value (not 0).
*/
// 0x8315BD98
void AiffWriter::IntToExtended(unsigned char *x, unsigned int num)
{
    unsigned int mantissa;
    unsigned int exponent;
    unsigned int tempnum;

    exponent = 1;
    tempnum = num;

    while (tempnum >>= 1)
        exponent++;

    // Normalize the mantissa so its highest set bit is the explicit integer bit; the exponent is biased by 16383,
    // less one for that bit.
    mantissa = num << (32 - exponent);
    exponent += 0x3ffe;

    x[0] = static_cast<unsigned char>(exponent >> 8);
    x[1] = static_cast<unsigned char>(exponent & 0xff);

    x[2] = static_cast<unsigned char>(mantissa >> 24);
    x[3] = static_cast<unsigned char>((mantissa >> 16) & 0xff);
    x[4] = static_cast<unsigned char>((mantissa >> 8) & 0xff);
    x[5] = static_cast<unsigned char>(mantissa & 0xff);
    x[6] = 0;
    x[7] = 0;
    x[8] = 0;
    x[9] = 0;
}

/// Channel configurations: any standard input, the same number of output channels.
ChannelMapPair AiffWriter::sChannelMaps[] =
{
    { CHANNELMAPVALUE_STANDARD, CHANNELMAPVALUE_SAMEASINPUT },
    { CHANNELMAPVALUE_TERMINATOR, CHANNELMAPVALUE_TERMINATOR }
};

/// Run-time description of the event parameters (StartParams::pFileName).
ParameterDescRunTime AiffWriter::sParameterDescRunTime[] =
{
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_POINTERTOSTRING, 0.0, 0.0, NULL }
};

/// Run-time description of the events: EVENT_START takes the file name, EVENT_STOP nothing.
EventDescRunTime AiffWriter::sEventDescRunTime[] =
{
    { 1, NULL },
    { 0, NULL }
};

/// Run-time description of the plug-in type.
PlugInDescRunTime AiffWriter::sPlugInDescRunTime =
{
    "AiffWriter",
    AiffWriter::GetSize,
    AiffWriter::CreateInstance,
    NULL,                   // no pre-process
    AiffWriter::Process,
    AiffWriter::sChannelMaps,
    AiffWriter::sParameterDescRunTime,
    AiffWriter::sEventDescRunTime,
    NULL,                   // set by GetPlugInDescToolSide
    NULL,
    AiffWriter::GUID,
    PLUGINTYPE_STANDARD,
    0,                      // constructor parameters
    0,                      // attributes
    2,                      // events
    0,
    0,
    0
};

/**
  \brief Gives the run-time description of the plug-in type (for PlugInRegistry::RegisterPlugIn).
  \return  The description.
*/
// 0x8315BE08
PlugInDescRunTime *AiffWriter::GetPlugInDescRunTime()
{
    return &sPlugInDescRunTime;
}

/**
  \brief Constructs an AIFF writer with no file open and allocates the 16-bit frame buffer Process fills.
  \param pPlugIn  The plug-in's memory.
  \return         False when the buffer could not be allocated.
*/
// 0x83181358
bool AiffWriter::CreateInstance(PlugIn *pPlugIn, void *)
{
    AiffWriter *pThis = static_cast<AiffWriter *>(pPlugIn);
    Initialize(pThis, 0);

    pThis->mFp = NULL;
    pThis->mBufAvailable = 0;

    // One mixer frame of interleaved 16-bit samples.
    pThis->mpBuf = static_cast<short *>(pThis->GetSystem()->Alloc(MIXER_FRAME_SIZE * sizeof(short) * pThis->GetOutputChannels(),
                                                                  "rw::audio::core::AiffWriter::mpBuf"));
    if (!pThis->mpBuf)
        return false;

    return true;
}

/**
  \brief Releases the writer: finishes the file if one is open and frees the frame buffer.
*/
// 0x8318B6A8
void AiffWriter::ReleaseEvent()
{
    // Run the stop handler directly to finish any file being written.
    Command command;
    command.pObject = this;
    StopHandler(&command);

    if (mpBuf)
        GetSystem()->Free(mpBuf);
}

/**
  \brief Handles an event (Event): queues the start or stop handler for the mixer thread.
  \param event             The event (EventId).
  \param pParameterBuffer  EVENT_START: the StartParams.
*/
// 0x83192D60
void AiffWriter::EventEvent(int event, void *pParameterBuffer)
{
    System *pSystem = GetSystem();

    if (event == EVENT_START)
    {
        StartParams *pStartParams = static_cast<StartParams *>(pParameterBuffer);

        // The command carries a copy of the file name: the Command header, the size of the whole command (so the
        // handler can return it), then the string, rounded up to COMMAND_ALIGNMENT.
        unsigned int commandLength = AlignUp(
            static_cast<unsigned int>(sizeof(Command) + sizeof(unsigned int) + strlen(pStartParams->pFileName) + 1), System::COMMAND_ALIGNMENT);

        Command *pCommand = pSystem->GetCommandSlot(commandLength);
        pCommand->handler = StartHandler;
        pCommand->pObject = this;

        unsigned int *pSizeOfCommand = reinterpret_cast<unsigned int *>(pCommand + 1);
        *pSizeOfCommand = commandLength;
        strcpy(reinterpret_cast<char *>(pSizeOfCommand + 1), pStartParams->pFileName);
    }
    else
    {
        pSystem->SetHandler(StopHandler, this);
    }
}

/**
  \brief Mixer thread side of EVENT_START: opens the file, writes a placeholder for the header StopHandler fills in
  and adds the timer client that appends the samples. Ignored while a file is open; fails silently when the file
  cannot be opened.
  \param pCommand  The command EventEvent queued (Command, its size, the file name).
  \return          The size of the command.
*/
// 0x8318B708
int AiffWriter::StartHandler(Command *pCommand)
{
    AiffWriter *pThis = static_cast<AiffWriter *>(pCommand->pObject);

    // Chunk headers, the FORM type and the INST, SSND and COMM chunk data. Marked so that a file whose header was
    // never written can be recognized.
    const int sizeOfPlaceHolder = sizeof(AIFCCHUNKHDR) * 4 + AIFC_CHUNK_SIZE + INST_CHUNK_SIZE + SND_CHUNK_SIZE + 18;
    char buf[sizeOfPlaceHolder] = "PlaceHolder";

    unsigned int *pSizeOfCommand = reinterpret_cast<unsigned int *>(pCommand + 1);

    if (!pThis->mFp)
    {
        pThis->mSamplesWritten = 0;
        // Process takes the mixer's output sample rate on its first frame.
        pThis->mSampleRate = 0;

        pThis->mFp = fopen(reinterpret_cast<const char *>(pSizeOfCommand + 1), "wb");
        if (pThis->mFp)
        {
            pThis->mTimerClient.SetContext(pThis);
            pThis->mTimerClient.SetCallback(RwacTimerClient);
            pThis->GetSystem()->AddTimerClient(&pThis->mTimerClient, TimerClient::STAGE_BEFORE_PROCESS);

            fwrite(buf, 1, sizeOfPlaceHolder, pThis->mFp);
        }
    }

    return *pSizeOfCommand;
}

/**
  \brief Mixer thread side of EVENT_STOP (and of the release): writes the real AIFF header over the placeholder,
  closes the file and removes the timer client. Ignored when no file is open.
  \param pCommand  The command (only pObject is used).
  \return          The size of the command.
*/
// 0x831813F8
int AiffWriter::StopHandler(Command *pCommand)
{
    AiffWriter *pThis = static_cast<AiffWriter *>(pCommand->pObject);

    if (pThis->mFp)
    {
        AIFCCHUNKHDR ach;
        AIFCCHUNK ac;
        AIFCCOMMONCHUNK acc;
        AIFCINSTRUMENTCHUNK aic;
        AIFCSOUNDCHUNK asc;

        // Back to the placeholder at the start of the file.
        fseek(pThis->mFp, 0, SEEK_SET);

        // 16-bit samples.
        unsigned int sizeOfSamples = pThis->mSamplesWritten * pThis->GetInputChannels() * 2;

        // The FORM size: the form type, the COMM, INST and SSND chunk data, three chunk headers and the samples.
        int aifcDataSize = AIFC_CHUNK_SIZE + CMN_CHUNK_SIZE + INST_CHUNK_SIZE + SND_CHUNK_SIZE + 8 * 3;
        aifcDataSize += sizeOfSamples;

        // FORM chunk.
        strncpy(ach.id, "FORM", 4);
        ENDIAN::PutUB(ach.size, aifcDataSize);
        fwrite(&ach, 1, sizeof(ach), pThis->mFp);
        strncpy(ac.form, "AIFF", 4);
        fwrite(&ac, 1, AIFC_CHUNK_SIZE, pThis->mFp);

        // Common chunk.
        strncpy(ach.id, "COMM", 4);
        int value = CMN_CHUNK_SIZE;
        ENDIAN::PutUB(ach.size, value);
        fwrite(&ach, 1, sizeof(ach), pThis->mFp);

        IntToExtended(acc.samplerate, pThis->mSampleRate);
        unsigned short valueshort = 16;
        ENDIAN::PutUB(acc.bitspersample, valueshort);
        valueshort = static_cast<unsigned short>(pThis->GetInputChannels());
        ENDIAN::PutUB(acc.numchannels, valueshort);
        ENDIAN::PutUB(acc.numframes, pThis->mSamplesWritten);
        fwrite(&acc, 1, CMN_CHUNK_SIZE, pThis->mFp);

        // Instrument chunk: middle C, the whole key and velocity range, no loops.
        strncpy(ach.id, "INST", 4);
        value = INST_CHUNK_SIZE;
        ENDIAN::PutUB(ach.size, value);
        fwrite(&ach, 1, sizeof(ach), pThis->mFp);

        value = 60;
        ENDIAN::PutUB(aic.basenote, value);
        value = 0;
        ENDIAN::PutUB(aic.detune, value);
        value = 0;
        ENDIAN::PutUB(aic.lownote, value);
        value = 127;
        ENDIAN::PutUB(aic.highnote, value);
        value = 0;
        ENDIAN::PutUB(aic.lowvelocity, value);
        value = 127;
        ENDIAN::PutUB(aic.highvelocity, value);
        value = 0;
        ENDIAN::PutUB(aic.gain, value);
        value = 0;
        ENDIAN::PutUB(aic.sustainloop.playmode, value);
        value = 0;
        ENDIAN::PutUB(aic.sustainloop.beginloop, value);
        value = 0;
        ENDIAN::PutUB(aic.sustainloop.endloop, value);
        value = 0;
        ENDIAN::PutUB(aic.releaseloop.playmode, value);
        value = 0;
        ENDIAN::PutUB(aic.releaseloop.beginloop, value);
        value = 0;
        ENDIAN::PutUB(aic.releaseloop.endloop, value);
        fwrite(&aic, 1, INST_CHUNK_SIZE, pThis->mFp);

        // Sound chunk header; the samples already follow it.
        strncpy(ach.id, "SSND", 4);
        value = 8 + sizeOfSamples;
        ENDIAN::PutUB(ach.size, value);
        fwrite(&ach, 1, sizeof(ach), pThis->mFp);

        value = 0;
        ENDIAN::PutUB(asc.offset, value);
        value = 0;
        ENDIAN::PutUB(asc.blocksize, value);
        fwrite(&asc, 1, SND_CHUNK_SIZE, pThis->mFp);

        fclose(pThis->mFp);
        pThis->mFp = NULL;

        pThis->GetSystem()->RemoveTimerClient(&pThis->mTimerClient);
    }

    return sizeof(*pCommand);
}

/**
  \brief Timer client (STAGE_BEFORE_PROCESS): appends one mixer frame to the file, silence when Process produced no
  frame since the last call, so the file keeps the timing of the signal.
  \param pContext  The AiffWriter.
*/
// 0x8315BE18
void AiffWriter::RwacTimerClient(void *pContext, float)
{
    AiffWriter *pThis = static_cast<AiffWriter *>(pContext);

    int bufSize = 2 * MIXER_FRAME_SIZE * pThis->GetInputChannels();

    if (!pThis->mBufAvailable)
        MemSet(pThis->mpBuf, 0, bufSize);

    fwrite(pThis->mpBuf, 1, bufSize, pThis->mFp);

    pThis->mBufAvailable = 0;
    pThis->mSamplesWritten += MIXER_FRAME_SIZE;
}

} // namespace core
} // namespace audio
} // namespace rw
