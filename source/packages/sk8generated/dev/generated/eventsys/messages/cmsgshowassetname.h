// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgShowAssetName: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGSHOWASSETNAME_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGSHOWASSETNAME_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "fe/fe_util.h"

/// Sent by Sk8::CACSelectionRing::DebugOutputAssetInfo to
/// Sk8::Presentation::ReceiveDrawCACAssetInfoMsg, which keeps fAttribList (the attribute lines of
/// the selected create-a-character asset) in mFECACAssetAttribs for the debug display.
class cMsgShowAssetName : public Hermes::Message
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
        Sk8::FE::FEStringList fAttribList;

        StaticData(EventSys::Hash32, Sk8::FE::FEStringList);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    Sk8::FE::FEStringList fAttribList;

public:
    static unsigned int _GetSize();

    // 0x827AF590
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x7CB1493D);    // EventSys::Hash32("cMsgShowAssetName")
    }

    // 0x827AF5A8
    cMsgShowAssetName(Sk8::FE::FEStringList _AttribList)
        : Hermes::Message(_GetKind(), sizeof(cMsgShowAssetName), 0)
        , fAttribList(_AttribList)
    {
    }

    // 0x82E47F38
    Sk8::FE::FEStringList GetAttribList() const
    {
        return fAttribList;
    }

    void SetAttribList(Sk8::FE::FEStringList);

    // 0x827AF630
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGSHOWASSETNAME_H
