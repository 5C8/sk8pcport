// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Mixer: runs every voice's plug-in chain for one mixer frame. Input plug-ins (sources, rechannel,
/// resample) are pulled until they produce a whole frame; standard plug-ins then process it in place. A source that
/// runs dry has its voice's decay flushed with silence before the voice stops producing.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name and the order of the definitions follow the Skate 2 PDB and Skate It (mixer.cpp: constructor line
/// 114, LoadPlugIn 336, HandleBufferStatusUnavailable 359, ProcessInputPlugIns 408, Execute 765; the Skate 2 names
/// of the constructor's static gStackMemory and of the locals); EAAudioCore's later mixer.cpp gives the structure
/// and comments (3.02 has no plug-in modules, bypass, solo or SPU paths, and keeps its buffers in statics).

#include "rw/audio/core/mixer.h"
#include "rw/audio/core/plugin.h"
#include "rw/audio/core/samplebuffer.h"
#include "rw/audio/core/stackallocator.h"
#include "rw/audio/core/system.h"
#include "rw/audio/core/voice.h"
#include "rw/audio/core/private/pbase.h"
#include "ibase.h"

namespace rw {
namespace audio {
namespace core {

/// Channels of each mixer frame buffer (MAX_ROUTE_CHANNELS in the 2.11.00 reference).
enum
{
    MIXER_MAX_CHANNELS = 64
};

/// Bytes of the system's scratch stack (StackAllocator), which the mixer sets up.
enum
{
    MIXER_STACK_SIZE = 22 * 1024
};

/// Memory of the mixer's three SampleBuffer objects (each over one of Mixer::mBuffer's frames).
// 0x845A1BF0
char gMemForSampleBufferInstances[3][276];

/**
  \brief Constructs the mixer with an empty source format, and points the system's stack allocator at the mixer's
         static scratch memory.
*/
// 0x8316D508
Mixer::Mixer()
{
    static char gStackMemory[MIXER_STACK_SIZE];

    mMixerCpuCycles = 0;
    mSrcNumChannels = 0;
    mSrcNumSamples = 0;
    mSrcSampleRate = 0.0f;

    System::GetInstance()->GetStackAllocator()->Init(&gStackMemory[0], &gStackMemory[MIXER_STACK_SIZE],
                                                     System::GetInstance());
}

/**
  \brief Gives the voice list node of a voice of this execution.
  \param voiceIndex  Index of the voice in the execution's list.
  \return            The node.
*/
// 0x831457E8
VoiceListNode *Mixer::GetNextVoiceListNode(int voiceIndex)
{
    return &mpMixerExecuteParams->pVoiceListNodes[voiceIndex];
}

/**
  \brief Gives the voice of a voice list node.
  \param pVoiceListNode  The node.
  \return                Its voice.
*/
// 0x83145808
Voice *Mixer::LoadVoice(VoiceListNode *pVoiceListNode)
{
    return pVoiceListNode->pVoice;
}

/**
  \brief Writes a voice back to its list node (nothing to do: the voice is processed in place).
  \param pVoiceListNode  The node.
*/
// 0x83145810
void Mixer::SaveVoice(VoiceListNode *pVoiceListNode)
{
    (void)pVoiceListNode;
}

/**
  \brief Gives the process functions of a plug-in.
  \param pPlugInLocationDesc  The plug-in's location descriptor.
  \param pPlugIn              The plug-in (unused).
  \param ppPreProcessFn       Receives the pre-process function, if not NULL.
  \param ppProcessFn          Receives the process function, if not NULL.
  \param pSpuCodeAddr         SPU code address (unused on this platform).
*/
// 0x83145818
void Mixer::LoadPlugIn(PlugInLocationDesc *pPlugInLocationDesc, PlugIn *pPlugIn,
                       int (**ppPreProcessFn)(PlugIn *, Mixer *, bool, int),
                       BufferStatus (**ppProcessFn)(PlugIn *, Mixer *, bool), unsigned int *pSpuCodeAddr)
{
    (void)pPlugIn;
    (void)pSpuCodeAddr;

    if (ppProcessFn)
        *ppProcessFn = pPlugInLocationDesc->pProcess;
    if (ppPreProcessFn)
        *ppPreProcessFn = pPlugInLocationDesc->pPreProcess;
}

/**
  \brief Handles a source plug-in that produced nothing: while the voice's decay is not flushed yet, eats
         numSamples of it and turns the frame into silence, so the downstream plug-ins flush their histories.
  \param pVoice      The voice.
  \param pPlugIn     The source plug-in.
  \param numSamples  Samples the source was asked for.
  \return            BUFFERSTATUS_AVAILABLE with a silent source buffer, or BUFFERSTATUS_UNAVAILABLE once the decay is
                     flushed.
*/
// 0x83145840
BufferStatus Mixer::HandleBufferStatusUnavailable(Voice *pVoice, PlugIn *pPlugIn, int numSamples)
{
    // The decay time could change during the decay due to an attribute change.
    // If it increases, also increase mExpelAfterDecaySamples.
    if (pVoice->mExpelAfterDecaySamples < pVoice->GetDecayInSamples())
        pVoice->mExpelAfterDecaySamples = pVoice->GetDecayInSamples();

    if (pVoice->mDecayEatenSamples >= pVoice->mExpelAfterDecaySamples)
    {
        // Only break out of voice processing if all latency has been eaten on the source plugin.
        // As only source plugins can cause a discontinuity, it is always set to index 0.
        pVoice->mDiscontinuityPlugIn = 0;
        return BUFFERSTATUS_UNAVAILABLE;
    }

    // Eat the latency and change back to available.
    pVoice->mDecayEatenSamples += static_cast<float>(numSamples);

    // Create a silent buffer in order to continue processing decay.
    SampleBuffer *pSrcSampleBuffer = GetSrcSampleBuffer();

    for (unsigned int i = 0; i < static_cast<unsigned int>(pPlugIn->GetOutputChannels()); i++)
    {
        float *pSrc = pSrcSampleBuffer->LockChannel(i);
        MemSet(pSrc, 0, numSamples * sizeof(float));
        pSrcSampleBuffer->UnlockChannel(i);
    }

    SetSrcNumSamples(numSamples);

    return BUFFERSTATUS_AVAILABLE;
}

/**
  \brief Runs a voice's input plug-ins until they produce a whole mixer frame: pre-process up the chain tells the
         source how many samples to make, process down the chain makes them; partial output is collected in the
         third buffer. When the source stops producing, a partial frame is padded with silence.
  \param pPlugInLocationDesc  The voice's plug-in location descriptors.
  \param pVoiceListNode       The voice's list node (unused).
  \param pVoice               The voice.
  \return                     BUFFERSTATUS_AVAILABLE when the source buffer holds a frame.
*/
// 0x83145918
BufferStatus Mixer::ProcessInputPlugIns(PlugInLocationDesc *pPlugInLocationDesc, VoiceListNode *pVoiceListNode,
                                        Voice *pVoice)
{
    (void)pVoiceListNode;

    unsigned int samplesProduced = 0;
    int outputBufferNumChannels = 0;
    float outputBufferSampleRate = 0.0f;
    BufferStatus bufferStatus = BUFFERSTATUS_UNAVAILABLE;
    unsigned int profilerReset = 0;

    // Input plugins pull and produce any number of samples; they may produce fewer samples than asked for
    // (e.g. channel output configuration or sample rate changes), so loop until a full mixer frame is produced.
    while (samplesProduced < MIXER_FRAME_SIZE)
    {
        int samplesToRequest = static_cast<int>(MIXER_FRAME_SIZE - samplesProduced);

        // Used to wipe the correct number of samples to zero if the source returns BUFFERSTATUS_UNAVAILABLE.
        int sourcePlugInSamplesRequested = 0;

        SetPitch(1.0f);

        // Call pre-process up the chain to determine how many samples the true source plugin should produce.
        for (int plugInIndex = pVoice->mInputPlugInStartPoint; plugInIndex >= 0; --plugInIndex)
        {
            unsigned int startingCpuCycle = GetCpuCycle();

            PlugIn *pPlugIn = pVoice->mpPlugIns[plugInIndex];
            int (*pPreProcessFn)(PlugIn *, Mixer *, bool, int);
            LoadPlugIn(&pPlugInLocationDesc[plugInIndex], pPlugIn, &pPreProcessFn, 0, 0);

            // Store how many samples need to be wiped in case we get an UNAVAILABLE from the source plugin.
            sourcePlugInSamplesRequested = samplesToRequest;

            samplesToRequest = pPreProcessFn(pPlugIn, this, plugInIndex > pVoice->mDiscontinuityPlugIn,
                                             samplesToRequest);

            // No plugin may process more than a mixer frame: that is all the buffer space there is.
            if (samplesToRequest >= MIXER_FRAME_SIZE)
                samplesToRequest = MIXER_FRAME_SIZE;

            // First time through this loop, reset the CPU counter of each plugin.
            if (!profilerReset)
                pPlugIn->mCpuCycles = 0;

            pPlugIn->mCpuCycles += GetCpuCycle() - startingCpuCycle;
        }

        // After this, no more cycle counting resets will occur.
        profilerReset++;

        // Call process down the chain.
        for (int plugInIndex = 0; plugInIndex <= pVoice->mInputPlugInStartPoint; ++plugInIndex)
        {
            unsigned int startingCpuCycle = GetCpuCycle();

            PlugIn *pPlugIn = pVoice->mpPlugIns[plugInIndex];
            BufferStatus (*pProcessFn)(PlugIn *, Mixer *, bool);
            LoadPlugIn(&pPlugInLocationDesc[plugInIndex], pPlugIn, 0, &pProcessFn, 0);

            bufferStatus = pProcessFn(pPlugIn, this, plugInIndex > pVoice->mDiscontinuityPlugIn);

            if (bufferStatus == BUFFERSTATUS_UNAVAILABLE)
            {
                bufferStatus = HandleBufferStatusUnavailable(pVoice, pPlugIn, sourcePlugInSamplesRequested);

                // Break out if we really are UNAVAILABLE.
                if (bufferStatus == BUFFERSTATUS_UNAVAILABLE)
                {
                    pPlugIn->mCpuCycles += GetCpuCycle() - startingCpuCycle;
                    break;
                }
            }
            else
            {
                // If source buffer produced, reset decay flushed to zero.
                if (plugInIndex == 0)
                    pVoice->mDecayEatenSamples = 0.0f;
            }

            pPlugIn->mCpuCycles += GetCpuCycle() - startingCpuCycle;
        }

        if (bufferStatus == BUFFERSTATUS_AVAILABLE)
        {
            // Collect the output produced into the third buffer, which fills up over the iterations.
            int numChannels = GetSrcNumChannels();
            int numSamples = GetSrcNumSamples();

            if (numSamples)
            {
                SampleBuffer *pSrcSampleBuffer = GetSrcSampleBuffer();
                SampleBuffer *pDstSampleBuffer = mpSampleBuffer[2];

                for (unsigned int chan = 0; chan < static_cast<unsigned int>(numChannels); ++chan)
                {
                    float *pSrc = pSrcSampleBuffer->LockChannel(chan);
                    float *pDst = pDstSampleBuffer->LockChannel(chan);
                    MemCpy(pDst + samplesProduced, pSrc, numSamples * sizeof(float));
                    pSrcSampleBuffer->UnlockChannel(chan);
                    pDstSampleBuffer->UnlockChannel(chan);
                }

                // Note the format of the data at the end of the input plugins, to pad output in the right format
                // if the next bit of buffer cannot be produced.
                outputBufferNumChannels = numChannels;
                outputBufferSampleRate = GetSrcSampleRate();

                mCurrentMixTime += static_cast<float>(numSamples) / GetOutputSampleRate();
            }

            samplesProduced += numSamples;
        }
        else
        {
            if (samplesProduced)
            {
                SampleBuffer *pDstSampleBuffer = mpSampleBuffer[2];

                // There was some useful data, so pad with zeroes and mark it as available.
                for (unsigned int i = 0; i < static_cast<unsigned int>(outputBufferNumChannels); ++i)
                {
                    float *pDst = pDstSampleBuffer->LockChannel(i);
                    MemSet(pDst + samplesProduced, 0, (MIXER_FRAME_SIZE - samplesProduced) * sizeof(float));
                    pDstSampleBuffer->UnlockChannel(i);
                }

                SetSrcNumChannels(outputBufferNumChannels);
                SetSrcSampleRate(outputBufferSampleRate);

                // If we produced some data and padded it, indicate it is available.
                bufferStatus = BUFFERSTATUS_AVAILABLE;
            }

            // Force a break out of the loop once no data is available.
            samplesProduced = MIXER_FRAME_SIZE;
        }
    }

    // Copy the frame collected in the third buffer into the destination buffer and make it the source buffer.
    SampleBuffer *pDstSampleBuffer = GetDstSampleBuffer();
    SampleBuffer *pSrcSampleBuffer = mpSampleBuffer[2];

    for (unsigned int i = 0; i < static_cast<unsigned int>(GetSrcNumChannels()); i++)
    {
        float *pDst = pDstSampleBuffer->LockChannel(i);
        float *pSrc = pSrcSampleBuffer->LockChannel(i);

        MemCpy(pDst, pSrc, MIXER_FRAME_SIZE * sizeof(float));

        pSrcSampleBuffer->UnlockChannel(i);
        pDstSampleBuffer->UnlockChannel(i);
    }

    SwapBuffers();
    SetSrcNumSamples(MIXER_FRAME_SIZE);

    return bufferStatus;
}

/**
  \brief Mixes one frame: runs every voice of the execution through its plug-ins, timing each plug-in, each voice
         (into its CPU cycle average) and the whole mixer.
  \param pMixerExecuteParams  The voices to process, system time and output sample rate.
  \return                     The buffer status of the last voice processed (the mastering voice).
*/
// 0x8316D588
BufferStatus Mixer::Execute(MixerExecuteParams *pMixerExecuteParams)
{
    // Track how much CPU the entire mixer takes to process.
    unsigned int mixerStartingCpuCycle = GetCpuCycle();

    mpMixerExecuteParams = pMixerExecuteParams;

    for (unsigned int i = 0; i < 3; ++i)
    {
        mpSampleBuffer[i] = SampleBuffer::CreateInstance(MIXER_MAX_CHANNELS, MIXER_MAX_CHANNELS, MIXER_FRAME_SIZE,
                                                         gMemForSampleBufferInstances[i], mBuffer[i], mpSystem);
    }

    // If there are no voices to process, the frame is UNAVAILABLE. Otherwise the last voice decides, which is
    // always the mastering voice.
    BufferStatus bufferStatus = BUFFERSTATUS_UNAVAILABLE;

    for (int i = 0; i < mpMixerExecuteParams->numVoices; i++)
    {
        VoiceListNode *pVoiceListNode = GetNextVoiceListNode(i);

        // Time each voice; CpuLoadBalancer uses the average.
        unsigned int voiceStartingCpuCycle = GetCpuCycle();

        Voice *pVoice = LoadVoice(pVoiceListNode);

        int plugInIndex;
        PlugInLocationDesc *pPlugInLocationDesc = pVoice->mpPlugInLocationDescs;

        SetPitch(1.0f);

        // Process the input plugins first: they pull data and may iterate more than once to produce a complete
        // mixer frame.
        if (pVoice->mInputPlugInStartPoint < 255)
        {
            mCurrentMixTime = mpMixerExecuteParams->systemTime;

            bufferStatus = ProcessInputPlugIns(pPlugInLocationDesc, pVoiceListNode, pVoice);
            plugInIndex = pVoice->mInputPlugInStartPoint + 1;
        }
        else
        {
            // A standard voice (Snd9, SubMix) starts at 0 and is assumed available.
            plugInIndex = 0;
            bufferStatus = BUFFERSTATUS_AVAILABLE;
        }

        // Reset the clock for the standard plugins.
        mCurrentMixTime = mpMixerExecuteParams->systemTime;

        if (bufferStatus == BUFFERSTATUS_AVAILABLE)
        {
            for (; plugInIndex < pVoice->mNumPlugIns; plugInIndex++)
            {
                unsigned int startingCpuCycle = GetCpuCycle();

                PlugIn *pPlugIn = pVoice->mpPlugIns[plugInIndex];
                BufferStatus (*pProcessFn)(PlugIn *, Mixer *, bool);
                LoadPlugIn(&pPlugInLocationDesc[plugInIndex], pPlugIn, 0, &pProcessFn, 0);

                // The third parameter tells whether the plugin's processing was skipped the previous time.
                bufferStatus = pProcessFn(pPlugIn, this, plugInIndex > pVoice->mDiscontinuityPlugIn);

                // A plugin that produces nothing (normally the source, out of data) skips the rest of the voice,
                // once the voice's decay has been flushed with silence.
                if (bufferStatus == BUFFERSTATUS_UNAVAILABLE)
                {
                    bufferStatus = HandleBufferStatusUnavailable(pVoice, pPlugIn, MIXER_FRAME_SIZE);

                    // Break out if we really are UNAVAILABLE.
                    if (bufferStatus == BUFFERSTATUS_UNAVAILABLE)
                        break;
                }
                else
                {
                    // If source buffer produced, reset decay flushed to zero.
                    if (plugInIndex == 0)
                        pVoice->mDecayEatenSamples = 0.0f;
                }

                pPlugIn->mCpuCycles = GetCpuCycle() - startingCpuCycle;
            }

            if (bufferStatus == BUFFERSTATUS_AVAILABLE)
            {
                // Reset discontinuity to end of plugins if we produced data.
                pVoice->mDiscontinuityPlugIn = pVoice->mNumPlugIns;
            }
        }

        // Voice CPU usage and its running average.
        pVoice->mCpuCycles = GetCpuCycle() - voiceStartingCpuCycle;
        pVoice->mCpuCycleAverager.Average(static_cast<float>(pVoice->mCpuCycles));
    }

    mMixerCpuCycles = GetCpuCycle() - mixerStartingCpuCycle;

    return bufferStatus;
}

} // namespace core
} // namespace audio
} // namespace rw
