// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMsgNISChallengeCameraInfo: a generated EventSys (Hermes) message.

#ifndef GENERATED_EVENTSYS_MESSAGES_CMSGNISCHALLENGECAMERAINFO_H
#define GENERATED_EVENTSYS_MESSAGES_CMSGNISCHALLENGECAMERAINFO_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"

/// Sent by Sk8::Scene::SceneManagerImpl::UpdateNIS with the camera of the running NIS (non-
/// interactive sequence): position fPosX/fPosY/fPosZ, direction fDirX/fDirY/fDirZ and field of view
/// fFOV from mCameraPanInfo; also posted by Lua (the cMsgNISChallengeCameraInfo_PostMessage
/// binding), through the challenge event broadcaster. Handled only in Lua
/// (cMsgNISChallengeCameraInfo_HandleMessage_LuaBinding, the handler BindAllMessageHandlersToLua
/// creates).
class cMsgNISChallengeCameraInfo : public Hermes::Message
{
public:
    /// The queue Post (and a posted Deliver) enqueues the message on.
    enum
    {
        kQueue = 7,
    };

    /// The message as data (kind, port and field values): Deliver builds the message from it
    /// and enqueues it (posted) or sends it at once.
    struct StaticData : public Hermes::StaticData
    {
        float fPosX;
        float fPosY;
        float fPosZ;
        float fDirX;
        float fDirY;
        float fDirZ;
        float fFOV;

        StaticData(EventSys::Hash32, float, float, float, float, float, float, float);

        StaticData(EventSys::Hash32);
    };

    static const Hermes::MessageDef MessageDefinition;
    static const EventSys::FieldDef PublicFields[];
private:
    float fPosX;
    float fPosY;
    float fPosZ;
    float fDirX;
    float fDirY;
    float fDirZ;
    float fFOV;

public:
    static unsigned int _GetSize();

    // 0x827AB920
    static EventSys::Hash32 _GetKind()
    {
        return EventSys::Hash32(0xF4CF0F81);    // EventSys::Hash32("cMsgNISChallengeCameraInfo")
    }

    // 0x827AB938
    cMsgNISChallengeCameraInfo(float PosX, float PosY, float PosZ, float DirX, float DirY, float DirZ, float FOV)
        : Hermes::Message(_GetKind(), sizeof(cMsgNISChallengeCameraInfo), 0)
        , fPosX(PosX)
        , fPosY(PosY)
        , fPosZ(PosZ)
        , fDirX(DirX)
        , fDirY(DirY)
        , fDirZ(DirZ)
        , fFOV(FOV)
    {
    }

    // 0x827AB988
    float GetPosX() const
    {
        return fPosX;
    }

    void SetPosX(float);

    // 0x827AB998
    float GetPosY() const
    {
        return fPosY;
    }

    void SetPosY(float);

    // 0x827AB9A8
    float GetPosZ() const
    {
        return fPosZ;
    }

    void SetPosZ(float);

    // 0x827AB9B8
    float GetDirX() const
    {
        return fDirX;
    }

    void SetDirX(float);

    // 0x827AB9C8
    float GetDirY() const
    {
        return fDirY;
    }

    void SetDirY(float);

    // 0x827AB9D8
    float GetDirZ() const
    {
        return fDirZ;
    }

    void SetDirZ(float);

    // 0x827AB9E8
    float GetFOV() const
    {
        return fFOV;
    }

    void SetFOV(float);

    // 0x827AB9F8
    void Post(EventSys::Hash32 port)
    {
        Enqueue(port, kQueue);
    }

    static void Deliver(const Hermes::StaticData *staticData, bool posted);
};

#endif // GENERATED_EVENTSYS_MESSAGES_CMSGNISCHALLENGECAMERAINFO_H
