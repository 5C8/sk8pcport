// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::GameManagerDemangler: finds out how to reach a game peer (its demangled address) from the
/// address it published, one DemanglerSession per request, and reports the result to its listeners.

#ifndef FESL_INTERNAL_GAMEMANAGER_GAMEMANAGERDEMANGLER_H
#define FESL_INTERNAL_GAMEMANAGER_GAMEMANAGERDEMANGLER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/internal/dispatcher.h"
#include "fesl/internal/heapstore.h"
#include "fesl/internal/idler.h"
#include "fesl/internal/util.h"
#include "fesl/gamemanager/gamemanagertypes.h"

namespace Fesl {

class Address;
class Xb360Session;

/// Demangler session with a peer: its address pair, a session id, user data and the demangler type. Clear
/// resets it; SetDemangledAddressToBestAddress picks the peer's internal address when its external address
/// is the one of this console (same NAT), else the external address. (Defined here, not in
/// source/gamemanager/gamemanagerdemangler.h: the PDB module file lists have no such header.)
struct DemanglerSession : public HeapStore
{
    Address *mAddr;
    int mSessionId;
    void *mUserData;
    GameManagerDemanglerType mType;

    DemanglerSession();

    virtual ~DemanglerSession();

    virtual void Clear();

    void SetDemangledAddressToBestAddress();
};

/// Receives the end of a demangling request: an error code, the session id, the demangled address (or
/// NULL) and the request's user data. Implemented by GameManagerConnectionDirtySock.
class GameManagerDemanglerListener
{
public:
    // 0x83339438
    virtual ~GameManagerDemanglerListener()
    {
    }
    friend class GameManagerDemangler;  // GameManagerDemangler dispatches OnDemanglingComplete.
private:
    virtual void OnDemanglingComplete(int err, int session, Address *address, void *userData) = 0;
};

/// Runs demangling requests: StartDemangling opens a DemanglerSession for the arguments and Idle finishes
/// them (here the simple ones on an internet address pair, by picking the better of the two addresses);
/// the result goes to the listeners through mDispatcher and the session is released.
/// CreateGameManagerDemangler makes the platform's demangler (Xb360GameManagerDemangler).
class GameManagerDemangler : private Idler, public HeapStore
{
public:
    /// Arguments of StartDemangling: the peer address, the demangler type, user data, the socket to use,
    /// the Xbox 360 session and whether presence is used.
    struct DemangleArguments
    {
        const Address *address;
        GameManagerDemanglerType type;
        void *userData;
        void *socketHandle;
        Xb360Session *session;
        bool usesPresence;

        // 0x83333A78
        DemangleArguments()
            : address(NULL),
              type(GAMEMANAGER_DEMANGLER_TYPE_SIMPLE),
              userData(NULL),
              socketHandle(NULL),
              session(NULL),
              usesPresence(true)
        {
        }
    };

protected:
    Dispatcher<GameManagerDemanglerListener,8> mDispatcher;
    HeapLinkedList<DemanglerSession> mDemanglerSessions;
    int mNextDemanglerSessionId;

public:
    GameManagerDemangler();

    virtual ~GameManagerDemangler();

    // 0x83332688
    virtual void AddListener(GameManagerDemanglerListener *listener)
    {
        mDispatcher.AddListener(listener);
    }

    // 0x833326C0
    virtual void RemoveListener(GameManagerDemanglerListener *listener)
    {
        mDispatcher.RemoveListener(listener);
    }

    // 0x83332810
    Dispatcher<GameManagerDemanglerListener,8> *GetDispatcher()
    {
        return &mDispatcher;
    }

    virtual int StartDemangling(GameManagerDemangler::DemangleArguments *args);

    void CancelDemangling(int sessionId);

    virtual void Idle(unsigned long curMillis);

protected:
    virtual int DemangleInet(const Address *addr, GameManagerDemanglerType type, void *userData, void *socketHandle);

    virtual DemanglerSession *CreateSession();

    DemanglerSession *GetSession(int sessionId);

    void HandleSessionSuccess(DemanglerSession *session);

    void HandleSessionError(int err, DemanglerSession *session, const char *text);

    void ReleaseSession(DemanglerSession *session);

private:
    void Clear();
};

GameManagerDemangler *CreateGameManagerDemangler();

} // namespace Fesl

#endif // FESL_INTERNAL_GAMEMANAGER_GAMEMANAGERDEMANGLER_H
