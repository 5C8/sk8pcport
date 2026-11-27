// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgReplaySetReplaySelection: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGREPLAYSETREPLAYSELECTION_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGREPLAYSETREPLAYSELECTION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "be/be_online.h"

/// Sent by Sk8::BE::ReplayBackEnd::SetCamSelectionMode to
/// Sk8::ManualTimeController::Implementation::ReceiveReplaySetCameraSelectionModeMsg, which, for
/// fEffect eSk8_REPLAYEFFECT_CAMERA, sets the selected camera to fValue and the camera selection
/// mode to fSelectionModeEnabled, and for eSk8_REPLAYEFFECT_EFFECT the selected effect and the
/// effect selection mode.
class cMsgReplaySetReplaySelection : public Hermes::Message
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
        Sk8::BE::eSk8_REPLAYEFFECT_TYPES fEffect;
        int fValue;
        bool fSelectionModeEnabled;

        StaticData(EventSys::Hash32, Sk8::BE::eSk8_REPLAYEFFECT_TYPES, int, bool);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    Sk8::BE::eSk8_REPLAYEFFECT_TYPES fEffect;
    int fValue;
    bool fSelectionModeEnabled;

public:
    static unsigned int _GetSize();

    // 0x827ADF58
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xA1F8DCAC);    // EventSys::Hash32("cMsgReplaySetReplaySelection")
    }

    // 0x827ADF70
    cMsgReplaySetReplaySelection(Sk8::BE::eSk8_REPLAYEFFECT_TYPES Effect, int Value, bool SelectionModeEnabled)
        : Hermes::Message(_GetKind(), sizeof(cMsgReplaySetReplaySelection), 0)
        , fEffect(Effect)
        , fValue(Value)
        , fSelectionModeEnabled(SelectionModeEnabled)
    {
    }

    // 0x82CAD900
    Sk8::BE::eSk8_REPLAYEFFECT_TYPES GetEffect() const
    {
        return fEffect;
    }

    void SetEffect(Sk8::BE::eSk8_REPLAYEFFECT_TYPES);

    // 0x827ADFB0
    int GetValue() const
    {
        return fValue;
    }

    void SetValue(int);

    // 0x827ADFC0
    bool GetSelectionModeEnabled() const
    {
        return fSelectionModeEnabled;
    }

    void SetSelectionModeEnabled(bool);

    // 0x827ADFD0
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGREPLAYSETREPLAYSELECTION_H
