// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PlayGroupMember: interface of a member of a play group.

#ifndef FESL_PLAYGROUPMANAGER_PLAYGROUPMEMBER_H
#define FESL_PLAYGROUPMANAGER_PLAYGROUPMEMBER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/gamemanager/gamemanagerplayer.h"

namespace Fesl {

class PlasmaUser;

/// Interface of a member of a play group (implemented by PlayGroupMemberImpl, which wraps a GameManagerPlayer): its user,
/// whether it is the owner of the group (the host of the game), the voice controls (sending enabled, speaking status,
/// mute), and TransferOwnership and Kick(reason), which act through its hosted player.
class PlayGroupMember
{
public:
    virtual ~PlayGroupMember();

    virtual const PlasmaUser *GetUser() const = 0;

    virtual bool IsOwner() const = 0;

    virtual bool IsVoiceSendingEnabled() const = 0;

    virtual void EnableVoiceSending(bool enable) = 0;

    virtual GameManagerSpeakerStatus GetSpeakingStatus() const = 0;

    virtual void Mute(bool mute) = 0;

    virtual void TransferOwnership() = 0;

    virtual void Kick(int reason) = 0;
};

} // namespace Fesl

#endif // FESL_PLAYGROUPMANAGER_PLAYGROUPMEMBER_H
