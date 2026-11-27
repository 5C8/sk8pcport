// (c) Electronic Arts. All Rights Reserved.

/// \file
/// JuiceOnlinePlayMgr: reports the game's online sessions, online games and game status to the
/// Juice server.

#include "juicecore/juicecom.h"
#include "online/juiceonlineplaymgr.h"
#include "juicecore/juicedebugsystem.h"
#include "juicecore/juicemgraccess.h"

namespace Juice {

JuiceOnlinePlayMgr *(*JuiceOnlinePlayMgr::Activate)() = JuiceOnlinePlayMgr::InstanceFunction;

/**
  \brief Returns the online play manager, constructing it on first use.
*/
// 0x8370AF98
JuiceOnlinePlayMgr *JuiceOnlinePlayMgr::InstanceFunction()
{
    static JuiceOnlinePlayMgr onlinePlayMgrInstance;

    return &onlinePlayMgrInstance;
}

/**
  \brief Reports any message from the server as an invalid command (this manager takes none).
  \param message  The command.
*/
// 0x8370B008
void JuiceOnlinePlayMgr::ProcessMessage(const int message)
{
    // 29 is the line of this call in the original source (passed as __LINE__ there).
    DebugSystem::WarningOnMsg(29, __FUNCTION__, __FILE__, message, "Invalid command %d was sent to the Online Play Manager.");
}

/**
  \brief Does nothing.
*/
// 0x8370B050
void JuiceOnlinePlayMgr::Update()
{
}

/**
  \brief Does nothing.
*/
// 0x8370B058
void JuiceOnlinePlayMgr::Disable()
{
}

/**
  \brief Registers the manager in JuiceMgrAccess.
*/
// 0x8370B060
JuiceOnlinePlayMgr::JuiceOnlinePlayMgr()
{
    JuiceMgrAccess::pJuiceOnlineMgr = this;
}

/**
  \brief Tells the server an online game has started (BEGIN_ONLINE_GAME).
  \param GameIdentifier  The game's identifier.
  \param onlineGameType  The game's type.
*/
// 0x8370B0B0
void JuiceOnlinePlayMgr::GameBegin(int GameIdentifier, JuiceOnlineGameType onlineGameType)
{
    mCom->NewMsg(BEGIN_ONLINE_GAME);
    mCom->PutInt(GameIdentifier);
    mCom->PutInt(onlineGameType);
    mCom->EndMsg();
    mCom->Send();
}

/**
  \brief Tells the server the online game has ended (END_ONLINE_GAME).
*/
// 0x8370B120
void JuiceOnlinePlayMgr::GameEnd()
{
    mCom->NewMsg(END_ONLINE_GAME);
    mCom->EndMsg();
    mCom->Send();
}

/**
  \brief Tells the server an online session has started (BEGIN_ONLINE_SESSION).
  \param serverID         The server's id.
  \param port             The server's port.
  \param serverIP         The server's IP address.
  \param playerName       The local player's name.
  \param userServerData   Game-defined server data.
  \param userSessionData  Game-defined session data.
*/
// 0x8370B168
void JuiceOnlinePlayMgr::SessionBegin(char *serverID, int port, char *serverIP, char *playerName, char *userServerData, char *userSessionData)
{
    mCom->NewMsg(BEGIN_ONLINE_SESSION);
    mCom->PutString(serverID);
    mCom->PutInt(port);
    mCom->PutString(serverIP);
    mCom->PutString(playerName);
    mCom->PutString(userServerData);
    mCom->PutString(userSessionData);
    mCom->EndMsg();
    mCom->Send();
}

/**
  \brief Tells the server the online session has ended (END_ONLINE_SESSION).
*/
// 0x8370B228
void JuiceOnlinePlayMgr::SessionEnd()
{
    mCom->NewMsg(END_ONLINE_SESSION);
    mCom->EndMsg();
    mCom->Send();
}

/**
  \brief Sends the game's current status text (SET_ONLINE_GAME_STATUS).
  \param gameStatus  The status.
*/
// 0x8370B270
void JuiceOnlinePlayMgr::SetGameStatus(char *gameStatus)
{
    mCom->NewMsg(SET_ONLINE_GAME_STATUS);
    mCom->PutString(gameStatus);
    mCom->EndMsg();
    mCom->Send();
}

} // namespace Juice
