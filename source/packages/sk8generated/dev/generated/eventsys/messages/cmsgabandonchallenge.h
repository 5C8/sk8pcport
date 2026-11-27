// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgAbandonChallenge: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGABANDONCHALLENGE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGABANDONCHALLENGE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "generated/attribsys/classes/challenges_hash.h"
#include "challenge/progressionmanager.h"
/// The player abandons the current challenge or event (Options quit/leave popups, sign-up poster,
/// accepting a game invite); IsQuitting is true when quitting out (QuitPopupCallback, invite from
/// the main menu).
class cMsgAbandonChallenge : public Hermes::Message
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
        bool fIsQuitting;

        StaticData(EventSys::Hash32, bool);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    bool fIsQuitting;

public:
    static unsigned int _GetSize();

    // 0x827A7950
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x85DA01E5);    // EventSys::Hash32("cMsgAbandonChallenge")
    }

    // 0x827A7968
    cMsgAbandonChallenge(bool IsQuitting)
        : Hermes::Message(_GetKind(), sizeof(cMsgAbandonChallenge), 0)
        , fIsQuitting(IsQuitting)
    {
    }

    // 0x827A79A0
    bool GetIsQuitting() const
    {
        return fIsQuitting;
    }

    void SetIsQuitting(bool);

    // 0x827A79B0
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGABANDONCHALLENGE_H
