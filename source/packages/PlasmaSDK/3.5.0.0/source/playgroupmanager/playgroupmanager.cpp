// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::PlayGroupManagerImpl: play group lookups, creating and joining the current play group, its idling and
/// destruction, and the play group error codes; Fesl::PlayGroupInfoImpl, a looked-up play group.

#include "fesl/communicator/plasmauser.h"
#include "fesl/hubsingle.h"
#include "fesl/internal/playgroupmanager/playgroupimpl.h"
#include "fesl/internal/playgroupmanager/playgroupmanagerimpl.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/telemetrymanager.h"

namespace Fesl {

/**
  \brief Creates the play group manager of a service hub.
  \param shi  The service hub (unused: the manager finds it through ServiceHubImpl::Instance()).
  \return     The new PlayGroupManagerImpl.
*/
// 0x833A8FE8
Manager *CreatePlayGroupManager(ServiceHubImpl *shi)
{
    return new PlayGroupManagerImpl;
}

// 0x833A9058
PlayGroupManager::~PlayGroupManager()
{
}

/** \brief Creates the manager with no current play group and registers it as an idler of the service hub. */
// 0x833A9090
PlayGroupManagerImpl::PlayGroupManagerImpl()
{
    Clear();
    ServiceHubImpl::Instance()->AddIdler(this);
}

/** \brief Unregisters the manager from the service hub and deletes its current play group. */
// 0x833A9158
PlayGroupManagerImpl::~PlayGroupManagerImpl()
{
    ServiceHubImpl::Instance()->RemoveIdler(this);
    if (mCurrentPlayGroup != NULL)
    {
        delete mCurrentPlayGroup;
    }
}

/** \brief Forgets the current play group and the last internal error. */
// 0x833A9298
void PlayGroupManagerImpl::Clear()
{
    mCurrentPlayGroup = NULL;
    mLastInternalError = 0;
}

/**
  \brief Translates a game browser or game manager error code into a play group error code. The original code
         (for "misc" and "request failed", the game manager's last internal error) becomes the last internal error.
  \param err  The error code to translate.
  \return     The play group error code; unknown codes are returned unchanged.
*/
// 0x833A92D0
int PlayGroupManagerImpl::TranslateErrorCode(int err)
{
    int result = err;
    mLastInternalError = err;
    if (err == kPlayGroupErrorJoinInterrupted || err == kPlayGroupErrorNotFound)
    {
        TelemetryHelperLogIntEvent(kPlayGroupTelemetryModule, kPlayGroupTelemetryError, err);
    }

    switch (err)
    {
        case kPlayGroupSourceErrorGameMisc: case kPlayGroupSourceErrorTheaterMisc:
            result = kPlayGroupErrorMisc;
            mLastInternalError = HubSingle::Instance()->GetGameManager()->GetLastInternalError();
            break;
        case kPlayGroupSourceErrorGameRequestFailed: case kPlayGroupSourceErrorTheaterRequestFailed:
            result = kPlayGroupErrorRequestFailed;
            mLastInternalError = HubSingle::Instance()->GetGameManager()->GetLastInternalError();
            break;
        case kPlayGroupSourceErrorGameNotFound: case kPlayGroupSourceErrorTheaterNotFound:
        case kPlayGroupSourceErrorTheaterNoGame:
            result = kPlayGroupErrorNotFound;
            break;
        case kPlayGroupSourceErrorJoinInterrupted:
            result = kPlayGroupErrorJoinInterrupted;
            break;
        case kPlayGroupSourceErrorSessionFailed:
            result = kPlayGroupErrorSessionFailed;
            break;
        case kPlayGroupSourceErrorJoinCancelled:
            result = kPlayGroupErrorJoinCancelled;
            break;
        default:
            result = err;
            break;
    }

    return result;
}

/**
  \brief Returns the current play group while its game is active or migrating to a new host.
  \return  The current play group, or NULL when there is none or its game is not (or no longer) running.
*/
// 0x833A94D8
PlayGroup *PlayGroupManagerImpl::GetCurrentPlayGroup() const
{
    return (mCurrentPlayGroup != NULL && mCurrentPlayGroup->GetGameInternal() != NULL &&
            (mCurrentPlayGroup->GetGameInternal()->IsActive() || mCurrentPlayGroup->GetGameInternal()->IsMigrating()))
        ? mCurrentPlayGroup : NULL;
}

/**
  \brief Idles the current play group, or destroys it once it has asked to be destroyed.
  \param curMillis  The current time in milliseconds.
*/
// 0x833A95A0
void PlayGroupManagerImpl::Idle(unsigned long curMillis)
{
    if (mCurrentPlayGroup != NULL)
    {
        if (mCurrentPlayGroup->IsDestroyPending())
        {
            DestroyPlayGroupInternal(mCurrentPlayGroup);
        }
        else
        {
            mCurrentPlayGroup->Idle(curMillis);
        }
    }
}

/** \brief Adds a listener for play group events. */
// 0x833A9618
void PlayGroupManagerImpl::AddListener(PlayGroupListener *listener)
{
    mDispatcher.AddListener(listener);
}

/** \brief Removes a listener added with AddListener. */
// 0x833A9650
void PlayGroupManagerImpl::RemoveListener(PlayGroupListener *listener)
{
    mDispatcher.RemoveListener(listener);
}

/**
  \brief Looks up the play group of a user by name; the result comes to OnPlayGroupLookupComplete.
  \param userName  The user's name.
*/
// 0x833A9688
void PlayGroupManagerImpl::LookupPlayGroup(const char *userName)
{
    Functor3<GameBrowserGameImpl *,LookupByUserKey const *,int> cb;
    MakeFunctor(cb, this, &PlayGroupManagerImpl::OnLookupPlayGroupCb);
    ServiceHubImpl::Instance()->GetGameBrowserImpl()->LookupGameInternal(userName, THEATER_GAME_TYPE_PLAYGROUP, cb);
}

/**
  \brief Looks up the play group of a user by user id.
  \param userId  The user's id.
*/
// 0x833A9738
void PlayGroupManagerImpl::LookupPlayGroup(__int64 userId)
{
    Functor3<GameBrowserGameImpl *,LookupByUserKey const *,int> cb;
    MakeFunctor(cb, this, &PlayGroupManagerImpl::OnLookupPlayGroupCb);
    ServiceHubImpl::Instance()->GetGameBrowserImpl()->LookupGameInternal(userId, THEATER_GAME_TYPE_PLAYGROUP, cb);
}

/**
  \brief Looks up the play group of a user by Xbox 360 user id.
  \param xuid  The user's XUID.
*/
// 0x833A97E8
void PlayGroupManagerImpl::LookupPlayGroup(const unsigned __int64 &xuid)
{
    Functor3<GameBrowserGameImpl *,LookupByUserKey const *,int> cb;
    MakeFunctor(cb, this, &PlayGroupManagerImpl::OnLookupPlayGroupCb);
    ServiceHubImpl::Instance()->GetGameBrowserImpl()->LookupGameInternal(xuid, THEATER_GAME_TYPE_PLAYGROUP, cb);
}

/**
  \brief Lookup result: lists a found play group (with a reference on its game until DropLookedUpPlayGroups)
         and reports the result to the listeners.
  \param game  The play group's game, or NULL when none was found.
  \param key   The user the lookup was for.
  \param err   The game browser's error code.
*/
// 0x833A9898
void PlayGroupManagerImpl::OnLookupPlayGroupCb(GameBrowserGameImpl *game, const LookupByUserKey *key, int err)
{
    PlayGroupInfoImpl *info = NULL;
    if (game != NULL)
    {
        mPlayGroupInfoList.push_back();
        info = &mPlayGroupInfoList.back();
        info->SetGame(game);
        game->AddRef();
    }
    else
    {
        TelemetryHelperLogEvent(kPlayGroupTelemetryModule, kPlayGroupTelemetryLookupNotFound, NULL);
    }

    mDispatcher.Dispatch(&PlayGroupListener::OnPlayGroupLookupComplete, static_cast<const PlayGroupInfo *>(info), key,
                         TranslateErrorCode(err));
}

/** \brief Releases the games of the looked-up play groups and empties their list. */
// 0x833A9960
void PlayGroupManagerImpl::DropLookedUpPlayGroups()
{
    for (PlayGroupInfoList::iterator itr = mPlayGroupInfoList.begin(),
                                     end = mPlayGroupInfoList.end(); itr != end; ++itr)
    {
        itr->GetGame()->RemoveRef();
    }

    mPlayGroupInfoList.clear();
}

/**
  \brief Creates a play group, the new current one (only one can be); the result comes to OnPlayGroupCreated.
  \param joinMode        Who may join.
  \param joinModeFlags   PlayGroupJoinModeFlags.
  \param playGroupSize   The maximum number of members.
  \param attribs         The play group's attributes.
  \param creationFlags   PlayGroupCreateFlags.
*/
// 0x833A99F0
void PlayGroupManagerImpl::CreatePlayGroup(PlayGroupJoinMode joinMode, unsigned int joinModeFlags, unsigned int playGroupSize, const AttributeMap *attribs, unsigned int creationFlags)
{
    FESL_VERIFY(mCurrentPlayGroup == NULL);
    if (mCurrentPlayGroup == NULL)
    {
        mCurrentPlayGroup = new PlayGroupImpl;
        mCurrentPlayGroup->Create(this, joinMode, joinModeFlags, playGroupSize, attribs, creationFlags);
    }
}

/**
  \brief Joins the play group of a user (overloads: PlasmaUser, user id, user name, XUID) as the current one
         (only one can be current); the result comes to OnPlayGroupJoined.
  \param requestAttribs  The join request's attributes.
*/
// 0x833A9B18
void PlayGroupManagerImpl::JoinPlayGroup(const PlasmaUser *user, const AttributeMap *requestAttribs)
{
    if (user != NULL)
    {
        JoinPlayGroup(user->GetUserId(), requestAttribs);
    }
}
// 0x833A9B90
void PlayGroupManagerImpl::JoinPlayGroup(__int64 id, const AttributeMap *requestAttribs)
{
    FESL_VERIFY(mCurrentPlayGroup == NULL);
    if (mCurrentPlayGroup == NULL)
    {
        mCurrentPlayGroup = new PlayGroupImpl;
        mCurrentPlayGroup->Join(this, id, requestAttribs);
    }
}
// 0x833A9C88
void PlayGroupManagerImpl::JoinPlayGroup(const char *userName, const AttributeMap *requestAttribs)
{
    FESL_VERIFY(mCurrentPlayGroup == NULL);
    if (mCurrentPlayGroup == NULL)
    {
        mCurrentPlayGroup = new PlayGroupImpl;
        mCurrentPlayGroup->Join(this, userName,
                                requestAttribs);
    }
}
// 0x833A9D80
void PlayGroupManagerImpl::JoinPlayGroup(unsigned __int64 xuid, const AttributeMap *requestAttribs)
{
    FESL_VERIFY(mCurrentPlayGroup == NULL);
    if (mCurrentPlayGroup == NULL)
    {
        mCurrentPlayGroup = new PlayGroupImpl;
        mCurrentPlayGroup->Join(this, xuid, requestAttribs);
    }
}

/**
  \brief Cancels joining the current play group.
*/
// 0x833A9E78
void PlayGroupManagerImpl::CancelJoinPlayGroup()
{
    if (mCurrentPlayGroup != NULL)
    {
        mCurrentPlayGroup->CancelJoin();
    }
}

/**
  \brief Destroys a play group: it stops being the current one, its listeners hear of it, and it is deleted.
  \param group  The play group to destroy.
*/
// 0x833A9EB8
void PlayGroupManagerImpl::DestroyPlayGroupInternal(PlayGroupImpl *group)
{
    if (mCurrentPlayGroup == group)
    {
        mCurrentPlayGroup = NULL;
    }

    group->DispatchDestroyListener();

    delete group;
}

// 0x833A9F60
PlayGroupInfo::~PlayGroupInfo()
{
}

/**
  \brief Creates an entry with no game (OnLookupPlayGroupCb sets it).
*/
// 0x833A9F90
PlayGroupInfoImpl::PlayGroupInfoImpl()
{
    mGame = NULL;
}

/**
  \brief Forgets the game (the manager releases its reference in DropLookedUpPlayGroups).
*/
// 0x833A9FE0
PlayGroupInfoImpl::~PlayGroupInfoImpl()
{
    mGame = NULL;
}

/**
  \brief Returns the name of the play group's owner (the creator of its game).
*/
// 0x833AA028
const char *PlayGroupInfoImpl::GetOwnerName() const
{
    return mGame->GetCreator();
}

/**
  \brief Returns the user id of the play group's owner (its game's host).
*/
// 0x833AA070
__int64 PlayGroupInfoImpl::GetOwnerUserId() const
{
    return mGame->GetHostPlayerUserId();
}

/**
  \brief Returns the number of members (the game's participants).
*/
// 0x833AA0B8
unsigned int PlayGroupInfoImpl::GetMemberCount() const
{
    return mGame->GetPlayerTypeCount(GAME_PLAYER_TYPE_PARTICIPANT);
}

/**
  \brief Returns the maximum number of members (the game's participant capacity).
*/
// 0x833AA108
unsigned int PlayGroupInfoImpl::GetMaxMemberCount() const
{
    return mGame->GetPlayerTypeCapacity(GAME_PLAYER_TYPE_PARTICIPANT);
}

/**
  \brief Returns whether the play group can be joined (its game's join mode is open).
*/
// 0x833AA158
bool PlayGroupInfoImpl::IsJoinable() const
{
    return mGame->GetJoinMode() == THEATER_JOIN_OPEN;
}

/**
  \brief Returns the play group's attributes (its game's).
*/
// 0x833AA1B0
const AttributeMap *PlayGroupInfoImpl::GetAttributes() const
{
    return mGame->GetAttributes();
}

} // namespace Fesl
