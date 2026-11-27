// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgTimerExpired: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGTIMEREXPIRED_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGTIMEREXPIRED_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Posted only by Lua (the cMsgTimerExpired_PostMessage binding) when timer fTimerID has expired;
/// the challenge broadcaster's send template for it
/// (Sk8::Challenge::cChallengeEventBroadcaster::SendMsg<cMsgTimerExpired>) exists but is never
/// called. Handled only in Lua (cMsgTimerExpired_HandleMessage_LuaBinding, the handler
/// BindAllMessageHandlersToLua creates).
class cMsgTimerExpired : public Hermes::Message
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
        int fTimerID;

        StaticData(EventSys::Hash32, int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    int fTimerID;

public:
    static unsigned int _GetSize();

    // 0x827B0090
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x69572ED6);    // EventSys::Hash32("cMsgTimerExpired")
    }

    // 0x827B00A8
    cMsgTimerExpired(int TimerID)
        : Hermes::Message(_GetKind(), sizeof(cMsgTimerExpired), 0)
        , fTimerID(TimerID)
    {
    }

    // 0x827B00E0
    int GetTimerID() const
    {
        return fTimerID;
    }

    void SetTimerID(int);

    // 0x827B00F0
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGTIMEREXPIRED_H
