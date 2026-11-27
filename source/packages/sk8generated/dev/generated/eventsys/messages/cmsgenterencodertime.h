// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgEnterEncoderTime: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGENTERENCODERTIME_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGENTERENCODERTIME_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::BE::ReplayBackEnd::RenderToWeb (rendering a replay to video) and Lua (the
/// cMsgEnterEncoderTime_PostMessage binding) to Sk8::PresThreadMsgMan::ReceiveEnterEncoderTimeMsg,
/// which gives the presentation's data system a new Sk8::EncoderTimeController for frames
/// fStartFrameNumber to fEndFrameNumber with video frame stride fVideoFrameStride, and a game
/// streamer controller (Sk8::CreateGameStreamerController).
class cMsgEnterEncoderTime : public Hermes::Message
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
        unsigned int fStartFrameNumber;
        unsigned int fEndFrameNumber;
        int fVideoFrameStride;

        StaticData(EventSys::Hash32, unsigned int, unsigned int, int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    unsigned int fStartFrameNumber;
    unsigned int fEndFrameNumber;
    int fVideoFrameStride;

public:
    static unsigned int _GetSize();

    // 0x827A97E8
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x49FEECE4);    // EventSys::Hash32("cMsgEnterEncoderTime")
    }

    // 0x827A9800
    cMsgEnterEncoderTime(unsigned int StartFrameNumber, unsigned int EndFrameNumber, int VideoFrameStride)
        : Hermes::Message(_GetKind(), sizeof(cMsgEnterEncoderTime), 0)
        , fStartFrameNumber(StartFrameNumber)
        , fEndFrameNumber(EndFrameNumber)
        , fVideoFrameStride(VideoFrameStride)
    {
    }

    // 0x827A9840
    unsigned int GetStartFrameNumber() const
    {
        return fStartFrameNumber;
    }

    void SetStartFrameNumber(unsigned int);

    // 0x827A9850
    unsigned int GetEndFrameNumber() const
    {
        return fEndFrameNumber;
    }

    void SetEndFrameNumber(unsigned int);

    // 0x827A9860
    int GetVideoFrameStride() const
    {
        return fVideoFrameStride;
    }

    void SetVideoFrameStride(int);

    // 0x827A9870
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGENTERENCODERTIME_H
