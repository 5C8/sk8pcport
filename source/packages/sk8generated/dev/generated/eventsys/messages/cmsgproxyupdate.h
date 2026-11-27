// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgProxyUpdate: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGPROXYUPDATE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGPROXYUPDATE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by cAssetStreamSystem::UpdateProxyMap and Lua (the cMsgProxyUpdate_PostMessage binding) to
/// Sk8::PresThreadMsgMan::ReceiveProxyUpdateMsg, which, once the presentation exists, hands the
/// rectangle fX1..fX2, fZ1..fZ2 to the world presentation (Sk8::WorldPresentation::ProxyUpdate).
class cMsgProxyUpdate : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 3,
    };

    /// The message as data (kind, port and field values): Deliver builds the message from it
    /// and enqueues it (posted) or sends it at once.
    struct StaticData : public Hermes::StaticData
    {
        float fX1;
        float fX2;
        float fZ1;
        float fZ2;

        StaticData(EventSys::Hash32, float, float, float, float);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    float fX1;
    float fX2;
    float fZ1;
    float fZ2;

public:
    static unsigned int _GetSize();

    // 0x827AD7A0
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x6803A99F);    // EventSys::Hash32("cMsgProxyUpdate")
    }

    // 0x827AD7B8
    cMsgProxyUpdate(float X1, float X2, float Z1, float Z2)
        : Hermes::Message(_GetKind(), sizeof(cMsgProxyUpdate), 0)
        , fX1(X1)
        , fX2(X2)
        , fZ1(Z1)
        , fZ2(Z2)
    {
    }

    // 0x827AD800
    float GetX1() const
    {
        return fX1;
    }

    void SetX1(float);

    // 0x827AD810
    float GetX2() const
    {
        return fX2;
    }

    void SetX2(float);

    // 0x827AD820
    float GetZ1() const
    {
        return fZ1;
    }

    void SetZ1(float);

    // 0x827AD830
    float GetZ2() const
    {
        return fZ2;
    }

    void SetZ2(float);

    // 0x827AD840
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGPROXYUPDATE_H
