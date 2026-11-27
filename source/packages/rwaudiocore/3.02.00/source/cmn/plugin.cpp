// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::PlugIn: creating a plug-in instance inside its voice, reading and writing its attributes (writes
/// go through the system command buffer, so the mixer thread applies them) and sending it events.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj),
/// so the definition order follows the rwaudiocore 4.04.00 line numbers of the Skate 2 PDB and the Skate It DWARF
/// (the binary's emission runs agree), and the names of locals are reconstructions.

#include "rw/audio/core/plugin.h"
#include "rw/audio/core/system.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Initialises the base members of a plug-in in the memory its voice reserved for it, then lets the plug-in
         type construct itself. A plug-in that fails to construct is released and destroyed again.
  \param pMemory              Memory for the plug-in (the size its GetSize returned).
  \param pVoice               The voice that owns the plug-in.
  \param pPlugInDescRunTime   The plug-in type.
  \param pPlugInConfig        Constructor parameters and output channel count of this instance.
  \param inputChannels        Number of input channels.
  \return                     The plug-in, or 0 when its CreateInstance failed.
*/
// 0x8316D840
PlugIn *PlugIn::CreateInstance(void *pMemory, Voice *pVoice, PlugInDescRunTime *pPlugInDescRunTime,
                               PlugInConfig *pPlugInConfig, int inputChannels)
{
    PlugIn *pThis = static_cast<PlugIn *>(pMemory);

    pThis->mLatencyInSamples = 0.0f;
    pThis->mpVoice = pVoice;
    pThis->mDecaySamples = 0.0f;
    pThis->mpPlugInDescRunTime = pPlugInDescRunTime;
    pThis->mCpuCycles = 0;
    pThis->mpSystemUseGetSystemAccessor = System::GetInstance();
    pThis->mInputChannels = static_cast<unsigned char>(inputChannels);
    pThis->mOutputChannels = pPlugInConfig->outputChannels;

    if (!pPlugInDescRunTime->CreateInstance(pThis, pPlugInConfig->pConstructorParams))
    {
        pThis->ReleaseEvent();
        pThis->~PlugIn();
        return 0;
    }
    return pThis;
}

/**
  \brief Sets a float attribute of the plug-in: queues a command, the mixer thread applies it.
  \param attribute  The attribute index.
  \param value      The new value.
*/
// 0x8317E840
void PlugIn::SetAttribute(int attribute, float value)
{
    SetAttributeCommand *pCommand =
        static_cast<SetAttributeCommand *>(GetSystem()->GetCommandSlot(sizeof(SetAttributeCommand)));

    pCommand->handler = SetAttributeHandler;
    pCommand->pObject = this;
    pCommand->attribute = attribute;
    pCommand->value = value;
}

/**
  \brief Command handler of SetAttribute, run by the mixer thread: stores the value in the attribute.
  \param pCommand  The SetAttributeCommand.
  \return          Size of the command.
*/
// 0x8316D8F0
int PlugIn::SetAttributeHandler(Command *pCommand)
{
    PlugIn *pThis;
    SetAttributeCommand *pSetAttributeCommand;
    System::HandlerGetThis(pCommand, &pThis, &pSetAttributeCommand);

    pThis->mpAttribute[pSetAttributeCommand->attribute].f32 = pSetAttributeCommand->value;
    return sizeof(SetAttributeCommand);
}

/**
  \brief Reads a float attribute of the plug-in.
  \param attribute  The attribute index.
  \param pValue     Receives the value.
*/
// 0x831463D8
void PlugIn::GetAttribute(int attribute, float *pValue)
{
    *pValue = mpAttribute[attribute].f32;
}

/**
  \brief Reads a double attribute of the plug-in.
  \param attribute  The attribute index.
  \param pValue     Receives the value.
*/
// 0x831463F0
void PlugIn::GetAttribute(int attribute, double *pValue)
{
    *pValue = mpAttribute[attribute].f64;
}

/**
  \brief Sends an event to the plug-in (EventEvent).
  \param event             The plug-in's event id.
  \param pParameterBuffer  The event's parameters.
*/
// 0x83146408
void PlugIn::Event(int event, void *pParameterBuffer)
{
    EventEvent(event, pParameterBuffer);
}

} // namespace core
} // namespace audio
} // namespace rw
