// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgPostChallengeDisplayExit: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGPOSTCHALLENGEDISPLAYEXIT_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGPOSTCHALLENGEDISPLAYEXIT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Posted by Sk8::Flow::StateOnlineGame::DisplayFinalResults and from Lua (the
/// cMsgPostChallengeDisplayExit_PostMessage binding) to leave the post-challenge results display.
/// No C++ handler in the binary (Lua handles it).
class cMsgPostChallengeDisplayExit : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 7,
    };

    /// The message as data (kind, port and field values): Deliver builds the message from it
    /// and enqueues it (posted) or sends it at once.
    struct StaticData : public Hermes::StaticData
    {
        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;

    static unsigned int _GetSize();

    // 0x827AD240
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x6DD2E3C4);    // EventSys::Hash32("cMsgPostChallengeDisplayExit")
    }

    // 0x827AD258
    cMsgPostChallengeDisplayExit()
        : Hermes::Message(_GetKind(), sizeof(cMsgPostChallengeDisplayExit), 0)
    {
    }

    // 0x827AD288
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGPOSTCHALLENGEDISPLAYEXIT_H
