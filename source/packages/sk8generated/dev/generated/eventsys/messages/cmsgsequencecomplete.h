// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgSequenceComplete: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGSEQUENCECOMPLETE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGSEQUENCECOMPLETE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::Physics::GenerateScoringMessages when the skater's trick sequence has completed
/// (mSequenceCompleted of the physics output's Scoring2 state), and by Lua (the
/// cMsgSequenceComplete_PostMessage binding), through the challenge event broadcaster: fPlayerID is
/// the skater's player ID; the other fields come from the Scoring2 state's finished sequence
/// (mFinishedSequenceScore, mFinishedSequenceStartVisualGameTick,
/// mFinishedSequenceReplayStartFrameNumber as fStartTick, mFinishedSequenceTrickCount,
/// mFinishedSequenceStoredTrickCount, mFinishedSequenceStartSimGameTick), fWipedout is set when a
/// wipeout interrupted the trick or the skater just wiped out. Handled only in Lua
/// (cMsgSequenceComplete_HandleMessage_LuaBinding, the handler BindAllMessageHandlersToLua
/// creates).
class cMsgSequenceComplete : public Hermes::Message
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
        int fPlayerID;
        int fSequenceScore;
        int fStartVisualGameTick;
        int fStartTick;
        int fTotalTrickCount;
        int fStoredTrickCount;
        bool fWipedout;
        int fStartSimGameTick;

        StaticData(EventSys::Hash32, int, int, int, int, int, int, bool, int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    int fPlayerID;
    int fSequenceScore;
    int fStartVisualGameTick;
    int fStartTick;
    int fTotalTrickCount;
    int fStoredTrickCount;
    bool fWipedout;
    int fStartSimGameTick;

public:
    static unsigned int _GetSize();

    // 0x827AECC8
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x781C092D);    // EventSys::Hash32("cMsgSequenceComplete")
    }

    // 0x827AECE0
    cMsgSequenceComplete(int PlayerID, int SequenceScore, int StartVisualGameTick, int StartTick, int TotalTrickCount, int StoredTrickCount, bool Wipedout, int StartSimGameTick)
        : Hermes::Message(_GetKind(), sizeof(cMsgSequenceComplete), 0)
        , fPlayerID(PlayerID)
        , fSequenceScore(SequenceScore)
        , fStartVisualGameTick(StartVisualGameTick)
        , fStartTick(StartTick)
        , fTotalTrickCount(TotalTrickCount)
        , fStoredTrickCount(StoredTrickCount)
        , fWipedout(Wipedout)
        , fStartSimGameTick(StartSimGameTick)
    {
    }

    // 0x827AED50
    int GetPlayerID() const
    {
        return fPlayerID;
    }

    void SetPlayerID(int);

    // 0x827AED60
    int GetSequenceScore() const
    {
        return fSequenceScore;
    }

    void SetSequenceScore(int);

    // 0x827AED70
    int GetStartVisualGameTick() const
    {
        return fStartVisualGameTick;
    }

    void SetStartVisualGameTick(int);

    // 0x827AED80
    int GetStartTick() const
    {
        return fStartTick;
    }

    void SetStartTick(int);

    // 0x827AED90
    int GetTotalTrickCount() const
    {
        return fTotalTrickCount;
    }

    void SetTotalTrickCount(int);

    // 0x827AEDA0
    int GetStoredTrickCount() const
    {
        return fStoredTrickCount;
    }

    void SetStoredTrickCount(int);

    // 0x827AEDB0
    bool GetWipedout() const
    {
        return fWipedout;
    }

    void SetWipedout(bool);

    // 0x827AEDC0
    int GetStartSimGameTick() const
    {
        return fStartSimGameTick;
    }

    void SetStartSimGameTick(int);

    // 0x827AEDD0
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGSEQUENCECOMPLETE_H
