// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgInputPattern: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGINPUTPATTERN_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGINPUTPATTERN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "input/recognizer.h"

/// Built by no code in the binary (only the handlers are created): input fInput (controller
/// fInputIndex) matched a recognizer pattern (fMatch). Handled by
/// Sk8::Skater::ActionGraphInputListener::ReceivePatternMsg (handler added by the
/// ActionGraphInputListener constructor), which, for the listener's player, queues an InputPattern
/// action-graph event with the pattern's name and speed, and remembers a kickflip or heelflip
/// pattern (or its nollie form) as the candidate for holding.
class cMsgInputPattern : public Hermes::Message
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
        Recognizer::Pattern::Match fMatch;
        int fInputIndex;

        StaticData(EventSys::Hash32, const Sk8::Input::InputSK8 *, Recognizer::Pattern::Match, int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    const Sk8::Input::InputSK8 *fInput;
    Recognizer::Pattern::Match fMatch;
    int fInputIndex;

public:
    static unsigned int _GetSize();

    // 0x827AA8C0
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x6889AA9B);    // EventSys::Hash32("cMsgInputPattern")
    }

    // 0x827AA8D8
    // _Match comes in r5:r6 (a 16-byte struct by value); the binary spills both registers to the
    // parameter area and copies the four words from there into fMatch.
    cMsgInputPattern(const Sk8::Input::InputSK8 *_Input, Recognizer::Pattern::Match _Match, int _InputIndex)
        : Hermes::Message(_GetKind(), sizeof(cMsgInputPattern), 0)
        , fInput(_Input)
        , fMatch(_Match)
        , fInputIndex(_InputIndex)
    {
    }

    // 0x827AA950
    const Sk8::Input::InputSK8 *GetInput() const
    {
        return fInput;
    }

    void SetInput(const Sk8::Input::InputSK8 *);

    // 0x82A3C330
    Recognizer::Pattern::Match GetMatch() const
    {
        return fMatch;
    }

    void SetMatch(Recognizer::Pattern::Match);

    // 0x827AA960
    int GetInputIndex() const
    {
        return fInputIndex;
    }

    void SetInputIndex(int);

    // 0x827AA970
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGINPUTPATTERN_H
