// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgWorldPainter_KeyChange: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGWORLDPAINTER_KEYCHANGE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGWORLDPAINTER_KEYCHANGE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "util/WorldPainter/quadtree.h"

/// The key of a world painter layer changed (layer LayerID, new Key); handled by
/// Sk8::FE::FrontEndManager::ReceiveMsg.
class cMsgWorldPainter_KeyChange : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 9,
    };

    /// The message as data (kind, port and field values): Deliver builds the message from it
    /// and enqueues it (posted) or sends it at once.
    struct StaticData : public Hermes::StaticData
    {
        WorldPainter::eLayerID fLayerID;
        unsigned __int64 fKey;

        StaticData(EventSys::Hash32, WorldPainter::eLayerID, unsigned __int64);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    WorldPainter::eLayerID fLayerID;
    unsigned __int64 fKey;

public:
    static unsigned int _GetSize();

    // 0x827B0B18
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x65C43D49);    // EventSys::Hash32("cMsgWorldPainter_KeyChange")
    }

    // 0x827B0B30
    cMsgWorldPainter_KeyChange(WorldPainter::eLayerID _LayerID, unsigned __int64 _Key)
        : Hermes::Message(_GetKind(), sizeof(cMsgWorldPainter_KeyChange), 0)
        , fLayerID(_LayerID)
        , fKey(_Key)
    {
    }

    // 0x829B2130
    WorldPainter::eLayerID GetLayerID() const
    {
        return fLayerID;
    }

    void SetLayerID(WorldPainter::eLayerID);

    // 0x827B0B68
    unsigned __int64 GetKey() const
    {
        return fKey;
    }

    void SetKey(unsigned __int64);

    // 0x827B0B78
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGWORLDPAINTER_KEYCHANGE_H
