// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Voice: creating a voice and its chain of plug-ins in one allocation, adding it to the system's
/// active voice list (ordered by processing stage) on the mixer thread, and releasing or expelling it.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj),
/// so the definition order follows the rwaudiocore 4.04.00 line numbers of the Skate 2 PDB and the Skate It DWARF
/// where they exist and the binary's emission runs otherwise, and the names of locals are reconstructions.

#include <string.h>
#include "rw/audio/core/voice.h"
#include "rw/audio/core/plugin.h"
#include "rw/audio/core/system.h"
#include "ibase.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Creates a voice with a chain of plug-ins. The voice, its plug-in pointers, the plug-ins' location
         descriptors and the plug-ins share one allocation; the voice joins the active voice list when the mixer
         thread runs the command this queues.
  \param processingStage  The voice's processing stage (the active voice list is sorted by it).
  \param numPlugIns       Number of plug-ins.
  \param pPlugInConfigs   One configuration per plug-in, in chain order.
  \param pPlugInPtrs      Receives the voice's plug-in pointer array.
  \param pSystem          The audio system.
  \return                 The voice, or 0 when the allocation or a plug-in's construction failed.
*/
// 0x8317F198
Voice *Voice::CreateInstance(int processingStage, int numPlugIns, PlugInConfig *pPlugInConfigs, PlugIn ***pPlugInPtrs,
                             System *pSystem)
{
    // The voice ends in a one-entry plug-in pointer array that extends to numPlugIns entries.
    unsigned int plugInPtrsSize = (numPlugIns - 1) * sizeof(PlugIn *);
    unsigned int size = sizeof(Voice) + plugInPtrsSize;
    LinearAllocAddSize(size, numPlugIns * sizeof(PlugInLocationDesc), 8);
    for (int i = 0; i < numPlugIns; ++i)
        LinearAllocAddSize(size, pPlugInConfigs[i].plugInHandle->GetSize(&pPlugInConfigs[i]), 16);

    Voice *pVoice;
    pSystem->New2(&pVoice, 0, size);
    if (!pVoice)
        return 0;

    pVoice->mSize = size;
    for (int i = 0; i < numPlugIns; ++i)
        pVoice->mpPlugIns[i] = 0;
    pVoice->mpSystem = pSystem;
    pVoice->mNumPlugIns = static_cast<unsigned char>(numPlugIns);
    pVoice->mState = STATE_ACTIVE;
    pVoice->mProcessingStage = static_cast<unsigned char>(processingStage);
    pVoice->mPitch = 1.0f;
    pVoice->mDecaySamples = 0.0f;
    pVoice->mDecayEatenSamples = 0.0f;
    pVoice->mExpelAfterDecaySamples = 0.0f;
    pVoice->mCreationTimeStamp = pSystem->GetCommandTimeStamp();
    pVoice->mPriority = 100.0f;
    pVoice->mDiscontinuityPlugIn = 0;
    pVoice->mCpuCycles = 0;
    pVoice->mCpuCycleAverager.OverRide(51200.0f);   // 800 cycles after the CPU_CLOCK_MULTIPLIER scaling
    pVoice->mInputPlugInStartPoint = 0xFF;          // none until an input plug-in is found below

    unsigned int cursor = reinterpret_cast<unsigned int>(pVoice) + sizeof(Voice) + plugInPtrsSize;
    LinearAlloc(pVoice->mpPlugInLocationDescs, cursor, numPlugIns * sizeof(PlugInLocationDesc), 8);

    // Each plug-in takes the previous one's output channels as its input channels.
    unsigned char inputChannels = 0;
    for (int i = 0; i < numPlugIns; ++i)
    {
        PlugInConfig *pPlugInConfig = &pPlugInConfigs[i];
        PlugInDescRunTime *pPlugInDescRunTime = pPlugInConfig->plugInHandle;
        PlugInLocationDesc *pPlugInLocationDesc = &pVoice->mpPlugInLocationDescs[i];

        if (pPlugInDescRunTime->plugInType <= PLUGINTYPE_INPUT_PROCESS)
            pVoice->mInputPlugInStartPoint = static_cast<unsigned char>(i);

        unsigned short instanceSize = static_cast<unsigned short>(pPlugInDescRunTime->GetSize(pPlugInConfig));
        void *pPlugInMemory;
        LinearAlloc(pPlugInMemory, cursor, instanceSize, 16);
        pPlugInLocationDesc->instanceSize = instanceSize;

        PlugIn *pPlugIn = PlugIn::CreateInstance(pPlugInMemory, pVoice, pPlugInDescRunTime, pPlugInConfig, inputChannels);
        pVoice->mpPlugIns[i] = pPlugIn;
        if (!pPlugIn)
        {
            pVoice->ReleaseImmediate(true);
            return 0;
        }

        pPlugInLocationDesc->pProcess = pPlugInDescRunTime->pProcess;
        pPlugInLocationDesc->pPreProcess = pPlugInDescRunTime->pPreProcess;
        inputChannels = pPlugInConfig->outputChannels;
    }

    *pPlugInPtrs = pVoice->mpPlugIns;
    pSystem->SetHandler(CreateInstanceHandler, pVoice);
    return pVoice;
}

/**
  \brief Releases the voice: queues a command, the mixer thread releases it (ReleaseImmediate).
*/
// 0x8317F478
void Voice::Release()
{
    mpSystem->SetHandler(ReleaseHandler, this);
}

/**
  \brief Releases the plug-ins, takes the voice out of the active (or expelled) voice list and frees it.
  \param failedCreation  True when CreateInstance failed: the voice was never added to a list.
*/
// 0x8316E6B0
void Voice::ReleaseImmediate(bool failedCreation)
{
    for (int i = 0; i < mNumPlugIns; ++i)
    {
        if (mpPlugIns[i])
        {
            mpPlugIns[i]->ReleaseEvent();
            mpPlugIns[i]->~PlugIn();
        }
    }

    if (!failedCreation && !RemoveActiveVoice())
        mpSystem->mExpelledVoiceList.Remove(&mExpelNode);

    mpSystem->Delete(this);
}

/**
  \brief Sets the voice's priority: queues a command, the mixer thread applies it.
  \param priority  The new priority.
*/
// 0x8317F4A8
void Voice::SetPriority(float priority)
{
    SetPriorityCommand *pCommand = static_cast<SetPriorityCommand *>(mpSystem->GetCommandSlot(sizeof(SetPriorityCommand)));

    pCommand->handler = SetPriorityHandler;
    pCommand->pObject = this;
    pCommand->priority = priority;
}

/**
  \brief Sum of the latencies of the plug-ins after the first one.
  \return  The latency in samples.
*/
// 0x831488D0
float Voice::GetLatencyInSamples()
{
    float latency = 0.0f;
    for (int i = 1; i < mNumPlugIns; ++i)
        latency += mpPlugIns[i]->mLatencyInSamples;
    return latency;
}

/**
  \brief Latency of the voice's plug-in chain.
  \return  The latency in seconds.
*/
// 0x83148980
float Voice::GetLatency()
{
    return GetLatencyInSamples() / mpSystem->GetSampleRate();
}

/**
  \brief Time the voice's plug-ins need to decay after it is released.
  \return  The decay time in seconds.
*/
// 0x831489B0
float Voice::GetDecayTime()
{
    return mDecaySamples / mpSystem->GetSampleRate();
}

/**
  \brief Expels the voice at once: clears its CPU cost, takes it out of the active voice list and puts it on the
         expelled voice list. Does nothing when it is already expelled.
*/
// 0x8317F4D8
void Voice::ExpelImmediate()
{
    if (mState != STATE_EXPELLED)
    {
        mCpuCycleAverager.OverRide(0.0f);
        mState = STATE_EXPELLED;
        RemoveActiveVoice();
        mpSystem->mExpelledVoiceList.Push(&mExpelNode);
    }
}

/**
  \brief Moves the voice from the active voice list to the expelled voice list.
*/
// 0x8316E7B0
void Voice::ExpelHandler()
{
    RemoveActiveVoice();
    mpSystem->mExpelledVoiceList.Push(&mExpelNode);
}

/**
  \brief Starts expelling an active voice: it stays active until its plug-ins' decay has played.
*/
// 0x831489C8
void Voice::ExpelAfterDecay()
{
    if (mState == STATE_ACTIVE)
    {
        mExpelAfterDecaySamples = mDecaySamples;
        mState = STATE_EXPELLING;
    }
}

/**
  \brief Command handler of CreateInstance, run by the mixer thread: inserts the voice into the system's active
         voice list after the voices of lower processing stages, growing the list by 32 entries when it is full.
         When the list cannot grow, the voice is expelled at once.
  \param pCom  The command.
  \return          Size of the command.
*/
// 0x831489E8
int Voice::CreateInstanceHandler(Command *pCom)
{
    Voice *pThis = static_cast<Voice *>(pCom->pObject);

    if (pThis->mpSystem->mNumActiveVoices >= pThis->mpSystem->mMaxActiveVoices)
    {
        // The list is full: grow it by 32 entries.
        int newMaxActiveVoices = static_cast<unsigned short>(pThis->mpSystem->mMaxActiveVoices) + 32;
        unsigned int oldSize = static_cast<unsigned short>(pThis->mpSystem->mMaxActiveVoices) * sizeof(VoiceListNode);
        VoiceListNode *pNewVoiceListNodes = static_cast<VoiceListNode *>(
            pThis->mpSystem->Alloc(newMaxActiveVoices * sizeof(VoiceListNode), "rw::audio::core::System::mpVoiceListNodes"));
        if (pNewVoiceListNodes)
        {
            MemCpy(pNewVoiceListNodes, pThis->mpSystem->mpVoiceListNodes, oldSize);
            pThis->mpSystem->Free(pThis->mpSystem->mpVoiceListNodes);
            pThis->mpSystem->mpVoiceListNodes = pNewVoiceListNodes;
            pThis->mpSystem->mMaxActiveVoices = static_cast<unsigned short>(newMaxActiveVoices);
        }
        else
        {
            // The list cannot grow: the voice is expelled at once.
            pThis->mState = STATE_EXPELLED;
            pThis->mpSystem->mExpelledVoiceList.Push(&pThis->mExpelNode);
            return sizeof(Command);
        }
    }

    int index;
    for (index = 0; index < pThis->mpSystem->mNumActiveVoices; ++index)
    {
        if (pThis->mProcessingStage <= pThis->mpSystem->mpVoiceListNodes[index].pVoice->mProcessingStage)
            break;
    }

    memmove(&pThis->mpSystem->mpVoiceListNodes[index + 1], &pThis->mpSystem->mpVoiceListNodes[index],
            (pThis->mpSystem->mNumActiveVoices - index) * sizeof(VoiceListNode));
    pThis->mpSystem->mpVoiceListNodes[index].pVoice = pThis;
    pThis->mpSystem->mpVoiceListNodes[index].size = pThis->mSize;
    ++pThis->mpSystem->mNumActiveVoices;
    return sizeof(Command);
}

/**
  \brief Command handler of Release, run by the mixer thread.
  \param pCom  The command.
  \return          Size of the command.
*/
// 0x8316E808
int Voice::ReleaseHandler(Command *pCom)
{
    static_cast<Voice *>(pCom->pObject)->ReleaseImmediate(false);
    return sizeof(Command);
}

/**
  \brief Command handler of SetPriority, run by the mixer thread.
  \param pCommand  The SetPriorityCommand.
  \return          Size of the command.
*/
// 0x8316E838
int Voice::SetPriorityHandler(Command *pCommand)
{
    Voice *pThis;
    SetPriorityCommand *pSetPriorityCommand;
    System::HandlerGetThis(pCommand, &pThis, &pSetPriorityCommand);

    pThis->mPriority = pSetPriorityCommand->priority;
    return sizeof(SetPriorityCommand);
}

/**
  \brief Takes the voice out of the system's active voice list.
  \return  True when it was in the list.
*/
// 0x83148B70
bool Voice::RemoveActiveVoice()
{
    for (int i = 0; i < mpSystem->mNumActiveVoices; ++i)
    {
        if (mpSystem->mpVoiceListNodes[i].pVoice == this)
        {
            --mpSystem->mNumActiveVoices;
            memmove(&mpSystem->mpVoiceListNodes[i], &mpSystem->mpVoiceListNodes[i + 1],
                    (mpSystem->mNumActiveVoices - i) * sizeof(VoiceListNode));
            return true;
        }
    }
    return false;
}

} // namespace core
} // namespace audio
} // namespace rw
