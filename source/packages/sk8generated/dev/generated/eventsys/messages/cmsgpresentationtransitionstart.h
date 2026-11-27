// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgPresentationTransitionStart: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGPRESENTATIONTRANSITIONSTART_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGPRESENTATIONTRANSITIONSTART_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "command/commanddata.h"

/// Sent by Sk8::TransitionManager::RunTransition to
/// Sk8::Presentation::ReceivePresentationTransitionStartMsg, which starts the visual transition
/// fVisualTransitionType in direction fVisualTransitionDirection
/// (Sk8::TransitionPresentation::StartTransition).
class cMsgPresentationTransitionStart : public Hermes::Message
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
        Sk8::eVisualTransitionType fVisualTransitionType;
        Sk8::eVisualTransitionDirection fVisualTransitionDirection;

        StaticData(EventSys::Hash32, Sk8::eVisualTransitionType, Sk8::eVisualTransitionDirection);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    Sk8::eVisualTransitionType fVisualTransitionType;
    Sk8::eVisualTransitionDirection fVisualTransitionDirection;

public:
    static unsigned int _GetSize();

    // 0x827AD420
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x5D08E80A);    // EventSys::Hash32("cMsgPresentationTransitionStart")
    }

    // 0x827AD438
    cMsgPresentationTransitionStart(Sk8::eVisualTransitionType VisualTransitionType, Sk8::eVisualTransitionDirection VisualTransitionDirection)
        : Hermes::Message(_GetKind(), sizeof(cMsgPresentationTransitionStart), 0)
        , fVisualTransitionType(VisualTransitionType)
        , fVisualTransitionDirection(VisualTransitionDirection)
    {
    }

    // 0x82E47FB0
    Sk8::eVisualTransitionType GetVisualTransitionType() const
    {
        return fVisualTransitionType;
    }

    void SetVisualTransitionType(Sk8::eVisualTransitionType);

    // 0x82E47FC0
    Sk8::eVisualTransitionDirection GetVisualTransitionDirection() const
    {
        return fVisualTransitionDirection;
    }

    void SetVisualTransitionDirection(Sk8::eVisualTransitionDirection);

    // 0x827AD470
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGPRESENTATIONTRANSITIONSTART_H
