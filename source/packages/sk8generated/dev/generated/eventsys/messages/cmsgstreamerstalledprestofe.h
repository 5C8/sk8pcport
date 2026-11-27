// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgStreamerStalledPresToFE: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGSTREAMERSTALLEDPRESTOFE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGSTREAMERSTALLEDPRESTOFE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "rw/core/debug/device.h"
#include "recipes/marqueeskaterloader.h"
#include "script/luacommon.h"
#include "state/StateState.h"
#include "util/xml/xmlwriter.h"
#line 18

/// Sent by Sk8::GameModule::DoLoadScreenOnStreamerStalled and Lua (the
/// cMsgStreamerStalledPresToFE_PostMessage binding) to
/// Sk8::FE::FrontEndManager::ReceiveStreamerStalledPresToFEMsg, which shows (fStreamerIsStalled
/// true) or hides the streamer stall screen (ShowStreamerStall).
class cMsgStreamerStalledPresToFE : public Hermes::Message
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
        bool fStreamerIsStalled;

        StaticData(EventSys::Hash32, bool);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    bool fStreamerIsStalled;

public:
    static unsigned int _GetSize();

    // 0x827AFDB8
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xAD5A2F76);    // EventSys::Hash32("cMsgStreamerStalledPresToFE")
    }

    // 0x827AFDD0
    cMsgStreamerStalledPresToFE(bool StreamerIsStalled)
        : Hermes::Message(_GetKind(), sizeof(cMsgStreamerStalledPresToFE), 0)
        , fStreamerIsStalled(StreamerIsStalled)
    {
    }

    // 0x827AFE08
    bool GetStreamerIsStalled() const
    {
        return fStreamerIsStalled;
    }

    void SetStreamerIsStalled(bool);

    // 0x827AFE18
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGSTREAMERSTALLEDPRESTOFE_H
