// (c) Electronic Arts. All Rights Reserved.

/// \file
/// JuiceOnlinePlayMgr: reports the game's online sessions and games to the Juice server.

#ifndef ONLINE_JUICEONLINEPLAYMGR_H
#define ONLINE_JUICEONLINEPLAYMGR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "juice/inireader.h"
#include "juicecore/juiceprocessor.h"

namespace Juice {

/// Singleton processor that sends online session begin/end, online game begin/end (identifier and
/// JuiceOnlineGameType) and game status messages to the Juice server; it takes no commands.
class JuiceOnlinePlayMgr : public Processor
{
public:
    static JuiceOnlinePlayMgr *(*Activate)();
private:
    int CurrentGameIdentifier;
    bool SessionStarted;
    bool GameInProgress;

public:
    virtual void ProcessMessage(const int message);

    virtual void Update();

    virtual void Disable();

    virtual void SessionBegin(char *serverID, int port, char *serverIP, char *playerName, char *userServerData, char *userSessionData);

    virtual void SessionEnd();

    virtual void GameBegin(int GameIdentifier, JuiceOnlineGameType onlineGameType);

    virtual void GameEnd();

    virtual void SetGameStatus(char *gameStatus);

private:
    static JuiceOnlinePlayMgr *InstanceFunction();

    JuiceOnlinePlayMgr();

    virtual ~JuiceOnlinePlayMgr()
    {
    }
};

} // namespace Juice

#endif // ONLINE_JUICEONLINEPLAYMGR_H
