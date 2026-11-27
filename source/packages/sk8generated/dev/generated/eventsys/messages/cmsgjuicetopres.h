// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgJuiceToPres: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGJUICETOPRES_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGJUICETOPRES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "juice/skatejuicemessaging.h"
#include "ai/skater/aicontroller.h"
/// Sent by Juice::JuiceMessaging::SkateJuiceMessaging::SendPresMessage (requests of the Juice test
/// tool for the presentation) to Sk8::Presentation::ReceiveJuiceToPresMsg, which, by fMsgType,
/// carries out the request fMsgId on the presentation thread (camera position, free and manual
/// camera, skater hip position, debug lines and texts, frame rate events) with the value the
/// message carries (fMatrix44AffineValue, fStringValue or fIntValue) and answers through
/// SkateJuiceMessaging.
class cMsgJuiceToPres : public Hermes::Message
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
        int fMsgId;
        Juice::JuiceMessaging::eJuiceMessageType fMsgType;
        rw::math::vpu::Matrix44Affine fMatrix44AffineValue;
        Juice::JuiceMessaging::JuiceString fStringValue;
        int fIntValue;

        StaticData(EventSys::Hash32, int, Juice::JuiceMessaging::eJuiceMessageType, rw::math::vpu::Matrix44Affine, Juice::JuiceMessaging::JuiceString, int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    int fMsgId;
    Juice::JuiceMessaging::eJuiceMessageType fMsgType;
    rw::math::vpu::Matrix44Affine fMatrix44AffineValue;
    Juice::JuiceMessaging::JuiceString fStringValue;
    int fIntValue;

public:
    static unsigned int _GetSize();

    // 0x827AAD70
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xF7D652E2);    // EventSys::Hash32("cMsgJuiceToPres")
    }

    // 0x827AAD88
    cMsgJuiceToPres(int _MsgId, Juice::JuiceMessaging::eJuiceMessageType _MsgType, rw::math::vpu::Matrix44Affine _Matrix44AffineValue, Juice::JuiceMessaging::JuiceString _StringValue, int _IntValue)
        : Hermes::Message(_GetKind(), sizeof(cMsgJuiceToPres), 0)
        , fMsgId(_MsgId)
        , fMsgType(_MsgType)
        , fMatrix44AffineValue(_Matrix44AffineValue)
        , fStringValue(_StringValue)
        , fIntValue(_IntValue)
    {
    }

    // 0x827AAE48
    int GetMsgId() const
    {
        return fMsgId;
    }

    void SetMsgId(int);

    // 0x82E48210
    Juice::JuiceMessaging::eJuiceMessageType GetMsgType() const
    {
        return fMsgType;
    }

    void SetMsgType(Juice::JuiceMessaging::eJuiceMessageType);

    // 0x82E48220
    rw::math::vpu::Matrix44Affine GetMatrix44AffineValue() const
    {
        return fMatrix44AffineValue;
    }

    void SetMatrix44AffineValue(rw::math::vpu::Matrix44Affine);

    // 0x82E48268
    Juice::JuiceMessaging::JuiceString GetStringValue() const
    {
        return fStringValue;
    }

    void SetStringValue(Juice::JuiceMessaging::JuiceString);

    // 0x827AAE58
    int GetIntValue() const
    {
        return fIntValue;
    }

    void SetIntValue(int);

    // 0x827AAE68
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGJUICETOPRES_H
