// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::PlayGroupListener: the callback interface of the Fesl playgroup manager.

#ifndef FESL_PLAYGROUPMANAGER_PLAYGROUPLISTENER_H
#define FESL_PLAYGROUPMANAGER_PLAYGROUPLISTENER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/gamemanager/gamemanagerplayer.h"

namespace Fesl {

class AttributeMap;
class GameManagerCreateGameParamsEx;
class LookupByUserKey;
class PlayGroup;
class PlayGroupInfo;
class PlayGroupMember;

/// Callback interface of the Fesl playgroup manager (a Dispatcher<PlayGroupListener> calls it): playgroup lookup, creation
/// and destruction, members joining and leaving, chat and messages, the playgroup's game and speaking status.
class PlayGroupListener
{
public:
    virtual ~PlayGroupListener();

    virtual void OnPlayGroupLookupComplete(const PlayGroupInfo *, const LookupByUserKey *, int) = 0;

    virtual void OnPlayGroupCreated(PlayGroup *, int) = 0;

    virtual void OnPlayGroupJoined(PlayGroup *, int, int) = 0;

    virtual void OnPlayGroupUserRequestedEntry(PlayGroup *, const char *, __int64, const AttributeMap *) = 0;

    virtual void OnPlayGroupOwnerTransitionStart(PlayGroup *) = 0;

    virtual void OnPlayGroupOwnerTransitionFinish(PlayGroup *) = 0;

    virtual void OnPlayGroupMemberJoin(PlayGroup *, PlayGroupMember *) = 0;

    virtual void OnPlayGroupMemberLeave(PlayGroup *, PlayGroupMember *, int) = 0;

    virtual void OnPlayGroupChatMessageReceived(PlayGroup *, PlayGroupMember *, const char *) = 0;

    virtual void OnPlayGroupMessageReceived(PlayGroup *, PlayGroupMember *, const char *, unsigned int) = 0;

    virtual void OnPlayGroupGameJoined(PlayGroup *, int, int) = 0;

    virtual void OnPlayGroupGameLeave(PlayGroup *) = 0;

    virtual void OnPlayGroupCreateGame(const GameManagerCreateGameParamsEx *, const AttributeMap *) = 0;

    virtual void OnPlayGroupAttributesChanged(PlayGroup *) = 0;

    virtual void OnPlayGroupLeaveComplete(PlayGroup *) = 0;

    virtual void OnPlayGroupKicked(PlayGroup *, int) = 0;

    virtual void OnPlayGroupDestroyed(PlayGroup *) = 0;

    virtual void OnPlayGroupUserSpeakingStatusChanged(PlayGroup *, PlayGroupMember *, GameManagerSpeakerStatus) = 0;
};

} // namespace Fesl

#endif // FESL_PLAYGROUPMANAGER_PLAYGROUPLISTENER_H
