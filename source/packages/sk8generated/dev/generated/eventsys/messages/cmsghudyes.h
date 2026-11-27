// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgHUDYes: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGHUDYES_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGHUDYES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// HUD event posted from Lua script (cMsgHUDYes_PostMessage_LuaBinding) when the player answers
/// yes; handled by Sk8::Challenge::cChallengeSignUpManager. No fields.
class cMsgHUDYes : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 7,
    };

    /// The message as data (kind, port): Deliver builds the message from it
    /// and enqueues it (posted) or sends it at once.
    struct StaticData : public Hermes::StaticData
    {
        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;

    static unsigned int _GetSize();

    // 0x827AA780
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xE4A8382F);    // EventSys::Hash32("cMsgHUDYes")
    }

    // 0x827AA798
    cMsgHUDYes()
        : Hermes::Message(_GetKind(), sizeof(cMsgHUDYes), 0)
    {
    }

    // 0x827AA7C8
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGHUDYES_H
