// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RecordedGameProxy: records the commands of a game to a file and plays them back.

#ifndef SIM_RECORDEDGAMEPROXY_H
#define SIM_RECORDEDGAMEPROXY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "Command/Command.h"
#include "EASTL/fixed_vector.h"
#include "interfaces/icommandproxy.h"

#include <stdio.h>
#include "main/simpres/simthreadbroadcaster.h"
#include "physics/collision/grinddata.h"
#include "singletons/theaiskatermanager.h"
#include "singletons/thepausemanager.h"
#include "state/statecache.h"

namespace Sk8 {

/// Header of a recorded game file ("CMD" four-cc, 296 bytes): the number of command and receiver ids the file was
/// recorded with (Validate rejects a file of a build with different counts), the world and location, whether it was
/// a network game, the challenge key and the game mode; ReadFromBE and WriteToBE copy it from and to the back end's
/// game info (CommonBackEnd::sGameInfo).
struct RecordedGameHeader
{
    unsigned int fourcc;
    unsigned int sizeofHeader;
    int maxCmdId;
    int maxRcvId;
    char worldFile[128];
    char location[128];
    bool networkGame;
    unsigned __int64 challengeKey;
    int gameMode;

    RecordedGameHeader();

    void Spew();

    void ReadFromBE();

    bool Validate();

    bool WriteToBE();
};

/// ICommandProxy that records a game or replays one: in Mode_Record it queues the commands it is given, forwards them
/// to the proxy it wraps and writes the commands of a tick to the file; in Mode_Play Tick reads the commands of the
/// frame from the file and feeds them to the wrapped proxy.
class RecordedGameProxy : public ICommandProxy
{
public:
    /// Whether the proxy records the commands it is given or plays recorded ones back.
    enum Mode
    {
        Mode_Play = 0,
        Mode_Record = 1,
    };

    /// Size of the buffer the commands of a frame are written from and read into.
    enum
    {
        MAX_SIZE_PER_FRAME = 32768,
    };

private:
    RecordedGameProxy::Mode mMode;
    ICommandProxy *mProxy;
    _iobuf *mFile;
    unsigned int mFilePos;
    unsigned int mFileSize;
    char mPerframeBuffer[32768];
    bool mReadError;
    eastl::fixed_vector<Command,10,1,eastl::allocator> mCommands;

public:
    RecordedGameProxy(const char *filename, RecordedGameProxy::Mode mode, ICommandProxy *proxy);

    virtual ~RecordedGameProxy();

    virtual void Tick();

    virtual void DoCommand(const Command &command);

private:
    void WriteHeader();

    void ReadHeader();

    void WriteCommands();

    void ReadCommands();
};

int fsize(_iobuf *f);

bool ValidateRecordedGameFile(const char *filename, bool setBE);

} // namespace Sk8

#endif // SIM_RECORDEDGAMEPROXY_H
