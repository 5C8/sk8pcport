// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgSecurityKnockedDown: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGSECURITYKNOCKEDDOWN_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGSECURITYKNOCKEDDOWN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::Behaviours::PedestrianColliding::Begin when the pedestrian that starts colliding is
/// a security guard (it has the Sk8::ISecurityGuard interface), and by Lua (the
/// cMsgSecurityKnockedDown_PostMessage binding), through the challenge event broadcaster: fID is
/// the guard's living-world ID (Sk8::ILivingEntity::mID). Handled only in Lua
/// (cMsgSecurityKnockedDown_HandleMessage_LuaBinding, the handler BindAllMessageHandlersToLua
/// creates).
class cMsgSecurityKnockedDown : public Hermes::Message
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

    // 0x827AE6D0
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x88C76DFA);    // EventSys::Hash32("cMsgSecurityKnockedDown")
    }

    // 0x827AE6E8
    cMsgSecurityKnockedDown(int ID)
        : Hermes::Message(_GetKind(), sizeof(cMsgSecurityKnockedDown), 0)
        , fID(ID)
    {
    }

    // 0x827AE720
    int GetID() const
    {
        return fID;
    }

    void SetID(int);

    // 0x827AE730
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGSECURITYKNOCKEDDOWN_H
