// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgNISSubtitle: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGNISSUBTITLE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGNISSUBTITLE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Show the subtitle with hash fSubtitleHash during an NIS (non-interactive sequence). Nothing in
/// the binary builds it (no Lua post binding either). Handled only in Lua
/// (cMsgNISSubtitle_HandleMessage_LuaBinding, the handler BindAllMessageHandlersToLua creates).
class cMsgNISSubtitle : public Hermes::Message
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
        unsigned int fSubtitleHash;

        StaticData(EventSys::Hash32, unsigned int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[1];
private:
    unsigned int fSubtitleHash;

public:
    static unsigned int _GetSize();

    // 0x827AC5D8
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x92CF84C3);    // EventSys::Hash32("cMsgNISSubtitle")
    }

    // 0x827AC5F0
    cMsgNISSubtitle(unsigned int SubtitleHash)
        : Hermes::Message(_GetKind(), sizeof(cMsgNISSubtitle), 0)
        , fSubtitleHash(SubtitleHash)
    {
    }

    unsigned int GetSubtitleHash() const;

    void SetSubtitleHash(unsigned int);

    // 0x827AC628
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGNISSUBTITLE_H
