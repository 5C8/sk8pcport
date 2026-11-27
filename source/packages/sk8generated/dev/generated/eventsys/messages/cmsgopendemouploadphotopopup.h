// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgOpenDemoUploadPhotoPopup: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGOPENDEMOUPLOADPHOTOPOPUP_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGOPENDEMOUPLOADPHOTOPOPUP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Posted only by Lua (the cMsgOpenDemoUploadPhotoPopup_PostMessage binding). Handled by
/// Sk8::FE::FrontEndManager::ReceivecOpenDemoUploadPhotoPopupMsg (handler added by
/// FrontEndManager::Initialize), which has the replay back-end state (BackEndState_Replay) upload
/// the photo saved in slot 0 (UploadSavedPhoto, told whether the slot is full); fOpenDemoPopup is
/// not read.
class cMsgOpenDemoUploadPhotoPopup : public Hermes::Message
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
        bool fOpenDemoPopup;

        StaticData(EventSys::Hash32, bool);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[1];
private:
    bool fOpenDemoPopup;

public:
    static unsigned int _GetSize();

    // 0x827AC790
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x6327AC6C);    // EventSys::Hash32("cMsgOpenDemoUploadPhotoPopup")
    }

    // 0x827AC7A8
    cMsgOpenDemoUploadPhotoPopup(bool OpenDemoPopup)
        : Hermes::Message(_GetKind(), sizeof(cMsgOpenDemoUploadPhotoPopup), 0)
        , fOpenDemoPopup(OpenDemoPopup)
    {
    }

    // 0x827AC7E0
    bool GetOpenDemoPopup() const
    {
        return fOpenDemoPopup;
    }

    void SetOpenDemoPopup(bool);

    // 0x827AC7F0
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGOPENDEMOUPLOADPHOTOPOPUP_H
