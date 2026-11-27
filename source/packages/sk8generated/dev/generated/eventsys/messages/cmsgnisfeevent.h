// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgNISFEEvent: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGNISFEEVENT_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGNISFEEVENT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Front-end event fID from an NIS (non-interactive sequence): posted by
/// ICEUserChannelFreeze::FireEvent, ICEUserChannelOverlays::UpdateFrameBegin,
/// Sk8::Scene::Scene::UnBindToGame and Lua script (cMsgNISFEEvent_PostMessage_LuaBinding).
class cMsgNISFEEvent : public Hermes::Message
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
        int fID;

        StaticData(EventSys::Hash32, int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    int fID;

public:
    static unsigned int _GetSize();

    // 0x827ABCF0
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x4EB59F71);    // EventSys::Hash32("cMsgNISFEEvent")
    }

    // 0x827ABD08
    cMsgNISFEEvent(int ID)
        : Hermes::Message(_GetKind(), sizeof(cMsgNISFEEvent), 0)
        , fID(ID)
    {
    }

    // 0x827ABD40
    int GetID() const
    {
        return fID;
    }

    void SetID(int);

    // 0x827ABD50
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGNISFEEVENT_H
