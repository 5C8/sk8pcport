// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::PlayGroupMemberImpl: a play group member, its Plasma user reference and the ownership transfer and kick
/// requests forwarded to its hosted player.

#include "fesl/internal/communicator/plasmauserimpl.h"
#include "fesl/internal/gamemanager/gamemanagerplayerimpl.h"
#include "fesl/internal/playgroupmanager/playgroupmemberimpl.h"

namespace Fesl {

// 0x833AA1F8
PlayGroupMember::~PlayGroupMember()
{
}

/**
  \brief Creates a member with no user and no player (Init sets them).
*/
// 0x833AA228
PlayGroupMemberImpl::PlayGroupMemberImpl()
{
    Clear();
}

/**
  \brief Releases the member's mark on its Plasma user and clears the member.
*/
// 0x833AA278
PlayGroupMemberImpl::~PlayGroupMemberImpl()
{
    if (mUser != NULL)
    {
        mUser->RemoveType(PLASMA_USER_SOURCE_PLAYGROUP_MEMBER);
        mUser = NULL;
    }

    Clear();
}

/**
  \brief Forgets the member's user and player.
*/
// 0x833AA2E8
void PlayGroupMemberImpl::Clear()
{
    mUser = NULL;
    mPlayer = NULL;
}

/**
  \brief Makes the member stand for a player of the play group's game and marks the player's Plasma user as a
         play group member.
  \param player  The member's player in the play group's game.
*/
// 0x833AA320
void PlayGroupMemberImpl::Init(GameManagerPlayerImpl *player)
{
    mUser = static_cast<PlasmaUserImpl *>(player->GetUser());
    mUser->AddType(PLASMA_USER_SOURCE_PLAYGROUP_MEMBER);
    mPlayer = player;
}

/**
  \brief Makes this member the play group's owner (the host of its game).
*/
// 0x833AA380
void PlayGroupMemberImpl::TransferOwnership()
{
    mPlayer->GetHostedPlayer()->TransferHost();
}

/**
  \brief Kicks this member out of the play group's game.
  \param reason  The kick reason passed to the game manager.
*/
// 0x833AA3E8
void PlayGroupMemberImpl::Kick(int reason)
{
    mPlayer->GetHostedPlayer()->Kick(reason);
}

} // namespace Fesl
