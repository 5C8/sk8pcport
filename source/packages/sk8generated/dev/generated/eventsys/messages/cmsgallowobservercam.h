// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgAllowObserverCam: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGALLOWOBSERVERCAM_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGALLOWOBSERVERCAM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent from the constructor and the destructor of Sk8::SpectatorUI to
/// Sk8::Presentation::ReceiveAllowObserverCamMsg, which sets the camera presentation's
/// mEnableObserverCam to fAllow.
class cMsgAllowObserverCam : public Hermes::Message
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
        bool fAllow;

        StaticData(EventSys::Hash32, bool);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    bool fAllow;

public:
    static unsigned int _GetSize();

    // 0x827A7E70
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xA616A75D);    // EventSys::Hash32("cMsgAllowObserverCam")
    }

    // 0x827A7E88
    cMsgAllowObserverCam(bool Allow)
        : Hermes::Message(_GetKind(), sizeof(cMsgAllowObserverCam), 0)
        , fAllow(Allow)
    {
    }

    // 0x827A7EC0
    bool GetAllow() const
    {
        return fAllow;
    }

    void SetAllow(bool);

    // 0x827A7ED0
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGALLOWOBSERVERCAM_H
