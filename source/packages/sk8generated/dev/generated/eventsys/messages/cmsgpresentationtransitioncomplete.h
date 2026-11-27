// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgPresentationTransitionComplete: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGPRESENTATIONTRANSITIONCOMPLETE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGPRESENTATIONTRANSITIONCOMPLETE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "command/commanddata.h"

/// Sent by Sk8::TransitionPresentation::Update when a visual transition has finished, to
/// Sk8::TransitionManager::ReceivePresentationTransitionCompleteMsg, which, for
/// fVisualTransitionDirection VISUAL_TRANSITION_DIRECTION_IN, sends cMsgTransitionBeginComplete to
/// the challenge manager and, for VISUAL_TRANSITION_DIRECTION_OUT, clears mIsInTransition and sends
/// cMsgTransitionEndComplete.
class cMsgPresentationTransitionComplete : public Hermes::Message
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

    // 0x827AD390
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x4E444D11);    // EventSys::Hash32("cMsgPresentationTransitionComplete")
    }

    // 0x827AD3A8
    cMsgPresentationTransitionComplete(Sk8::eVisualTransitionType VisualTransitionType, Sk8::eVisualTransitionDirection VisualTransitionDirection)
        : Hermes::Message(_GetKind(), sizeof(cMsgPresentationTransitionComplete), 0)
        , fVisualTransitionType(VisualTransitionType)
        , fVisualTransitionDirection(VisualTransitionDirection)
    {
    }

    Sk8::eVisualTransitionType GetVisualTransitionType() const;

    void SetVisualTransitionType(Sk8::eVisualTransitionType);

    // 0x82FC2EF8
    Sk8::eVisualTransitionDirection GetVisualTransitionDirection() const
    {
        return fVisualTransitionDirection;
    }

    void SetVisualTransitionDirection(Sk8::eVisualTransitionDirection);

    // 0x827AD3E0
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGPRESENTATIONTRANSITIONCOMPLETE_H
