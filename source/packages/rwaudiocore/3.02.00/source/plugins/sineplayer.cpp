// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::SinePlayer: the sine player plug-in's run-time description, creation and events (the processing
/// is in sineplayerprocess.cpp, the tool-side description in sineplayertoolside.cpp).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// the file name and the functions' order come from the Skate 2 PDB (rwaudiocore 4.04.00, sineplayer.cpp:125-166).
/// The descriptions are the binary's data (.data 0x8447C070-0x8447C0F7, in the binary's order).

#include "rw/audio/core/plugins/sineplayer.h"
#include "rw/audio/core/pluginregistry.h"
#include "rw/audio/core/system.h"

namespace rw {
namespace audio {
namespace core {

/// Run-time descriptions of the frequency attribute and the EVENT_PLAY parameter (start time).
ParameterDescRunTime SinePlayer::sParameterDescRunTime[] =
{
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 0.0, 96000.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT64, 0.0, 1000000000.0, NULL }
};

/// Run-time descriptions of the events: EVENT_PLAY (one parameter) and EVENT_STOP.
EventDescRunTime SinePlayer::sEventDescRunTime[] =
{
    { 1, NULL },
    { 0, NULL }
};

/// Channel configurations: no input, any number of output channels.
ChannelMapPair SinePlayer::sChannelMaps[] =
{
    { 0, CHANNELMAPVALUE_ANY },
    { CHANNELMAPVALUE_TERMINATOR, CHANNELMAPVALUE_TERMINATOR }
};

/// Run-time description of the plug-in type.
PlugInDescRunTime SinePlayer::sPlugInDescRunTime =
{
    "SinePlayer",
    SinePlayer::GetSize,
    SinePlayer::CreateInstance,
    SinePlayer::PreProcess,
    SinePlayer::Process,
    SinePlayer::sChannelMaps,
    SinePlayer::sParameterDescRunTime,
    SinePlayer::sEventDescRunTime,
    NULL,                   // set by GetPlugInDescToolSide
    NULL,
    SinePlayer::GUID,
    PLUGINTYPE_INPUT_SOURCE,
    0,                      // constructor parameters
    ATTRIBUTE_MAX,
    2,                      // events
    0,
    0,
    0
};

/**
  \brief Gives the run-time description of the plug-in type (for PlugInRegistry::RegisterPlugIn).
  \return  The description.
*/
// 0x83161BC0
PlugInDescRunTime *SinePlayer::GetPlugInDescRunTime()
{
    return &sPlugInDescRunTime;
}

/**
  \brief Constructs a sine player: stopped, frequency 0, phase 0.
  \param pPlugIn  The plug-in's memory.
  \return         True.
*/
// 0x83183490
bool SinePlayer::CreateInstance(PlugIn *pPlugIn, void *)
{
    SinePlayer *pThis = static_cast<SinePlayer *>(pPlugIn);
    Initialize(pThis, offsetof(SinePlayer, mAttribute));

    pThis->mAttribute[ATTRIBUTE_SETFREQUENCY].f32 = 0.0f;
    pThis->mAngle = 0.0f;
    pThis->mPlaying = false;
    return true;
}

/**
  \brief Queues an event's command for the mixer thread.
  \param event             The event (EventId).
  \param pParameterBuffer  EVENT_PLAY: the PlayParams.
*/
// 0x83174E98
void SinePlayer::EventEvent(int event, void *pParameterBuffer)
{
    System *pSystem = GetSystem();

    if (event == EVENT_PLAY)
    {
        pSystem->SetParamHandler(static_cast<PlayParams *>(pParameterBuffer), PlayHandler, this);
    }
    else
    {
        pSystem->SetHandler(StopHandler, this);
    }
}

/**
  \brief Command handler of EVENT_PLAY: starts generating at the given start time.
  \param pCommand  The PlayCommand.
  \return          Size of the command.
*/
// 0x83161BD0
int SinePlayer::PlayHandler(Command *pCommand)
{
    SinePlayer *pThis;
    PlayCommand *pPlayCommand;
    System::HandlerGetThis(pCommand, &pThis, &pPlayCommand);

    pThis->mStartTime = pPlayCommand->startTime;
    pThis->mPlaying = true;
    return sizeof(PlayCommand);
}

/**
  \brief Command handler of EVENT_STOP: stops generating.
  \param pCommand  The command.
  \return          Size of the command.
*/
// 0x83161BF0
int SinePlayer::StopHandler(Command *pCommand)
{
    SinePlayer *pThis = static_cast<SinePlayer *>(pCommand->pObject);
    pThis->mPlaying = false;
    return sizeof(Command);
}

} // namespace core
} // namespace audio
} // namespace rw
