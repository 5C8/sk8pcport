// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgSkaterPushed: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGSKATERPUSHED_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGSKATERPUSHED_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::Physics::PhysOutModule_MissionSystem::Update for the local skater, at most once
/// every 60 updates (mPushMessageDelay), when the board is physically pushing
/// (PhysOut_SkateboardMotion::mIsPhysicallyPushing), and by Lua (the cMsgSkaterPushed_PostMessage
/// binding), through the challenge event broadcaster: player fPlayerID and the push attempts
/// (rising edges of PhysOut_Intents::mIsPushing) counted since the last message (fPushAttempts,
/// then reset). Handled only in Lua (cMsgSkaterPushed_HandleMessage_LuaBinding, the handler
/// BindAllMessageHandlersToLua creates).
class cMsgSkaterPushed : public Hermes::Message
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
        int fPushAttempts;

        StaticData(EventSys::Hash32, int, int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    int fPlayerID;
    int fPushAttempts;

public:
    static unsigned int _GetSize();

    // 0x827AF850
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x11474FFA);    // EventSys::Hash32("cMsgSkaterPushed")
    }

    // 0x827AF868
    cMsgSkaterPushed(int PlayerID, int PushAttempts)
        : Hermes::Message(_GetKind(), sizeof(cMsgSkaterPushed), 0)
        , fPlayerID(PlayerID)
        , fPushAttempts(PushAttempts)
    {
    }

    // 0x827AF8A0
    int GetPlayerID() const
    {
        return fPlayerID;
    }

    void SetPlayerID(int);

    // 0x827AF8B0
    int GetPushAttempts() const
    {
        return fPushAttempts;
    }

    void SetPushAttempts(int);

    // 0x827AF8C0
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGSKATERPUSHED_H
