// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::VoIPGroup, SymmVoIPGroup and GameVoIPManager: the VoIP interfaces of the game manager (a group
/// of players that talk to each other, a group whose members can be gagged, a game's group manager).

#ifndef FESL_GAMEMANAGER_VOIPGROUP_H
#define FESL_GAMEMANAGER_VOIPGROUP_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Fesl {

/// Interface of a VoIP group of the game manager: enabled or disabled as a whole, with members added, removed and
/// listed by player reference, and a debug name.
class VoIPGroup
{
public:
    virtual ~VoIPGroup();

    virtual void Enable() = 0;

    virtual void Disable() = 0;

    virtual bool IsEnabled() = 0;

    virtual void AddMember(int) = 0;

    virtual void RemoveMember(int) = 0;

    virtual bool IsMember(int) const = 0;

    virtual int GetPlayerRefByIndex(unsigned int) const = 0;

    virtual unsigned int GetMemberCount() const = 0;

    virtual const char *GetDebugName() const = 0;

    virtual void SetDebugName(const char *) = 0;
};

/// Symmetric VoIP group whose members can be gagged.
class SymmVoIPGroup : public VoIPGroup
{
public:
    virtual ~SymmVoIPGroup();

    virtual void GagMember(int) = 0;

    virtual void UnGagMember(int) = 0;

    virtual bool IsGagged(int) const = 0;

    virtual void AddGaggedPlayer(int) = 0;

    virtual void GagAllMembers() = 0;

    virtual void UnGagAllMembers() = 0;
};

/// Creates and owns the symmetric VoIP groups of a game.
class GameVoIPManager
{
public:
    virtual ~GameVoIPManager();

    virtual SymmVoIPGroup *CreateSymmVoIpGroup() = 0;

    virtual SymmVoIPGroup *GetDefaultSymmVoIpGroup() = 0;

    virtual void DestroySymmVoIPGroup(SymmVoIPGroup *) = 0;
};

} // namespace Fesl

#endif // FESL_GAMEMANAGER_VOIPGROUP_H
