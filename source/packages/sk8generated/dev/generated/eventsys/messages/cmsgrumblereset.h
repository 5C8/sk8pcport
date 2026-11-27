// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgRumbleReset: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGRUMBLERESET_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGRUMBLERESET_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "scaffold/core/input/xenonpad.h"
/// Posted from Lua (the cMsgRumbleReset_PostMessage binding) to Sk8::PlayerUI, which resets the
/// vibration of the player's controller (Sk8::Input::Vibration::Reset); fReset is not read by the
/// handler.
class cMsgRumbleReset : public Hermes::Message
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
        bool fReset;

        StaticData(EventSys::Hash32, bool);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    bool fReset;

public:
    static unsigned int _GetSize();

    // 0x827AE280
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xD82EBCF6);    // EventSys::Hash32("cMsgRumbleReset")
    }

    // 0x827AE298
    cMsgRumbleReset(bool Reset)
        : Hermes::Message(_GetKind(), sizeof(cMsgRumbleReset), 0)
        , fReset(Reset)
    {
    }

    // 0x827AE2D0
    bool GetReset() const
    {
        return fReset;
    }

    void SetReset(bool);

    // 0x827AE2E0
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGRUMBLERESET_H
