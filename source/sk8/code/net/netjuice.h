// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Juice (EA test automation) hooks of the game's online code: the Plasma test API implementation and its
/// RPC command handler.

#ifndef NET_NETJUICE_H
#define NET_NETJUICE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/juice/juiceplasmaapi.h"
#include "scripting/juicescripting.h"

namespace Fesl {

class Service;
class Transaction;

} // namespace Fesl

namespace Sk8 {
namespace Net {

/// The game's Juice Plasma test API: logs Plasma connection, game and player events to Juice and serves the
/// Juice commands that inject Plasma transaction and service errors or drop connections.
class JuicePlasma : public Juice::PlasmaApi::cPlasmaBase
{
public:
    JuicePlasma();

    virtual ~JuicePlasma();

    virtual bool CheckChannel(int group, int channel, int level);

    virtual void LogText(const char *formal);

    virtual void LogPrintf(const char *format, ...);

    virtual void GameEvent(const char *category, const char *event, const char *outcomeString, int intValue, float floatResult, const char *stringResult, const char *imageName, const char *coordinates);

    virtual void AssetHit(const char *category, const char *name);

    virtual void AssertLog(int lineNumber, const char *functionName, const char *fileName, const char *condition, const char *message);

    virtual void OnConnInitialization(int err);

    virtual void OnConnConnection(int err);

    virtual void OnConnDisconnection(int err);

    virtual void OnConnDestruction();

    virtual void OnGameCreate(int lobbyRef, int gameRef, int err);

    virtual void OnGameJoin(int lobbyRef, int gameRef, int err);

    virtual void OnGameLeave(int err);

    virtual void OnGameDestroy(int err);

    virtual void OnPlayerJoin(int playerRef);

    virtual void OnPlayerLeave(int playerRef, int reason);

    virtual void OnGameStarted(int err);

    virtual void OnGameEnded();

    virtual void OnPlayNowStart(int err);

    virtual void OnPlayNowFinish(const char *result, int err);
};

/// The Juice command namespace of the Plasma test API (transaction errors), registered on construction.
class JuicePlasmaRPCHandler : public Juice::Scripting::ICommands
{
public:
    // 0x82CD6378
    JuicePlasmaRPCHandler()
    {
        RegisterRPCCalls();
    }

    // 0x82CD63D0
    virtual ~JuicePlasmaRPCHandler()
    {
    }

    int GetDebugError(Fesl::Transaction *, Fesl::Service *);

private:
    virtual void RegisterRPCCalls();

    virtual const char *GetNamespaceName() const;

    const int SetTransactionError(Juice::Scripting::VarArgs &args);

    const int ClearTransactionError(Juice::Scripting::VarArgs &args);

    const int SetServiceError(Juice::Scripting::VarArgs &args);

    const int ClearServiceError(Juice::Scripting::VarArgs &args);

    const int DisconnectFeslConn(Juice::Scripting::VarArgs &args);

    const int DisconnectTheaterConn(Juice::Scripting::VarArgs &args);

    const int DisconnectMessengerConn(Juice::Scripting::VarArgs &args);
};

} // namespace Net
} // namespace Sk8

void StartPlasmaJuiceRPCHandler();

void StopPlasmaJuiceRPCHandler();

#endif // NET_NETJUICE_H
