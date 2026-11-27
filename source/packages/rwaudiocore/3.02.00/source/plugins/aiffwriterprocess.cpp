// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::AiffWriter: the AIFF writer plug-in's processing (clipping and interleaving each mixer frame into
/// the 16-bit buffer the timer client writes to the file).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// the file name and Process's place come from the Skate 2 PDB (rwaudiocore 4.04.00, aiffwriterprocess.cpp), the
/// names of the locals from the EAAudioCore reference.

#include "rw/audio/core/plugins/aiffwriter.h"
#include "rw/audio/core/mixer.h"
#include "rw/audio/core/samplebuffer.h"
#include "rw/audio/core/stackallocator.h"
#include "rw/audio/core/system.h"
#include "../cmn/ibase.h"
#include "../extern/endian.h"

namespace rw {
namespace audio {
namespace core {

// Most channels a voice can have (MAX_CHANNELS of the 2.11.00 reference's channel.h, which this tree does not have).
enum { kMaxChannels = 6 };

/**
  \brief Converts the mixer's source buffer to hard-clipped, interleaved 16-bit samples in mpBuf while a file is
  open, and flags the frame for the timer client. The signal passes through unchanged.
  \param pPlugIn  The AIFF writer.
  \param pMixer   The mixer running the voice.
  \return         BUFFERSTATUS_AVAILABLE.
*/
// 0x83181698
BufferStatus AiffWriter::Process(PlugIn *pPlugIn, Mixer *pMixer, bool)
{
    AiffWriter *pThis = static_cast<AiffWriter *>(pPlugIn);

    // No file open: just pass the samples along.
    if (!pThis->mFp)
        return BUFFERSTATUS_AVAILABLE;

    // StartHandler cleared the sample rate; the header gets the mixer's output rate.
    if (pThis->mSampleRate == 0)
        pThis->mSampleRate = static_cast<int>(pMixer->GetOutputSampleRate());

    SampleBuffer *pSrcSampleBuffer = pMixer->GetSrcSampleBuffer();

    // Scratch space for the worst case channel count.
    StackMemoryHandle stackMemoryHandle;
    pThis->GetSystem()->GetStackAllocator()->Alloc(&stackMemoryHandle, kMaxChannels * MIXER_FRAME_SIZE * sizeof(short));
    short *pTempInterleaveBuffer = static_cast<short *>(stackMemoryHandle.pMem);

    for (unsigned int channel = 0; channel < static_cast<unsigned int>(pThis->GetInputChannels()); ++channel)
    {
        float *pSrc = pSrcSampleBuffer->LockChannel(channel);

        for (int sample = 0; sample < MIXER_FRAME_SIZE; ++sample)
        {
            float tempFloat = pSrc[sample];

            // Hard clip.
            if (tempFloat > 1.0f)
                tempFloat = 1.0f;
            else if (tempFloat < -1.0f)
                tempFloat = -1.0f;

            short temp = static_cast<short>(tempFloat * 32767.0f);
            ENDIAN::PutUB(pTempInterleaveBuffer[sample * pThis->GetInputChannels() + channel], temp);
        }

        pSrcSampleBuffer->UnlockChannel(channel);
    }

    MemCpy(pThis->mpBuf, pTempInterleaveBuffer, 2 * MIXER_FRAME_SIZE * pThis->GetInputChannels());

    pThis->GetSystem()->GetStackAllocator()->Free(&stackMemoryHandle);

    // Tell the timer client a frame is ready, so it writes it instead of silence.
    pThis->mBufAvailable = 1;

    return BUFFERSTATUS_AVAILABLE;
}

} // namespace core
} // namespace audio
} // namespace rw
