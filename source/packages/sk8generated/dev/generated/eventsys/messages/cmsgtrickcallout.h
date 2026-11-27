// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgTrickCallout: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGTRICKCALLOUT_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGTRICKCALLOUT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "challenge/hud/challengehudmanager.h"
#include "fe/localize/languagemanager.h"
#include "main/simpres/presthreadbroadcaster.h"
#include "util/menu/menuitem/vector.h"
/// Sent by Lua::ModuleContest::SetCalledTrickData and Lua (the cMsgTrickCallout_PostMessage
/// binding) to Sk8::FE::FrontEndManager::ReceiveTrickCalloutMsg, which starts the HUD callout of
/// trick fTrickID (HudManager::StartTrickCallout).
class cMsgTrickCallout : public Hermes::Message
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
        int fTrickID;

        StaticData(EventSys::Hash32, int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    int fTrickID;

public:
    static unsigned int _GetSize();

    // 0x827B0240
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x92C8620F);    // EventSys::Hash32("cMsgTrickCallout")
    }

    // 0x827B0258
    cMsgTrickCallout(int TrickID)
        : Hermes::Message(_GetKind(), sizeof(cMsgTrickCallout), 0)
        , fTrickID(TrickID)
    {
    }

    // 0x827B0290
    int GetTrickID() const
    {
        return fTrickID;
    }

    void SetTrickID(int);

    // 0x827B02A0
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGTRICKCALLOUT_H
