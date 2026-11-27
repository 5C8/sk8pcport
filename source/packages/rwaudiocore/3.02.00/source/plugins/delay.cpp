// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Delay: the delay plug-in's descriptions, creation, release and the timer client that grows its
/// delay line (the processing is in delayprocess.cpp, the tool-side description in delaytoolside.cpp).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj),
/// so the definition order follows the rwaudiocore 4.04.00 line numbers of the Skate 2 PDB, and the names of the
/// locals are reconstructions. The descriptions are the binary's data (BB_runtime.rwaudiocore.obj .data).

#include <stddef.h>
#include "rw/audio/core/plugins/delay.h"
#include "rw/audio/core/pluginregistry.h"
#include "rw/audio/core/system.h"

namespace rw {
namespace audio {
namespace core {

/// Channel configurations: any standard input, the same number of output channels.
ChannelMapPair Delay::sChannelMaps[] =
{
    { CHANNELMAPVALUE_STANDARD, CHANNELMAPVALUE_SAMEASINPUT },
    { CHANNELMAPVALUE_TERMINATOR, CHANNELMAPVALUE_TERMINATOR }
};

/// Run-time descriptions of the constructor parameter (maxDelaySeconds) and the two attributes. The tool-side
/// pointers are filled in by GetPlugInDescToolSide.
ParameterDescRunTime Delay::sParameterDescRunTime[] =
{
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 0.0, 20.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 0.0, 20.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, -0.99, 0.99, NULL }
};

/// Run-time description of the plug-in type.
PlugInDescRunTime Delay::sPlugInDescRunTime =
{
    "Delay",
    Delay::GetSize,
    Delay::CreateInstance,
    NULL,                   // no pre-process
    Delay::Process,
    Delay::sChannelMaps,
    Delay::sParameterDescRunTime,
    NULL,                   // no events
    NULL,                   // set by GetPlugInDescToolSide
    NULL,
    Delay::GUID,
    PLUGINTYPE_STANDARD,
    1,                      // constructor parameters
    ATTRIBUTE_MAX,
    0,                      // events
    0,
    0,
    0
};

/**
  \brief Gives the run-time description of the plug-in type (for PlugInRegistry::RegisterPlugIn).
  \return  The description.
*/
// 0x8315C948
PlugInDescRunTime *Delay::GetPlugInDescRunTime()
{
    return &sPlugInDescRunTime;
}

/**
  \brief Constructs a delay plug-in: no delay and no feedback, a delay line long enough for the maximum delay
         (ConstructorParams::maxDelaySeconds, 0 when not given), and the timer client that grows the line.
  \param pPlugIn             The plug-in's memory.
  \param pConstructorParams  A ConstructorParams, or NULL.
  \return                    False when the delay line cannot be allocated.
*/
// 0x83193308
bool Delay::CreateInstance(PlugIn *pPlugIn, void *pConstructorParams)
{
    Delay *pThis = static_cast<Delay *>(pPlugIn);
    Initialize(pThis, offsetof(Delay, mAttribute));

    pThis->mAttribute[ATTRIBUTE_SETDELAYTIME].f32 = 0.0f;
    pThis->mAttribute[ATTRIBUTE_SETFEEDBACK].f32 = 0.0f;
    pThis->mFilterState = FILTERSTATE_OFF;
    pThis->mSampleRate = System::GetInstance()->GetSampleRate();
    pThis->mMaxDelaySeconds = 0.0f;
    if (pConstructorParams)
    {
        pThis->mMaxDelaySeconds = static_cast<ConstructorParams *>(pConstructorParams)->maxDelaySeconds;
    }

    bool success = pThis->mDelayLine.Init(pThis->GetInputChannels(),
                                          static_cast<int>(pThis->mMaxDelaySeconds * pThis->mSampleRate),
                                          pThis->mDelayFilter.GetReadLength());
    if (success)
    {
        pThis->mTimerClient.SetContext(pThis);
        pThis->mTimerClient.SetCallback(RwacTimerClient);
        System::GetInstance()->AddTimerClient(&pThis->mTimerClient, TimerClient::STAGE_BEFORE_PROCESS);
    }
    return success;
}

/**
  \brief Releases the plug-in: frees the delay line and removes the timer client.
*/
// 0x83181AD0
void Delay::ReleaseEvent()
{
    mDelayLine.Release();
    System::GetInstance()->RemoveTimerClient(&mTimerClient);
}

/**
  \brief Timer client: raises the maximum delay to the delay time attribute, follows a change of the system's
         sample rate (turning the filter off until Process sets it up again) and grows the delay line when the
         maximum delay no longer fits. Runs outside the mixer, so Process never allocates.
  \param pContext  The plug-in.
*/
// 0x83172FF0
void Delay::RwacTimerClient(void *pContext, float)
{
    Delay *pThis = static_cast<Delay *>(pContext);

    if (pThis->mMaxDelaySeconds < pThis->mAttribute[ATTRIBUTE_SETDELAYTIME].f32)
    {
        pThis->mMaxDelaySeconds = pThis->mAttribute[ATTRIBUTE_SETDELAYTIME].f32;
    }

    float sampleRate = System::GetInstance()->GetSampleRate();
    if (sampleRate != pThis->mSampleRate)
    {
        pThis->mSampleRate = sampleRate;
        pThis->mFilterState = FILTERSTATE_OFF;
    }

    int maxDelaySamples = static_cast<int>(pThis->mMaxDelaySeconds * pThis->mSampleRate);
    if (pThis->mDelayLine.GetMaxDelaySamples() < maxDelaySamples)
    {
        pThis->mDelayLine.Resize(maxDelaySamples);
    }
}

} // namespace core
} // namespace audio
} // namespace rw
