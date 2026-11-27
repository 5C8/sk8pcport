// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Send: the send plug-in's run-time description, creation, events and submix connection (the
/// processing is in sendprocess.cpp, the tool-side description in sendtoolside.cpp).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// the file name and the functions' order come from the Skate 2 PDB (rwaudiocore 4.04.00, send.cpp:141-289); the
/// newer EAAudioCore Send is a different (signal based) design. The descriptions are the binary's data
/// (.data 0x8447BF14-0x8447BFBB).

#include <string.h>
#include "rw/audio/core/plugins/send.h"
#include "rw/audio/core/plugins/submix.h"
#include "rw/audio/core/channel.h"
#include "rw/audio/core/pluginregistry.h"
#include "rw/audio/core/system.h"
#include "../cmn/ibase.h"
#include "../cmn/rechannelgainwrite.h"

namespace rw {
namespace audio {
namespace core {

/// Channel configurations: any standard input, the same number of output channels.
ChannelMapPair Send::sChannelMaps[] =
{
    { CHANNELMAPVALUE_STANDARD, CHANNELMAPVALUE_SAMEASINPUT },
    { CHANNELMAPVALUE_TERMINATOR, CHANNELMAPVALUE_TERMINATOR }
};

/// Run-time descriptions of the gain attribute and the two events' parameters (submix pointer, submix name).
ParameterDescRunTime Send::sParameterDescRunTime[] =
{
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, -100000.0, 100000.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_POINTER, 0.0, 0.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_POINTERTOSTRING, 0.0, 0.0, NULL }
};

/// Run-time descriptions of the events: EVENT_CONNECTBYPOINTER and EVENT_CONNECTBYNAME (one parameter each).
EventDescRunTime Send::sEventDescRunTime[] =
{
    { 1, NULL },
    { 1, NULL }
};

/// Run-time description of the plug-in type.
PlugInDescRunTime Send::sPlugInDescRunTime =
{
    "Send",
    Send::GetSize,
    Send::CreateInstance,
    NULL,                   // no pre-process
    Send::Process,
    Send::sChannelMaps,
    Send::sParameterDescRunTime,
    Send::sEventDescRunTime,
    NULL,                   // set by GetPlugInDescToolSide
    NULL,
    Send::GUID,
    PLUGINTYPE_STANDARD,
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
// 0x83161958
PlugInDescRunTime *Send::GetPlugInDescRunTime()
{
    return &sPlugInDescRunTime;
}

/**
  \brief Constructs a send: not connected, unity gain, no declick values.
  \param pPlugIn  The plug-in's memory.
  \return         True.
*/
// 0x83183370
bool Send::CreateInstance(PlugIn *pPlugIn, void *)
{
    Send *pThis = static_cast<Send *>(pPlugIn);
    Initialize(pThis, offsetof(Send, mAttribute));

    pThis->mDiscontinuity = 0;
    pThis->mPreviousGain = 1.0f;
    pThis->mAttribute[ATTRIBUTE_SETGAIN].f32 = 1.0f;

    for (int i = 0; i < MAX_CHANNELS; i++)
        pThis->mDeClickValue[i] = 0.0f;

    return true;
}

/**
  \brief Releases the send: disconnects it from its submix.
*/
// 0x831833D0
void Send::ReleaseEvent()
{
    DisconnectImmediate();
}

/**
  \brief Queues an event's command for the mixer thread.
  \param event             The event (EventId).
  \param pParameterBuffer  EVENT_CONNECTBYPOINTER: the ConnectByPointerParams; EVENT_CONNECTBYNAME: the
                           ConnectByNameParams.
*/
// 0x831833D8
void Send::EventEvent(int event, void *pParameterBuffer)
{
    System *pSystem = GetSystem();

    if (event == EVENT_CONNECTBYPOINTER)
    {
        pSystem->SetParamHandler(static_cast<ConnectByPointerParams *>(pParameterBuffer), ConnectByPointerHandler, this);
    }
    else
    {
        // The name is copied into the command: the Command header, the size of the whole command (so the handler
        // can return it), then the string, rounded up to COMMAND_ALIGNMENT.
        ConnectByNameParams *pConnectParams = static_cast<ConnectByNameParams *>(pParameterBuffer);
        unsigned int commandLength = AlignUp(
            static_cast<unsigned int>(sizeof(Command) + sizeof(unsigned int) + strlen(pConnectParams->pName) + 1),
            System::COMMAND_ALIGNMENT);

        Command *pCommand = pSystem->GetCommandSlot(commandLength);
        pCommand->handler = ConnectByNameHandler;
        pCommand->pObject = this;

        unsigned int *pSizeOfCommand = reinterpret_cast<unsigned int *>(pCommand + 1);
        *pSizeOfCommand = commandLength;
        strcpy(reinterpret_cast<char *>(pSizeOfCommand + 1), pConnectParams->pName);
    }
}

/**
  \brief Disconnects the send from its submix at once. The last sample of each channel is folded to the submix's
  channel count first, so the submix can declick from it.
*/
// 0x83174BE0
void Send::DisconnectImmediate()
{
    unsigned int numSubMixChannels = mSubMixConnector.GetNumSubMixChannels();

    if (numSubMixChannels)
    {
        float *pSrcPointers[MAX_CHANNELS];
        float *pDstPointers[MAX_CHANNELS];
        float deClickValues[MAX_CHANNELS];

        // One sample per channel: the declick values, rechannelled into the local array.
        for (int i = 0; i < MAX_CHANNELS; i++)
        {
            pSrcPointers[i] = &mDeClickValue[i];
            pDstPointers[i] = &deClickValues[i];
        }

        ReChannelGainWrite(pDstPointers, pSrcPointers, 1.0f, numSubMixChannels, GetInputChannels(), 1);
        mSubMixConnector.Disconnect(deClickValues);
    }
    else
    {
        mSubMixConnector.Disconnect(NULL);
    }
}

/**
  \brief Command handler of EVENT_CONNECTBYPOINTER: disconnects from the current submix, then connects to the given
  one (if any).
  \param pCommand  The ConnectByPointerCommand.
  \return          Size of the command.
*/
// 0x83174D10
int Send::ConnectByPointerHandler(Command *pCommand)
{
    Send *pThis;
    ConnectByPointerCommand *pConnectCommand;
    System::HandlerGetThis(pCommand, &pThis, &pConnectCommand);

    pThis->mSubMixConnector.Disconnect(pThis->mDeClickValue);

    if (pConnectCommand->pSubMix)
    {
        pThis->mSubMixConnector.Connect(pThis->GetVoice(), static_cast<SubMix *>(pConnectCommand->pSubMix));
    }

    return sizeof(ConnectByPointerCommand);
}

/**
  \brief Command handler of EVENT_CONNECTBYNAME: disconnects from the current submix, then connects to the first
  submix with the given name. Nothing is connected when no submix has that name.
  \param pCommand  The command EventEvent queued (Command, its size, the name).
  \return          Size of the command.
*/
// 0x83174D90
int Send::ConnectByNameHandler(Command *pCommand)
{
    Send *pThis = static_cast<Send *>(pCommand->pObject);

    pThis->mSubMixConnector.Disconnect(pThis->mDeClickValue);

    // The size of the whole command follows the Command header, then the name.
    unsigned int *pSizeOfCommand = reinterpret_cast<unsigned int *>(pCommand + 1);
    const char *pName = reinterpret_cast<const char *>(pSizeOfCommand + 1);

    // The submixes keep a list of themselves: connect to the first one with a matching name.
    SubMix::EnumerateSubMixReset();
    SubMix *pSubMix = SubMix::EnumerateSubMix();

    while (pSubMix)
    {
        if (!strcmp(pName, pSubMix->GetName()))
        {
            pThis->mSubMixConnector.Connect(pThis->GetVoice(), pSubMix);
            break;
        }

        pSubMix = SubMix::EnumerateSubMix();
    }

    return *pSizeOfCommand;
}

} // namespace core
} // namespace audio
} // namespace rw
