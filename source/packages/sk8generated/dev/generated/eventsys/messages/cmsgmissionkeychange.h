// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgMissionKeyChange: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGMISSIONKEYCHANGE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGMISSIONKEYCHANGE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::Audio::AudioSystem::AudioMissionKeyChanged when the mission changes (fAttribKey:
/// the mission's challenges collection key) and by Lua (the cMsgMissionKeyChange_PostMessage
/// binding), on the audio event broadcaster, to Sk8::Audio::AudioSystem::AudioMissionKeyChangedMsg
/// (handler added by the AudioSystem constructor), which points mCurrentChallenge at that
/// collection, sets mbIsChallengeKeySet and resets mAnnouncerMinScore, taking it from the
/// challenge's attributes for challenge types 8, 15, 26 and 27.
class cMsgMissionKeyChange : public Hermes::Message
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
        unsigned __int64 fAttribKey;

        StaticData(EventSys::Hash32, unsigned __int64);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    unsigned __int64 fAttribKey;

public:
    static unsigned int _GetSize();

    // 0x827AB6F8
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x376198B8);    // EventSys::Hash32("cMsgMissionKeyChange")
    }

    // 0x827AB710
    cMsgMissionKeyChange(unsigned __int64 _AttribKey)
        : Hermes::Message(_GetKind(), sizeof(cMsgMissionKeyChange), 0)
        , fAttribKey(_AttribKey)
    {
    }

    // 0x827AB748
    unsigned __int64 GetAttribKey() const
    {
        return fAttribKey;
    }

    void SetAttribKey(unsigned __int64);

    // 0x827AB758
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGMISSIONKEYCHANGE_H
