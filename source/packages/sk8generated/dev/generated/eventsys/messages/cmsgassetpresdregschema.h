// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgAssetPresDRegSchema: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGASSETPRESDREGSCHEMA_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGASSETPRESDREGSCHEMA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "assman/assetid.h"
#include "assman/assetloader.h"

/// Posted by Schema::CharacterRecipeLoader::Unload and Sk8::AI::SkaterAsset::Unregister to
/// Sk8::PresThreadMsgMan, which deregisters the character recipe fRecipeID of peer fPeerID from the
/// skater presentation (Sk8::SkaterPresentation::DRegRecipe) and then notifies fCallback, if any.
class cMsgAssetPresDRegSchema : public Hermes::Message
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
        assman::cAssetID fRecipeID;
        __int64 fPeerID;
        assman::cAssetRequestCallback *fCallback;

        StaticData(EventSys::Hash32, assman::cAssetID, __int64, assman::cAssetRequestCallback *);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    assman::cAssetID fRecipeID;
    __int64 fPeerID;
    assman::cAssetRequestCallback *fCallback;

public:
    static unsigned int _GetSize();

    // 0x827A84B0
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x460F4247);    // EventSys::Hash32("cMsgAssetPresDRegSchema")
    }

    // 0x827A84C8
    cMsgAssetPresDRegSchema(assman::cAssetID _RecipeID, __int64 _PeerID, assman::cAssetRequestCallback *_Callback)
        : Hermes::Message(_GetKind(), sizeof(cMsgAssetPresDRegSchema), 0)
        , fRecipeID(_RecipeID)
        , fPeerID(_PeerID)
        , fCallback(_Callback)
    {
    }

    // 0x82CAD1F8
    assman::cAssetID GetRecipeID() const
    {
        return fRecipeID;
    }

    void SetRecipeID(assman::cAssetID);

    // 0x82CAD208
    __int64 GetPeerID() const
    {
        return fPeerID;
    }

    void SetPeerID(__int64);

    // 0x827A8508
    assman::cAssetRequestCallback *GetCallback() const
    {
        return fCallback;
    }

    void SetCallback(assman::cAssetRequestCallback *);

    // 0x827A8518
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGASSETPRESDREGSCHEMA_H
