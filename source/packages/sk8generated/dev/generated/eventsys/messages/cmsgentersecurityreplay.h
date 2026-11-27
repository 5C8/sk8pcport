// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgEnterSecurityReplay: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGENTERSECURITYREPLAY_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGENTERSECURITYREPLAY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Posted only by Lua (the cMsgEnterSecurityReplay_PostMessage binding): enter the security replay
/// from frame fStartFrameNumber to fEndFrameNumber (auto-time fAutoTimeID). Handled in Lua
/// (cMsgEnterSecurityReplay_HandleMessage_LuaBinding);
/// Sk8::Challenge::ChallengeReplayManager::ReceiveEnterSecurityReplayMsg is an empty function.
class cMsgEnterSecurityReplay : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 5,
    };

    /// The message as data (kind, port and field values): Deliver builds the message from it
    /// and enqueues it (posted) or sends it at once.
    struct StaticData : public Hermes::StaticData
    {
        unsigned int fStartFrameNumber;
        unsigned int fEndFrameNumber;
        int fAutoTimeID;

        StaticData(EventSys::Hash32, unsigned int, unsigned int, int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    unsigned int fStartFrameNumber;
    unsigned int fEndFrameNumber;
    int fAutoTimeID;

public:
    static unsigned int _GetSize();

    // 0x827A9BF8
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x36B0F2CE);    // EventSys::Hash32("cMsgEnterSecurityReplay")
    }

    // 0x827A9C10
    cMsgEnterSecurityReplay(unsigned int StartFrameNumber, unsigned int EndFrameNumber, int AutoTimeID)
        : Hermes::Message(_GetKind(), sizeof(cMsgEnterSecurityReplay), 0)
        , fStartFrameNumber(StartFrameNumber)
        , fEndFrameNumber(EndFrameNumber)
        , fAutoTimeID(AutoTimeID)
    {
    }

    // 0x827A9C50
    unsigned int GetStartFrameNumber() const
    {
        return fStartFrameNumber;
    }

    void SetStartFrameNumber(unsigned int);

    // 0x827A9C60
    unsigned int GetEndFrameNumber() const
    {
        return fEndFrameNumber;
    }

    void SetEndFrameNumber(unsigned int);

    // 0x827A9C70
    int GetAutoTimeID() const
    {
        return fAutoTimeID;
    }

    void SetAutoTimeID(int);

    // 0x827A9C80
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGENTERSECURITYREPLAY_H
