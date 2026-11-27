// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgProgressDoBoardSponsor: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGPROGRESSDOBOARDSPONSOR_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGPROGRESSDOBOARDSPONSOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::BackEndState_ShopSponsers::AcceptSponsorship and Lua (the
/// cMsgProgressDoBoardSponsor_PostMessage binding) to
/// cProgressionManager::ReceiveSponsorFlowMessage, which, by fType (0 board, of the player's board
/// sponsor brand; 1 shoe; 2 truck; otherwise wheel), unlocks the completion action of the matching
/// sponsorship challenge and queues the challenge in mSponsorFlowQueue.
class cMsgProgressDoBoardSponsor : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 4,
    };

    /// The message as data (kind, port and field values): Deliver builds the message from it
    /// and enqueues it (posted) or sends it at once.
    struct StaticData : public Hermes::StaticData
    {
        int fType;

        StaticData(EventSys::Hash32, int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    int fType;

public:
    static unsigned int _GetSize();

    // 0x827AD700
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xFA74F2F9);    // EventSys::Hash32("cMsgProgressDoBoardSponsor")
    }

    // 0x827AD718
    cMsgProgressDoBoardSponsor(int Type)
        : Hermes::Message(_GetKind(), sizeof(cMsgProgressDoBoardSponsor), 0)
        , fType(Type)
    {
    }

    // 0x827AD750
    int GetType() const
    {
        return fType;
    }

    void SetType(int);

    // 0x827AD760
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGPROGRESSDOBOARDSPONSOR_H
