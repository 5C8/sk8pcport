// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgAssetPresCollection: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGASSETPRESCOLLECTION_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGASSETPRESCOLLECTION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "assman/assetid.h"
#include "assman/assetloader.h"

/// Built up by cAssetStreamManager (its mPresCollectionMsg, sent and reset by
/// SendPresCollectionMsg): the high, low and proxy collections of a streamed asset with their
/// states and request callbacks, and whether their registration is deferred.
/// Sk8::PresThreadMsgMan::ReceiveCollectionMsg processes each collection whose state is not -1
/// (PresThreadMsgMan::ProcessCollection) and sends cMsgAssetPresRegCollection (state not 0) or
/// cMsgAssetPresDRegCollection for it.
class cMsgAssetPresCollection : public Hermes::Message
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
        assman::cAssetID fHighID;
        assman::cAssetID fLowID;
        assman::cAssetID fProxyID;
        int fHighState;
        int fLowState;
        int fProxyState;
        assman::cAssetRequestCallback *fHighCallback;
        assman::cAssetRequestCallback *fLowCallback;
        assman::cAssetRequestCallback *fProxyCallback;
        bool fDeferred;

        StaticData(EventSys::Hash32, assman::cAssetID, assman::cAssetID, assman::cAssetID, int, int, int, assman::cAssetRequestCallback *, assman::cAssetRequestCallback *, assman::cAssetRequestCallback *, bool);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    assman::cAssetID fHighID;
    assman::cAssetID fLowID;
    assman::cAssetID fProxyID;
    int fHighState;
    int fLowState;
    int fProxyState;
    assman::cAssetRequestCallback *fHighCallback;
    assman::cAssetRequestCallback *fLowCallback;
    assman::cAssetRequestCallback *fProxyCallback;
    bool fDeferred;

public:
    static unsigned int _GetSize();

    // 0x827A81B0
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x753E3FA1);    // EventSys::Hash32("cMsgAssetPresCollection")
    }

    // 0x827A81C8
    cMsgAssetPresCollection(assman::cAssetID _HighID, assman::cAssetID _LowID, assman::cAssetID _ProxyID,
                            int _HighState, int _LowState, int _ProxyState,
                            assman::cAssetRequestCallback *_HighCallback,
                            assman::cAssetRequestCallback *_LowCallback,
                            assman::cAssetRequestCallback *_ProxyCallback, bool _Deferred)
        : Hermes::Message(_GetKind(), sizeof(cMsgAssetPresCollection), 0)
        , fHighID(_HighID)
        , fLowID(_LowID)
        , fProxyID(_ProxyID)
        , fHighState(_HighState)
        , fLowState(_LowState)
        , fProxyState(_ProxyState)
        , fHighCallback(_HighCallback)
        , fLowCallback(_LowCallback)
        , fProxyCallback(_ProxyCallback)
        , fDeferred(_Deferred)
    {
    }

    // 0x82CAD1A8
    assman::cAssetID GetHighID() const
    {
        return fHighID;
    }

    // 0x8287F540
    void SetHighID(assman::cAssetID _HighID)
    {
        fHighID = _HighID;
    }

    // 0x82CAD1B8
    assman::cAssetID GetLowID() const
    {
        return fLowID;
    }

    // 0x8287F550
    void SetLowID(assman::cAssetID _LowID)
    {
        fLowID = _LowID;
    }

    // 0x82CAD1C8
    assman::cAssetID GetProxyID() const
    {
        return fProxyID;
    }

    // 0x8287F560
    void SetProxyID(assman::cAssetID _ProxyID)
    {
        fProxyID = _ProxyID;
    }

    // 0x827A8250
    int GetHighState() const
    {
        return fHighState;
    }

    // 0x8287F570
    void SetHighState(int HighState)
    {
        fHighState = HighState;
    }

    // 0x827A8260
    int GetLowState() const
    {
        return fLowState;
    }

    // 0x8287F580
    void SetLowState(int LowState)
    {
        fLowState = LowState;
    }

    // 0x827A8270
    int GetProxyState() const
    {
        return fProxyState;
    }

    // 0x8287F590
    void SetProxyState(int ProxyState)
    {
        fProxyState = ProxyState;
    }

    // 0x827A8280
    assman::cAssetRequestCallback *GetHighCallback() const
    {
        return fHighCallback;
    }

    // 0x8287F5A0
    void SetHighCallback(assman::cAssetRequestCallback *HighCallback)
    {
        fHighCallback = HighCallback;
    }

    // 0x827A8290
    assman::cAssetRequestCallback *GetLowCallback() const
    {
        return fLowCallback;
    }

    // 0x8287F5B0
    void SetLowCallback(assman::cAssetRequestCallback *LowCallback)
    {
        fLowCallback = LowCallback;
    }

    // 0x827A82A0
    assman::cAssetRequestCallback *GetProxyCallback() const
    {
        return fProxyCallback;
    }

    // 0x8287F5C0
    void SetProxyCallback(assman::cAssetRequestCallback *ProxyCallback)
    {
        fProxyCallback = ProxyCallback;
    }

    // 0x827A82B0
    bool GetDeferred() const
    {
        return fDeferred;
    }

    // 0x8287F5D0
    void SetDeferred(bool Deferred)
    {
        fDeferred = Deferred;
    }

    // 0x827A82C0
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGASSETPRESCOLLECTION_H
