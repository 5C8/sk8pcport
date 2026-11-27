// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgLocationRemoved: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGLOCATIONREMOVED_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGLOCATIONREMOVED_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Location fHashName (the hash of its name) was removed: the counterpart of cMsgLocationAdded.
/// Nothing in the binary builds it (no Lua post binding either); the challenge broadcaster's send
/// template for it
/// (Sk8::Events::Queues::ThreadSafeSinglePortBroadcaster::SendMsg<cMsgLocationRemoved>) exists but
/// is never called. Handled only in Lua (cMsgLocationRemoved_HandleMessage_LuaBinding, the handler
/// BindAllMessageHandlersToLua creates).
class cMsgLocationRemoved : public Hermes::Message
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
        unsigned int fHashName;

        StaticData(EventSys::Hash32, unsigned int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    unsigned int fHashName;

public:
    static unsigned int _GetSize();

    // 0x827AB2F8
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x1A31B406);    // EventSys::Hash32("cMsgLocationRemoved")
    }

    // 0x827AB310
    cMsgLocationRemoved(unsigned int HashName)
        : Hermes::Message(_GetKind(), sizeof(cMsgLocationRemoved), 0)
        , fHashName(HashName)
    {
    }

    unsigned int GetHashName() const;

    void SetHashName(unsigned int);

    // 0x827AB348
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGLOCATIONREMOVED_H
