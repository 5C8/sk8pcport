// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgRenderCharacter: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGRENDERCHARACTER_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGRENDERCHARACTER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "assman/assetid.h"
#include "command/commanddata.h"
#include "rw/math/vpu/matrix44.h"

/// Sent by PreviewMarqueeAssetsLoaded::OnComplete to Sk8::Presentation: updates the character
/// rendered from recipe fRecipeID (fRecipeType) at fTransformation; fCommand holds Sk8::eCommand
/// update flags.
class cMsgRenderCharacter : public Hermes::Message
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
        Sk8::eRecipeType fRecipeType;
        rw::math::vpu::Matrix44 fTransformation;
        Sk8::eCommand fCommand;

        StaticData(EventSys::Hash32, assman::cAssetID, Sk8::eRecipeType, rw::math::vpu::Matrix44, Sk8::eCommand);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    assman::cAssetID fRecipeID;
    Sk8::eRecipeType fRecipeType;
    rw::math::vpu::Matrix44 fTransformation;
    Sk8::eCommand fCommand;

public:
    static unsigned int _GetSize();

    // 0x827ADD38
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x60952CFC);    // EventSys::Hash32("cMsgRenderCharacter")
    }

    // 0x827ADD50
    cMsgRenderCharacter(assman::cAssetID _RecipeID, Sk8::eRecipeType _RecipeType, rw::math::vpu::Matrix44 _Transformation, Sk8::eCommand _Command)
        : Hermes::Message(_GetKind(), sizeof(cMsgRenderCharacter), 0)
        , fRecipeID(_RecipeID)
        , fRecipeType(_RecipeType)
        , fTransformation(_Transformation)
        , fCommand(_Command)
    {
    }

    // 0x82E47C90
    assman::cAssetID GetRecipeID() const
    {
        return fRecipeID;
    }

    void SetRecipeID(assman::cAssetID);

    // 0x82E47CA0
    Sk8::eRecipeType GetRecipeType() const
    {
        return fRecipeType;
    }

    void SetRecipeType(Sk8::eRecipeType);

    // 0x82E47CB0
    rw::math::vpu::Matrix44 GetTransformation() const
    {
        return fTransformation;
    }

    void SetTransformation(rw::math::vpu::Matrix44);

    // 0x82E47CF8
    Sk8::eCommand GetCommand() const
    {
        return fCommand;
    }

    void SetCommand(Sk8::eCommand);

    // 0x827ADDD8
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGRENDERCHARACTER_H
