// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgShopSpeechEnded: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGSHOPSPEECHENDED_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGSHOPSPEECHENDED_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::Audio::Sk8SpeechSystem::EventFinished and Lua (the cMsgShopSpeechEnded_PostMessage
/// binding) to Sk8::FE::FrontEndManager::ReceiveShopSpeechEndedMsg (handler added by
/// FrontEndManager::Initialize), which stops the talking animation of the skate shop state showing
/// (clerk, store or lounge).
class cMsgShopSpeechEnded : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 8,
    };

    /// The message as data (kind, port and field values): Deliver builds the message from it
    /// and enqueues it (posted) or sends it at once.
    struct StaticData : public Hermes::StaticData
    {
        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;

    static unsigned int _GetSize();

    // 0x827AF508
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x134131B0);    // EventSys::Hash32("cMsgShopSpeechEnded")
    }

    // 0x827AF520
    cMsgShopSpeechEnded()
        : Hermes::Message(_GetKind(), sizeof(cMsgShopSpeechEnded), 0)
    {
    }

    // 0x827AF550
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGSHOPSPEECHENDED_H
