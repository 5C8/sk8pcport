// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgEnterPhotoReplay: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGENTERPHOTOREPLAY_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGENTERPHOTOREPLAY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "challenge/challengestatus.h"

/// Sent by Lua (Lua::ModuleChallengeReplay::EnterPhotoReplay and CameraOutroMovieStart) to
/// Sk8::Challenge::ChallengeReplayManager::ReceiveEnterPhotoReplayMsg, which gives the
/// presentation's data system a new Sk8::Challenge::PhotoReplayController made from the fields
/// (replay frames fStartFrameNumber to fEndFrameNumber, fAutoTimeID, the photo frames fReplayFrames
/// and fFreezeFrameDelay).
class cMsgEnterPhotoReplay : public Hermes::Message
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
        Sk8::Challenge::tReplayFrameList fReplayFrames;
        float fFreezeFrameDelay;

        StaticData(EventSys::Hash32, unsigned int, unsigned int, int, Sk8::Challenge::tReplayFrameList, float);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    unsigned int fStartFrameNumber;
    unsigned int fEndFrameNumber;
    int fAutoTimeID;
    Sk8::Challenge::tReplayFrameList fReplayFrames;
    float fFreezeFrameDelay;

public:
    static unsigned int _GetSize();

    // 0x827A9A18
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x184E4681);    // EventSys::Hash32("cMsgEnterPhotoReplay")
    }

    // 0x827A9A30
    cMsgEnterPhotoReplay(unsigned int _StartFrameNumber, unsigned int _EndFrameNumber, int _AutoTimeID, Sk8::Challenge::tReplayFrameList _ReplayFrames, float _FreezeFrameDelay)
        : Hermes::Message(_GetKind(), sizeof(cMsgEnterPhotoReplay), 0)
        , fStartFrameNumber(_StartFrameNumber)
        , fEndFrameNumber(_EndFrameNumber)
        , fAutoTimeID(_AutoTimeID)
        , fReplayFrames(_ReplayFrames)
        , fFreezeFrameDelay(_FreezeFrameDelay)
    {
    }

    // 0x827A9AF0
    unsigned int GetStartFrameNumber() const
    {
        return fStartFrameNumber;
    }

    void SetStartFrameNumber(unsigned int);

    // 0x827A9B00
    unsigned int GetEndFrameNumber() const
    {
        return fEndFrameNumber;
    }

    void SetEndFrameNumber(unsigned int);

    // 0x827A9B10
    int GetAutoTimeID() const
    {
        return fAutoTimeID;
    }

    void SetAutoTimeID(int);

    // 0x829E6E78
    Sk8::Challenge::tReplayFrameList GetReplayFrames() const
    {
        return fReplayFrames;
    }

    void SetReplayFrames(Sk8::Challenge::tReplayFrameList);

    // 0x827A9B20
    float GetFreezeFrameDelay() const
    {
        return fFreezeFrameDelay;
    }

    void SetFreezeFrameDelay(float);

    // 0x827A9B30
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGENTERPHOTOREPLAY_H
