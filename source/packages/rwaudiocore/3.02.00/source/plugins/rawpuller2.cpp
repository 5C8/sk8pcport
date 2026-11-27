// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::RawPuller2: the raw data puller plug-in's run-time description, creation and events (the
/// processing is in rawpuller2process.cpp, the tool-side description in rawpuller2toolside.cpp).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// No later version has RawPuller2, so the file names are reconstructions (UNPROVEN): the plug-in's code and data
/// sit exactly where rawpuller2*.cpp sort in the alphabetical emission runs (between peakingiir2toolside.cpp and
/// rechannel.cpp); the split between the files follows sineplayer.cpp's (Skate 2: handlers, events and creation in
/// <plugin>.cpp, PreProcess/Process in <plugin>process.cpp). The descriptions are the binary's data
/// (.data 0x8447B6FC-0x8447B7C3).

#include "rw/audio/core/plugins/rawpuller2.h"
#include "rw/audio/core/pluginregistry.h"
#include "rw/audio/core/system.h"

namespace rw {
namespace audio {
namespace core {

/// Channel configurations: no input, any number of output channels.
ChannelMapPair RawPuller2::sChannelMaps[] =
{
    { 0, CHANNELMAPVALUE_ANY },
    { CHANNELMAPVALUE_TERMINATOR, CHANNELMAPVALUE_TERMINATOR }
};

/// Run-time descriptions of the EVENT_PLAY parameters (PlayParams: channels, sample rate, context, callback).
ParameterDescRunTime RawPuller2::sParameterDescRunTime[] =
{
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 0.0, 100000.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 22050.0, 192000.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_POINTER, 0.0, 0.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_POINTER, 0.0, 0.0, NULL }
};

/// Run-time descriptions of the events: EVENT_PLAY (four parameters) and EVENT_STOP.
EventDescRunTime RawPuller2::sEventDescRunTime[] =
{
    { 4, NULL },
    { 0, NULL }
};

/// Run-time description of the plug-in type.
PlugInDescRunTime RawPuller2::sPlugInDescRunTime =
{
    "RawPuller2",
    RawPuller2::GetSize,
    RawPuller2::CreateInstance,
    RawPuller2::PreProcess,
    RawPuller2::Process,
    RawPuller2::sChannelMaps,
    RawPuller2::sParameterDescRunTime,
    RawPuller2::sEventDescRunTime,
    NULL,                   // set by GetPlugInDescToolSide
    NULL,
    RawPuller2::GUID,
    PLUGINTYPE_INPUT_SOURCE,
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
// 0x831605D0
PlugInDescRunTime *RawPuller2::GetPlugInDescRunTime()
{
    return &sPlugInDescRunTime;
}

/**
  \brief Command handler of EVENT_PLAY: takes the data format, context and callback (a changed format is passed to
  the mixer on the next frame).
  \param pCommand  The PlayCommand.
  \return          Size of the command.
*/
// 0x831605E0
int RawPuller2::PlayHandler(Command *pCommand)
{
    RawPuller2 *pThis;
    PlayCommand *pPlayCommand;
    System::HandlerGetThis(pCommand, &pThis, &pPlayCommand);

    if (pThis->mPlaySampleRate != pPlayCommand->sampleRate
        || pThis->mPlayNumChannels != static_cast<unsigned char>(pPlayCommand->numChannels))
    {
        pThis->mFormatChanged = true;
    }

    pThis->mPlayNumChannels = static_cast<unsigned char>(pPlayCommand->numChannels);
    pThis->mPlaySampleRate = pPlayCommand->sampleRate;
    pThis->mpContext = pPlayCommand->pContext;
    pThis->mpPullCallback = pPlayCommand->pPullCallback;
    return sizeof(PlayCommand);
}

/**
  \brief Command handler of EVENT_STOP: forgets the callback, so Process stops pulling.
  \param pCommand  The command.
  \return          Size of the command.
*/
// 0x83160650
int RawPuller2::StopHandler(Command *pCommand)
{
    RawPuller2 *pThis = static_cast<RawPuller2 *>(pCommand->pObject);
    pThis->mpPullCallback = NULL;
    return sizeof(Command);
}

/**
  \brief Queues an event's command for the mixer thread: EVENT_PLAY with its PlayParams, any other event stops.
  \param event             The event (EventId).
  \param pParameterBuffer  The PlayParams of EVENT_PLAY.
*/
// 0x83174398
void RawPuller2::EventEvent(int event, void *pParameterBuffer)
{
    System *pSystem = GetSystem();

    if (event == EVENT_PLAY)
    {
        pSystem->SetParamHandler(static_cast<PlayParams *>(pParameterBuffer), PlayHandler, this);
    }
    else
    {
        Command *pCommand = pSystem->GetCommandSlot(sizeof(Command));
        pCommand->handler = StopHandler;
        pCommand->pObject = this;
    }
}

/**
  \brief Constructs a puller: no callback yet, the format to be passed on the first frame.
  \param pPlugIn  The plug-in's memory.
  \return         True.
*/
// 0x831825D8
bool RawPuller2::CreateInstance(PlugIn *pPlugIn, void *)
{
    RawPuller2 *pThis = static_cast<RawPuller2 *>(pPlugIn);
    Initialize(pThis, 0);

    pThis->mpPullCallback = NULL;
    pThis->mSamplesRequested = 0;
    pThis->mFormatChanged = true;
    return true;
}

} // namespace core
} // namespace audio
} // namespace rw
