// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VoIP groups of the game manager: VoIPGroupImpl (a member set), SymmVoIPGroupImpl (a symmetric
/// group whose members can be gagged) and GameVoIPManagerImpl (a hosted game's groups, and who sends
/// voice to whom: a reference count per pair of players).

#include "fesl/debug.h"
#include "fesl/gamemanager/voipgroup.h"
#include "fesl/internal/allocimpl.h"
#include "fesl/internal/util.h"
#include "fesl/internal/gamemanager/gamemanagergameimpl.h"
#include "fesl/internal/gamemanager/gamemanagerplayerimpl.h"
#include "fesl/internal/gamemanager/voipgroupimpl.h"

namespace Fesl {

// VoIPGroup






// 0x8332B280
VoIPGroup::~VoIPGroup()
{
}

/// An enabled group without members.
// 0x8332B2B0
VoIPGroupImpl::VoIPGroupImpl(GameVoIPManagerImpl *manager) : mManager(manager), mGroupMembers(), mEnabled(true)
{
    mDebugName[0] = 0;
}
// 0x8332B330
VoIPGroupImpl::~VoIPGroupImpl()
{
}

// 0x8332B360
const char *VoIPGroupImpl::GetDebugName() const
{
    return mDebugName;
}
// 0x8332B390
void VoIPGroupImpl::SetDebugName(const char *name)
{
    Utilities::StringCopy(mDebugName, sizeof(mDebugName), name);
}
// 0x8332B3C8
bool VoIPGroupImpl::IsEnabled()
{
    return mEnabled;
}

/// Whether the player (ref) is a member.
// 0x8332B3F8
bool VoIPGroupImpl::IsMember(int player) const
{
    VoIPMemberSet::const_iterator iter = mGroupMembers.find(player);
    return iter != mGroupMembers.end();
}
// 0x8332B488
int VoIPGroupImpl::GetPlayerRefByIndex(unsigned int index) const
{
    if (index > mGroupMembers.size())
    {
        FESL_VERIFY(false && "Passing out of bounds index to GetPlayerRefByIndex");
        return 0;
    }

    VoIPMemberSet::const_iterator iter = mGroupMembers.begin();
    VoIPMemberSet::const_iterator end = mGroupMembers.end();
    for (unsigned int i = 0; i < index; i++)
    {
        ++iter;
    }
    // Binary bug, kept: index == GetMemberCount() passes the check above; *iter then reads the end.
    return *iter;

}
// 0x8332B5B0
unsigned int VoIPGroupImpl::GetMemberCount() const
{
    return mGroupMembers.size();
}
// 0x8332B5E8
void VoIPGroupImpl::SetEnabledStatus(bool enabled)
{
    mEnabled = enabled;
}
// 0x8332B618
VoIPGroupImpl::VoIPMemberSet *VoIPGroupImpl::GetVoIPMembers()
{
    return &mGroupMembers;
}
// 0x8332B648
const VoIPGroupImpl::VoIPMemberSet *VoIPGroupImpl::GetVoIPMembers() const
{
    return &mGroupMembers;
}

// SymmVoIPGroup, SymmVoIPGroupImpl
// The members of a group all hear each other, except gagged members, who are not heard: the speaking
// members (mSpeakingMembers) send to every member.


// 0x8332B678
SymmVoIPGroup::~SymmVoIPGroup()
{
}

// 0x8332B6B0
SymmVoIPGroupImpl::SymmVoIPGroupImpl(GameVoIPManagerImpl *manager) : mVoIPGroupImpl(manager), mSpeakingMembers()
{
}
// 0x8332B738
SymmVoIPGroupImpl::~SymmVoIPGroupImpl()
{
    // The speaking members stop sending to the members (whether or not the group is enabled:
    // binary behaviour, kept).
    mVoIPGroupImpl.GetManager()->RemovePlayersFromSendLists(&mSpeakingMembers, mVoIPGroupImpl.GetVoIPMembers());
}
// 0x8332B7C8
bool SymmVoIPGroupImpl::IsEnabled()
{
    return mVoIPGroupImpl.IsEnabled();
}

// 0x8332B800
bool SymmVoIPGroupImpl::IsMember(int player) const
{
    return mVoIPGroupImpl.IsMember(player);
}

// 0x8332B840
int SymmVoIPGroupImpl::GetPlayerRefByIndex(unsigned int index) const
{
    return mVoIPGroupImpl.GetPlayerRefByIndex(index);
}
// 0x8332B880
unsigned int SymmVoIPGroupImpl::GetMemberCount() const
{
    return mVoIPGroupImpl.GetMemberCount();
}

// 0x8332B8B8
const char *SymmVoIPGroupImpl::GetDebugName() const
{
    return mVoIPGroupImpl.GetDebugName();
}
// 0x8332B8F0
void SymmVoIPGroupImpl::SetDebugName(const char *name)
{
    mVoIPGroupImpl.SetDebugName(name);
}
// 0x8332B928
void SymmVoIPGroupImpl::Enable()
{
    if (!mVoIPGroupImpl.IsEnabled())
    {
        // Every speaking member sends to every member (the manager skips sending to
        // oneself).
        mVoIPGroupImpl.GetManager()->AddPlayersToSendLists(&mSpeakingMembers, mVoIPGroupImpl.GetVoIPMembers());
        mVoIPGroupImpl.SetEnabledStatus(true);
    }
}
// 0x8332B9B0
void SymmVoIPGroupImpl::Disable()
{
    if (mVoIPGroupImpl.IsEnabled())
    {
        // The speaking members stop sending to the members.

        mVoIPGroupImpl.GetManager()->RemovePlayersFromSendLists(&mSpeakingMembers, mVoIPGroupImpl.GetVoIPMembers());
        mVoIPGroupImpl.SetEnabledStatus(false);
    }
}
/// Adds a speaking member: it hears the speaking members and they hear it.
// 0x8332BA38
void SymmVoIPGroupImpl::AddMember(int player)
{
    if (IsMember(player))
    {
        // Already in the group.

        return;
    }
    if (mVoIPGroupImpl.IsEnabled())
    {
        // The new member sends to the members (it is not one yet, so not to itself), and every
        // speaking member sends to it.
        mVoIPGroupImpl.GetManager()->AddPlayersToSendList(player, mVoIPGroupImpl.GetVoIPMembers());
        mVoIPGroupImpl.GetManager()->AddPlayerToSendLists(&mSpeakingMembers, player);
    }

    // A member, and speaking.
    mVoIPGroupImpl.GetVoIPMembers()->insert(player);
    mSpeakingMembers.insert(player);
}
// 0x8332BB60
void SymmVoIPGroupImpl::RemoveMember(int player)
{
    if (!IsMember(player))
    {
        // Not in the group.

        return;
    }

    bool canSpeak = !IsGagged(player);

    // Out of the members...
    mVoIPGroupImpl.GetVoIPMembers()->erase(player);

    if (canSpeak)
    {
        // ...and of the speaking members.

        mSpeakingMembers.erase(player);
    }

    if (mVoIPGroupImpl.IsEnabled())
    {
        // A speaking player stops sending to the members; every speaking member stops sending to
        // the player.
        if (canSpeak)
        {
            // (The player is no longer a member, so not itself.)

            mVoIPGroupImpl.GetManager()->RemovePlayersFromSendList(player, mVoIPGroupImpl.GetVoIPMembers());
        }
        mVoIPGroupImpl.GetManager()->RemovePlayerFromSendLists(&mSpeakingMembers, player);
    }

}
/// Gags a member: the others no longer hear it.
// 0x8332BCA8
void SymmVoIPGroupImpl::GagMember(int player)
{
    if (!IsMember(player))
    {
        return;
    }
    // Gagged already.
    if (IsGagged(player))
    {
        FESL_VERIFY(false && "Attemtping to gag a player who is already gagged");
        return;
    }

    mSpeakingMembers.erase(player);

    if (mVoIPGroupImpl.IsEnabled())
    {
        mVoIPGroupImpl.GetManager()->RemovePlayersFromSendList(player, mVoIPGroupImpl.GetVoIPMembers());
    }

}
// 0x8332BDE0
void SymmVoIPGroupImpl::UnGagMember(int player)
{
    if (!IsMember(player))
    {
        return;
    }
    // Not gagged.
    if (!IsGagged(player))
    {
        FESL_VERIFY(false && "Attemtping to ungag a player who is not gagged");
        return;
    }

    // It sends to the members again.

    if (mVoIPGroupImpl.IsEnabled())
    {
        // (not to itself)

        mVoIPGroupImpl.GetManager()->AddPlayersToSendList(player, mVoIPGroupImpl.GetVoIPMembers());
    }

    // Speaking again.
    mSpeakingMembers.insert(player);

}
// 0x8332BF28
bool SymmVoIPGroupImpl::IsGagged(int player) const
{
    VoIPGroupImpl::VoIPMemberSet::const_iterator iter = mSpeakingMembers.find(player);
    return iter == mVoIPGroupImpl.GetVoIPMembers()->end();
    // Binary bug, kept: compared with the end of the member set, not of mSpeakingMembers.
}
// 0x8332BFD0
void SymmVoIPGroupImpl::AddGaggedPlayer(int player)
{
    if (IsMember(player))
    {
        // Already in the group.

        return;
    }
    if (mVoIPGroupImpl.IsEnabled())
    {
        // Every speaking member sends to it.

        mVoIPGroupImpl.GetManager()->AddPlayerToSendLists(&mSpeakingMembers, player);
    }

    // A member, not speaking.
    mVoIPGroupImpl.GetVoIPMembers()->insert(player);
}
/// Gags every member.
// 0x8332C0A8
void SymmVoIPGroupImpl::GagAllMembers()
{
    if (mVoIPGroupImpl.IsEnabled())
    {
        // Nobody sends any more.

        mVoIPGroupImpl.GetManager()->RemovePlayersFromSendLists(&mSpeakingMembers, mVoIPGroupImpl.GetVoIPMembers());
    }

    mSpeakingMembers.clear();
}
// 0x8332C130
void SymmVoIPGroupImpl::UnGagAllMembers()
{
    // The gagged members become speaking members, and (if enabled) send to the members.


    VoIPGroupImpl::VoIPMemberSet nonSpeakingMembers;
    VoIPGroupImpl::VoIPMemberSet::iterator iter;
    VoIPGroupImpl::VoIPMemberSet::iterator end = mVoIPGroupImpl.GetVoIPMembers()->end();

    // (IsGagged has the bug noted there.)
    for (iter = mVoIPGroupImpl.GetVoIPMembers()->begin(); iter != end; ++iter)
    {
        if (IsGagged(*iter))
        {
            nonSpeakingMembers.insert(*iter);
            mSpeakingMembers.insert(*iter);
        }
    }

    if (mVoIPGroupImpl.IsEnabled())
    {
        mVoIPGroupImpl.GetManager()->AddPlayersToSendLists(&nonSpeakingMembers, mVoIPGroupImpl.GetVoIPMembers());
    }
}

// GameVoIPManager, GameVoIPManagerImpl
// mMap counts, for every (receiving player, sending player) pair, how many groups make the sender
// send voice to the receiver; the sending starts with the first and stops with the last. In a mesh
// game the receiving player's machine is told (VOIP_RECEIVER_CHANGE system packet, or directly
// for the local player); the client/server tunnel calls are empty in this version.










// 0x8332C2D0
GameVoIPManager::~GameVoIPManager()
{
}


/// A manager of the game's VoIP groups (no groups until Initialize), with the game's VoIP type.
// 0x8332C300
GameVoIPManagerImpl::GameVoIPManagerImpl(GameManagerHostedGameImpl *game) : mMap(), mGroups(), mDefaultGroup(NULL), mVoIPTunnelRef(NULL), mGame(game)
{
    if (mGame != NULL)
    {
        mVoipType = mGame->GetVoipTypeInternal();
    }
}
// 0x8332C3D0
GameVoIPManagerImpl::~GameVoIPManagerImpl()
{
    Shutdown();
}
// 0x8332C428
void GameVoIPManagerImpl::Initialize()
{
    // The VoIP tunnel of client/server games (mVoIPTunnelRef) is not created in this version;
    // the code that did is compiled out (it left no code and no line records).






















    mGroups.reserve(8);

    // Every player of the game joins it.
    mDefaultGroup = CreateSymmVoIpGroup();
}
// 0x8332C478
void GameVoIPManagerImpl::Shutdown()
{
    // Each group's destructor stops its voice.
    while (mGroups.begin() != mGroups.end())
    {
        mGroups.erase(mGroups.begin());
    }

    // (No VoIP tunnel to destroy in this version.)








}

/// Nothing to do in this version (the VoIP tunnel's idle is compiled out).
// 0x8332C4E8
void GameVoIPManagerImpl::Idle(unsigned long curMillis)
{






}






/// A new symmetric group (enabled, without members), owned by the manager.
// 0x8332C510
SymmVoIPGroup *GameVoIPManagerImpl::CreateSymmVoIpGroup()
{
    SymmVoIPGroupImpl *result = new SymmVoIPGroupImpl(this);
    mGroups.push_back(VoIPGroupPtr(result));

    return result;
}
void GameVoIPManagerImpl::DestroySymmVoIPGroup(SymmVoIPGroup *group)  // 0x8332C5C0
{
    if (group == mDefaultGroup)
    {
        FESL_VERIFY(false && "Attempting to destroy default SymmetricVoipGroup");
        return;
    }

    VoIPGroupListIter end = mGroups.end();
    for (VoIPGroupListIter iter = mGroups.begin(); iter != end; ++iter)
        // The shared pointer's release destroys the group.
        if (iter->get() == group)
        {
            mGroups.erase(iter);
            break;
        }

}
// 0x8332C6C8
SymmVoIPGroup *GameVoIPManagerImpl::GetDefaultSymmVoIpGroup()
{
    return mDefaultGroup;
}





/// A player joins the game's voice: the default group.
// 0x8332C6F8
void GameVoIPManagerImpl::AddVoIPPlayer(int player)
{
    // (The client/server tunnel registration of this version is compiled out.)






















    GetDefaultSymmVoIpGroup()->AddMember(player);
}
// 0x8332C760
void GameVoIPManagerImpl::RemoveVoIPPlayer(int player)
{
    RemovePlayerFromAllGameVoIPGroups(player);

    // (The client/server tunnel removal of this version is compiled out.)









}






/// Removes a player from every group.
// 0x8332C790
void GameVoIPManagerImpl::RemovePlayerFromAllGameVoIPGroups(int player)
{
    VoIPGroupListIter end = mGroups.end();

    for (VoIPGroupListIter iter = mGroups.begin(); iter != end; ++iter)
        // (A group the player is not in ignores it.)
        (*iter)->RemoveMember(player);

}
// 0x8332C838
void GameVoIPManagerImpl::AddPlayersToSendList(int receivingPlayerId, VoIPGroupImpl::VoIPMemberSet *playersToAdd)
{
    AllocNamePusher tempMemPusher("GameVoIPManagerImpl::AddPlayersFromSendList");

    VoIPGroupImpl::VoIPMemberSet::iterator iter;
    VoIPGroupImpl::VoIPMemberSet::iterator end = playersToAdd->end();

    // The players the receiver starts hearing.
    int *toAdd = (int *)AllocatorImpl::InternalInstance()->Alloc(playersToAdd->size() * sizeof(int), ALLOCATION_TYPE_TEMPORARY_USE);
    unsigned int toAddCount = 0;

    for (iter = playersToAdd->begin(); iter != end; ++iter)
    {
        if (receivingPlayerId == *iter)
        {
            // Nobody hears itself.
            continue;
        }

        GlobalPlayerKey key(receivingPlayerId, *iter);
        GlobalPlayerMapIter tupleIter = mMap.find(key);

        // Heard through another group already: one more.
        if (tupleIter != mMap.end())
        {
            tupleIter->second++;
        }
        else
        {
            // The first group: the sending starts.
            mMap.insert(GlobalPlayerTupleRefCountPair(key, 1));

            // Client/server: through the tunnel; mesh: told to the receiver below.
            if (mVoipType == GAMEMANAGER_VOIP_TYPE_CLIENT_SERVER)
            {

                AddPlayerToVoIPTunnelList(receivingPlayerId, *iter);
            }
            else
            {

                toAdd[toAddCount++] = *iter;
            }
        }
    }

    if (mVoipType == GAMEMANAGER_VOIP_TYPE_MESH && toAddCount > 0)
    {
        // The receiver's machine starts receiving them.
        SendReceiverChangeMessage(receivingPlayerId, toAdd, toAddCount, NULL, 0);
    }

    AllocatorImpl::InternalInstance()->Free(toAdd, ALLOCATION_TYPE_TEMPORARY_USE);
}
// 0x8332CA90
void GameVoIPManagerImpl::AddPlayersToSendLists(VoIPGroupImpl::VoIPMemberSet *receivingPlayers, VoIPGroupImpl::VoIPMemberSet *playersToAdd)
{
    VoIPGroupImpl::VoIPMemberSet::iterator iter;
    VoIPGroupImpl::VoIPMemberSet::iterator end = receivingPlayers->end();

    for (iter = receivingPlayers->begin(); iter != end; ++iter)

        AddPlayersToSendList(*iter, playersToAdd);

}
// 0x8332CB60
void GameVoIPManagerImpl::AddPlayerToSendLists(VoIPGroupImpl::VoIPMemberSet *receivingPlayers, int playerToAdd)
{
    VoIPGroupImpl::VoIPMemberSet members;
    members.insert(playerToAdd);
    AddPlayersToSendLists(receivingPlayers, &members);
}
// 0x8332CBF8
void GameVoIPManagerImpl::RemovePlayersFromSendList(int releasingPlayerId, VoIPGroupImpl::VoIPMemberSet *playersToRemove)
{
    AllocNamePusher tempMemPusher("GameVoIPManagerImpl::RemovePlayersFromSendList");

    VoIPGroupImpl::VoIPMemberSet::iterator iter;
    VoIPGroupImpl::VoIPMemberSet::iterator end = playersToRemove->end();

    // The players the receiver stops hearing.
    int *toRemove = (int *)AllocatorImpl::InternalInstance()->Alloc(playersToRemove->size() * sizeof(int), ALLOCATION_TYPE_TEMPORARY_USE);
    unsigned int toRemoveCount = 0;

    for (iter = playersToRemove->begin(); iter != end; ++iter)
    {
        if (releasingPlayerId == *iter)
        {
            // Nobody hears itself.
            continue;
        }

        GlobalPlayerKey key(releasingPlayerId, *iter);

        // Heard at all?
        GlobalPlayerMapIter tupleIter = mMap.find(key);
        if (tupleIter != mMap.end())
        {
            tupleIter->second--;

            if (tupleIter->second == 0)
            {
                mMap.erase(tupleIter);

                // The last group: the sending stops.
                if (mVoipType == GAMEMANAGER_VOIP_TYPE_CLIENT_SERVER)
                {

                    RemovePlayerFromVoIPTunnelList(releasingPlayerId, *iter);
                }
                else
                {

                    toRemove[toRemoveCount++] = *iter;
                }
            }
        }

    }

    if (mVoipType == GAMEMANAGER_VOIP_TYPE_MESH && toRemoveCount > 0)
    {
        // The receiver's machine stops receiving them.
        SendReceiverChangeMessage(releasingPlayerId, NULL, 0, toRemove, toRemoveCount);
    }

    AllocatorImpl::InternalInstance()->Free(toRemove, ALLOCATION_TYPE_TEMPORARY_USE);
}
// 0x8332CE40
void GameVoIPManagerImpl::RemovePlayersFromSendLists(VoIPGroupImpl::VoIPMemberSet *releasingPlayers, VoIPGroupImpl::VoIPMemberSet *playersToRemove)
{
    VoIPGroupImpl::VoIPMemberSet::iterator iter;
    VoIPGroupImpl::VoIPMemberSet::iterator end = releasingPlayers->end();

    for (iter = releasingPlayers->begin(); iter != end; ++iter)

        RemovePlayersFromSendList(*iter, playersToRemove);

}
// 0x8332CF10
void GameVoIPManagerImpl::RemovePlayerFromSendLists(VoIPGroupImpl::VoIPMemberSet *releasingPlayers, int playerToRemove)
{
    VoIPGroupImpl::VoIPMemberSet members;
    members.insert(playerToRemove);
    RemovePlayersFromSendLists(releasingPlayers, &members);
}






/// The client/server VoIP tunnel: playerId starts hearing newClientId (compiled out in this version).
// 0x8332CFA8
void GameVoIPManagerImpl::AddPlayerToVoIPTunnelList(int playerId, int newClientId)
{



















}

/// The client/server VoIP tunnel: playerId stops hearing newClientId (compiled out in this version).
// 0x8332CFD0
void GameVoIPManagerImpl::RemovePlayerFromVoIPTunnelList(int playerId, unsigned int newClientId)
{























}
// 0x8332CFF8
bool GameVoIPManagerImpl::IsClientSpeaking(int playerId)
{












    return false;

}





/// Tells dest's machine which players it now receives voice from (toAdd) and no longer does
/// (toRemove): a VOIP_RECEIVER_CHANGE system packet, or directly for the local player.
// 0x8332D028
void GameVoIPManagerImpl::SendReceiverChangeMessage(int dest, int toAdd[], unsigned int toAddSize, int toRemove[], unsigned int toRemoveSize)
{
    // (Players that have left are skipped.)
    GameManagerPlayerImpl *player = mGame->GetPlayerByRefInternal(dest);
    if (player != NULL)
    {
        if (!player->IsLocalPlayer())
        {
            // A remote machine: the counts (at most 255 each) and the refs.
            SystemPacketEncoder msg(GAMEMANAGER_PACKET_TYPE_VOIP_RECEIVER_CHANGE);
            msg.EncodeUint8((unsigned char)toAddSize);
            for (unsigned int counter = 0; counter < toAddSize; counter++)
            {
                msg.EncodeSint32(toAdd[counter]);
            }

            msg.EncodeUint8((unsigned char)toRemoveSize);
            for (unsigned int counter = 0; counter < toRemoveSize; counter++)
            {
                msg.EncodeSint32(toRemove[counter]);
            }

            player->SendToInternal(msg, true, true, true);
        }
        else
        {
            // This machine: the players' voice sending is switched directly.
            for (unsigned int counter = 0; counter < toAddSize; counter++)
            {
                GameManagerPlayerImpl *player = mGame->GetPlayerByRefInternal(toAdd[counter]);
                if (player != NULL)
                    player->EnableVoiceSending(true);
            }

            for (unsigned int counter = 0; counter < toRemoveSize; counter++)
            {
                GameManagerPlayerImpl *player = mGame->GetPlayerByRefInternal(toRemove[counter]);
                if (player != NULL)
                    player->EnableVoiceSending(false);

            }
        }
    }
}

} // namespace Fesl
