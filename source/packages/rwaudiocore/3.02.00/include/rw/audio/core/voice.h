// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Voice, a chain of plug-ins (a source and its effects) that the mixer processes as one unit.

#ifndef RW_AUDIO_CORE_VOICE_H
#define RW_AUDIO_CORE_VOICE_H

#if defined _MSC_VER
    #pragma once
#endif

// linklist.h and pbase.h directly: when packetplayer.h is included first, it reaches this header through
// plugin.h before its own includes of them.
#include "rw/audio/core/private/linklist.h"
#include "rw/audio/core/private/pbase.h"
#include "rw/audio/core/plugins/packetplayer.h"

namespace rw {
namespace audio {
namespace core {

class PlugIn;
class System;
struct PlugInConfig;
struct PlugInLocationDesc;

/// A voice: the plug-in instances of one sound chain, allocated as one block behind the object
/// (mpPlugIns runs past the end of the class), with its priority, CPU cost estimate, latency and
/// decay. Created and released through commands to the mixer thread; when released it is expelled
/// either at once or after the decay tail of its plug-ins has played out.
class Voice
{
public:
    /// How Release removes the voice: after the plug-ins' decay has played, or at once.
    enum ExpelType
    {
        EXPELTYPE_AFTERDECAY = -1,
        EXPELTYPE_IMMEDIATE = 0,
    };

    /// Life cycle of a voice (mState).
    enum State
    {
        STATE_ACTIVE = 0,
        STATE_EXPELLING = 1,
        STATE_EXPELLED = 2,
    };

    /// Command that sets a voice's priority on the mixer thread.
    struct SetPriorityCommand : public Command
    {
        float priority;
    };

private:
    friend class PlugIn;
    friend class System;
    friend class CpuLoadBalancer;
    friend class Mixer;

    CpuCycleAverager mCpuCycleAverager;
    System *mpSystem;
    PlugInLocationDesc *mpPlugInLocationDescs;
    ListDNode mExpelNode;
    float mPitch;
    float mDecaySamples;
    float mDecayEatenSamples;
    float mExpelAfterDecaySamples;
    unsigned int mCreationTimeStamp;
    float mPriority;
    unsigned int mCpuCycles;
    unsigned int mSize;
    unsigned char mNumPlugIns;
    unsigned char mDiscontinuityPlugIn;
    unsigned char mInputPlugInStartPoint;
    unsigned char mState;
    unsigned char mProcessingStage;
    PlugIn *mpPlugIns[1];

public:
    static Voice *CreateInstance(int processingStage, int numPlugIns, PlugInConfig *pPlugInConfigs, PlugIn ***pPlugInPtrs, System *pSystem);

    void Release();

    void SetPriority(float priority);

    // 0x83127B78
    float GetPriority()
    {
        return mPriority;
    }

    // 0x828BD920
    bool IsExpelled()
    {
        return mState == STATE_EXPELLED;
    }

    float GetLatency();

    float GetDecayTime();

    float GetCpu();

    System *GetSystem();

    int GetProcessingStage();

    /**
      \brief Raises the voice's CPU cost to an estimate when the measured average is lower (a new voice has no
             measurement yet).
      \param estimatedCycles  Estimated CPU cycles per mixer frame.
    */
    // 0x83127B80
    void ProvideCpuEstimate(float estimatedCycles)
    {
        if (mCpuCycleAverager.GetAverage() < estimatedCycles)
            mCpuCycleAverager.OverRide(estimatedCycles);
    }

    void ReleaseImmediate(bool failedCreation);

private:
    void ExpelImmediate();

    void ExpelAfterDecay();

    void ExpelHandler();

    float GetLatencyInSamples();

    // 0x83127BB8
    float GetDecayInSamples()
    {
        return mDecaySamples;
    }

    // 0x83127BC0
    void AdjustDecaySamples(float decay)
    {
        mDecaySamples += decay;
    }

    static int CreateInstanceHandler(Command *pCommand);

    static int ReleaseHandler(Command *pCommand);

    static int SetPriorityHandler(Command *pCommand);

    bool RemoveActiveVoice();
};

// PlugIn members that work on the plug-in's voice. The 2.11.00 reference defines them in the PlugIn class
// (its plugin.h includes voice.h first); here plugin.h and voice.h include each other, so they follow the
// Voice class, where both classes are complete.

/// Expels the plug-in's voice once its decay tail has played out.
// 0x83164B08
inline void PlugIn::ExpelAfterDecay()
{
    mpVoice->ExpelAfterDecay();
}

/**
  \brief Sets the plug-in's decay (its tail after the input stops) and moves the voice's total decay by
         the difference.
  \param decay  The plug-in's decay in samples.
*/
// 0x83164B30
inline void PlugIn::SetDecay(float decay)
{
    GetVoice()->AdjustDecaySamples(decay - mDecaySamples);
    mDecaySamples = decay;
}

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_VOICE_H
