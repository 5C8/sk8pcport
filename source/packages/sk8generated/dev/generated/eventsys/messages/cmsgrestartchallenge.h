// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgRestartChallenge: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGRESTARTCHALLENGE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGRESTARTCHALLENGE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "generated/eventsys/messages/cmsgdebugwin.h"
/// Posted by ChallengeRuntime::cActivity::RestartMission,
/// Sk8::Flow::StateLoading::RestartChallengeState, the challenge debug menu
/// (Sk8::Challenge::cChallengeDebugMenu::onCommand) and from Lua (the
/// cMsgRestartChallenge_PostMessage binding): restarts the current challenge for player fPlayerID.
/// No C++ handler in the binary (Lua handles it).
class cMsgRestartChallenge : public Hermes::Message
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

        StaticData(EventSys::Hash32, int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    int fPlayerID;

public:
    static unsigned int _GetSize();

    // 0x827A7500
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x1CFE4364);    // EventSys::Hash32("cMsgRestartChallenge")
    }

    // 0x827A7518
    cMsgRestartChallenge(int PlayerID)
        : Hermes::Message(_GetKind(), sizeof(cMsgRestartChallenge), 0)
        , fPlayerID(PlayerID)
    {
    }

    // 0x827A7550
    int GetPlayerID() const
    {
        return fPlayerID;
    }

    void SetPlayerID(int);

    // 0x827A7560
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

struct lua_State;

/// Pushes the message as a Lua table of its fields (defined in messagedefs.cpp with the other
/// Lua bindings; cActivity::HandleLocalMessage takes it).
void cMsgRestartChallenge_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase);

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGRESTARTCHALLENGE_H
