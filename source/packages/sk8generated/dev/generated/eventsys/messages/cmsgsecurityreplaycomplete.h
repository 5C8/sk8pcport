// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgSecurityReplayComplete: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGSECURITYREPLAYCOMPLETE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGSECURITYREPLAYCOMPLETE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "eventsys/runtime/eventdef.h"

/// Posted only by Lua (the cMsgSecurityReplayComplete_PostMessage binding) when security replay
/// fSecurityReplayID has finished playing. Handled only in Lua
/// (cMsgSecurityReplayComplete_HandleMessage_LuaBinding, the handler BindAllMessageHandlersToLua
/// creates).
class cMsgSecurityReplayComplete : public Hermes::Message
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
        int fSecurityReplayID;

        StaticData(EventSys::Hash32, int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[1];
private:
    int fSecurityReplayID;

public:
    static unsigned int _GetSize();

    // 0x827AE770
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x195854A5);    // EventSys::Hash32("cMsgSecurityReplayComplete")
    }

    // 0x827AE788
    cMsgSecurityReplayComplete(int SecurityReplayID)
        : Hermes::Message(_GetKind(), sizeof(cMsgSecurityReplayComplete), 0)
        , fSecurityReplayID(SecurityReplayID)
    {
    }

    // 0x827AE7C0
    int GetSecurityReplayID() const
    {
        return fSecurityReplayID;
    }

    void SetSecurityReplayID(int);

    // 0x827AE7D0
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGSECURITYREPLAYCOMPLETE_H
