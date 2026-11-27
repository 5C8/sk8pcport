// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgSecurityGaveUp: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGSECURITYGAVEUP_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGSECURITYGAVEUP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::Behaviours::BreakOffChase::Begin when a security guard breaks off its chase (it is
/// no longer registered as a chaser or warner) and by Lua (the cMsgSecurityGaveUp_PostMessage
/// binding), through the challenge event broadcaster: fID is the guard's living-world ID
/// (Sk8::ILivingEntity::mID). Handled only in Lua (cMsgSecurityGaveUp_HandleMessage_LuaBinding, the
/// handler BindAllMessageHandlersToLua creates).
class cMsgSecurityGaveUp : public Hermes::Message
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

    // 0x827AE630
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x5F1EAA2B);    // EventSys::Hash32("cMsgSecurityGaveUp")
    }

    // 0x827AE648
    cMsgSecurityGaveUp(int ID)
        : Hermes::Message(_GetKind(), sizeof(cMsgSecurityGaveUp), 0)
        , fID(ID)
    {
    }

    // 0x827AE680
    int GetID() const
    {
        return fID;
    }

    void SetID(int);

    // 0x827AE690
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGSECURITYGAVEUP_H
