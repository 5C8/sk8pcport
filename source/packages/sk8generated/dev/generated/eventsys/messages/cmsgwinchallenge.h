// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgWinChallenge: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGWINCHALLENGE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGWINCHALLENGE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Lua::ModuleChallenge::WinChallenge and Lua (the cMsgWinChallenge_PostMessage binding) to
/// Sk8::VisualDirector::VDWriter::ReceiveWinChallengeMsg, which restarts its time since the last
/// challenge win (mTimeSinceWinChallenge = 0).
class cMsgWinChallenge : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 4,
    };

    /// The message as data (kind, port and field values): Deliver builds the message from it
    /// and enqueues it (posted) or sends it at once.
    struct StaticData : public Hermes::StaticData
    {
        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;

    static unsigned int _GetSize();

    // 0x827B09F0
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x6514FCC2);    // EventSys::Hash32("cMsgWinChallenge")
    }

    // 0x827B0A08
    cMsgWinChallenge()
        : Hermes::Message(_GetKind(), sizeof(cMsgWinChallenge), 0)
    {
    }

    // 0x827B0A38
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGWINCHALLENGE_H
