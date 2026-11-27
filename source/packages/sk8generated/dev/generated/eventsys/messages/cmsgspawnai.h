// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgSpawnAi: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGSPAWNAI_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGSPAWNAI_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "rw/math/vpu/matrix44affine.h"

/// Sent by Sk8::AI::AISkaterManager::SpawnAISkater to Sk8::PlayerUI::ReceiveAiSpawnMsg, which
/// (never in a network game) sends the player's simulation proxy a spawn command (Sk8::AiSpawnData:
/// fSpawnMatrix, fAiIndex, fClientType, fRecipeId and fSkaterProfileName, shorter than 32
/// characters).
class cMsgSpawnAi : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 4,
    };

    /// The message as data (kind, port and field values): Deliver builds the message from it
    /// and enqueues it (posted) or sends it at once.
    struct StaticData : public Hermes::StaticData
    {
        rw::math::vpu::Matrix44Affine fSpawnMatrix;
        int fAiIndex;
        int fClientType;
        int fRecipeId;
        const char *fSkaterProfileName;

        StaticData(EventSys::Hash32, rw::math::vpu::Matrix44Affine, int, int, int, const char *);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    rw::math::vpu::Matrix44Affine fSpawnMatrix;
    int fAiIndex;
    int fClientType;
    int fRecipeId;
    const char *fSkaterProfileName;

public:
    static unsigned int _GetSize();

    // 0x827AFA30
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x3405243E);    // EventSys::Hash32("cMsgSpawnAi")
    }

    // 0x827AFA48
    cMsgSpawnAi(rw::math::vpu::Matrix44Affine _SpawnMatrix, int _AiIndex, int _ClientType, int _RecipeId, const char *_SkaterProfileName)
        : Hermes::Message(_GetKind(), sizeof(cMsgSpawnAi), 0)
        , fSpawnMatrix(_SpawnMatrix)
        , fAiIndex(_AiIndex)
        , fClientType(_ClientType)
        , fRecipeId(_RecipeId)
        , fSkaterProfileName(_SkaterProfileName)
    {
    }

    // 0x83099148
    rw::math::vpu::Matrix44Affine GetSpawnMatrix() const
    {
        return fSpawnMatrix;
    }

    void SetSpawnMatrix(rw::math::vpu::Matrix44Affine);

    // 0x827AFAE0
    int GetAiIndex() const
    {
        return fAiIndex;
    }

    void SetAiIndex(int);

    // 0x827AFAF0
    int GetClientType() const
    {
        return fClientType;
    }

    void SetClientType(int);

    // 0x827AFB00
    int GetRecipeId() const
    {
        return fRecipeId;
    }

    void SetRecipeId(int);

    // 0x827AFB10
    const char *GetSkaterProfileName() const
    {
        return fSkaterProfileName;
    }

    void SetSkaterProfileName(const char *);

    // 0x827AFB20
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGSPAWNAI_H
