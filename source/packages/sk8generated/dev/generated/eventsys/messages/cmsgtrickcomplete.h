// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgTrickComplete: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGTRICKCOMPLETE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGTRICKCOMPLETE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "scaffold/util/FastString.h"
#include "generated/eventsys/messages/cmsglinetimerexpired.h"
/// Sent by Sk8::Physics::GenerateScoringMessages for each finished trick, by Lua (the
/// cMsgTrickComplete_PostMessage binding) and by Deliver, through the challenge event broadcaster;
/// handled by Sk8::Challenge::ChallengeScoringSystem::ReceiveTrickCompleteMsg, which, while the
/// line timer runs, extends it by mExtendTime seconds.
class cMsgTrickComplete : public Hermes::Message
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
        Util::FastString<36> fTrickName;
        int fTrickIndex;
        int fTrickType;
        int fPlayerID;
        int fTrickScore;
        int fTrickReversed;
        int fTrickEntry;

        StaticData(EventSys::Hash32, Util::FastString<36>, int, int, int, int, int, int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    Util::FastString<36> fTrickName;
    int fTrickIndex;
    int fTrickType;
    int fPlayerID;
    int fTrickScore;
    int fTrickReversed;
    int fTrickEntry;

public:
    static unsigned int _GetSize();

    // 0x827B0380
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x92CC9BBD);    // EventSys::Hash32("cMsgTrickComplete")
    }

    // 0x827E6180
    cMsgTrickComplete(Util::FastString<36> _TrickName, int _TrickIndex, int _TrickType, int _PlayerID, int _TrickScore, int _TrickReversed, int _TrickEntry)
        : Hermes::Message(_GetKind(), sizeof(cMsgTrickComplete), 0)
    {
        // Assigned, not copy-constructed: the binary clears fTrickName (FastString's default
        // constructor) before copying the name in.
        fTrickName = _TrickName;
        fTrickIndex = _TrickIndex;
        fTrickType = _TrickType;
        fPlayerID = _PlayerID;
        fTrickScore = _TrickScore;
        fTrickReversed = _TrickReversed;
        fTrickEntry = _TrickEntry;
    }

    Util::FastString<36> GetTrickName() const;

    void SetTrickName(Util::FastString<36>);

    // 0x827B0398
    int GetTrickIndex() const
    {
        return fTrickIndex;
    }

    void SetTrickIndex(int);

    // 0x827B03A8
    int GetTrickType() const
    {
        return fTrickType;
    }

    void SetTrickType(int);

    // 0x827B03B8
    int GetPlayerID() const
    {
        return fPlayerID;
    }

    void SetPlayerID(int);

    // 0x827B03C8
    int GetTrickScore() const
    {
        return fTrickScore;
    }

    void SetTrickScore(int);

    // 0x827B03D8
    int GetTrickReversed() const
    {
        return fTrickReversed;
    }

    void SetTrickReversed(int);

    // 0x827B03E8
    int GetTrickEntry() const
    {
        return fTrickEntry;
    }

    void SetTrickEntry(int);

    // 0x827B03F8
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGTRICKCOMPLETE_H
