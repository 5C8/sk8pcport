// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgFEMusicStateChange: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGFEMUSICSTATECHANGE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGFEMUSICSTATECHANGE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "fe/fe_thumbnail.h"

/// Handled by Sk8::Audio::AudioSystem (ReceiveFEStateChangeMsg) and Sk8::Presentation (an empty
/// handler): the front-end music state changed to fFEMusicState. No code in the binary posts it.
class cMsgFEMusicStateChange : public Hermes::Message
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
        Sk8::FE::eFEMusicState fFEMusicState;

        StaticData(EventSys::Hash32, Sk8::FE::eFEMusicState);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    Sk8::FE::eFEMusicState fFEMusicState;

public:
    static unsigned int _GetSize();

    // 0x827A9CC0
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x19129FF3);    // EventSys::Hash32("cMsgFEMusicStateChange")
    }

    // 0x827A9CD8
    cMsgFEMusicStateChange(Sk8::FE::eFEMusicState FEMusicState)
        : Hermes::Message(_GetKind(), sizeof(cMsgFEMusicStateChange), 0)
        , fFEMusicState(FEMusicState)
    {
    }

    // 0x828BB018
    Sk8::FE::eFEMusicState GetFEMusicState() const
    {
        return fFEMusicState;
    }

    void SetFEMusicState(Sk8::FE::eFEMusicState);

    // 0x827A9D10
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGFEMUSICSTATECHANGE_H
