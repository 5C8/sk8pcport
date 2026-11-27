// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgAssetDeferPresRegArena: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGASSETDEFERPRESREGARENA_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGASSETDEFERPRESREGARENA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "assman/assetid.h"
#include "assman/assetloader.h"
#include "scaffold/singletons/thefileloader.h"
#include "generated/eventsys/messages/cmsgassetpresdregcollection.h"
#include "generated/eventsys/messages/cmsgassetpresregcollection.h"
#include "generated/eventsys/messages/cmsgproxyupdate.h"
#include "render/imageoperateman.h"
/// Sent by cAssetStreamSystem::UpdateAssetStreamManager to
/// Sk8::PresThreadMsgMan::ReceiveDeferRegArenaMsg on the presentation thread, which adds fArenaID
/// to the presentation's arena reference counter and, when that succeeds, looks the arena up and
/// registers it with the presentation as deferred (Presentation::RegDeferredArena, passing
/// fCallback); otherwise it calls fCallback at once.
class cMsgAssetDeferPresRegArena : public Hermes::Message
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
        assman::cAssetID fArenaID;
        assman::cAssetRequestCallback *fCallback;

        StaticData(EventSys::Hash32, assman::cAssetID, assman::cAssetRequestCallback *);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    assman::cAssetID fArenaID;
    assman::cAssetRequestCallback *fCallback;

public:
    static unsigned int _GetSize();

    // 0x827A8070
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x91772140);    // EventSys::Hash32("cMsgAssetDeferPresRegArena")
    }

    // 0x827A8088
    cMsgAssetDeferPresRegArena(assman::cAssetID _ArenaID, assman::cAssetRequestCallback *_Callback)
        : Hermes::Message(_GetKind(), sizeof(cMsgAssetDeferPresRegArena), 0)
        , fArenaID(_ArenaID)
        , fCallback(_Callback)
    {
    }

    // 0x82CAD178
    assman::cAssetID GetArenaID() const
    {
        return fArenaID;
    }

    void SetArenaID(assman::cAssetID);

    // 0x827A80C0
    assman::cAssetRequestCallback *GetCallback() const
    {
        return fCallback;
    }

    void SetCallback(assman::cAssetRequestCallback *);

    // 0x827A80D0
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGASSETDEFERPRESREGARENA_H
