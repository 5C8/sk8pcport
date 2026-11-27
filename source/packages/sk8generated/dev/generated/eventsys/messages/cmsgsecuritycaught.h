// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgSecurityCaught: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGSECURITYCAUGHT_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGSECURITYCAUGHT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "physics/output/data/physout_audio.h"
#include "physics/output/data/physout_scoring2.h"
#include "score/scoringinterface.h"
#include "singletons/thebackend.h"
#include "state/statetransitionhookfactory.h"
/// Sent by Sk8::Behaviours::CatchSkater::Begin when a security guard catches the skater (the guard
/// stops chasing and starts its take-down timers) and by Lua (the cMsgSecurityCaught_PostMessage
/// binding), through the challenge event broadcaster: fID is the guard's living-world ID
/// (Sk8::ILivingEntity::mID). Handled only in Lua (cMsgSecurityCaught_HandleMessage_LuaBinding, the
/// handler BindAllMessageHandlersToLua creates).
class cMsgSecurityCaught : public Hermes::Message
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

    // 0x827AE450
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xE5971816);    // EventSys::Hash32("cMsgSecurityCaught")
    }

    // 0x827AE468
    cMsgSecurityCaught(int ID)
        : Hermes::Message(_GetKind(), sizeof(cMsgSecurityCaught), 0)
        , fID(ID)
    {
    }

    // 0x827AE4A0
    int GetID() const
    {
        return fID;
    }

    void SetID(int);

    // 0x827AE4B0
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGSECURITYCAUGHT_H
