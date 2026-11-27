// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Juice (EA test automation) hooks of the game's online code: the Plasma test API implementation
/// (JuicePlasma) and the Juice RPC commands that drop Plasma connections (JuicePlasmaRPCHandler).

#include "netjuice.h"

#include "NetUtil.h"
#include "fesl/address.h"
#include "fesl/juice/juiceplasmahelpers.h"
#include "juice/juicehookmanager.h"

// The singletons' debug names (their allocation names in DynamicMemorySingletonTypeTraits::Construct).
// 0x8446DB30
template <>
const char *SingletonHolder<Sk8::Net::JuicePlasma, DynamicMemorySingletonTypeTraits<Sk8::Net::JuicePlasma> >::sName = "Sk8::Net::TheJuicePlasma";
// 0x8446DB34
template <>
const char *SingletonHolder<Sk8::Net::JuicePlasmaRPCHandler, DynamicMemorySingletonTypeTraits<Sk8::Net::JuicePlasmaRPCHandler> >::sName = "Sk8::Net::TheJuicePlasmaRPCHandler";

// XCORE_SPAM passes __LINE__: the original numbering goes on after the definitions above.
#line 14
/**
  \brief Creates the Juice Plasma RPC handler, which registers its commands.
*/
// 0x82CE7038
void StartPlasmaJuiceRPCHandler()
{
    SingletonHolder<Sk8::Net::JuicePlasmaRPCHandler, DynamicMemorySingletonTypeTraits<Sk8::Net::JuicePlasmaRPCHandler> >::CreateInstance();
}

/**
  \brief Deletes the Juice Plasma RPC handler.
*/
// 0x82CDC480
void StopPlasmaJuiceRPCHandler()
{
    SingletonHolder<Sk8::Net::JuicePlasmaRPCHandler, DynamicMemorySingletonTypeTraits<Sk8::Net::JuicePlasmaRPCHandler> >::DestroyInstance();
}

namespace Sk8 {
namespace Net {

/**
  \brief Installs this object as the Plasma SDK's Juice hook.
*/
// 0x82CDC4E8
JuicePlasma::JuicePlasma()
{
    SetInstance(this);
}

/**
  \brief Destroys the hook. SetInstance(NULL) only reads the installed instance (GetSetInstance), so the
         SDK keeps pointing at this object.
*/
// 0x82CDC538
JuicePlasma::~JuicePlasma()
{
    SetInstance(NULL);
}

// 0x82CC77D0
bool JuicePlasma::CheckChannel(int group, int channel, int level)
{
    return false;
}

// 0x82CC77E0
void JuicePlasma::LogText(const char *formal)
{
}

// 0x82CC77E8
void JuicePlasma::LogPrintf(const char *format, ...)
{
}

// 0x82CC77F0
void JuicePlasma::GameEvent(const char *category, const char *event, const char *outcomeString, int intValue, float floatResult, const char *stringResult, const char *imageName, const char *coordinates)
{
}

// 0x82CC77F8
void JuicePlasma::AssetHit(const char *category, const char *name)
{
}

// 0x82CC7800
void JuicePlasma::AssertLog(int lineNumber, const char *functionName, const char *fileName, const char *condition, const char *message)
{
}

// 0x82CC7808
void JuicePlasma::OnConnInitialization(int err)
{
}

// 0x82CC7810
void JuicePlasma::OnConnConnection(int err)
{
}

// 0x82CC7818
void JuicePlasma::OnConnDisconnection(int err)
{
}

// 0x82CC7820
void JuicePlasma::OnConnDestruction()
{
}

// 0x82CC7828
void JuicePlasma::OnGameCreate(int lobbyRef, int gameRef, int err)
{
}

/**
  \brief Prints the address of the joined game's host.
*/
// 0x82CC7830
void JuicePlasma::OnGameJoin(int lobbyRef, int gameRef, int err)
















{
    Fesl::GameManagerGame *game = GetGame();
    if (game != NULL)
    {
        char ip[64];
        char value[64];

        game->GetConnectionInfo()->GetRemoteAddress()->IpToString(ip, sizeof(ip));
        rw::core::stdc::Snprintf(value, sizeof(value), "%s:%d", ip, game->GetConnectionInfo()->GetRemoteAddress()->GetPort());


        XCORE_SPAM("Connected to %s\n", value);
    }
}

// 0x82CC7948
void JuicePlasma::OnGameLeave(int err)
{
}

// 0x82CC7950
void JuicePlasma::OnGameDestroy(int err)
{
}

/**
  \brief Logs a player joining the game to Juice.
*/
// 0x82CDC5D0
void JuicePlasma::OnPlayerJoin(int playerRef)
{
    Fesl::GameManagerPlayer *player = GetGame()->GetPlayerByRef(playerRef);
    if (player != NULL)
    {
        XCORE_SPAM("Player [%s] Joined\n", player->GetName());
        SingletonHolder<Juice::HookManager::JuiceHookManager, DynamicMemorySingletonTypeTraits<Juice::HookManager::JuiceHookManager> >::Get().LogOnlinePlayerJoin(player->GetName());
    }
}

/** \brief Logs a player leaving the game to Juice. */
// 0x82CDC6D0
void JuicePlasma::OnPlayerLeave(int playerRef, int reason)

{
    Fesl::GameManagerPlayer *player = GetGame()->GetPlayerByRef(playerRef);
    if (player != NULL)
    {
        XCORE_SPAM("Player [%s] left\n", player->GetName());
        SingletonHolder<Juice::HookManager::JuiceHookManager, DynamicMemorySingletonTypeTraits<Juice::HookManager::JuiceHookManager> >::Get().LogOnlinePlayerLeave(player->GetName(), reason);
    }
}

// 0x82CC7958
void JuicePlasma::OnGameStarted(int err)
{
}

// 0x82CC7960
void JuicePlasma::OnGameEnded()
{
}

// 0x82CC7968
void JuicePlasma::OnPlayNowStart(int err)
{
}

// 0x82CC7970
void JuicePlasma::OnPlayNowFinish(const char *result, int err)
{
}

/**
  \brief Registers the commands that drop the Plasma connections (the error-injection commands are
         not registered).
*/
// 0x82CD1A78
void JuicePlasmaRPCHandler::RegisterRPCCalls()
{
    Register(this, &JuicePlasmaRPCHandler::DisconnectFeslConn, "DisconnectFeslConn", "; unused (Causes the fesl services connection to disconnect)");
    Register(this, &JuicePlasmaRPCHandler::DisconnectTheaterConn, "DisconnectTheaterConn", "; unused (Causes the theater connection to disconnect)");
    Register(this, &JuicePlasmaRPCHandler::DisconnectMessengerConn, "DisconnectMessengerConn", "; unused (Causes the messenger connection to disconnect)");
}

// 0x82CC7978
const char *JuicePlasmaRPCHandler::GetNamespaceName() const
{
    return "Plasma";
}

// 0x82CC7988
const int JuicePlasmaRPCHandler::SetTransactionError(Juice::Scripting::VarArgs &args)
{
    return 0;
}

// 0x82CC7998
const int JuicePlasmaRPCHandler::ClearTransactionError(Juice::Scripting::VarArgs &args)
{
    return 0;
}

// 0x82CC79A8
const int JuicePlasmaRPCHandler::SetServiceError(Juice::Scripting::VarArgs &args)
{
    return 0;
}

// 0x82CC79B8
const int JuicePlasmaRPCHandler::ClearServiceError(Juice::Scripting::VarArgs &args)
{
    return 0;
}

// 0x82CC79C8
const int JuicePlasmaRPCHandler::DisconnectFeslConn(Juice::Scripting::VarArgs &args)
{
    Fesl::JuicePlasmaHelpers::DisconnectFeslConn();
    return 0;
}

// 0x82CC79F8
const int JuicePlasmaRPCHandler::DisconnectTheaterConn(Juice::Scripting::VarArgs &args)
{
    Fesl::JuicePlasmaHelpers::DisconnectTheaterConn();
    return 0;
}

// 0x82CC7A28
const int JuicePlasmaRPCHandler::DisconnectMessengerConn(Juice::Scripting::VarArgs &args)
{
    Fesl::JuicePlasmaHelpers::DisconnectMessengerConn();
    return 0;
}

} // namespace Net
} // namespace Sk8
