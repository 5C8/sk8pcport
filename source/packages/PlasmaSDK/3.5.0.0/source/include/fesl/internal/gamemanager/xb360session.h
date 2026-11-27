// (c) Electronic Arts. All Rights Reserved.



/// \file
/// Fesl::Xb360Session: the Xbox LIVE (or system link) session of a game manager game, run as a queue of
/// asynchronous session requests (create, join, start, add/remove player, modify, end, arbitration).



#ifndef FESL_INTERNAL_GAMEMANAGER_XB360SESSION_H
#define FESL_INTERNAL_GAMEMANAGER_XB360SESSION_H



#if defined _MSC_VER
    #pragma once
#endif



#include "eastl/queue.h"
#include "fesl/callback.h"
#include "fesl/xboxtypes.h"
#include "fesl/gamemanager/gamemanagertypes.h"
#include "fesl/internal/heapstore.h"


#include <xtl.h>        // winsockx.h needs the Xbox 360 system headers first.
#include <winsockx.h>
#include <xbox.h>
#include <xonline.h>



namespace Fesl {



class GameManagerCreateGameParams;



/// A queued Xb360Session request: its type (an Xb360SessionParameterType) and the callback that gets the
/// request's result.
class TypedParameters
{
public:
    Functor1<int> cb;
private:
    int mType;



    TypedParameters();


public:
    TypedParameters(int type) : mType(type) {}  // 0x8333E460
    virtual ~TypedParameters() {}  // 0x8333A2C8
    int GetType() const { return mType; }  // 0x8333A160
};

/// Base of the parameters of one kind of Xb360Session request: T is the derived parameter struct
/// (Xb360CreateSessionParams, Xb360AddPlayerParams, ...), N its Xb360SessionParameterType.
template <typename T, int N>
class Xb360SessionParameters : public TypedParameters, public HeapStore
{
public:
    // 0x8333E418: <Fesl::Xb360CreateSessionParams,0>    0x8333E4B8: <Fesl::Xb360JoinSessionParams,1>
    // 0x8333E500: <Fesl::Xb360StartSessionParams,2>     0x8333E548: <Fesl::Xb360AddPlayerParams,3>
    // 0x8333E590: <Fesl::Xb360RemovePlayerParams,4>     0x8333E5D8: <Fesl::Xb360ModifySessionParams,5>
    // 0x8333E620: <Fesl::Xb360EndSessionParams,6>       0x8333E668: <Fesl::Xb360ArbitrationRegisterParams,7>
    Xb360SessionParameters() : TypedParameters(N) {}





    operator T() const;
};




/// The Xbox LIVE session of a game: creates or joins it (or a system link session with its own key),
/// starts and ends it, adds and removes players, modifies it and registers it for arbitration. Each
/// request is queued as TypedParameters and run asynchronously from Idle; its callback gets the result.
class Xb360Session : public HeapStore
{
public:
    Xb360Session();





    virtual ~Xb360Session();




    bool IsSessionActive() const { return mSessionHandle != INVALID_HANDLE_VALUE || mIsLANSessionActive; }  // 0x83333DE8
    bool IsLANSession() const { return mIsLANSession; }  // 0x8333A130





    void *GetHandle() const { return mSessionHandle; }  // 0x83333790

    const _XSESSION_INFO &GetSessionInfo() const { return mSessionInfo; }  // 0x8333A080
    const XNKID &GetSessionId() const;
    const XNKEY &GetSystemLinkKey() const;

    _XSESSION_REGISTRATION_RESULTS *const GetRegistrationResults() const { return mRegistrationResults; }  // 0x833352D0

    unsigned __int64 GetNonce() const { return mNonce; }  // 0x83335270
    void SetNonce(unsigned __int64 nonce) { mNonce = nonce; }  // 0x83333C08

    void Initialize();

    void Shutdown();

    virtual void Idle(unsigned long millis);

    void SetSessionFlags(unsigned int flags);

    void ClearSessionFlags();

    void CreateSession(Functor1<int> &createCb, unsigned int maxPlayers, unsigned int flags, bool joinLocal);

    void CreateSession(Functor1<int> &createCb, unsigned int maxPlayers, bool ranked, bool joinInProgress, bool joinViaPresence, GameManagerInviteStatus inviteStatus, bool joinLocal, bool usePresence);

    void CreateSession(Functor1<int> &createCb, const GameManagerCreateGameParams *options, bool joinLocal, bool usePresence);

    void JoinSystemLinkSession(const XNKID *kid, const XNKEY *key);

    void JoinSession(Functor1<int> &joinCb, XNKID sessionId, bool usePresence);

    void StartSession(Functor1<int> &startCb);

    void AddPlayer(Functor1<int> &addCb, const unsigned __int64 *xuid);

    void AddPlayerImmediate(const unsigned __int64 *xuid);

    void RemovePlayer(Functor1<int> &removeCb, const unsigned __int64 *xuid);

    void ModifySession(Functor1<int> &modifyCb, unsigned int maxSize, unsigned int flags);

    void EndSession(Functor1<int> &endCb);

    void DestroySessionImmediate();

    void ArbitrationRegister(Functor1<int> &arbitrationRegisterCb);

private:
    bool TryEarlyLANCallback();

    void CreateSessionInternal();

    void JoinSessionInternal();

    void StartSessionInternal();

    void AddPlayerInternal();

    void RemovePlayerInternal();

    void ModifySessionInternal();

    void EndSessionInternal();

    void ArbitrationRegisterInternal();

    void Clear();

    void OnCreateLocalSession(unsigned int result);

    void OnSessionSearch(unsigned int result);

    void OnCreateRemoteSession(unsigned int result);

    void UpdateState(unsigned int result, Functor1<int> &callback, Xb360SessionState eSuccessState, Xb360SessionState ePendingState, Xb360SessionState eFailState);

    void FreeParamsQueue();

    void FreeCurrentParams();

    void FreeSearchResults();

    void FreeRegistrationResults();

    void ReleaseLANKey();

    void CallCurrentParamsCb(int result);

    unsigned int GetActiveUserIndex();

    const unsigned long *GetActiveUserIndexPtr();

protected:
    Functor1<int> mCreateLocalSessionCb;
    Functor1<int> mSessionSearchCb;
    Functor1<int> mCreateRemoteSessionCb;
    Functor1<int> mJoinRemoteSessionCb;
    _XSESSION_INFO mSessionInfo;
    _XOVERLAPPED mOverlapped;
    XNKID mLANSessionId;
    XNKEY mLANKey;
    plasma_eastl::queue<TypedParameters *,plasma_eastl::deque<TypedParameters *,plasma_eastl::allocator,64> > mParamQueue;
    bool mIsLANSession;
    bool mIsLANSessionActive;
    bool mIsSessionListeningForQoS;
    unsigned __int64 mNonce;
    TypedParameters *mCurrentParams;
    void *mSessionHandle;
    Xb360SessionState mState;
    unsigned int mSessionFlags;
    unsigned int mMaxPublicSlots;
    unsigned int mMaxPrivateSlots;
    unsigned long mUserIndex;
    _XSESSION_SEARCHRESULT_HEADER *mSessionSearchResults;
    _XSESSION_REGISTRATION_RESULTS *mRegistrationResults;
    unsigned long mSessionSearchResultsSize;
    unsigned long mRegistrationResultsSize;
    static int PRIVATE_SLOT;
    bool mIsAsync;
};

} // namespace Fesl

#endif // FESL_INTERNAL_GAMEMANAGER_XB360SESSION_H
