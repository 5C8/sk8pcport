// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgPlayShoptalkSpeech: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGPLAYSHOPTALKSPEECH_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGPLAYSHOPTALKSPEECH_H

#if defined _MSC_VER
    #pragma once
#endif

#include "audio/music/musictasks.h"   // SPCHSK8Type_Main_Cast_Context
#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::Audio::AudioSystem::PlayShopTalkSpeech through the audio system's
/// AudioEventBroadcaster: the main cast member who talks (fContext) and the player's progression
/// rank (fRank, a Sk8::BE::ProfileBackEnd::eProgressionRank). Handled by
/// Sk8::Audio::AudioSystem::PlayShopTalkSpeechMsg (handler added by the AudioSystem constructor),
/// which picks the cast member's row of AudioSystem::mShopSpeech (Fabio, Eric, Shingo, Slappy,
/// Freeway, Sammi, Mike; row 0 for anyone else) and plays its speech level for fRank
/// (Sk8::Audio::Sk8SpeechSystem::PlayShopTalkSpeech), and in Lua
/// (cMsgPlayShoptalkSpeech_HandleMessage_LuaBinding); Lua has no binding that posts it.
class cMsgPlayShoptalkSpeech : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 10,
    };

    /// The message as data (kind, port and field values): Deliver builds the message from it
    /// and enqueues it (posted) or sends it at once.
    struct StaticData : public Hermes::StaticData
    {
        SPCHSK8Type_Main_Cast_Context fContext;
        int fRank;

        StaticData(EventSys::Hash32, SPCHSK8Type_Main_Cast_Context, int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    SPCHSK8Type_Main_Cast_Context fContext;
    int fRank;

public:
    static unsigned int _GetSize();

    // 0x827AD0F0
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xF5B4B79E);    // EventSys::Hash32("cMsgPlayShoptalkSpeech")
    }

    // 0x827AD108
    cMsgPlayShoptalkSpeech(SPCHSK8Type_Main_Cast_Context Context, int Rank)
        : Hermes::Message(_GetKind(), sizeof(cMsgPlayShoptalkSpeech), 0)
        , fContext(Context)
        , fRank(Rank)
    {
    }

    // 0x828BCF30
    SPCHSK8Type_Main_Cast_Context GetContext() const
    {
        return fContext;
    }

    void SetContext(SPCHSK8Type_Main_Cast_Context);

    // 0x827AD140
    int GetRank() const
    {
        return fRank;
    }

    void SetRank(int);

    // 0x827AD150
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGPLAYSHOPTALKSPEECH_H
