// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgDataSysResetSystem: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGDATASYSRESETSYSTEM_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGDATASYSRESETSYSTEM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::BackEndState_Replay::OnLeave (leaving the replay) to
/// Sk8::Presentation::ReceiveDataSysResetSystemMsg, which resets the presentation's data system
/// (IDataSysClient::ResetSystem).
class cMsgDataSysResetSystem : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 5,
    };

    static const Hermes::MessageDef MessageDefinition;

    static unsigned int _GetSize();

    // 0x82E47FD0
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xF83CCE1A);    // EventSys::Hash32("cMsgDataSysResetSystem")
    }

    // 0x838EE898
    cMsgDataSysResetSystem()
        : Hermes::Message(_GetKind(), sizeof(cMsgDataSysResetSystem), 0)
    {
    }

    // 0x83906558
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGDATASYSRESETSYSTEM_H
