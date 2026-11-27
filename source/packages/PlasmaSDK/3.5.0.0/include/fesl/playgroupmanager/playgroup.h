// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::PlayGroup: interface of a play group of the play group manager.

#ifndef FESL_PLAYGROUPMANAGER_PLAYGROUP_H
#define FESL_PLAYGROUPMANAGER_PLAYGROUP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/playgroupmanager/playgrouptypes.h"

namespace Fesl {

class AttributeMap;
class EncodingBuffer;
class PlasmaUser;
class PlayGroupMember;

/// Interface of a play group (a group of players that gather before a game): its owner, local member and members,
/// attributes, join mode, chat and data broadcasts, voice chat and the calls that update, leave or destroy it.
class PlayGroup
{
public:
    virtual ~PlayGroup();

    virtual __int64 GetReference() const = 0;

    virtual bool IsOwner() const = 0;

    virtual PlayGroupMember *GetOwner() const = 0;

    virtual PlayGroupMember *GetLocalMember() const = 0;

    virtual unsigned int GetMemberCount() const = 0;

    virtual unsigned int GetMaxMemberCount() const = 0;

    virtual PlayGroupMember *GetMemberAtIndex(unsigned int) = 0;

    virtual PlayGroupMember *GetMemberByUser(PlasmaUser *) = 0;

    virtual PlayGroupMember *GetMemberByUser(__int64) = 0;

    virtual PlayGroupMember *GetMemberByName(const char *) = 0;

    virtual AttributeMap *GetAttributes() = 0;

    virtual PlayGroupJoinMode GetJoinMode() const = 0;

    virtual unsigned int GetJoinModeFlags() const = 0;

    virtual bool IsInGame() const = 0;

    virtual void GetCurrentGameInfo(int &, int &) const = 0;

    virtual void BroadcastChatMessage(const char *, bool) const = 0;

    virtual void BroadcastMessage(EncodingBuffer &, bool) const = 0;

    virtual void BroadcastMessage(const void *, unsigned int, bool) const = 0;

    virtual void LeavePlayGroup() = 0;

    virtual bool IsLocalVoipHWAvailable() const = 0;

    virtual void SetSendingVoiceEnabled(bool) = 0;

    virtual bool IsSendingVoiceEnabled() const = 0;

    virtual void AllowMemberEntry(__int64, bool, int) = 0;

    virtual void UpdatePlayGroup() = 0;

    virtual void DestroyPlayGroup() = 0;

    virtual void SetJoinMode(PlayGroupJoinMode, unsigned int) = 0;
};

} // namespace Fesl

namespace Fesl {

class AttributeMap;

/// What a play group lookup reports about a play group (PlayGroupListener::OnPlayGroupLookupComplete;
/// PlayGroupInfoImpl answers from the play group's game browser game): its owner, member counts,
/// whether it can be joined, and its attributes.
class PlayGroupInfo
{
public:
    virtual ~PlayGroupInfo();

    virtual const char *GetOwnerName() const = 0;

    virtual __int64 GetOwnerUserId() const = 0;

    virtual unsigned int GetMemberCount() const = 0;

    virtual unsigned int GetMaxMemberCount() const = 0;

    virtual bool IsJoinable() const = 0;

    virtual const AttributeMap *GetAttributes() const = 0;
};

} // namespace Fesl

#endif // FESL_PLAYGROUPMANAGER_PLAYGROUP_H
