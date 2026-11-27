// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgEnableDirectionIndicator: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGENABLEDIRECTIONINDICATOR_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGENABLEDIRECTIONINDICATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::LivingWorld::ChaseManager to Sk8::Presentation when an entity registers as a chaser
/// (fMode 3) or warner (fMode 2) or unregisters (fMode 0); fId is the entity's id.
class cMsgEnableDirectionIndicator : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 5,
    };

    /// The message as data (kind, port and field values): Deliver builds the message from it
    /// and enqueues it (posted) or sends it at once.
    struct StaticData : public Hermes::StaticData
    {
        int fMode;
        unsigned int fId;

        StaticData(EventSys::Hash32, int, unsigned int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    int fMode;
    unsigned int fId;

public:
    static unsigned int _GetSize();

    // 0x827A96C0
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xFE2F11CA);    // EventSys::Hash32("cMsgEnableDirectionIndicator")
    }

    // 0x827A96D8
    cMsgEnableDirectionIndicator(int Mode, unsigned int Id)
        : Hermes::Message(_GetKind(), sizeof(cMsgEnableDirectionIndicator), 0)
        , fMode(Mode)
        , fId(Id)
    {
    }

    // 0x827A9710
    int GetMode() const
    {
        return fMode;
    }

    void SetMode(int);

    // 0x83837D28
    unsigned int GetId() const
    {
        return fId;
    }

    void SetId(unsigned int);

    // 0x827A9720
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGENABLEDIRECTIONINDICATOR_H
