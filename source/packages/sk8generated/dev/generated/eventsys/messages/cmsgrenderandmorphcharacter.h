// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgRenderAndMorphCharacter: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGRENDERANDMORPHCHARACTER_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGRENDERANDMORPHCHARACTER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "assman/assetid.h"
#include "command/commanddata.h"
#include "rw/math/vpu/matrix44.h"
#include <string.h>

/// Handled by Sk8::Presentation::ReceiveRenderAndMorphCharacterMsg, which looks up the character
/// schema fRecipeID in cGameAssetManager and hands it to the Create-A-Character presentation
/// (Sk8::CACPresentation::AddRecipeAndMorph) with the head and body morphs, the transform
/// fTransformation and the command fCmd. No C++ code calls its constructor or Post directly.
class cMsgRenderAndMorphCharacter : public Hermes::Message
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
        Sk8::tMorphInfo fvMorphInfoHead;
        Sk8::tMorphInfo fvMorphInfoBody;
        rw::math::vpu::Matrix44 fTransformation;
        int fCmd;

        StaticData(EventSys::Hash32, assman::cAssetID, Sk8::tMorphInfo, Sk8::tMorphInfo, rw::math::vpu::Matrix44, int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    assman::cAssetID fRecipeID;
    Sk8::tMorphInfo fvMorphInfoHead;
    Sk8::tMorphInfo fvMorphInfoBody;
    rw::math::vpu::Matrix44 fTransformation;
    int fCmd;

public:
    static unsigned int _GetSize();

    // 0x827ADBD0
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x21C424C5);    // EventSys::Hash32("cMsgRenderAndMorphCharacter")
    }

    // 0x827ADBE8
    cMsgRenderAndMorphCharacter(assman::cAssetID _RecipeID, Sk8::tMorphInfo _vMorphInfoHead, Sk8::tMorphInfo _vMorphInfoBody, rw::math::vpu::Matrix44 _Transformation, int _Cmd)
        : Hermes::Message(_GetKind(), sizeof(cMsgRenderAndMorphCharacter), 0)
        , fRecipeID(_RecipeID)
        , fvMorphInfoHead(_vMorphInfoHead)
        , fvMorphInfoBody(_vMorphInfoBody)
        , fTransformation(_Transformation)
        , fCmd(_Cmd)
    {
    }

    // 0x82E47D08
    assman::cAssetID GetRecipeID() const
    {
        return fRecipeID;
    }

    void SetRecipeID(assman::cAssetID);

    // 0x82E47D18
    Sk8::tMorphInfo GetvMorphInfoHead() const
    {
        return fvMorphInfoHead;
    }

    void SetvMorphInfoHead(Sk8::tMorphInfo);

    // 0x82E47D60
    Sk8::tMorphInfo GetvMorphInfoBody() const
    {
        return fvMorphInfoBody;
    }

    void SetvMorphInfoBody(Sk8::tMorphInfo);

    // 0x82E47DA8
    rw::math::vpu::Matrix44 GetTransformation() const
    {
        return fTransformation;
    }

    void SetTransformation(rw::math::vpu::Matrix44);

    // 0x827ADCE8
    int GetCmd() const
    {
        return fCmd;
    }

    void SetCmd(int);

    // 0x827ADCF8
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGRENDERANDMORPHCHARACTER_H
