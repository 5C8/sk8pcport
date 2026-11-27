// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::SubMix: the submix plug-in's run-time description, creation, release and the submix list, and
/// SubMixConnector, which links a Route or Send to a submix (the processing is in submixprocess.cpp, the tool-side
/// description in submixtoolside.cpp).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// the file name and the functions' order come from the Skate 2 PDB (rwaudiocore 4.04.00, submix.cpp:100-337). The
/// descriptions are the binary's data (.data 0x8447C2E4-0x8447C33B); the list statics are in .bss.

#include "rw/audio/core/plugins/submix.h"
#include "rw/audio/core/pluginregistry.h"
#include "rw/audio/core/system.h"
#include "../cmn/ibase.h"

namespace rw {
namespace audio {
namespace core {

/// Every created submix (linked by CreateInstanceHandler), and the enumeration's next node.
ListDStack SubMix::sSubMixList;
ListDNode *SubMix::spSubMixNextNode;

/// Channel configurations: no input, any standard number of output channels.
ChannelMapPair SubMix::sChannelMaps[] =
{
    { 0, CHANNELMAPVALUE_STANDARD },
    { CHANNELMAPVALUE_TERMINATOR, CHANNELMAPVALUE_TERMINATOR }
};

/// Run-time description of the constructor parameter (the submix's name).
ParameterDescRunTime SubMix::sParameterDescRunTime[] =
{
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_POINTERTOSTRING, 0.0, 0.0, NULL }
};

/// Run-time description of the plug-in type.
PlugInDescRunTime SubMix::sPlugInDescRunTime =
{
    "SubMix",
    SubMix::GetSize,
    SubMix::CreateInstance,
    NULL,                   // no pre-process
    SubMix::Process,
    SubMix::sChannelMaps,
    SubMix::sParameterDescRunTime,
    NULL,                   // no events
    NULL,                   // set by GetPlugInDescToolSide
    NULL,
    SubMix::GUID,
    PLUGINTYPE_STANDARD,
    1,                      // constructor parameters
    0,                      // attributes
    0,                      // events
    0,
    0,
    0
};

/**
  \brief Gives the run-time description of the plug-in type (for PlugInRegistry::RegisterPlugIn).
  \return  The description.
*/
// 0x831624D8
PlugInDescRunTime *SubMix::GetPlugInDescRunTime()
{
    return &sPlugInDescRunTime;
}

/**
  \brief Gives the next submix of the enumeration started by EnumerateSubMixReset.
  \return  The submix, or NULL after the last.
*/
// 0x831624E8
SubMix *SubMix::EnumerateSubMix()
{
    if (!spSubMixNextNode)
        return NULL;

    SubMix *pSubMix = RWAUDIOCORE_GETOBJECTFROMMEMBER(spSubMixNextNode, SubMix, mSubMixListNode);
    spSubMixNextNode = spSubMixNextNode->GetNext();
    return pSubMix;
}

/**
  \brief Command handler queued by CreateInstance: adds the submix to the submix list on the mixer thread.
  \param pCommand  The command.
  \return          Size of the command.
*/
// 0x83162510
int SubMix::CreateInstanceHandler(Command *pCommand)
{
    SubMix *pThis = static_cast<SubMix *>(pCommand->pObject);
    sSubMixList.Push(&pThis->mSubMixListNode);
    pThis->mSubMixAdded = true;
    return sizeof(Command);
}

/**
  \brief Connects to a submix: takes its buffer and channel count and joins its send list.
  \param pVoice   The voice of the connecting plug-in (not used).
  \param pSubMix  The submix.
*/
// 0x83162550
void SubMixConnector::Connect(Voice *, SubMix *pSubMix)
{
    mpSubMix = pSubMix;
    mpSubMixBuffer = pSubMix->GetBuffer();
    mNumSubMixChannels = static_cast<unsigned char>(pSubMix->GetOutputChannels());
    pSubMix->mSendList.Push(&mListNode);
}

/**
  \brief Disconnects from the submix (if connected): leaves its send list and hands it the last sample values to
  declick from.
  \param pDeClickValue  The last sample of each channel, or NULL for no declick.
*/
// 0x83162590
void SubMixConnector::Disconnect(float *pDeClickValue)
{
    if (mpSubMix)
    {
        mpSubMix->mSendList.Remove(&mListNode);

        if (pDeClickValue)
        {
            mpSubMix->mDeClickRequired = true;
            for (int i = 0; i < mpSubMix->GetOutputChannels(); i++)
                mpSubMix->mDeClickValueTotal[i] += pDeClickValue[i];
        }

        mpSubMix = NULL;
        mpSubMixBuffer = NULL;
        mNumSubMixChannels = 0;
    }
}

/**
  \brief Releases the submix: disconnects every route and send still feeding it, leaves the submix list and frees
  the buffer.
*/
// 0x83175A28
void SubMix::ReleaseEvent()
{
    while (mSendList.GetHead())
        SubMixConnector::GetConnectorFromNode(mSendList.GetHead())->Disconnect(NULL);

    if (mSubMixAdded)
        sSubMixList.Remove(&mSubMixListNode);

    if (mpSubMixBuffer)
        GetSystem()->Free(mpSubMixBuffer);
}

/**
  \brief Constructs a submix: names it, allocates and clears its mix buffer (one mixer frame per channel) and queues
  its addition to the submix list.
  \param pPlugIn             The plug-in's memory.
  \param pConstructorParams  A ConstructorParams with the name, or NULL for no name.
  \return                    False when the buffer cannot be allocated.
*/
// 0x83183900
bool SubMix::CreateInstance(PlugIn *pPlugIn, void *pConstructorParams)
{
    SubMix *pThis = static_cast<SubMix *>(pPlugIn);
    Initialize(pThis, 0);

    pThis->mSubMixAdded = false;

    ConstructorParams *pParams = static_cast<ConstructorParams *>(pConstructorParams);
    if (pParams)
    {
        const char *pSrc = pParams->pName;
        char *pDst = pThis->mName;
        while ((*pDst++ = *pSrc++) != 0)
        {
        }
    }
    else
    {
        pThis->mName[0] = 0;
    }

    unsigned int bufferSize = pThis->GetOutputChannels() * MIXER_FRAME_SIZE * sizeof(float);
    pThis->mpSubMixBuffer = static_cast<float *>(pThis->GetSystem()->Alloc(bufferSize,
        "rw::audio::core::SubMix::mpSubMixBuffer", 128));
    if (!pThis->mpSubMixBuffer)
        return false;

    MemSet(pThis->mpSubMixBuffer, 0, bufferSize);

    Command *pCommand = pThis->GetSystem()->GetCommandSlot(sizeof(Command));
    pCommand->handler = CreateInstanceHandler;
    pCommand->pObject = pThis;

    pThis->mDeClickRequired = false;
    for (int i = 0; i < 6; i++)
        pThis->mDeClickValueTotal[i] = 0.0f;

    return true;
}

} // namespace core
} // namespace audio
} // namespace rw
