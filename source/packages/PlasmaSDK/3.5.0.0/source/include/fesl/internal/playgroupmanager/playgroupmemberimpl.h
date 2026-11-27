// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::PlayGroupMemberImpl: a member of a play group.

#ifndef FESL_INTERNAL_PLAYGROUPMANAGER_PLAYGROUPMEMBERIMPL_H
#define FESL_INTERNAL_PLAYGROUPMANAGER_PLAYGROUPMEMBERIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/internal/communicator/plasmauserimpl.h"
#include "fesl/internal/gamemanager/gamemanagerplayerimpl.h"
#include "fesl/internal/theaterservice.h"
#include "fesl/playgroupmanager/playgroupmember.h"

namespace Fesl {

class GameManagerPlayerImpl;
class PlasmaUser;
class PlasmaUserImpl;

/// A member of a play group (PlayGroupImpl): the member's Plasma user and its player in the play group's game
/// (PlayGroupImpl::mGame); ownership (the player hosts the game), voice and mute forward to that player.
class PlayGroupMemberImpl : public PlayGroupMember, public HeapStore
{
    PlasmaUserImpl *mUser;
    GameManagerPlayerImpl *mPlayer;

public:
    // 0x833AB958
    virtual const PlasmaUser *GetUser() const
    {
        return mUser;
    }

    // 0x833AB988
    virtual bool IsOwner() const
    {
        return mPlayer->IsHost();
    }

    // 0x833AB9D0
    virtual bool IsVoiceSendingEnabled() const
    {
        return mPlayer->IsVoiceSendingEnabled();
    }

    // 0x833ABA18
    virtual void EnableVoiceSending(bool enable)
    {
        mPlayer->EnableVoiceSending(enable);
    }

    // 0x833ABA60
    virtual GameManagerSpeakerStatus GetSpeakingStatus() const
    {
        return mPlayer->GetSpeakingStatus();
    }

    // 0x833ABAA8
    virtual void Mute(bool mute)
    {
        mPlayer->Mute(mute);
    }

    virtual void TransferOwnership();

    virtual void Kick(int reason);

    PlayGroupMemberImpl();

    virtual ~PlayGroupMemberImpl();

    void Clear();

    static void *operator new(unsigned int, void *);

    // 0x833AAF68
    static void *operator new(unsigned int size)
    {
        return HeapStore::newObject(size, "PlayGroupMemberImpl");
    }

    static void *operator new[](unsigned int);

    void Init(GameManagerPlayerImpl *player);

    // 0x833AB550
    GameManagerPlayerImpl *GetPlayer()
    {
        return mPlayer;
    }

    // 0x833AB068
    void SetPlayer(GameManagerPlayerImpl *player)
    {
        mPlayer = player;
    }
};

} // namespace Fesl

#endif // FESL_INTERNAL_PLAYGROUPMANAGER_PLAYGROUPMEMBERIMPL_H
