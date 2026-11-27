// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Route: the route plug-in's run-time description, creation, events and submix connection (the
/// processing is in routeprocess.cpp, the tool-side description in routetoolside.cpp).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// the file name and the functions' order come from the Skate 2 PDB (rwaudiocore 4.04.00, route.cpp:145-200); the
/// newer EAAudioCore Route is a different (signal based) design. The descriptions are the binary's data
/// (.data 0x8447BB64-0x8447BC23).

#include "rw/audio/core/plugins/route.h"
#include "rw/audio/core/plugins/submix.h"
#include "rw/audio/core/pluginregistry.h"
#include "rw/audio/core/system.h"

namespace rw {
namespace audio {
namespace core {

/// Channel configurations: any input, the same number of output channels.
ChannelMapPair Route::sChannelMaps[] =
{
    { CHANNELMAPVALUE_ANY, CHANNELMAPVALUE_SAMEASINPUT },
    { CHANNELMAPVALUE_TERMINATOR, CHANNELMAPVALUE_TERMINATOR }
};

/// Run-time descriptions of the EVENT_CONNECTBYPOINTER parameters (submix, source and target channel, channels).
ParameterDescRunTime Route::sParameterDescRunTime[] =
{
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_POINTER, 0.0, 0.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 0.0, 63.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 0.0, 5.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 0.0, 6.0, NULL }
};

/// Run-time description of the event: EVENT_CONNECTBYPOINTER (four parameters).
EventDescRunTime Route::sEventDescRunTime[] =
{
    { 4, NULL }
};

/// Run-time description of the plug-in type.
PlugInDescRunTime Route::sPlugInDescRunTime =
{
    "Route",
    Route::GetSize,
    Route::CreateInstance,
    NULL,                   // no pre-process
    Route::Process,
    Route::sChannelMaps,
    Route::sParameterDescRunTime,
    Route::sEventDescRunTime,
    NULL,                   // set by GetPlugInDescToolSide
    NULL,
    Route::GUID,
    PLUGINTYPE_STANDARD,
    0,                      // constructor parameters
    0,                      // attributes
    1,                      // events
    0,
    0,
    0
};

/**
  \brief Gives the run-time description of the plug-in type (for PlugInRegistry::RegisterPlugIn).
  \return  The description.
*/
// 0x83161298
PlugInDescRunTime *Route::GetPlugInDescRunTime()
{
    return &sPlugInDescRunTime;
}

/**
  \brief Constructs a route: not connected, no declick values.
  \param pPlugIn  The plug-in's memory.
  \return         True.
*/
// 0x831831D8
bool Route::CreateInstance(PlugIn *pPlugIn, void *)
{
    Route *pThis = static_cast<Route *>(pPlugIn);
    Initialize(pThis, 0);

    for (int i = 0; i < 6; i++)
        pThis->mDeClickValue[i] = 0.0f;

    return true;
}

/**
  \brief Releases the route: disconnects it from its submix (handing over the declick values).
*/
// 0x83183220
void Route::ReleaseEvent()
{
    mSubMixConnector.Disconnect(mDeClickValue);
}

/**
  \brief Queues an event's command for the mixer thread (EVENT_CONNECTBYPOINTER, the only event).
  \param event             The event (EventId).
  \param pParameterBuffer  The ConnectByPointerParams.
*/
// 0x83183230
void Route::EventEvent(int, void *pParameterBuffer)
{
    GetSystem()->SetParamHandler(static_cast<ConnectByPointerParams *>(pParameterBuffer), ConnectByPointerHandler,
        this);
}

/**
  \brief Disconnects the route from its submix at once.
*/
// 0x83174B08
void Route::DisconnectImmediate()
{
    mSubMixConnector.Disconnect(mDeClickValue);
}

/**
  \brief Command handler of EVENT_CONNECTBYPOINTER: disconnects from the current submix, then connects to the given
  one (if any) with the channel range to route.
  \param pCommand  The ConnectByPointerCommand.
  \return          Size of the command.
*/
// 0x83174B18
int Route::ConnectByPointerHandler(Command *pCommand)
{
    Route *pThis;
    ConnectByPointerCommand *pConnectCommand;
    System::HandlerGetThis(pCommand, &pThis, &pConnectCommand);

    pThis->mSubMixConnector.Disconnect(pThis->mDeClickValue);

    if (pConnectCommand->pSubMix)
    {
        pThis->mSubMixConnector.Connect(pThis->GetVoice(), static_cast<SubMix *>(pConnectCommand->pSubMix));
        pThis->mSourceStartChannel = static_cast<unsigned char>(pConnectCommand->sourceChannel);
        pThis->mTargetStartChannel = static_cast<unsigned char>(pConnectCommand->targetChannel);
        pThis->mNumChannels = static_cast<unsigned char>(pConnectCommand->numChannels);
    }

    return sizeof(ConnectByPointerCommand);
}

} // namespace core
} // namespace audio
} // namespace rw
