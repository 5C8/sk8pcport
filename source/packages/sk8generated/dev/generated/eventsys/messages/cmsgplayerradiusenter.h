// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgPlayerRadiusEnter: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGPLAYERRADIUSENTER_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGPLAYERRADIUSENTER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::AI::AISkaterManager::UpdateSkaterDistanceCallbackMessages, for a skater distance
/// callback (AISkaterManager::RegisterSkaterDistanceCallbackMessage), when the squared distance
/// between the local skater and skater fPlayerID drops to or below the callback's boundaryDistSqr
/// (fDistance, a squared distance) after being above it, and by Lua (the
/// cMsgPlayerRadiusEnter_PostMessage binding), through the challenge event broadcaster. Handled
/// only in Lua (cMsgPlayerRadiusEnter_HandleMessage_LuaBinding, the handler
/// BindAllMessageHandlersToLua creates).
class cMsgPlayerRadiusEnter : public Hermes::Message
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
        float fDistance;
        int fPlayerID;

        StaticData(EventSys::Hash32, float, int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    float fDistance;
    int fPlayerID;

public:
    static unsigned int _GetSize();

    // 0x827ACD88
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xE84A37DE);    // EventSys::Hash32("cMsgPlayerRadiusEnter")
    }

    // 0x827ACDA0
    cMsgPlayerRadiusEnter(float Distance, int PlayerID)
        : Hermes::Message(_GetKind(), sizeof(cMsgPlayerRadiusEnter), 0)
        , fDistance(Distance)
        , fPlayerID(PlayerID)
    {
    }

    // 0x827ACDD8
    float GetDistance() const
    {
        return fDistance;
    }

    void SetDistance(float);

    // 0x827ACDE8
    int GetPlayerID() const
    {
        return fPlayerID;
    }

    void SetPlayerID(int);

    // 0x827ACDF8
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGPLAYERRADIUSENTER_H
