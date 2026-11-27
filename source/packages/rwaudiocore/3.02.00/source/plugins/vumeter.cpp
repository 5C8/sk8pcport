// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::VuMeter: the VU meter plug-in's run-time description, creation, release, reset event and the
/// timer client that expires the running levels (the measuring is in vumeterprocess.cpp, the tool-side description
/// in vumetertoolside.cpp).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// the file name and the functions' order come from the Skate 2 PDB and the Skate It DWARF (rwaudiocore 4.04.00,
/// vumeter.cpp:303-422); the newer EAAudioCore VuMeter is a different (history window) design. The descriptions are
/// the binary's data (.data 0x8447C608-0x8447C87F); sEventDescRunTime is all zero, so it is in .bss (0x845A4BB8).

#include <stddef.h>
#include "rw/audio/core/plugins/vumeter.h"
#include "rw/audio/core/pluginregistry.h"
#include "rw/audio/core/system.h"

namespace rw {
namespace audio {
namespace core {

/// Channel configurations: any standard input, the same number of output channels.
ChannelMapPair VuMeter::sChannelMaps[] =
{
    { CHANNELMAPVALUE_STANDARD, CHANNELMAPVALUE_SAMEASINPUT },
    { CHANNELMAPVALUE_TERMINATOR, CHANNELMAPVALUE_TERMINATOR }
};

/// Run-time description of the plug-in type.
PlugInDescRunTime VuMeter::sPlugInDescRunTime =
{
    "VuMeter",
    VuMeter::GetSize,
    VuMeter::CreateInstance,
    NULL,                   // no pre-process
    VuMeter::Process,
    VuMeter::sChannelMaps,
    VuMeter::sParameterDescRunTime,
    VuMeter::sEventDescRunTime,
    NULL,                   // set by GetPlugInDescToolSide
    NULL,
    VuMeter::GUID,
    PLUGINTYPE_STANDARD,
    0,                      // constructor parameters
    ATTRIBUTE_MAX,
    1,                      // events
    0,
    0,
    0
};

/// Run-time descriptions of the attributes (outputs: RMS, peak and largest peak of each speaker).
ParameterDescRunTime VuMeter::sParameterDescRunTime[] =
{
    { PARAMETERDIRECTION_OUTPUT, PARAMETERTYPE_FLOAT32, 0.0, 100000.0, NULL },
    { PARAMETERDIRECTION_OUTPUT, PARAMETERTYPE_FLOAT32, 0.0, 100000.0, NULL },
    { PARAMETERDIRECTION_OUTPUT, PARAMETERTYPE_FLOAT32, 0.0, 100000.0, NULL },
    { PARAMETERDIRECTION_OUTPUT, PARAMETERTYPE_FLOAT32, 0.0, 100000.0, NULL },
    { PARAMETERDIRECTION_OUTPUT, PARAMETERTYPE_FLOAT32, 0.0, 100000.0, NULL },
    { PARAMETERDIRECTION_OUTPUT, PARAMETERTYPE_FLOAT32, 0.0, 100000.0, NULL },
    { PARAMETERDIRECTION_OUTPUT, PARAMETERTYPE_FLOAT32, 0.0, 100000.0, NULL },
    { PARAMETERDIRECTION_OUTPUT, PARAMETERTYPE_FLOAT32, 0.0, 100000.0, NULL },
    { PARAMETERDIRECTION_OUTPUT, PARAMETERTYPE_FLOAT32, 0.0, 100000.0, NULL },
    { PARAMETERDIRECTION_OUTPUT, PARAMETERTYPE_FLOAT32, 0.0, 100000.0, NULL },
    { PARAMETERDIRECTION_OUTPUT, PARAMETERTYPE_FLOAT32, 0.0, 100000.0, NULL },
    { PARAMETERDIRECTION_OUTPUT, PARAMETERTYPE_FLOAT32, 0.0, 100000.0, NULL },
    { PARAMETERDIRECTION_OUTPUT, PARAMETERTYPE_FLOAT32, 0.0, 100000.0, NULL },
    { PARAMETERDIRECTION_OUTPUT, PARAMETERTYPE_FLOAT32, 0.0, 100000.0, NULL },
    { PARAMETERDIRECTION_OUTPUT, PARAMETERTYPE_FLOAT32, 0.0, 100000.0, NULL },
    { PARAMETERDIRECTION_OUTPUT, PARAMETERTYPE_FLOAT32, 0.0, 100000.0, NULL },
    { PARAMETERDIRECTION_OUTPUT, PARAMETERTYPE_FLOAT32, 0.0, 100000.0, NULL },
    { PARAMETERDIRECTION_OUTPUT, PARAMETERTYPE_FLOAT32, 0.0, 100000.0, NULL }
};

/// Run-time description of the event: EVENT_RESET (no parameters).
EventDescRunTime VuMeter::sEventDescRunTime[] =
{
    { 0, NULL }
};

/**
  \brief Gives the run-time description of the plug-in type (for PlugInRegistry::RegisterPlugIn).
  \return  The description.
*/
// 0x83163390
PlugInDescRunTime *VuMeter::GetPlugInDescRunTime()
{
    return &sPlugInDescRunTime;
}

/**
  \brief Clears every attribute and level (the data being collected for the current block is kept).
*/
// 0x831633A0
void VuMeter::ResetFunc()
{
    for (int i = 0; i < ATTRIBUTE_MAX; i++)
        mAttribute[i].f32 = 0.0f;

    mMaxPeakLevel[0] = mPeakLevel[0] = mRMSLevel[0] = 0.0f;
    mMaxPeakLevel[1] = mPeakLevel[1] = mRMSLevel[1] = 0.0f;
    mMaxPeakLevel[2] = mPeakLevel[2] = mRMSLevel[2] = 0.0f;
    mMaxPeakLevel[3] = mPeakLevel[3] = mRMSLevel[3] = 0.0f;
    mMaxPeakLevel[4] = mPeakLevel[4] = mRMSLevel[4] = 0.0f;
    mMaxPeakLevel[5] = mPeakLevel[5] = mRMSLevel[5] = 0.0f;
}

/**
  \brief Clears the running RMS and peak attributes (the largest peaks stay).
*/
// 0x83163410
void VuMeter::ResetNonMaxAttributes()
{
    mAttribute[ATTRIBUTE_GETRMS_FRONTLEFT].f32 = 0.0f;
    mAttribute[ATTRIBUTE_GETRMS_CENTER].f32 = 0.0f;
    mAttribute[ATTRIBUTE_GETRMS_FRONTRIGHT].f32 = 0.0f;
    mAttribute[ATTRIBUTE_GETRMS_REARLEFT].f32 = 0.0f;
    mAttribute[ATTRIBUTE_GETRMS_REARRIGHT].f32 = 0.0f;
    mAttribute[ATTRIBUTE_GETRMS_LFE].f32 = 0.0f;
    mAttribute[ATTRIBUTE_GETPEAK_FRONTLEFT].f32 = 0.0f;
    mAttribute[ATTRIBUTE_GETPEAK_CENTER].f32 = 0.0f;
    mAttribute[ATTRIBUTE_GETPEAK_FRONTRIGHT].f32 = 0.0f;
    mAttribute[ATTRIBUTE_GETPEAK_REARLEFT].f32 = 0.0f;
    mAttribute[ATTRIBUTE_GETPEAK_REARRIGHT].f32 = 0.0f;
    mAttribute[ATTRIBUTE_GETPEAK_LFE].f32 = 0.0f;
}

/**
  \brief Constructs a VU meter: levels over blocks of 10 ms at the system sample rate, everything cleared, and a timer
  client that clears the running levels when Process stops updating them.
  \param pPlugIn  The plug-in's memory.
  \return         True.
*/
// 0x8318DBC8
bool VuMeter::CreateInstance(PlugIn *pPlugIn, void *)
{
    VuMeter *pThis = static_cast<VuMeter *>(pPlugIn);
    Initialize(pThis, offsetof(VuMeter, mAttribute));

    // One level per 10 ms.
    pThis->mBlockSamples = static_cast<int>(pThis->GetSystem()->GetSampleRate() * 0.01f);

    for (int i = 0; i < ATTRIBUTE_MAX; i++)
        pThis->mAttribute[i].f32 = 0.0f;

    pThis->mUpdateAvailable = 0;
    pThis->ResetFunc();
    pThis->mCurBlockSamples = 0;

    for (int i = 0; i < MAX_CHANNELS; i++)
        pThis->ResetCollectedData(i);

    pThis->mTimerClient.SetContext(pThis);
    pThis->mTimerClient.SetCallback(RwacTimerClient);
    pThis->GetSystem()->AddTimerClient(&pThis->mTimerClient, TimerClient::STAGE_BEFORE_PROCESS);
    return true;
}

/**
  \brief Releases the VU meter: removes its timer client.
*/
// 0x83183D70
void VuMeter::ReleaseEvent()
{
    GetSystem()->RemoveTimerClient(&mTimerClient);
}

/**
  \brief Timer client (STAGE_BEFORE_PROCESS): clears the running RMS and peak attributes when Process did not update
  them since the last call (the voice stopped processing), so they do not stay at their last values.
  \param pContext  The VuMeter.
*/
// 0x83163450
void VuMeter::RwacTimerClient(void *pContext, float)
{
    VuMeter *pThis = static_cast<VuMeter *>(pContext);

    if (pThis->mUpdateAvailable)
        pThis->mUpdateAvailable = 0;
    else
        pThis->ResetNonMaxAttributes();
}

/**
  \brief Queues the reset handler for the mixer thread (EVENT_RESET, the only event).
*/
// 0x831761D8
void VuMeter::EventEvent(int, void *)
{
    GetSystem()->SetHandler(ResetHandler, this);
}

/**
  \brief Command handler of EVENT_RESET: clears every attribute and level.
  \param pCommand  The command.
  \return          Size of the command.
*/
// 0x831634A8
int VuMeter::ResetHandler(Command *pCommand)
{
    VuMeter *pThis = static_cast<VuMeter *>(pCommand->pObject);
    pThis->ResetFunc();
    return sizeof(*pCommand);
}

} // namespace core
} // namespace audio
} // namespace rw
