// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgInputEvent: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGINPUTEVENT_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGINPUTEVENT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "input/inputsk8.h"

/// Sent by Sk8::Input::GameInputManager::GenerateGameInputEvents to
/// Sk8::Skater::ActionGraphInputListener::ReceiveInputEventMsg, which, when fInputIndex is its
/// player (mPlayerId), queues an InputEvent action graph event carrying fInputEvent.
class cMsgInputEvent : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 6,
    };

    /// The message as data (kind, port and field values): Deliver builds the message from it
    /// and enqueues it (posted) or sends it at once.
    struct StaticData : public Hermes::StaticData
    {
        const Sk8::Input::InputSK8 *fInput;
        Sk8::Input::eInputEvent fInputEvent;
        int fInputIndex;

        StaticData(EventSys::Hash32, const Sk8::Input::InputSK8 *, Sk8::Input::eInputEvent, int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    const Sk8::Input::InputSK8 *fInput;
    Sk8::Input::eInputEvent fInputEvent;
    int fInputIndex;

public:
    static unsigned int _GetSize();

    // 0x827AA808
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x7381D2E7);    // EventSys::Hash32("cMsgInputEvent")
    }

    // 0x827AA820
    cMsgInputEvent(const Sk8::Input::InputSK8 *Input, Sk8::Input::eInputEvent InputEvent, int InputIndex)
        : Hermes::Message(_GetKind(), sizeof(cMsgInputEvent), 0)
        , fInput(Input)
        , fInputEvent(InputEvent)
        , fInputIndex(InputIndex)
    {
    }

    // 0x827AA860
    const Sk8::Input::InputSK8 *GetInput() const
    {
        return fInput;
    }

    void SetInput(const Sk8::Input::InputSK8 *);

    // 0x82A3C320
    Sk8::Input::eInputEvent GetInputEvent() const
    {
        return fInputEvent;
    }

    void SetInputEvent(Sk8::Input::eInputEvent);

    // 0x827AA870
    int GetInputIndex() const
    {
        return fInputIndex;
    }

    void SetInputIndex(int);

    // 0x827AA880
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGINPUTEVENT_H
