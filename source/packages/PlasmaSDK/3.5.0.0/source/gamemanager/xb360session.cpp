// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::Xb360Session: the queued Xbox LIVE / system link session requests and their XSession calls.

#include "fesl/debug.h"
#include "fesl/hubsingle.h"
#include "fesl/gamebrowser/gamebrowser.h"
#include "fesl/gamemanager/gamemanager.h"
#include "fesl/internal/allocimpl.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/internal/xb360sessionhandler.h"
#include "fesl/internal/gamemanager/xb360session.h"

#include <stdio.h>
#include <string.h>

namespace Fesl {

/// Queued request (XB360_CREATE_SESSION): create the session (flagOverrides, when set, replaces the flags made).
struct Xb360CreateSessionParams : public Xb360SessionParameters<Xb360CreateSessionParams, XB360_CREATE_SESSION>
{
    Xb360CreateSessionParams() : joinLocal(true), flagOverrides(0) {}

    unsigned int maxPlayers;
    bool isRanked;
    bool joinInProgress;
    bool joinViaPresence;
    GameManagerInviteStatus inviteStatus;
    bool joinLocal;
    bool usePresence;
    unsigned int flagOverrides;
};

/// Queued request (XB360_JOIN_SESSION): join session sessionId.
struct Xb360JoinSessionParams : public Xb360SessionParameters<Xb360JoinSessionParams, XB360_JOIN_SESSION>
{
    Xb360JoinSessionParams() { memset(&sessionId, 0, sizeof(sessionId)); }

    bool usePresence;
    XNKID sessionId;
};

/// Queued request (XB360_START_SESSION): start the session.
struct Xb360StartSessionParams : public Xb360SessionParameters<Xb360StartSessionParams, XB360_START_SESSION>
{
    Xb360StartSessionParams() {}
};

/// Queued request (XB360_ADD_PLAYER): add player xuid.
struct Xb360AddPlayerParams : public Xb360SessionParameters<Xb360AddPlayerParams, XB360_ADD_PLAYER>
{
    Xb360AddPlayerParams() { memset(&xuid, 0, sizeof(xuid)); }

    unsigned __int64 xuid;
};

/// Queued request (XB360_REMOVE_PLAYER): remove player xuid.
struct Xb360RemovePlayerParams : public Xb360SessionParameters<Xb360RemovePlayerParams, XB360_REMOVE_PLAYER>
{
    Xb360RemovePlayerParams() { memset(&xuid, 0, sizeof(xuid)); }

    unsigned __int64 xuid;
};

/// Queued request (XB360_MODIFY_SESSION): replace the modifier flags and the public slot count.
struct Xb360ModifySessionParams : public Xb360SessionParameters<Xb360ModifySessionParams, XB360_MODIFY_SESSION>
{
    Xb360ModifySessionParams() : flags(0) {}

    unsigned int flags;
    unsigned int maxSize;
};

/// Queued request (XB360_END_SESSION): end the session.
struct Xb360EndSessionParams : public Xb360SessionParameters<Xb360EndSessionParams, XB360_END_SESSION>
{
    Xb360EndSessionParams() {}
};

/// Queued request (XB360_ARBITRATION_REGISTER): register the session for arbitration.
struct Xb360ArbitrationRegisterParams : public Xb360SessionParameters<Xb360ArbitrationRegisterParams, XB360_ARBITRATION_REGISTER>
{

    Xb360ArbitrationRegisterParams() {}
};

// 0x8332E558
Xb360Session::Xb360Session()
{
    Clear();
}
// 0x8332E5D8
Xb360Session::~Xb360Session()
{
    Shutdown();
}
// 0x8332E620
void Xb360Session::Clear()
{
    // (mSessionInfo and the search results size are left as they are.)
    memset(&mOverlapped, 0, sizeof(mOverlapped));
    memset(&mLANKey, 0, sizeof(mLANKey));
    memset(&mLANSessionId, 0, sizeof(mLANSessionId));

    mIsLANSession = false;
    mIsLANSessionActive = false;
    mIsSessionListeningForQoS = false;
    mNonce = 0;
    mCurrentParams = NULL;
    mSessionHandle = INVALID_HANDLE_VALUE;
    mState = XB360_SESSION_STATE_NONE;
    mSessionFlags = 0;
    mMaxPublicSlots = 0;
    mMaxPrivateSlots = 0;
    mUserIndex = 0;

    mSessionSearchResults = NULL;
    mRegistrationResults = NULL;

    mIsAsync = false;
}

/// The XSessionJoinLocal / XSessionJoinRemote private slot flag of every player: public slots only.
int Xb360Session::PRIVATE_SLOT;
// 0x8332E728
void Xb360Session::Initialize()
{
    Clear();
}
// 0x8332E750
void Xb360Session::Shutdown()
{
    FreeParamsQueue();

    DestroySessionImmediate();

    FreeCurrentParams();

    FreeSearchResults();

    FreeRegistrationResults();
}
// 0x8332E798
void Xb360Session::FreeParamsQueue()
{
    while (!mParamQueue.empty())
    {
        delete mParamQueue.front();
        mParamQueue.pop();
    }
}
// 0x8332E848
void Xb360Session::FreeSearchResults()
{
    if (mSessionSearchResults != NULL)
    {
        AllocatorImpl::InternalInstance()->Free(mSessionSearchResults, ALLOCATION_TYPE_DEFAULT);
        mSessionSearchResults = NULL;
    }
}
// 0x8332E8C0
void Xb360Session::FreeRegistrationResults()
{
    if (mRegistrationResults != NULL)
    {
        AllocatorImpl::InternalInstance()->Free(mRegistrationResults, ALLOCATION_TYPE_DEFAULT);
        mRegistrationResults = NULL;
    }
}
// 0x8332E938
void Xb360Session::FreeCurrentParams()
{
    if (mCurrentParams != NULL)
    {
        delete mCurrentParams;
        mCurrentParams = NULL;
    }
}

// 0x8332E9D8
void Xb360Session::CallCurrentParamsCb(int result)
{
    mCurrentParams->cb(result);

    FreeCurrentParams();
}
// 0x8332EA18
void Xb360Session::SetSessionFlags(unsigned int flags)
{
    mSessionFlags = flags;
}
// 0x8332EA48
void Xb360Session::ClearSessionFlags()
{
    mSessionFlags = 0;
}
// 0x8332EA78
unsigned int Xb360Session::GetActiveUserIndex()
{
    // The user signed in on the Fesl connection.
    mUserIndex = HubSingle::ConnInstance()->GetActiveUserIndex();
    return mUserIndex;
}

// 0x8332EAE0
const unsigned long *Xb360Session::GetActiveUserIndexPtr()
{
    // As GetActiveUserIndex, for the XSession calls that take an array of user indexes.
    mUserIndex = HubSingle::ConnInstance()->GetActiveUserIndex();
    return &mUserIndex;
}
// 0x8332EB48
const XNKID &Xb360Session::GetSessionId() const
{
    if (IsLANSession())
    {
        return mLANSessionId;
    }
    else
    {
        return mSessionInfo.sessionID;
    }
}
// 0x8332EBA0
const XNKEY &Xb360Session::GetSystemLinkKey() const
{
    return mLANKey;
}
// 0x8332EBD0
void Xb360Session::UpdateState(unsigned int result, Functor1<int> &callback, Xb360SessionState eSuccessState, Xb360SessionState ePendingState, Xb360SessionState eFailState)
{
    if (result == ERROR_SUCCESS)
    {
        // Done at once.
        mState = eSuccessState;
        mIsAsync = false;
        memset(&mOverlapped, 0, sizeof(mOverlapped));

        callback(0);
    }
    else if (result == ERROR_IO_PENDING || result == ERROR_IO_INCOMPLETE)
    {
        mState = ePendingState;
        mIsAsync = true;
        // Idle finishes the request once the overlapped operation completes.
    }
    else
    {
        // Failed.




        Debug::Instance()->Logf(128, "xb360session: UpdateState XSession call failure (%x) toState=%d,pendState=%d,failState=%d\n", result, eSuccessState, ePendingState, eFailState);

        // A description of the failed request (formatted but never logged in this build).
        if (mCurrentParams != NULL)
        {
            char buf[256];
            Xb360SessionParameterType paramType = (Xb360SessionParameterType)mCurrentParams->GetType();
            switch (paramType)
            {
                case XB360_CREATE_SESSION:
                {
                    Xb360CreateSessionParams *params = static_cast<Xb360CreateSessionParams *>(mCurrentParams);
                    // Binary bug, kept: maxPlayers is printed as a bool.
                    sprintf(buf, "createsession: flagOverrides=%u, inviteStatus=%u, isRanked=%u, joinInProgress=%u, joinLocal=%u, joinViaPresence=%u, maxPlayers=%u, usePresence=%u\n",
                        params->flagOverrides,
                        params->inviteStatus,
                        params->isRanked != 0,
                        params->joinInProgress != 0,
                        params->joinLocal != 0,
                        params->joinViaPresence != 0,
                        params->maxPlayers != 0,
                        params->usePresence != 0);
                }
                break;
                case XB360_JOIN_SESSION:
                {
                    Xb360JoinSessionParams *params = static_cast<Xb360JoinSessionParams *>(mCurrentParams);
                    sprintf(buf, "joinsession: usePresence=%u\n", params->usePresence != 0);
                }
                break;
                case XB360_START_SESSION:
                    strcpy(buf, "startsession\n");
                    break;
                case XB360_ADD_PLAYER:
                {
                    Xb360AddPlayerParams *params = static_cast<Xb360AddPlayerParams *>(mCurrentParams);
                    sprintf(buf, "addplayer: %I64d", params->xuid);
                }
                break;
                case XB360_REMOVE_PLAYER:
                {
                    Xb360RemovePlayerParams *params = static_cast<Xb360RemovePlayerParams *>(mCurrentParams);
                    sprintf(buf, "removeplayer: %I64d\n", params->xuid);
                }
                break;
                case XB360_MODIFY_SESSION:
                {
                    Xb360ModifySessionParams *params = static_cast<Xb360ModifySessionParams *>(mCurrentParams);
                    sprintf(buf, "modifysession: maxSize=%u, flags=%u\n", params->maxSize, params->flags);
                }
                break;
                case XB360_END_SESSION:
                {
                    strcpy(buf, "endsession\n");
                }
                break;
                case XB360_ARBITRATION_REGISTER:
                {
                    strcpy(buf, "arbitrationregister\n");
                }
                break;
                default:
                    buf[0] = 0;
                    break;
            }
        }

        mState = eFailState;
        mIsAsync = false;
        memset(&mOverlapped, 0, sizeof(mOverlapped));

        callback(-1);
    }
}
// 0x8332EF38
bool Xb360Session::TryEarlyLANCallback()
{
    if (IsLANSession())
    {
        CallCurrentParamsCb(0);
        return true;
    }

    return false;
}

// 0x8332EF90
void Xb360Session::CreateSession(Functor1<int> &createCb, const GameManagerCreateGameParams *options, bool joinLocal, bool usePresence)
{
    // A game in the LAN lobby gets a system link session.
    mIsLANSession = options->GetLobbyRef() == GAMEBROWSER_LAN_LOBBY_ID;


    CreateSession(createCb, options->GetMaxPlayers(), options->IsRanked(), options->IsJoinInProgressEnabled(), options->IsJoinViaPresenceEnabled(), options->GetInviteStatus(), joinLocal, usePresence);
}



// 0x8332F040
void Xb360Session::CreateSession(Functor1<int> &createCb, unsigned int maxPlayers, bool ranked, bool joinInProgress, bool joinViaPresence, GameManagerInviteStatus inviteStatus, bool joinLocal, bool usePresence)
{
    Xb360CreateSessionParams *createParams = new Xb360CreateSessionParams();

    createParams->cb = createCb;
    createParams->maxPlayers = maxPlayers;
    createParams->isRanked = ranked;
    createParams->joinInProgress = joinInProgress;
    createParams->joinViaPresence = joinViaPresence;
    createParams->inviteStatus = inviteStatus;
    createParams->joinLocal = joinLocal;
    createParams->usePresence = usePresence;

    mParamQueue.push(createParams);
}
// 0x8332F198
void Xb360Session::CreateSession(Functor1<int> &createCb, unsigned int maxPlayers, unsigned int flags, bool joinLocal)
{
    Xb360CreateSessionParams *createParams = new Xb360CreateSessionParams();

    createParams->cb = createCb;
    createParams->flagOverrides = flags;
    createParams->maxPlayers = maxPlayers;
    createParams->joinLocal = joinLocal;
    createParams->isRanked = (flags & XSESSION_CREATE_USES_ARBITRATION) != 0;

    mParamQueue.push(createParams);
}
// 0x8332F2D0
void Xb360Session::CreateSessionInternal()
{
    // System link: the session is a key pair of our own.
    if (IsLANSession())
    {
        mIsLANSessionActive = false;

        if (XNetCreateKey(&mLANSessionId, &mLANKey) == 0)
        {
            if (XNetRegisterKey(&mLANSessionId, &mLANKey) == 0)
            {
                mIsLANSessionActive = true;
            }
            else
            {
                Debug::Instance()->Log("Error registering LAN key!\n");
            }
        }
        else
        {
            Debug::Instance()->Log("Error creating LAN key!\n");
        }

        CallCurrentParamsCb(mIsLANSessionActive ? 0 : -1);
        return;
    }

    // Xbox LIVE.
    FESL_VERIFY(!IsSessionActive());
    if (IsSessionActive())
    {
        CallCurrentParamsCb(-1);
        return;
    }

    Xb360CreateSessionParams *params = static_cast<Xb360CreateSessionParams *>(mCurrentParams);

    // Public slots only.
    mMaxPublicSlots = params->maxPlayers;
    mMaxPrivateSlots = 0;

    if (params->flagOverrides == 0)
    {
        // A matchmaking session; the settings add the modifiers.
        mSessionFlags = XSESSION_CREATE_USES_STATS | XSESSION_CREATE_USES_MATCHMAKING | XSESSION_CREATE_USES_PEER_NETWORK;

        if (params->isRanked)
            mSessionFlags |= XSESSION_CREATE_USES_ARBITRATION;
        if (!params->joinInProgress)
            mSessionFlags |= XSESSION_CREATE_JOIN_IN_PROGRESS_DISABLED;
        if (!params->joinViaPresence)
            mSessionFlags |= XSESSION_CREATE_JOIN_VIA_PRESENCE_DISABLED;
        if (params->inviteStatus == GAMEMANAGER_INVITE_STATUS_DISABLED)
            mSessionFlags |= XSESSION_CREATE_INVITES_DISABLED;
        if (params->usePresence)
            mSessionFlags |= XSESSION_CREATE_USES_PRESENCE;

        // We are the host.
        mSessionFlags |= XSESSION_CREATE_HOST;
    }
    else
    {
        mSessionFlags = params->flagOverrides;
    }

    // XSessionCreate fills in the session info.
    memset(&mSessionInfo, 0, sizeof(mSessionInfo));

    // The game type context must match the session's arbitration.
    XUserSetContext(GetActiveUserIndex(), X_CONTEXT_GAME_TYPE, params->isRanked ? X_CONTEXT_GAME_TYPE_RANKED : X_CONTEXT_GAME_TYPE_STANDARD);

    // Asynchronous: UpdateState waits for the overlapped operation when it is pending.
    unsigned int result = XSessionCreate(mSessionFlags, GetActiveUserIndex(), mMaxPublicSlots, mMaxPrivateSlots, &mNonce, &mSessionInfo, &mOverlapped, &mSessionHandle);

    Functor1<int> createLocalSessionCb;
    MakeFunctor(createLocalSessionCb, this, &Xb360Session::OnCreateLocalSession);

    UpdateState(result, createLocalSessionCb, XB360_SESSION_STATE_IDLE, XB360_SESSION_STATE_CREATE_WAIT, XB360_SESSION_STATE_FAIL);

}
// 0x8332F678
void Xb360Session::OnCreateLocalSession(unsigned int result)
{
    Xb360CreateSessionParams *params = static_cast<Xb360CreateSessionParams *>(mCurrentParams);

    // Others probe the session's host (game browser pings) through XNet QoS.
    if (result == ERROR_SUCCESS && !IsLANSession() && (mSessionFlags & (XSESSION_CREATE_USES_MATCHMAKING | XSESSION_CREATE_USES_PEER_NETWORK)) != 0)
    {
        // Answer QoS probes for the session.
        XNetQosListen(&mSessionInfo.sessionID, NULL, 0, 0, XNET_QOS_LISTEN_ENABLE);
        mIsSessionListeningForQoS = true;
    }

    if (params->joinLocal && mMaxPublicSlots > 0 && result == ERROR_SUCCESS)
    {
        // The local user takes a public slot.
        result = XSessionJoinLocal(mSessionHandle, 1, GetActiveUserIndexPtr(), &PRIVATE_SLOT, &mOverlapped);
    }

    UpdateState(result, params->cb, XB360_SESSION_STATE_IDLE, XB360_SESSION_STATE_CREATE_JOIN_WAIT, XB360_SESSION_STATE_FAIL);
}

// 0x8332F7A8
void Xb360Session::JoinSession(Functor1<int> &joinCb, XNKID sessionId, bool usePresence)
{
    Xb360JoinSessionParams *joinParams = new Xb360JoinSessionParams();

    joinParams->cb = joinCb;
    joinParams->sessionId = sessionId;
    joinParams->usePresence = usePresence;

    mParamQueue.push(joinParams);
}
// 0x8332F8F0
void Xb360Session::JoinSessionInternal()
{
    AllocNamePusher tempMemPusher("Xb360Session::JoinSessionInternal");

    if (TryEarlyLANCallback())
        return;

    // A Live session can only be joined from none.
    FESL_VERIFY(!IsSessionActive());
    if (IsSessionActive())
    {
        CallCurrentParamsCb(-1);
        return;
    }

    const Xb360JoinSessionParams *params = static_cast<const Xb360JoinSessionParams *>(mCurrentParams);

    // The joiner's copy of the session: a matchmaking peer session, with presence if asked.
    mSessionFlags = XSESSION_CREATE_USES_STATS | XSESSION_CREATE_USES_MATCHMAKING | XSESSION_CREATE_USES_PEER_NETWORK;
    if (params->usePresence)
        mSessionFlags |= XSESSION_CREATE_USES_PRESENCE;

    // First call: only the size of the results (ERROR_INSUFFICIENT_BUFFER).

    mSessionSearchResultsSize = 0;
    unsigned int result = XSessionSearchByID(params->sessionId, GetActiveUserIndex(), &mSessionSearchResultsSize, NULL, NULL);

    if (result != ERROR_INSUFFICIENT_BUFFER || mSessionSearchResultsSize == 0)
    {
        FESL_VERIFY(false && "XSessionSearchByID failed");
        Debug::Instance()->Logf(128, "xb360session: XSessionSearchByID error %x\n", result);
    }
    else
    {
        FreeSearchResults();
        mSessionSearchResults = (XSESSION_SEARCHRESULT_HEADER *)AllocatorImpl::InternalInstance()->Alloc(mSessionSearchResultsSize, ALLOCATION_TYPE_DEFAULT);

        // Second call: the search itself, asynchronous.
        result = XSessionSearchByID(params->sessionId, GetActiveUserIndex(), &mSessionSearchResultsSize, mSessionSearchResults, &mOverlapped);
    }

    Functor1<int> sessionSearchCb;
    MakeFunctor(sessionSearchCb, this, &Xb360Session::OnSessionSearch);

    UpdateState(result, sessionSearchCb, XB360_SESSION_STATE_IDLE, XB360_SESSION_STATE_JOIN_SEARCH_WAIT, XB360_SESSION_STATE_FAIL);
}

// 0x8332FC00
void Xb360Session::OnSessionSearch(unsigned int result)
{
    // (Not found: the request fails.)
    if (result == ERROR_SUCCESS && mSessionSearchResults != NULL)
    {
        unsigned long numResults = mSessionSearchResults->dwSearchResults;
        if (numResults == 0)
        {
            // The session is gone.
            result = (unsigned int)-1;
        }
        else
        {
            // One id, one session.
            FESL_VERIFY(numResults == 1);

            XUserSetContext(GetActiveUserIndex(), X_CONTEXT_GAME_TYPE, X_CONTEXT_GAME_TYPE_STANDARD);

            XSESSION_SEARCHRESULT &session = mSessionSearchResults->pResults[0];
            mMaxPublicSlots = session.dwOpenPublicSlots + session.dwFilledPublicSlots;
            mMaxPrivateSlots = session.dwOpenPrivateSlots + session.dwFilledPrivateSlots;
            memcpy(&mSessionInfo, &session.info, sizeof(mSessionInfo));

            // The local copy of the session: the host's slot counts and info, the flags JoinSessionInternal
            // set.






















            result = XSessionCreate(mSessionFlags, GetActiveUserIndex(), mMaxPublicSlots, mMaxPrivateSlots, &mNonce, &mSessionInfo, &mOverlapped, &mSessionHandle);
        }
    }


    Functor1<int> createRemoteSessionCb;
    MakeFunctor(createRemoteSessionCb, this, &Xb360Session::OnCreateRemoteSession);
    UpdateState(result, createRemoteSessionCb, XB360_SESSION_STATE_IDLE, XB360_SESSION_STATE_JOIN_CREATE_WAIT, XB360_SESSION_STATE_FAIL);

}

// 0x8332FE00
void Xb360Session::OnCreateRemoteSession(unsigned int result)
{
    if (result == ERROR_SUCCESS)
    {
        // A public slot, as in OnCreateLocalSession.
        result = XSessionJoinLocal(mSessionHandle, 1, GetActiveUserIndexPtr(), &PRIVATE_SLOT, &mOverlapped);
    }

    UpdateState(result, mCurrentParams->cb, XB360_SESSION_STATE_IDLE, XB360_SESSION_STATE_JOIN_JOIN_WAIT, XB360_SESSION_STATE_FAIL);

}
// 0x8332FEA0
void Xb360Session::JoinSystemLinkSession(const XNKID *kid, const XNKEY *key)
{
    mIsLANSession = true;
    memcpy(&mLANSessionId, kid, sizeof(mLANSessionId));
    memcpy(&mLANKey, key, sizeof(mLANKey));
    if (XNetRegisterKey(&mLANSessionId, &mLANKey) == 0)
    {
        mIsLANSessionActive = true;
    }
    else
    {
        mIsLANSessionActive = false;
        Debug::Instance()->Log("Unable to register System Link Key!\n");
    }
}

// 0x8332FF68
void Xb360Session::StartSession(Functor1<int> &startCb)
{
    Xb360StartSessionParams *startParams = new Xb360StartSessionParams();

    startParams->cb = startCb;

    mParamQueue.push(startParams);
}
// 0x83330050
void Xb360Session::StartSessionInternal()
{
    if (TryEarlyLANCallback())
        return;

    FESL_VERIFY(IsSessionActive());

    if (!IsSessionActive())
    {
        CallCurrentParamsCb(-1);
        return;
    }

    unsigned int result = XSessionStart(mSessionHandle, 0, &mOverlapped);

    UpdateState(result, mCurrentParams->cb, XB360_SESSION_STATE_IDLE, XB360_SESSION_STATE_START_WAIT, XB360_SESSION_STATE_FAIL);
}
// 0x83330158
void Xb360Session::AddPlayer(Functor1<int> &addCb, const unsigned __int64 *xuid)
{
    Xb360AddPlayerParams *addPlayerParams = new Xb360AddPlayerParams();

    addPlayerParams->cb = addCb;
    memcpy(&addPlayerParams->xuid, xuid, sizeof(addPlayerParams->xuid));

    mParamQueue.push(addPlayerParams);
}
// 0x83330258
void Xb360Session::AddPlayerInternal()
{
    if (TryEarlyLANCallback())
        return;

    FESL_VERIFY(IsSessionActive());

    if (!IsSessionActive())
    {
        CallCurrentParamsCb(-1);
        return;
    }

    Xb360AddPlayerParams *params = static_cast<Xb360AddPlayerParams *>(mCurrentParams);

    unsigned int result = XSessionJoinRemote(mSessionHandle, 1, &params->xuid, &PRIVATE_SLOT, &mOverlapped);
    UpdateState(result, params->cb, XB360_SESSION_STATE_IDLE, XB360_SESSION_STATE_ADD_WAIT, XB360_SESSION_STATE_FAIL);
}
// 0x83330380
void Xb360Session::AddPlayerImmediate(const unsigned __int64 *xuid)
{
    if (IsLANSession())
        return;

    FESL_VERIFY(IsSessionActive());

    XSessionJoinRemote(mSessionHandle, 1, xuid, &PRIVATE_SLOT, NULL);
}
// 0x83330448
void Xb360Session::RemovePlayer(Functor1<int> &removeCb, const unsigned __int64 *xuid)
{
    Xb360RemovePlayerParams *removePlayerParams = new Xb360RemovePlayerParams();

    removePlayerParams->cb = removeCb;
    memcpy(&removePlayerParams->xuid, xuid, sizeof(removePlayerParams->xuid));

    mParamQueue.push(removePlayerParams);
}
// 0x83330548
void Xb360Session::RemovePlayerInternal()
{
    if (TryEarlyLANCallback())
        return;

    FESL_VERIFY(IsSessionActive());

    if (!IsSessionActive())
    {
        CallCurrentParamsCb(-1);
        return;
    }

    Xb360RemovePlayerParams *params = static_cast<Xb360RemovePlayerParams *>(mCurrentParams);

    unsigned int result = XSessionLeaveRemote(mSessionHandle, 1, &params->xuid, &mOverlapped);
    UpdateState(result, params->cb, XB360_SESSION_STATE_IDLE, XB360_SESSION_STATE_REMOVE_WAIT, XB360_SESSION_STATE_FAIL);

}
// 0x83330668
void Xb360Session::EndSession(Functor1<int> &endCb)
{
    Xb360EndSessionParams *endSessionParams = new Xb360EndSessionParams();

    endSessionParams->cb = endCb;

    mParamQueue.push(endSessionParams);
}
// 0x83330750
void Xb360Session::EndSessionInternal()
{
    if (TryEarlyLANCallback())
        return;

    FESL_VERIFY(IsSessionActive());

    if (!IsSessionActive())
    {
        CallCurrentParamsCb(-1);
        return;
    }

    Xb360EndSessionParams *params = static_cast<Xb360EndSessionParams *>(mCurrentParams);

    unsigned int result = XSessionEnd(mSessionHandle, &mOverlapped);
    UpdateState(result, params->cb, XB360_SESSION_STATE_IDLE, XB360_SESSION_STATE_END_WAIT, XB360_SESSION_STATE_FAIL);

}
// 0x83330860
void Xb360Session::DestroySessionImmediate()
{
    // Cancels the operation in flight; a Live session goes to the session handler (deleted once nothing is
    // pending), a system link session's key is unregistered.
    if (mIsAsync)
    {
        XCancelOverlapped(&mOverlapped);
        mIsAsync = false;
    }

    if (IsSessionActive())
    {
        if (!IsLANSession())
        {
            if (mIsSessionListeningForQoS)
            {
                XNetQosListen(&mSessionInfo.sessionID, NULL, 0, 0, XNET_QOS_LISTEN_RELEASE);
                mIsSessionListeningForQoS = false;
            }

            static_cast<ServiceHubImpl *>(HubSingle::Instance())->GetXb360SessionHandler()->CleanUpSession(mSessionHandle);

            mNonce = 0;
            mSessionHandle = INVALID_HANDLE_VALUE;

            ClearSessionFlags();
        }
        else
        {
            XNetUnregisterKey(&mLANSessionId);
            memset(&mLANKey, 0, sizeof(mLANKey));
            memset(&mLANSessionId, 0, sizeof(mLANSessionId));
            mIsLANSessionActive = false;
        }
    }
}
// 0x83330990
void Xb360Session::ModifySession(Functor1<int> &modifyCb, unsigned int maxSize, unsigned int flags)
{
    Xb360ModifySessionParams *modifySessionParams = new Xb360ModifySessionParams();

    modifySessionParams->cb = modifyCb;
    modifySessionParams->maxSize = maxSize;
    modifySessionParams->flags = flags;

    mParamQueue.push(modifySessionParams);
}
// 0x83330A98
void Xb360Session::ModifySessionInternal()
{
    if (TryEarlyLANCallback())
        return;

    if (!IsSessionActive())
    {
        CallCurrentParamsCb(-1);
        return;
    }

    Xb360ModifySessionParams *params = static_cast<Xb360ModifySessionParams *>(mCurrentParams);

    // Only the modifiers (and arbitration) change; the session's other flags stay.


    unsigned int mask = ~(XSESSION_CREATE_USES_ARBITRATION | XSESSION_CREATE_INVITES_DISABLED | XSESSION_CREATE_JOIN_VIA_PRESENCE_DISABLED | XSESSION_CREATE_JOIN_IN_PROGRESS_DISABLED);
    mSessionFlags &= mask;
    mSessionFlags |= params->flags;
    mMaxPublicSlots = params->maxSize;

    unsigned int result = XSessionModify(mSessionHandle, mSessionFlags, mMaxPublicSlots, mMaxPrivateSlots, &mOverlapped);

    UpdateState(result, params->cb, XB360_SESSION_STATE_IDLE, XB360_SESSION_STATE_MODIFY_WAIT, XB360_SESSION_STATE_FAIL);
}
// 0x83330BB0
void Xb360Session::ArbitrationRegister(Functor1<int> &arbitrationRegisterCb)
{
    Xb360ArbitrationRegisterParams *arbitrationRegisterParams = new Xb360ArbitrationRegisterParams();

    arbitrationRegisterParams->cb = arbitrationRegisterCb;

    mParamQueue.push(arbitrationRegisterParams);
}
// 0x83330C98
void Xb360Session::ArbitrationRegisterInternal()
{
    AllocNamePusher tempMemPusher("Xb360Session::ArbitrationRegisterInternal");

    if (TryEarlyLANCallback())
        return;

    if (!IsSessionActive())
    {
        CallCurrentParamsCb(-1);
        return;
    }
    // First call: only the size of the results.
    mRegistrationResultsSize = 0;
    unsigned int result = XSessionArbitrationRegister(mSessionHandle, 0, mNonce, &mRegistrationResultsSize, NULL, NULL);

    if (result != ERROR_INSUFFICIENT_BUFFER || mRegistrationResultsSize == 0)
    {
        FESL_VERIFY(false && "XSessionSearchByID failed");
        Debug::Instance()->Logf(128, "xb360session: XSessionArbitrationRegister error %x \n", result);
    }
    else
    {
        FreeRegistrationResults();
        mRegistrationResults = (XSESSION_REGISTRATION_RESULTS *)AllocatorImpl::InternalInstance()->Alloc(mRegistrationResultsSize, ALLOCATION_TYPE_DEFAULT);
        result = XSessionArbitrationRegister(mSessionHandle, 0, mNonce, &mRegistrationResultsSize, mRegistrationResults, &mOverlapped);
        Debug::Instance()->Logf(1024, "xb360session: XSessionArbitrationRegister,  mNonce [%x] result [%d]\n", mNonce, result);
    }

    UpdateState(result, mCurrentParams->cb, XB360_SESSION_STATE_IDLE, XB360_SESSION_STATE_ARBITRATION_REGISTER_WAIT, XB360_SESSION_STATE_FAIL);
}
// 0x83330EF0
void Xb360Session::Idle(unsigned long millis)
{
    // One request at a time: while its overlapped operation runs, wait for it; then start the next queued
    // request.

    if (mIsAsync)
    {
        if (mOverlapped.InternalLow != ERROR_IO_PENDING)
        {
            // Completed: on to the state's next step.
            unsigned int result = XGetOverlappedExtendedError(&mOverlapped);

            switch (mState)
            {
                case XB360_SESSION_STATE_CREATE_WAIT:
                {
                    OnCreateLocalSession(result);
                }
                break;

                case XB360_SESSION_STATE_CREATE_JOIN_WAIT:
                {
                    Functor1<int> &createCb = mCurrentParams->cb;
                    UpdateState(result, createCb, XB360_SESSION_STATE_IDLE, XB360_SESSION_STATE_FAIL, XB360_SESSION_STATE_FAIL);
                }
                break;

                case XB360_SESSION_STATE_JOIN_SEARCH_WAIT:
                {
                    OnSessionSearch(result);
                    // The search results are not needed any more.
                    FreeSearchResults();
                }
                break;

                case XB360_SESSION_STATE_JOIN_CREATE_WAIT:
                {
                    OnCreateRemoteSession(result);
                }
                break;

                case XB360_SESSION_STATE_JOIN_JOIN_WAIT:
                {
                    Functor1<int> &joinSessionCb = mCurrentParams->cb;
                    UpdateState(result, joinSessionCb, XB360_SESSION_STATE_IDLE, XB360_SESSION_STATE_FAIL, XB360_SESSION_STATE_FAIL);
                }
                break;

                case XB360_SESSION_STATE_ADD_WAIT:
                {
                    Functor1<int> &addPlayerCb = mCurrentParams->cb;
                    UpdateState(result, addPlayerCb, XB360_SESSION_STATE_IDLE, XB360_SESSION_STATE_FAIL, XB360_SESSION_STATE_FAIL);
                }
                break;

                case XB360_SESSION_STATE_REMOVE_WAIT:
                {
                    Functor1<int> &removePlayerCb = mCurrentParams->cb;
                    UpdateState(result, removePlayerCb, XB360_SESSION_STATE_IDLE, XB360_SESSION_STATE_FAIL, XB360_SESSION_STATE_FAIL);
                }
                break;

                case XB360_SESSION_STATE_START_WAIT:
                {
                    Functor1<int> &startSessionCb = mCurrentParams->cb;
                    UpdateState(result, startSessionCb, XB360_SESSION_STATE_IDLE, XB360_SESSION_STATE_FAIL, XB360_SESSION_STATE_FAIL);
                }
                break;

                case XB360_SESSION_STATE_END_WAIT:
                {
                    Functor1<int> &endSessionCb = mCurrentParams->cb;
                    UpdateState(result, endSessionCb, XB360_SESSION_STATE_IDLE, XB360_SESSION_STATE_FAIL, XB360_SESSION_STATE_FAIL);
                }
                break;

                case XB360_SESSION_STATE_MODIFY_WAIT:
                {
                    Functor1<int> &modifySessionCb = mCurrentParams->cb;
                    UpdateState(result, modifySessionCb, XB360_SESSION_STATE_IDLE, XB360_SESSION_STATE_FAIL, XB360_SESSION_STATE_FAIL);
                }
                break;

                case XB360_SESSION_STATE_ARBITRATION_REGISTER_WAIT:
                {
                    Functor1<int> &arbitrationRegisterCb = mCurrentParams->cb;
                    UpdateState(result, arbitrationRegisterCb, XB360_SESSION_STATE_IDLE, XB360_SESSION_STATE_FAIL, XB360_SESSION_STATE_FAIL);

                    // The registration results stay for GetRegistrationResults until the next
                    // registration.
                }
                break;

                default:
                    // Waiting in no other state.
                    FESL_VERIFY(false && "unknown xb360 session state");
                    break;
            }
        }
        // (Still pending: polled again on the next idle.)
    }
    else
    {
        // Idle: the finished request goes, the next queued one starts.

        FreeCurrentParams();

        if (!mParamQueue.empty())
        {
            // The request becomes current until its callback has its result.

            mCurrentParams = mParamQueue.front();
            mParamQueue.pop();
            switch (mCurrentParams->GetType())
            {
                case XB360_CREATE_SESSION:
                    CreateSessionInternal();
                    break;

                case XB360_JOIN_SESSION:
                    JoinSessionInternal();
                    break;

                case XB360_START_SESSION:
                    StartSessionInternal();
                    break;

                case XB360_ADD_PLAYER:
                    AddPlayerInternal();
                    break;

                case XB360_REMOVE_PLAYER:
                    RemovePlayerInternal();
                    break;

                case XB360_MODIFY_SESSION:
                    ModifySessionInternal();
                    break;

                case XB360_END_SESSION:
                    EndSessionInternal();
                    break;

                case XB360_ARBITRATION_REGISTER:
                    ArbitrationRegisterInternal();
                    break;
                default:
                    FESL_VERIFY(false && "unknown xb360 job parameter type");
            }
        }
    }
}

} // namespace Fesl
