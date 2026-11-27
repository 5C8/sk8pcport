// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgInputPatternHeld: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGINPUTPATTERNHELD_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGINPUTPATTERNHELD_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Posted only by Lua (the cMsgInputPatternHeld_PostMessage binding): the recognizer pattern
/// fPatternName is held on controller fInputIndex. Handled by
/// Sk8::Skater::ActionGraphInputListener::ReceivePatternHeldMsg (handler added by the
/// ActionGraphInputListener constructor), which, for the listener's player, asks for a held-pattern
/// intent (mGenerateHeldPatternIntent) when fPatternName is (ignoring case) its candidate pattern
/// for holding.
class cMsgInputPatternHeld : public Hermes::Message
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
        const char *fPatternName;
        int fInputIndex;

        StaticData(EventSys::Hash32, const char *, int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    const char *fPatternName;
    int fInputIndex;

public:
    static unsigned int _GetSize();

    // 0x827AA9B0
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x95D81395);    // EventSys::Hash32("cMsgInputPatternHeld")
    }

    // 0x827AA9C8
    cMsgInputPatternHeld(const char *PatternName, int InputIndex)
        : Hermes::Message(_GetKind(), sizeof(cMsgInputPatternHeld), 0)
        , fPatternName(PatternName)
        , fInputIndex(InputIndex)
    {
    }

    // 0x827AAA00
    const char *GetPatternName() const
    {
        return fPatternName;
    }

    void SetPatternName(const char *);

    // 0x827AAA10
    int GetInputIndex() const
    {
        return fInputIndex;
    }

    void SetInputIndex(int);

    // 0x827AAA20
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGINPUTPATTERNHELD_H
