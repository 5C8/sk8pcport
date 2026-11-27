// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgRenderingPhotoStorageComplete: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGRENDERINGPHOTOSTORAGECOMPLETE_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGRENDERINGPHOTOSTORAGECOMPLETE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::BE::ReplayBackEnd::StorePhotoCoverageTexture and Lua (the
/// cMsgRenderingPhotoStorageComplete_PostMessage binding) to
/// Sk8::FE::FrontEndManager::ReceiveRenderingPhotoStorageCompleteMsg (handler added by
/// FrontEndManager::Initialize), which, during a photo challenge (eChallengeTypes_Photo), tells the
/// photo challenge back end state the photo is stored (BackEndState_PhotoChallenge::PhotoDone);
/// fPhotoStorageComplete is not read.
class cMsgRenderingPhotoStorageComplete : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 8,
    };

    /// The message as data (kind, port and field values): Deliver builds the message from it
    /// and enqueues it (posted) or sends it at once.
    struct StaticData : public Hermes::StaticData
    {
        bool fPhotoStorageComplete;

        StaticData(EventSys::Hash32, bool);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[1];
private:
    bool fPhotoStorageComplete;

public:
    static unsigned int _GetSize();

    // 0x827ADE18
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xD442F580);    // EventSys::Hash32("cMsgRenderingPhotoStorageComplete")
    }

    // 0x827ADE30
    cMsgRenderingPhotoStorageComplete(bool PhotoStorageComplete)
        : Hermes::Message(_GetKind(), sizeof(cMsgRenderingPhotoStorageComplete), 0)
        , fPhotoStorageComplete(PhotoStorageComplete)
    {
    }

    // 0x827ADE68
    bool GetPhotoStorageComplete() const
    {
        return fPhotoStorageComplete;
    }

    void SetPhotoStorageComplete(bool);

    // 0x827ADE78
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGRENDERINGPHOTOSTORAGECOMPLETE_H
