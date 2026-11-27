// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgNISPhotoSelect: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGNISPHOTOSELECT_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGNISPHOTOSELECT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Posted by Sk8::NISManager::PhotoSelect and from Lua (the cMsgNISPhotoSelect_PostMessage binding)
/// to Sk8::Scene::SceneManagerImpl: selects photo fPhotoIndex during an NIS (non-interactive
/// sequence).
class cMsgNISPhotoSelect : public Hermes::Message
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
        int fPhotoIndex;

        StaticData(EventSys::Hash32, int);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    int fPhotoIndex;

public:
    static unsigned int _GetSize();

    // 0x827AC400
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0x59AA95D5);    // EventSys::Hash32("cMsgNISPhotoSelect")
    }

    // 0x827AC418
    cMsgNISPhotoSelect(int PhotoIndex)
        : Hermes::Message(_GetKind(), sizeof(cMsgNISPhotoSelect), 0)
        , fPhotoIndex(PhotoIndex)
    {
    }

    // 0x827AC450
    int GetPhotoIndex() const
    {
        return fPhotoIndex;
    }

    void SetPhotoIndex(int);

    // 0x827AC460
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGNISPHOTOSELECT_H
