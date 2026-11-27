// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgSetSubtitle: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGSETSUBTITLE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGSETSUBTITLE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::Audio::Sk8SpeechSystem::ShowSubtitle, Sk8::FE::SubTitler::Update and Lua (the
/// cMsgSetSubtitle_PostMessage binding) to Sk8::FE::FrontEndManager::ReceiveSubtitleMsg, which sets
/// the front end's generic subtitle text to the line fHalID identifies
/// (FESubtitle::SetSubtitleText).
class cMsgSetSubtitle : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 8,
    };

    /// The message as data (kind, port and field values): Deliver builds the message from it
    /// and enqueues it (posted) or sends it at once.
    struct StaticData : public Hermes::StaticData
    {
        int fHalID;

        StaticData(EventSys::Hash32, int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    int fHalID;

public:
    static unsigned int _GetSize();

    // 0x827AF468
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x61363201);    // EventSys::Hash32("cMsgSetSubtitle")
    }

    // 0x827AF480
    cMsgSetSubtitle(int HalID)
        : Hermes::Message(_GetKind(), sizeof(cMsgSetSubtitle), 0)
        , fHalID(HalID)
    {
    }

    // 0x827AF4B8
    int GetHalID() const
    {
        return fHalID;
    }

    void SetHalID(int);

    // 0x827AF4C8
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGSETSUBTITLE_H
