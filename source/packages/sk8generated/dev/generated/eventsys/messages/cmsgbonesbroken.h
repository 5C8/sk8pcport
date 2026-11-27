// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgBonesBroken: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGBONESBROKEN_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGBONESBROKEN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::Physics::GenerateScoringMessages when the number of the skater's physics bones at
/// damage level eDAMAGELEVEL_BROKEN changes (to a positive count, or back to zero from a positive
/// one), and by Lua (the cMsgBonesBroken_PostMessage binding), through the challenge event
/// broadcaster: fBonesCount is the new count, fPlayerID the skater's player ID. Handled only in Lua
/// (cMsgBonesBroken_HandleMessage_LuaBinding, the handler BindAllMessageHandlersToLua creates).
class cMsgBonesBroken : public Hermes::Message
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
        int fBonesCount;

        StaticData(EventSys::Hash32, int, int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    int fPlayerID;
    int fBonesCount;

public:
    static unsigned int _GetSize();

    // 0x827A8EB0
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x1E32BC46);    // EventSys::Hash32("cMsgBonesBroken")
    }

    // 0x827A8EC8
    cMsgBonesBroken(int PlayerID, int BonesCount)
        : Hermes::Message(_GetKind(), sizeof(cMsgBonesBroken), 0)
        , fPlayerID(PlayerID)
        , fBonesCount(BonesCount)
    {
    }

    // 0x827A8F00
    int GetPlayerID() const
    {
        return fPlayerID;
    }

    void SetPlayerID(int);

    // 0x827A8F10
    int GetBonesCount() const
    {
        return fBonesCount;
    }

    void SetBonesCount(int);

    // 0x827A8F20
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGBONESBROKEN_H
