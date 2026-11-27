// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::GainFader: the gain fader plug-in's descriptions, creation and its fade event and command (the
/// processing is in gainfaderprocess.cpp, the tool-side description in gainfadertoolside.cpp).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj),
/// so the definition order follows the rwaudiocore 4.04.00 line numbers of the Skate 2 PDB, and the names of the
/// locals are reconstructions. The descriptions are the binary's data (.data 0x8447A178-0x8447A257, in this order).

#include <stddef.h>
#include "rw/audio/core/plugins/gainfader.h"
#include "rw/audio/core/pluginregistry.h"
#include "rw/audio/core/system.h"

namespace rw {
namespace audio {
namespace core {

/// Channel configurations: any standard input, the same number of output channels.
ChannelMapPair GainFader::sChannelMaps[] =
{
    { CHANNELMAPVALUE_STANDARD, CHANNELMAPVALUE_SAMEASINPUT },
    { CHANNELMAPVALUE_TERMINATOR, CHANNELMAPVALUE_TERMINATOR }
};

/// Run-time description of the plug-in type.
PlugInDescRunTime GainFader::sPlugInDescRunTime =
{
    "GainFader",
    GainFader::GetSize,
    GainFader::CreateInstance,
    NULL,                   // no pre-process
    GainFader::Process,
    GainFader::sChannelMaps,
    GainFader::sParameterDescRunTime,
    GainFader::sEventDescRunTime,
    NULL,                   // set by GetPlugInDescToolSide
    NULL,
    GainFader::GUID,
    PLUGINTYPE_STANDARD,
    0,                      // constructor parameters
    ATTRIBUTE_MAX,
    1,                      // events
    0,
    0,
    0
};

/// Run-time descriptions of the current gain attribute, then of StartFadeParams (startTime, fadeTime, endGain,
/// fadeType). The tool-side pointers are filled in by GetPlugInDescToolSide.
ParameterDescRunTime GainFader::sParameterDescRunTime[] =
{
    { PARAMETERDIRECTION_OUTPUT, PARAMETERTYPE_FLOAT32, 0.0, 100000.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT64, 0.0, 2251799813685248.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 0.0, 100.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 0.0, 100000.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_ENUM, 0.0, 2.0, NULL }
};

/// Run-time description of EVENT_STARTFADE: its four parameters.
EventDescRunTime GainFader::sEventDescRunTime[] =
{
    { 4, NULL }
};

/**
  \brief Gives the run-time description of the plug-in type (for PlugInRegistry::RegisterPlugIn).
  \return  The description.
*/
// 0x8315C9B8
PlugInDescRunTime *GainFader::GetPlugInDescRunTime()
{
    return &sPlugInDescRunTime;
}

/**
  \brief Constructs a gain fader: unity gain, no fade.
  \param pPlugIn  The plug-in's memory.
  \return         True.
*/
// 0x83181D70
bool GainFader::CreateInstance(PlugIn *pPlugIn, void *)
{
    GainFader *pThis = static_cast<GainFader *>(pPlugIn);
    Initialize(pThis, offsetof(GainFader, mAttribute));

    pThis->mLastGain = 1.0f;
    pThis->mAttribute[ATTRIBUTE_GETCURRENTGAIN].f32 = 1.0f;
    pThis->mUnservicedRequest = 0;
    pThis->mFadeState = FADESTATE_FINISHED;
    return true;
}

/**
  \brief Handles EVENT_STARTFADE: queues the fade as a StartFadeCommand for the mixer thread.
  \param event   The event (EventId).
  \param pParams  A StartFadeParams.
*/
// 0x83181DB8
void GainFader::EventEvent(int event, void *pParams)
{
    System *pSystem = GetSystem();

    if (event == EVENT_STARTFADE)
    {
        StartFadeParams *pStartFadeParams = static_cast<StartFadeParams *>(pParams);
        StartFadeCommand *pCommand = static_cast<StartFadeCommand *>(pSystem->GetCommandSlot(sizeof(StartFadeCommand)));
        pCommand->handler = StartFadeHandler;
        pCommand->pObject = this;
        pCommand->startTime = pStartFadeParams->startTime;
        pCommand->fadeTime = pStartFadeParams->fadeTime;
        pCommand->endGain = pStartFadeParams->endGain;
        pCommand->fadeType = static_cast<FadeType>(static_cast<int>(pStartFadeParams->fadeType));
    }
}

/**
  \brief Command handler of EVENT_STARTFADE: a fade with no start time and no length sets the gain at once and
         ends any fade; any other is kept as the request Process starts on its next frame (one request only, the
         newest wins).
  \param pCommand  A StartFadeCommand.
  \return          The size of the command.
*/
// 0x83173148
int GainFader::StartFadeHandler(Command *pCommand)
{
    GainFader *pThis;
    StartFadeCommand *pStartFadeCommand;
    System::HandlerGetThis(pCommand, &pThis, &pStartFadeCommand);

    if (pStartFadeCommand->startTime == 0.0 && pStartFadeCommand->fadeTime == 0.0f)
    {
        pThis->mLastGain = pStartFadeCommand->endGain;
        pThis->mFadeState = FADESTATE_FINISHED;
        pThis->mUnservicedRequest = 0;
    }
    else
    {
        pThis->mLastRequest.startTime = pStartFadeCommand->startTime;
        pThis->mLastRequest.fadeTime = pStartFadeCommand->fadeTime;
        pThis->mLastRequest.endGain = pStartFadeCommand->endGain;
        pThis->mLastRequest.fadeType = pStartFadeCommand->fadeType;
        pThis->mUnservicedRequest = 1;
    }
    return sizeof(StartFadeCommand);
}

} // namespace core
} // namespace audio
} // namespace rw
