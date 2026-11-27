// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgNISChallengeNotify: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGNISCHALLENGENOTIFY_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGNISCHALLENGENOTIFY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Challenge notification from an NIS (non-interactive sequence): posted by
/// Sk8::NISManager::ReceiveNISMgrCompleteMsg, Sk8::Scene::Scene::Update,
/// ICEUserChannelFreeze::FireEvent and Lua script (cMsgNISChallengeNotify_PostMessage_LuaBinding);
/// handled by Sk8::Challenge::cChallengeSignUpManager.
class cMsgNISChallengeNotify : public Hermes::Message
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
        int fNotificationID;

        StaticData(EventSys::Hash32, int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    int fNotificationID;

public:
    static unsigned int _GetSize();

    // 0x827ABA38
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x95C091D3);    // EventSys::Hash32("cMsgNISChallengeNotify")
    }

    // 0x827ABA50
    cMsgNISChallengeNotify(int NotificationID)
        : Hermes::Message(_GetKind(), sizeof(cMsgNISChallengeNotify), 0)
        , fNotificationID(NotificationID)
    {
    }

    // 0x827ABA88
    int GetNotificationID() const
    {
        return fNotificationID;
    }

    void SetNotificationID(int);

    // 0x827ABA98
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGNISCHALLENGENOTIFY_H
