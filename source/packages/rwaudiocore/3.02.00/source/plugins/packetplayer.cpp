// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::PacketPlayer: the packet player plug-in's run-time description, creation and release, its events
/// and command handlers, the packet queue and the feeding of the packets to the decoder (the mixing is in
/// packetplayerprocess.cpp, the tool-side description in packetplayertoolside.cpp).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj),
/// following EAAudioCore's packetplayer.cpp (names, order); the definition order matches the rwaudiocore 4.04.00 line
/// numbers of the Skate 2 PDB and the Skate It DWARF (packetplayer.cpp:231-728). The descriptions are the binary's data
/// (.rdata 0x8228A780, .data 0x8447ABD4-0x8447AD0B). 3.02.00 has no decoder release in StopHandler/ReleaseEvent and
/// no Decoder::SetOwner, unlike the later version.

#include <stddef.h>
#include "rw/audio/core/plugins/packetplayer.h"
#include "rw/audio/core/decoder.h"
#include "rw/audio/core/decoderregistry.h"
#include "rw/audio/core/decoders/decpcm16little.h"
#include "rw/audio/core/pluginregistry.h"
#include "rw/audio/core/system.h"
#include "rw/audio/core/voice.h"
#include "../cmn/ibase.h"

namespace rw {
namespace audio {
namespace core {

/// Decoder GUID of each sample format (indexed by Format; the library build has no names, see
/// DecoderIndexToGuidDesc).
const PacketPlayer::DecoderIndexToGuidDesc PacketPlayer::sDecoderGuidLut[] =
{
    { Pcm16LittleDec::GUID }    // FORMAT_16BIT_INT_LE
};

/// Channel configurations: no input, any number of output channels.
ChannelMapPair PacketPlayer::sChannelMaps[] =
{
    { 0, CHANNELMAPVALUE_ANY },
    { CHANNELMAPVALUE_TERMINATOR, CHANNELMAPVALUE_TERMINATOR }
};

/// Run-time descriptions of the attribute and of the event parameters in event order (PlayParams, SubmitParams,
/// IsPacketDoneParams). The tool-side pointers are filled in by GetPlugInDescToolSide.
ParameterDescRunTime PacketPlayer::sParameterDescRunTime[] =
{
    { PARAMETERDIRECTION_OUTPUT, PARAMETERTYPE_FLOAT64, 0.0, 2251799813685248.0, NULL },    // ATTRIBUTE_GETTIMEPLAYED
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_ENUM, 0.0, 0.0, NULL },                       // sampleFormat
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 0.0, 192000.0, NULL },               // sampleRate
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, 0.0, 6.0, NULL },                    // numChannels
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_POINTER, 0.0, 0.0, NULL },                    // packet (EVENT_SUBMIT)
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_POINTER, 0.0, 0.0, NULL },                    // packet (EVENT_ISPACKETDONE)
    { PARAMETERDIRECTION_OUTPUT, PARAMETERTYPE_ENUM, 0.0, 1.0, NULL }                       // isPacketDone
};

/// Run-time descriptions of the events: the number of parameters of each (EventId order).
EventDescRunTime PacketPlayer::sEventDescRunTime[] =
{
    { 3, NULL },            // EVENT_PLAY: PlayParams
    { 0, NULL },            // EVENT_STOP
    { 1, NULL },            // EVENT_SUBMIT: SubmitParams
    { 2, NULL }             // EVENT_ISPACKETDONE: IsPacketDoneParams
};

/// Run-time description of the plug-in type.
PlugInDescRunTime PacketPlayer::sPlugInDescRunTime =
{
    "PacketPlayer",
    PacketPlayer::GetSize,
    PacketPlayer::CreateInstance,
    PacketPlayer::PreProcess,
    PacketPlayer::Process,
    PacketPlayer::sChannelMaps,
    PacketPlayer::sParameterDescRunTime,
    PacketPlayer::sEventDescRunTime,
    NULL,                   // set by GetPlugInDescToolSide
    NULL,
    PacketPlayer::GUID,
    PLUGINTYPE_INPUT_SOURCE,
    0,                      // constructor parameters
    ATTRIBUTE_MAX,
    EVENT_MAX_,
    0,
    1,                      // any number of output channels
    0
};

/**
  \brief Gives the run-time description of the plug-in type (for PlugInRegistry::RegisterPlugIn).
  \return  The description.
*/
// 0x8315DBB8
PlugInDescRunTime *PacketPlayer::GetPlugInDescRunTime()
{
    return &sPlugInDescRunTime;
}

/**
  \brief Gives the size of a player instance: the plug-in and its declick buffer (a sample per output channel).
  \param pPlugInConfig  The output channel count.
  \return               The size in bytes.
*/
// 0x83173B08
unsigned int PacketPlayer::GetSize(PlugInConfig *pPlugInConfig)
{
    unsigned int size = sizeof(PacketPlayer);
    LinearAllocAddSize(size, pPlugInConfig->outputChannels * sizeof(float), 8);
    return size;
}

/**
  \brief Constructs a player: lays out the declick buffer after the plug-in, allocates the request's source state,
  clears the request, the queue, the feed slots and the attribute, and registers the timer client.
  \param pPlugIn  The plug-in's memory (GetSize bytes).
  \return         False when the allocation failed.
*/
// 0x83193408
bool PacketPlayer::CreateInstance(PlugIn *pPlugIn, void *)
{
    PacketPlayer *pThis = static_cast<PacketPlayer *>(pPlugIn);
    Initialize(pThis, offsetof(PacketPlayer, mAttribute));

    unsigned int cursor = reinterpret_cast<unsigned int>(pThis) + sizeof(PacketPlayer);
    float *pDeclickBuffer;
    LinearAlloc(pDeclickBuffer, cursor, pThis->GetOutputChannels() * sizeof(float), 8);
    pThis->mDeclickBufferOffset = static_cast<unsigned short>(reinterpret_cast<unsigned int>(pDeclickBuffer) - reinterpret_cast<unsigned int>(pThis));

    pThis->mpRequestExternal = static_cast<RequestExternal *>(pThis->GetSystem()->Alloc(sizeof(RequestExternal),
                                                                                        "PacketPlayer RequestExternal array"));
    if (!pThis->mpRequestExternal)
        return false;

    pThis->mPlayRequestInfo.state = REQUESTSTATE_FREE;
    pThis->mMaxChannels = pThis->GetOutputChannels();
    pThis->mAttribute[ATTRIBUTE_GETTIMEPLAYED].f64 = 0.0;
    pThis->mSubmittedPackets.Reset();
    pThis->mCurrentSamplesPlayed = 0;
    pThis->mNumDeclickSamples = 0;
    pThis->mDcOffsetsGathered = 0;
    pThis->mPreviousSampleRate = pThis->GetSystem()->GetSampleRate();
    pThis->mNextFeedSlotToFill = 0;
    pThis->mNextFeedSlotToFree = 0;

    for (int feedIndex = 0; feedIndex < MAX_DECODERFEEDS; feedIndex++)
    {
        pThis->mFeedDesc[feedIndex].feedState = FEEDSTATE_FREE;
        pThis->mFeedDesc[feedIndex].pPacket = NULL;
    }

    pThis->mTimerClient.SetContext(pThis);
    pThis->mTimerClient.SetCallback(RwacTimerClient);
    pThis->GetSystem()->AddTimerClient(&pThis->mTimerClient, TimerClient::STAGE_BEFORE_PROCESS);
    return true;
}

/**
  \brief Releases the player: removes the timer client and frees the request's source state.
*/
// 0x831820B0
void PacketPlayer::ReleaseEvent()
{
    GetSystem()->RemoveTimerClient(&mTimerClient);
    if (mpRequestExternal)
        GetSystem()->Free(mpRequestExternal);
}

/**
  \brief Handles an event (Event): queues a play, stop or packet submission for the mixer thread, or answers whether
  a packet is done.
  \param event             The event (EventId).
  \param pParameterBuffer  The event's parameters (PlayParams, SubmitParams, IsPacketDoneParams).
*/
// 0x83193570
void PacketPlayer::EventEvent(int event, void *pParameterBuffer)
{
    System *pSystem = GetSystem();

    if (event == EVENT_PLAY)
    {
        PlayParams *pPlayParams = static_cast<PlayParams *>(pParameterBuffer);
        PlayCommand *pCommand = static_cast<PlayCommand *>(pSystem->GetCommandSlot(sizeof(PlayCommand)));
        pCommand->handler = PlayHandler;
        pCommand->pObject = this;
        pCommand->sampleFormat = pPlayParams->sampleFormat;
        pCommand->sampleRate = pPlayParams->sampleRate;
        pCommand->numChannels = pPlayParams->numChannels;
    }
    else if (event == EVENT_STOP)
    {
        pSystem->SetHandler(StopHandler, this);
    }
    else if (event == EVENT_SUBMIT)
    {
        SubmitCommand *pCommand = static_cast<SubmitCommand *>(pSystem->GetCommandSlot(sizeof(SubmitCommand)));
        pCommand->handler = SubmitHandler;
        pCommand->pObject = this;
        pCommand->packet = static_cast<SubmitParams *>(pParameterBuffer)->packet;
    }
    else if (event == EVENT_ISPACKETDONE)
    {
        IsPacketDoneParams *pParams = static_cast<IsPacketDoneParams *>(pParameterBuffer);
        Packet *pPacket = pParams->packet;
        bool isQueued = false;

        // Still in the submitted queue?
        for (Packet *pNext = mSubmittedPackets.Head(); pNext; pNext = pNext->GetNext())
        {
            if (pNext == pPacket)
            {
                isQueued = true;
                break;
            }
        }

        // Fed to the decoder and not decoded yet?
        if (!isQueued)
        {
            for (int feedIndex = 0; feedIndex < MAX_DECODERFEEDS; feedIndex++)
            {
                if (mFeedDesc[feedIndex].pPacket == pPacket)
                {
                    isQueued = (mFeedDesc[feedIndex].feedState != FEEDSTATE_DECODECOMPLETED);
                    break;
                }
            }
        }

        if (isQueued)
            pParams->isPacketDone = static_cast<float>(BOOLEAN_FALSE);
        else
            pParams->isPacketDone = static_cast<float>(BOOLEAN_TRUE);
    }
}

/**
  \brief Command handler of EVENT_PLAY, run by the mixer thread: takes the format of the packets to come and queues
  the request (the timer client starts it).
  \param pCommand  The PlayCommand.
  \return          Size of the command.
*/
// 0x8318BA88
int PacketPlayer::PlayHandler(Command *pCommand)
{
    PacketPlayer *pThis;
    PlayCommand *pPlayCommand;
    System::HandlerGetThis(pCommand, &pThis, &pPlayCommand);

    pThis->mPlayRequestInfo.pDecoder = NULL;
    pThis->mPlayRequestInfo.sampleFormat = static_cast<unsigned char>(pPlayCommand->sampleFormat);
    pThis->mPlayRequestInfo.sampleRate = pPlayCommand->sampleRate;
    pThis->mPlayRequestInfo.numChannels = static_cast<unsigned char>(pPlayCommand->numChannels);
    pThis->mPlayRequestInfo.state = REQUESTSTATE_QUEUED;

    RequestExternal *pRequestExternal = &pThis->mpRequestExternal[0];
    pRequestExternal->numSamplesFed = 0;
    pRequestExternal->codec = pThis->mPlayRequestInfo.sampleFormat;

    // The request was just queued, so this never starts it here (the binary keeps the test).
    if (!IsPlaying(pThis->mPlayRequestInfo.state))
        pThis->StartPlaying();

    return sizeof(PlayCommand);
}

/**
  \brief Command handler of EVENT_STOP, run by the mixer thread: ends the request, empties the queue and the feed
  slots, and starts the declick.
  \param pCommand  The command.
  \return          Size of the command.
*/
// 0x83173B18
int PacketPlayer::StopHandler(Command *pCommand)
{
    PacketPlayer *pThis = static_cast<PacketPlayer *>(pCommand->pObject);

    MemSet(&pThis->mPlayRequestInfo, 0, sizeof(pThis->mPlayRequestInfo));
    pThis->mPlayRequestInfo.state = REQUESTSTATE_COMPLETE;

    Packet *pPacket = pThis->mSubmittedPackets.Dequeue();
    while (pPacket != NULL)
        pPacket = pThis->mSubmittedPackets.Dequeue();

    for (int feedIndex = 0; feedIndex < MAX_DECODERFEEDS; feedIndex++)
    {
        pThis->mFeedDesc[feedIndex].feedState = FEEDSTATE_FREE;
        pThis->mFeedDesc[feedIndex].pPacket = NULL;
    }

    pThis->mNextFeedSlotToFill = 0;
    pThis->mNextFeedSlotToFree = 0;

    // Process fades the output out over this many samples.
    pThis->mNumDeclickSamples = 16;
    return sizeof(Command);
}

/**
  \brief Command handler of EVENT_SUBMIT, run by the mixer thread: queues the packet.
  \param pCommand  The SubmitCommand.
  \return          Size of the command.
*/
// 0x83173BE0
int PacketPlayer::SubmitHandler(Command *pCommand)
{
    PacketPlayer *pThis;
    SubmitCommand *pSubmitCommand;
    System::HandlerGetThis(pCommand, &pThis, &pSubmitCommand);

    pThis->mSubmittedPackets.Enqueue(pSubmitCommand->packet);
    return sizeof(SubmitCommand);
}

/**
  \brief Feeds the queued packets to the decoder while feed slots are free.
  \param resetDecoder  RESET_DECODER for the first packet of a request (FEEDTYPE_NEW).
  \return              True when at least one packet was fed.
*/
// 0x83182108
bool PacketPlayer::SubmitNextPacket(PacketPlayer::DecoderReset resetDecoder)
{
    bool wasFed = false;

    while (mSubmittedPackets.Head() != NULL)
    {
        int slot;
        if (!GetFeedSlot(&slot))
            break;

        Packet *pPacket = mSubmittedPackets.Dequeue();
        RequestExternal *pRequestExternal = &mpRequestExternal[0];
        pRequestExternal->feedSlotLatest = static_cast<unsigned char>(slot);
        mFeedDesc[slot].pPacket = pPacket;

        PlayFeedDesc *pFeedDesc = &mFeedDesc[pRequestExternal->feedSlotLatest];
        pFeedDesc->feedState = FEEDSTATE_FED;
        pFeedDesc->packetSamplesPlayed = 0;
        pFeedDesc->decoderRequestHandle = mPlayRequestInfo.pDecoder->Feed(pPacket->GetData(),
            static_cast<int>(pPacket->GetNumSamples()),
            resetDecoder == RESET_DECODER ? Decoder::FEEDTYPE_NEW : Decoder::FEEDTYPE_CONTINUE, 0, NULL, 0);

        wasFed = true;
        pRequestExternal->numSamplesFed += pPacket->GetNumSamples();
    }

    return wasFed;
}

/**
  \brief Timer client, run every mixer frame: frees the feeds the decoder has finished, updates the time played,
  and starts the queued request and feeds its packets while feed slots are free.
  \param pContext  The player.
*/
// 0x8318BB28
void PacketPlayer::RwacTimerClient(void *pContext, float)
{
    PacketPlayer *pThis = static_cast<PacketPlayer *>(pContext);
    if (pThis->GetVoice()->IsExpelled())
        return;

    pThis->FeedCleanup();

    if (!IsPlaying(pThis->mPlayRequestInfo.state))
    {
        pThis->mAttribute[ATTRIBUTE_GETTIMEPLAYED].f64 = 0.0;
        return;
    }

    pThis->mAttribute[ATTRIBUTE_GETTIMEPLAYED].f64 =
        static_cast<double>(pThis->mCurrentSamplesPlayed) / pThis->mPlayRequestInfo.sampleRate;

    while (IsPlaying(pThis->mPlayRequestInfo.state)
           && pThis->mFeedDesc[pThis->mNextFeedSlotToFill].feedState == FEEDSTATE_FREE)
    {
        if (pThis->mPlayRequestInfo.state == REQUESTSTATE_QUEUED)
        {
            // No decoder or nothing to feed yet: try again next frame.
            if (!pThis->StartPlaying())
                return;
            pThis->mPlayRequestInfo.state = REQUESTSTATE_FEEDING;
        }

        if (pThis->mPlayRequestInfo.state == REQUESTSTATE_FEEDING
            && pThis->mFeedDesc[pThis->mNextFeedSlotToFill].feedState == FEEDSTATE_FREE)
        {
            if (!pThis->SubmitNextPacket(DONT_RESET_DECODER))
                return;
        }
    }
}

/**
  \brief Frees the feed slots whose packets the decoder has used up.
*/
// 0x83173C28
void PacketPlayer::FeedCleanup()
{
    for (int feedIndex = 0; feedIndex < MAX_DECODERFEEDS; feedIndex++)
    {
        if (mFeedDesc[feedIndex].feedState == FEEDSTATE_DECODECOMPLETED
            && mPlayRequestInfo.pDecoder->GetSamplesRemaining(mFeedDesc[feedIndex].decoderRequestHandle) == 0)
        {
            mFeedDesc[feedIndex].feedState = FEEDSTATE_FREE;
            mFeedDesc[feedIndex].pPacket = NULL;
        }
    }
}

/**
  \brief Appends a packet to the queue.
  \param pPacket  The packet.
*/
// 0x8315DBC8
void PacketQueue::Enqueue(Packet *pPacket)
{
    if (pQueueHead == NULL)
        pQueueHead = pPacket;
    else
        pQueueTail->SetNext(pPacket);

    pQueueTail = pPacket;
    pPacket->SetNext(NULL);
}

/**
  \brief Takes the packet at the head of the queue.
  \return  The packet, or NULL when the queue is empty.
*/
// 0x8315DC00
Packet *PacketQueue::Dequeue()
{
    Packet *pNextPacket = NULL;

    if (pQueueHead != NULL)
    {
        pNextPacket = pQueueHead;
        pQueueHead = pQueueHead->GetNext();
        if (pQueueHead == NULL)
            pQueueTail = NULL;
        pNextPacket->SetNext(NULL);
    }

    return pNextPacket;
}

/**
  \brief Takes the next feed slot if it is free.
  \param pSlot  Receives the slot.
  \return       False when the slot is still in use.
*/
// 0x83173CB0
bool PacketPlayer::GetFeedSlot(int *pSlot)
{
    if (mFeedDesc[mNextFeedSlotToFill].feedState == FEEDSTATE_FREE)
    {
        *pSlot = mNextFeedSlotToFill;
        mNextFeedSlotToFill = IncrementCircularIndex(mNextFeedSlotToFill, MAX_DECODERFEEDS);
        return true;
    }
    return false;
}

/**
  \brief Finds the decoder type of a sample format.
  \param pDecoderRegistry  The system's decoder registry.
  \param codec             The sample format (index into sDecoderGuidLut).
  \return                  The decoder handle, NULL when that decoder is not registered.
*/
// 0x8315DC38
void *PacketPlayer::GetDecoderHandle(DecoderRegistry *pDecoderRegistry, int codec)
{
    return pDecoderRegistry->GetDecoderHandle(sDecoderGuidLut[codec].guid);
}

/**
  \brief Starts the queued request: creates its decoder and feeds the packets queued so far.
  \return  False when the decoder could not be created.
*/
// 0x83182258
bool PacketPlayer::StartPlaying()
{
    bool succeeded = false;
    System *pSystem = GetSystem();
    RequestExternal *pRequestExternal = &mpRequestExternal[0];

    pSystem->Lock();

    DecoderRegistry *pDecoderRegistry = GetSystem()->GetDecoderRegistry();
    void *decoderHandle = GetDecoderHandle(pDecoderRegistry, pRequestExternal->codec);
    mPlayRequestInfo.pDecoder = pDecoderRegistry->DecoderFactory(decoderHandle, mPlayRequestInfo.numChannels, MAX_DECODERFEEDS,
                                                                 GetSystem());
    if (mPlayRequestInfo.pDecoder)
    {
        mPlayRequestInfo.decoderInstanceSize = static_cast<unsigned short>(mPlayRequestInfo.pDecoder->GetInstanceSize());
        SubmitNextPacket(RESET_DECODER);
        succeeded = true;
    }

    pSystem->Unlock();
    return succeeded;
}

} // namespace core
} // namespace audio
} // namespace rw
