// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgMorphAsset: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGMORPHASSET_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGMORPHASSET_H

#if defined _MSC_VER
    #pragma once
#endif

#include "assman/assetid.h"
#include "eventsys/runtime/hermes.h"
#include <string.h>
#include "command/commanddata.h"
#line 16

/// Posted by Schema::CACCharacterRecipeLoader::UpdateBodyMorphs and UpdateHeadMorphs on the
/// presentation broadcaster: the recipe's asset (fRecipeID) and its body or head morph values
/// (fvMorphInfo, each slider value split into a negative and a positive weight). Handled by
/// Sk8::Presentation::ReceiveMorphCACAssetMsg (handler added by the Presentation constructor),
/// which morphs the recipe's assets through the presentation's Sk8::CACPresentation (MorphAssets).
class cMsgMorphAsset : public Hermes::Message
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
        assman::cAssetID fRecipeID;
        Sk8::tMorphInfo fvMorphInfo;

        StaticData(EventSys::Hash32, assman::cAssetID, Sk8::tMorphInfo);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    assman::cAssetID fRecipeID;
    Sk8::tMorphInfo fvMorphInfo;

public:
    static unsigned int _GetSize();

    // 0x827AB798
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x3252D251);    // EventSys::Hash32("cMsgMorphAsset")
    }

    // 0x827AB7B0
    // _vMorphInfo comes in r5-r10 and the caller's parameter area; the binary spills r5-r10 next
    // to the rest and copies the 100 bytes with memcpy.
    cMsgMorphAsset(assman::cAssetID _RecipeID, Sk8::tMorphInfo _vMorphInfo)
        : Hermes::Message(_GetKind(), sizeof(cMsgMorphAsset), 0)
        , fRecipeID(_RecipeID)
        , fvMorphInfo(_vMorphInfo)
    {
    }

    // 0x82E47DF0
    assman::cAssetID GetRecipeID() const
    {
        return fRecipeID;
    }

    void SetRecipeID(assman::cAssetID);

    // 0x82E47E00
    Sk8::tMorphInfo GetvMorphInfo() const
    {
        return fvMorphInfo;
    }

    void SetvMorphInfo(Sk8::tMorphInfo);

    // 0x827AB850
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGMORPHASSET_H
