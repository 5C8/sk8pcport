// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::PlayGroupManagerImpl: the PlasmaSDK play group manager, and PlayGroupInfoImpl, a looked-up play group.

#ifndef FESL_INTERNAL_PLAYGROUPMANAGER_PLAYGROUPMANAGERIMPL_H
#define FESL_INTERNAL_PLAYGROUPMANAGER_PLAYGROUPMANAGERIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/playgroupmanager/playgroup.h"
#include "fesl/internal/dispatcher.h"
#include "fesl/internal/idler.h"
#include "fesl/playgroupmanager/playgrouplistener.h"
#include "fesl/playgroupmanager/playgroupmanager.h"

namespace Fesl {

class AttributeMap;
class GameBrowserGameImpl;
class PlasmaUser;
class PlayGroup;
class PlayGroupImpl;

// The game browser and game manager error codes PlayGroupManagerImpl::TranslateErrorCode translates (no header
// names them; the names follow gamebrowser.cpp's).
enum
{
    kPlayGroupSourceErrorGameMisc = -301,
    kPlayGroupSourceErrorGameRequestFailed = -302,
    kPlayGroupSourceErrorGameNotFound = -303,
    kPlayGroupSourceErrorTheaterMisc = -601,
    kPlayGroupSourceErrorTheaterRequestFailed = -602,
    kPlayGroupSourceErrorTheaterNotFound = -603,
    kPlayGroupSourceErrorSessionFailed = -604,     // the Xbox 360 session or connection could not be set up
    kPlayGroupSourceErrorJoinInterrupted = -605,   // e.g. a host transfer started while joining
    kPlayGroupSourceErrorJoinCancelled = -606,
    kPlayGroupSourceErrorTheaterNoGame = 'ngam'    // Theater's "no such game" code, passed through
};

// The play group error codes TranslateErrorCode gives the listeners (no header names them).
enum
{
    kPlayGroupErrorMisc = -801,
    kPlayGroupErrorRequestFailed = -802,
    kPlayGroupErrorNotFound = -803,
    kPlayGroupErrorJoinInterrupted = -804,
    kPlayGroupErrorSessionFailed = -805,
    kPlayGroupErrorJoinCancelled = -806
};

// The play group telemetry module ('PGRP', TelemetryHelperLog*), and the manager's event groups: 'ERRR' (error
// codes) and 'ENVZ' (a play group lookup that found nothing).
enum
{
    kPlayGroupTelemetryModule = 'PGRP',
    kPlayGroupTelemetryError = 'ERRR',
    kPlayGroupTelemetryLookupNotFound = 'ENVZ'
};

/// A play group found by PlayGroupManagerImpl::LookupPlayGroup: answers PlayGroupInfo from the play group's game
/// browser game, on which the manager holds a reference until DropLookedUpPlayGroups.
class PlayGroupInfoImpl : public PlayGroupInfo, public HeapStore
{
    GameBrowserGameImpl *mGame;

public:
    PlayGroupInfoImpl();

    virtual ~PlayGroupInfoImpl();

    virtual const char *GetOwnerName() const;

    virtual __int64 GetOwnerUserId() const;

    virtual unsigned int GetMemberCount() const;

    virtual unsigned int GetMaxMemberCount() const;

    virtual bool IsJoinable() const;

    virtual const AttributeMap *GetAttributes() const;

    // 0x833AB788
    void SetGame(GameBrowserGameImpl *game)
    {
        mGame = game;
    }

    // 0x833AB7B8
    GameBrowserGameImpl *GetGame()
    {
        return mGame;
    }
};

/// The play group manager (PlayGroupManager): looks play groups up through the game browser, creates or joins
/// the one current play group (PlayGroupImpl), idles it and destroys it when it asks to, and translates the game
/// browser and game manager error codes into play group error codes for its listeners.
class PlayGroupManagerImpl : public PlayGroupManager, public HeapStore, private Idler
{
    typedef plasma_eastl::fixed_vector<PlayGroupInfoImpl,8,1> PlayGroupInfoList;
    int mLastInternalError;
    Dispatcher<PlayGroupListener,8> mDispatcher;
    PlayGroupImpl *mCurrentPlayGroup;
    plasma_eastl::fixed_vector<PlayGroupInfoImpl,8,1> mPlayGroupInfoList;

public:
    virtual void AddListener(PlayGroupListener *listener);

    virtual void RemoveListener(PlayGroupListener *listener);

    // 0x833AB650
    virtual int GetLastInternalError()
    {
        return mLastInternalError;
    }

    virtual void LookupPlayGroup(const char *userName);

    virtual void LookupPlayGroup(__int64 userId);

    virtual void LookupPlayGroup(const unsigned __int64 &xuid);

    virtual void DropLookedUpPlayGroups();

    virtual void CreatePlayGroup(PlayGroupJoinMode joinMode, unsigned int joinModeFlags, unsigned int playGroupSize, const AttributeMap *attribs, unsigned int creationFlags);

    virtual void JoinPlayGroup(const PlasmaUser *user, const AttributeMap *requestAttribs);

    virtual void JoinPlayGroup(__int64 id, const AttributeMap *requestAttribs);

    virtual void JoinPlayGroup(const char *userName, const AttributeMap *requestAttribs);

    virtual void JoinPlayGroup(unsigned __int64 xuid, const AttributeMap *requestAttribs);

    virtual void CancelJoinPlayGroup();

    virtual PlayGroup *GetCurrentPlayGroup() const;

    PlayGroupManagerImpl();

    virtual ~PlayGroupManagerImpl();

    void Clear();

    static void *operator new(unsigned int, void *);

    // 0x833AB5C8
    static void *operator new(unsigned int size)
    {
        return HeapStore::newObject(size, "PlayGroupManagerImpl");
    }

    static void *operator new[](unsigned int);

    int TranslateErrorCode(int err);

    void OnLookupPlayGroupCb(GameBrowserGameImpl *game, const LookupByUserKey *key, int err);

    // 0x833AB008
    const Dispatcher<PlayGroupListener,8> *GetDispatcher() const
    {
        return &mDispatcher;
    }

private:
    virtual void Idle(unsigned long curMillis);

    void DestroyPlayGroupInternal(PlayGroupImpl *group);
};

} // namespace Fesl

#endif // FESL_INTERNAL_PLAYGROUPMANAGER_PLAYGROUPMANAGERIMPL_H
