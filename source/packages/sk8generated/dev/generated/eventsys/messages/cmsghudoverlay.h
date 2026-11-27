// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgHUDOverlay: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGHUDOVERLAY_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGHUDOVERLAY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::BackEndState_FreeSkate::ReceiveInput, Sk8::BackEndState_SignUpPoster::OnOutroDone
/// and Sk8::BackEndState_ProChallenge::OnEnterState and by Lua (the cMsgHUDOverlay_PostMessage
/// binding), through the challenge event broadcaster; no fields. Handled by
/// Sk8::Challenge::cChallengeSignUpManager::ReceiveDPadUpMessage (handler added by the
/// cChallengeSignUpManager constructor), which clears the sign-up indicators (locations and
/// triggers of the SBM, Thrasher and tutorial sign-ups) and updates the sign-up state with
/// DUPPressed.
class cMsgHUDOverlay : public Hermes::Message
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
        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;

    static unsigned int _GetSize();

    // 0x827AA4D8
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x4116DB66);    // EventSys::Hash32("cMsgHUDOverlay")
    }

    // 0x827AA4F0
    cMsgHUDOverlay()
        : Hermes::Message(_GetKind(), sizeof(cMsgHUDOverlay), 0)
    {
    }

    // 0x827AA520
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGHUDOVERLAY_H
