// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgEnterFilmReplay: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGENTERFILMREPLAY_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGENTERFILMREPLAY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Posted from Lua (ModuleChallengeReplay::EnterFilmReplay and SecurityReplayStart, and the
/// cMsgEnterFilmReplay_PostMessage binding) to Sk8::Audio::AudioSystem and
/// Sk8::Challenge::ChallengeReplayManager, which switches the presentation's time controller to a
/// new Sk8::Challenge::FilmReplayController for fStartFrameNumber and fAutoTimeID: plays back a
/// film (fIsSecurityFilm: a security camera film).
class cMsgEnterFilmReplay : public Hermes::Message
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
        unsigned int fStartFrameNumber;
        unsigned int fEndFrameNumber;
        int fAutoTimeID;
        bool fIsSecurityFilm;

        StaticData(EventSys::Hash32, unsigned int, unsigned int, int, bool);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    unsigned int fStartFrameNumber;
    unsigned int fEndFrameNumber;
    int fAutoTimeID;
    bool fIsSecurityFilm;

public:
    static unsigned int _GetSize();

    // 0x827A98B0
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x3E580FCA);    // EventSys::Hash32("cMsgEnterFilmReplay")
    }

    // 0x827A98C8
    cMsgEnterFilmReplay(unsigned int StartFrameNumber, unsigned int EndFrameNumber, int AutoTimeID, bool IsSecurityFilm)
        : Hermes::Message(_GetKind(), sizeof(cMsgEnterFilmReplay), 0)
        , fStartFrameNumber(StartFrameNumber)
        , fEndFrameNumber(EndFrameNumber)
        , fAutoTimeID(AutoTimeID)
        , fIsSecurityFilm(IsSecurityFilm)
    {
    }

    // 0x827A9910
    unsigned int GetStartFrameNumber() const
    {
        return fStartFrameNumber;
    }

    void SetStartFrameNumber(unsigned int);

    // 0x827A9920
    unsigned int GetEndFrameNumber() const
    {
        return fEndFrameNumber;
    }

    void SetEndFrameNumber(unsigned int);

    // 0x827A9930
    int GetAutoTimeID() const
    {
        return fAutoTimeID;
    }

    void SetAutoTimeID(int);

    // 0x827A9940
    bool GetIsSecurityFilm() const
    {
        return fIsSecurityFilm;
    }

    void SetIsSecurityFilm(bool);

    // 0x827A9950
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGENTERFILMREPLAY_H
