// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::VoIPGroupImpl, SymmVoIPGroupImpl and GameVoIPManagerImpl: the VoIP groups of a hosted game
/// (voipgroup.cpp); gamemanagergameimpl.h needs GameVoIPManagerImpl complete.

#ifndef FESL_INTERNAL_GAMEMANAGER_VOIPGROUPIMPL_H
#define FESL_INTERNAL_GAMEMANAGER_VOIPGROUPIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eastl/hash_set.h"
#include "eastl/shared_ptr.h"
#include "eastl/vector.h"
#include "eastl/vector_map.h"
#include "fesl/gamemanager/gamemanagertypes.h"
#include "fesl/gamemanager/voipgroup.h"
#include "fesl/internal/heapstore.h"

struct VoipTunnelRefT;

namespace Fesl {

class GameManagerHostedGameImpl;
class GameVoIPManagerImpl;

/// A VoIP group of a hosted game (72 bytes), wrapped by SymmVoIPGroupImpl: its members (player refs),
/// whether it is enabled, a debug name, and the GameVoIPManagerImpl that owns it.
class VoIPGroupImpl
{
public:
    typedef plasma_eastl::hash_set<int,plasma_eastl::hash<int>,plasma_eastl::equal_to<int>,plasma_eastl::allocator,0> VoIPMemberSet;

private:
    GameVoIPManagerImpl *mManager;
    plasma_eastl::hash_set<int,plasma_eastl::hash<int>,plasma_eastl::equal_to<int>,plasma_eastl::allocator,0> mGroupMembers;
    bool mEnabled;
    char mDebugName[32];

public:
    VoIPGroupImpl(GameVoIPManagerImpl *manager);
    ~VoIPGroupImpl();
    bool IsEnabled();
    bool IsMember(int player) const;
    int GetPlayerRefByIndex(unsigned int index) const;
    unsigned int GetMemberCount() const;
    const char *GetDebugName() const;
    void SetDebugName(const char *name);
    void SetEnabledStatus(bool enabled);
    const plasma_eastl::hash_set<int,plasma_eastl::hash<int>,plasma_eastl::equal_to<int>,plasma_eastl::allocator,0> *GetVoIPMembers() const;
    plasma_eastl::hash_set<int,plasma_eastl::hash<int>,plasma_eastl::equal_to<int>,plasma_eastl::allocator,0> *GetVoIPMembers();







    GameVoIPManagerImpl *GetManager() { return mManager; }  // 0x83339DA0
};

/// Implementation of a symmetric VoIP group: members can be added, removed and gagged. Wraps a VoIPGroupImpl and keeps
/// the set of members that are speaking.
class SymmVoIPGroupImpl : public SymmVoIPGroup, public HeapStore
{
    VoIPGroupImpl mVoIPGroupImpl;
    plasma_eastl::hash_set<int,plasma_eastl::hash<int>,plasma_eastl::equal_to<int>,plasma_eastl::allocator,0> mSpeakingMembers;

public:
    SymmVoIPGroupImpl(GameVoIPManagerImpl *manager);

    virtual ~SymmVoIPGroupImpl();

    virtual bool IsEnabled();

    virtual bool IsMember(int player) const;

    virtual int GetPlayerRefByIndex(unsigned int index) const;

    virtual unsigned int GetMemberCount() const;

    virtual const char *GetDebugName() const;

    virtual void SetDebugName(const char *name);

    virtual void Enable();

    virtual void Disable();

    virtual void AddMember(int player);

    virtual void RemoveMember(int player);

    virtual void GagMember(int player);

    virtual void UnGagMember(int player);

    virtual bool IsGagged(int player) const;

    virtual void AddGaggedPlayer(int player);

    virtual void GagAllMembers();

    virtual void UnGagAllMembers();
};

/// VoIP manager of a hosted game: owns the VoIP groups (symmetric groups, one of them the default) and the VoIP tunnel,
/// keeps a count per pair of player ids, and adds or removes players from the send lists of the other players.
class GameVoIPManagerImpl : public GameVoIPManager, public HeapStore
{
    typedef plasma_eastl::pair<int,int> GlobalPlayerKey;
    typedef plasma_eastl::vector_map<plasma_eastl::pair<int,int>,int,plasma_eastl::less<plasma_eastl::pair<int,int> >,plasma_eastl::allocator,plasma_eastl::vector<plasma_eastl::pair<plasma_eastl::pair<int,int>,int>,plasma_eastl::allocator> > GlobalPlayerMap;
    typedef plasma_eastl::pair<plasma_eastl::pair<int,int>,int> *GlobalPlayerMapIter;
    typedef plasma_eastl::pair<plasma_eastl::pair<int,int>,int> GlobalPlayerTupleRefCountPair;
    typedef plasma_eastl::shared_ptr<VoIPGroup,plasma_eastl::allocator,plasma_eastl::smart_ptr_deleter<VoIPGroup> > VoIPGroupPtr;
    typedef plasma_eastl::vector<plasma_eastl::shared_ptr<VoIPGroup,plasma_eastl::allocator,plasma_eastl::smart_ptr_deleter<VoIPGroup> >,plasma_eastl::allocator> VoIPGroupList;
    typedef plasma_eastl::shared_ptr<VoIPGroup,plasma_eastl::allocator,plasma_eastl::smart_ptr_deleter<VoIPGroup> > *VoIPGroupListIter;
    plasma_eastl::vector_map<plasma_eastl::pair<int,int>,int,plasma_eastl::less<plasma_eastl::pair<int,int> >,plasma_eastl::allocator,plasma_eastl::vector<plasma_eastl::pair<plasma_eastl::pair<int,int>,int>,plasma_eastl::allocator> > mMap;
    plasma_eastl::vector<plasma_eastl::shared_ptr<VoIPGroup,plasma_eastl::allocator,plasma_eastl::smart_ptr_deleter<VoIPGroup> >,plasma_eastl::allocator> mGroups;
    SymmVoIPGroup *mDefaultGroup;
    VoipTunnelRefT *mVoIPTunnelRef;
    GameManagerVoipType mVoipType;
    GameManagerHostedGameImpl *mGame;

public:
    virtual SymmVoIPGroup *CreateSymmVoIpGroup();

    virtual SymmVoIPGroup *GetDefaultSymmVoIpGroup();

    virtual void DestroySymmVoIPGroup(SymmVoIPGroup *group);

    GameVoIPManagerImpl(GameManagerHostedGameImpl *game);

    virtual ~GameVoIPManagerImpl();

    void Initialize();

    void Shutdown();

    void AddVoIPPlayer(int player);

    void RemoveVoIPPlayer(int player);

    bool IsClientSpeaking(int playerId);

    void AddPlayersToSendList(int receivingPlayerId, plasma_eastl::hash_set<int,plasma_eastl::hash<int>,plasma_eastl::equal_to<int>,plasma_eastl::allocator,0> *playersToAdd);

    void AddPlayersToSendLists(plasma_eastl::hash_set<int,plasma_eastl::hash<int>,plasma_eastl::equal_to<int>,plasma_eastl::allocator,0> *receivingPlayers, plasma_eastl::hash_set<int,plasma_eastl::hash<int>,plasma_eastl::equal_to<int>,plasma_eastl::allocator,0> *playersToAdd);

    void AddPlayerToSendLists(plasma_eastl::hash_set<int,plasma_eastl::hash<int>,plasma_eastl::equal_to<int>,plasma_eastl::allocator,0> *receivingPlayers, int playerToAdd);

    void RemovePlayersFromSendList(int releasingPlayerId, plasma_eastl::hash_set<int,plasma_eastl::hash<int>,plasma_eastl::equal_to<int>,plasma_eastl::allocator,0> *playersToRemove);

    void RemovePlayersFromSendLists(plasma_eastl::hash_set<int,plasma_eastl::hash<int>,plasma_eastl::equal_to<int>,plasma_eastl::allocator,0> *releasingPlayers, plasma_eastl::hash_set<int,plasma_eastl::hash<int>,plasma_eastl::equal_to<int>,plasma_eastl::allocator,0> *playersToRemove);

    void RemovePlayerFromSendLists(plasma_eastl::hash_set<int,plasma_eastl::hash<int>,plasma_eastl::equal_to<int>,plasma_eastl::allocator,0> *releasingPlayers, int playerToRemove);

    void RemovePlayerFromAllGameVoIPGroups(int player);

    void Idle(unsigned long curMillis);

private:
    void AddPlayerToVoIPTunnelList(int playerId, int newClientId);

    void RemovePlayerFromVoIPTunnelList(int playerId, unsigned int newClientId);

    void SendReceiverChangeMessage(int dest, int toAdd[], unsigned int toAddSize, int toRemove[], unsigned int toRemoveSize);
};

/// Implementation of a symmetric VoIP group: members can be added, removed and gagged. Wraps a VoIPGroupImpl and keeps

} // namespace Fesl

#endif // FESL_INTERNAL_GAMEMANAGER_VOIPGROUPIMPL_H
