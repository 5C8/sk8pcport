// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgStopSpeechByChannel: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGSTOPSPEECHBYCHANNEL_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGSTOPSPEECHBYCHANNEL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "audio/music/musictasks.h"

/// Sent by Sk8::Audio::AudioSystem::StopSpeechByChannel through the audio system's
/// AudioEventBroadcaster. Handled by Sk8::Audio::AudioSystem::StopSpeechByChannelMsg (handler added
/// by the AudioSystem constructor), which stops the speech playing on channel fChannel
/// (Sk8::Audio::Sk8SpeechSystem::StopSpeechByChannel), and in Lua
/// (cMsgStopSpeechByChannel_HandleMessage_LuaBinding); Lua has no binding that posts it.
class cMsgStopSpeechByChannel : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 10,
    };

    /// The message as data (kind, port and field values): Deliver builds the message from it
    /// and enqueues it (posted) or sends it at once.
    struct StaticData : public Hermes::StaticData
    {
        Sk8::Audio::eSpeechChannels fChannel;

        StaticData(EventSys::Hash32, Sk8::Audio::eSpeechChannels);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    Sk8::Audio::eSpeechChannels fChannel;

public:
    static unsigned int _GetSize();

    // 0x827AFD28
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x75052452);    // EventSys::Hash32("cMsgStopSpeechByChannel")
    }

    // 0x827AFD40
    cMsgStopSpeechByChannel(Sk8::Audio::eSpeechChannels Channel)
        : Hermes::Message(_GetKind(), sizeof(cMsgStopSpeechByChannel), 0)
        , fChannel(Channel)
    {
    }

    // 0x828BCF40
    Sk8::Audio::eSpeechChannels GetChannel() const
    {
        return fChannel;
    }

    void SetChannel(Sk8::Audio::eSpeechChannels);

    // 0x827AFD78
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGSTOPSPEECHBYCHANNEL_H
