// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgBoundaryTriggered: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGBOUNDARYTRIGGERED_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGBOUNDARYTRIGGERED_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "generated/attribsys/classes/presentationmanager_hash.h"
#include "be/missions/be_followmemission.h"
#include "singletons/thejuiceskatefemanager.h"
#include "singletons/thespeechsystem.h"
#include "trigger/triggervolumeocttree.h"
/// Sent by Sk8::Challenge::cChallengeBoundaryManager::Update when a tracked player crosses
/// challenge boundary fBoundaryID (fInBoundary: the player is now inside) and by Lua (the
/// cMsgBoundaryTriggered_PostMessage binding), through the challenge event broadcaster. Handled
/// only in Lua (cMsgBoundaryTriggered_HandleMessage_LuaBinding, the handler
/// BindAllMessageHandlersToLua creates).
class cMsgBoundaryTriggered : public Hermes::Message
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
        int fBoundaryID;
        int fPlayerID;
        bool fInBoundary;

        StaticData(EventSys::Hash32, int, int, bool);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    int fBoundaryID;
    int fPlayerID;
    bool fInBoundary;

public:
    static unsigned int _GetSize();

    // 0x827A8F60
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xF84E02F8);    // EventSys::Hash32("cMsgBoundaryTriggered")
    }

    // 0x827A8F78
    cMsgBoundaryTriggered(int BoundaryID, int PlayerID, bool InBoundary)
        : Hermes::Message(_GetKind(), sizeof(cMsgBoundaryTriggered), 0)
        , fBoundaryID(BoundaryID)
        , fPlayerID(PlayerID)
        , fInBoundary(InBoundary)
    {
    }

    // 0x827A8FB8
    int GetBoundaryID() const
    {
        return fBoundaryID;
    }

    void SetBoundaryID(int);

    // 0x827A8FC8
    int GetPlayerID() const
    {
        return fPlayerID;
    }

    void SetPlayerID(int);

    // 0x827A8FD8
    bool GetInBoundary() const
    {
        return fInBoundary;
    }

    void SetInBoundary(bool);

    // 0x827A8FE8
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGBOUNDARYTRIGGERED_H
