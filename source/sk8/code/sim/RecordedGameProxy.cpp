// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::RecordedGameProxy: records the commands of a game to a file, or plays a recorded file back,
/// with the file's header (Sk8::RecordedGameHeader).

#include "recordedgameproxy.h"

#include "be/be_common.h"
#include "be/be_game.h"
#include "command/commanddata.h"
#include "command/commandtypes.h"
#include "EASTL/algorithm.h"
#include "scaffold/core/confman/consolevarman.h"
#include "scaffold/util/fixfilepath.h"
#include "scaffold/util/singletonholder.h"
#include "Util/ByteStream.h"

#include <limits.h>
#include <stdio.h>
#include <string.h>

namespace Sk8 {

/**
  \brief The size of an open file.
  \param f  The file (its position is kept).
  \return   Its size in bytes.
*/
// 0x82FC27A0
#line 24
int fsize(_iobuf *f)
{



    const int pos = ftell(f);
    fseek(f, 0, SEEK_END);
    const int size = ftell(f);
    fseek(f, pos, SEEK_SET);

    return size;
}

/**
  \brief A header for this build: the "CMD" four-cc, its own size and this build's command and
         receiver counts, no challenge.
*/
// 0x82FC2808
#line 39
RecordedGameHeader::RecordedGameHeader()
{
    memset(this, 0, sizeof(*this));
    strcpy(reinterpret_cast<char *>(&fourcc), "CMD");
    sizeofHeader = sizeof(RecordedGameHeader);
    maxCmdId = Command_Count;
    maxRcvId = CommandID_Count;
    networkGame = false;
    challengeKey = 0xFFFFFFFFFFFFFFFFull;   // no challenge (invalid attribute collection key)
    gameMode = BE::CommonBackEnd::GM_NoProfileFreeSkate;
}

/**
  \brief Fills the header from the back end's game info (and this build's counts).
*/
// 0x82FC2898
#line 54
void RecordedGameHeader::ReadFromBE()
{
    const BE::CommonBackEnd::GameInfo &gameInfo = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetGameInfo();

    maxCmdId = Command_Count;
    maxRcvId = CommandID_Count;
    strcpy(location, gameInfo.locationName);
    strcpy(worldFile, gameInfo.worldFile);
    networkGame = gameInfo.isNetworkGame;
    gameMode = gameInfo.gameMode;
    challengeKey = gameInfo.challengeKey;
}

/**
  \brief Whether the header was written by a build like this one (same header size, command and
         receiver counts).
  \return False, with a spam message, when it was not.
*/
// 0x82FC2938
#line 69
bool RecordedGameHeader::Validate()
{
    if (sizeofHeader != sizeof(RecordedGameHeader))
    {
        XCORE_SPAM("RecordedGameHeader: Size is different\n");
        return false;
    }

    if (maxCmdId != Command_Count)
    {
        XCORE_SPAM("RecordedGameHeader: Command Count is different\n");
        return false;
    }

    if (maxRcvId != CommandID_Count)
    {
        XCORE_SPAM("RecordedGameHeader: Command Receiver Count is different\n");
        return false;
    }

    return true;
}

/**
  \brief Copies the header into the back end's game info, if it is valid.
  \return Whether it was.
*/
// 0x82FC2A78
#line 94
bool RecordedGameHeader::WriteToBE()
{


    if (!Validate())
    {
        return false;
    }
    BE::CommonBackEnd::GameInfo &gameInfo = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME))->GetGameInfo();
    strcpy(gameInfo.locationName, location);
    strcpy(gameInfo.worldFile, worldFile);
    gameInfo.isNetworkGame = networkGame;
    gameInfo.challengeKey = challengeKey;
    gameInfo.gameMode = static_cast<BE::CommonBackEnd::GameMode>(gameMode);

    return true;
}

/**
  \brief Prints the header (spam).
*/
// 0x82FC2B60
#line 114
void RecordedGameHeader::Spew()
{
    XCORE_SPAM("RecordedGame: maxCmd %d, maxRcv %d, location %s, worldfile %s\n", maxCmdId, maxRcvId, location, worldFile);
}

/**
  \brief Checks a recorded game file's header and, if asked, sets the back end's game info from it.
  \param filename  The file.
  \param setBE     Copy the header into the back end's game info.
  \return          Whether the header could be read and is valid.
*/
// 0x82FC2BD0
#line 121
bool ValidateRecordedGameFile(const char *filename, bool setBE)
{
    char szFilename[256];
    FixFopenPath(filename, szFilename);

    bool valid = false;
    FILE *file = fopen(szFilename, "rb");
    if (file != NULL)
    {
        RecordedGameHeader header;
        fseek(file, 0, SEEK_SET);
        if (fread(&header, 1, sizeof(header), file) == sizeof(header))
        {
            valid = setBE ? header.WriteToBE() : header.Validate();
        }

        fclose(file);
    }
    return valid;
}

/**
  \brief Opens the file and records (writing the header from the back end) or plays back (reading
         the header).
  \param filename  The recorded game file.
  \param mode      Record or play.
  \param proxy     The command proxy the commands go to.
*/
// 0x82FC9560
#line 148
RecordedGameProxy::RecordedGameProxy(const char *filename, RecordedGameProxy::Mode mode, ICommandProxy *proxy)
    : mMode(mode), mProxy(proxy), mFile(NULL), mFilePos(0), mReadError(false)
{
    // Recorded games run without the front end's "firsts" notifications.

    SingletonHolder<cVarMan, DynamicMemorySingletonTypeTraits<cVarMan> >::Get().SetBool("FE", "kbEnableFirstsNotification", false);

    char szFilename[256];

    FixFopenPath(filename, szFilename);

    mFile = fopen(szFilename, mode == Mode_Play ? "rb" : "wb");
    XCORE_ASSERT_MSG(mFile != NULL, "Error: Failed to open playback file %s\n", filename);

    mFileSize = fsize(mFile);

    if (mode == Mode_Play)
    {
        ReadHeader();
    }
    else
    {
        WriteHeader();
    }
}

/**
  \brief Closes the file.
*/
// 0x82FC9738
#line 176
RecordedGameProxy::~RecordedGameProxy()
{
    fclose(mFile);
}

/**
  \brief Plays the next frame's commands into the proxy (play), or writes the frame's commands
         (record), then ticks the proxy.
*/
// 0x82FCDE18
#line 183
void RecordedGameProxy::Tick()
{
    if (mMode == Mode_Play)
    {

        ReadCommands();





        for (eastl::fixed_vector<Command,10,1,eastl::allocator>::iterator it = mCommands.begin(), end = mCommands.end(); it != end; ++it)
        {
            mProxy->DoCommand(*it);
        }
    }
    else
    {
        WriteCommands();
    }

    mProxy->Tick();
}

/**
  \brief Writes the header (from the back end's game info) at the start of the file.
*/
// 0x82FC2CE8
#line 208
void RecordedGameProxy::WriteHeader()
{
    RecordedGameHeader header;
    header.ReadFromBE();

    mFilePos = 0;
    fseek(mFile, 0, SEEK_SET);
    mFilePos += fwrite(&header, 1, sizeof(header), mFile);
}

/**
  \brief Reads the header at the start of the file (and prints it).
*/
// 0x82FC2DC0
#line 220
void RecordedGameProxy::ReadHeader()
{
    RecordedGameHeader header;

    mFilePos = 0;
    fseek(mFile, 0, SEEK_SET);
    mFilePos += fread(&header, 1, sizeof(header), mFile);

    header.Spew();
}

/**
  \brief Queues a command to record (Mode_Record) and passes it on to the proxy.
  \param command  The command.
*/
// 0x82FCD398
#line 233
void RecordedGameProxy::DoCommand(const Command &command)
{
    if (mMode == Mode_Record)
    {
        mCommands.push_back(command);

        mProxy->DoCommand(command);
    }
}

/**
  \brief Writes the queued commands as one frame (count, then each command's receiver, type, size
         and data) at the current file position and empties the queue.
*/
// 0x82FC6EE0
#line 245
void RecordedGameProxy::WriteCommands()
{
    ByteStream stream;


    stream.Attach(mPerframeBuffer, MAX_SIZE_PER_FRAME);
    stream.Write(mCommands.size());


    for (unsigned int i = 0; i < mCommands.size(); ++i)
    {
        const Command &command = mCommands[i];
        unsigned char id = static_cast<unsigned char>(command.GetReceiverID());
        unsigned char type = static_cast<unsigned char>(command.GetType());
        unsigned char size = static_cast<unsigned char>(command.GetDataSize());


        stream.Write(id);
        stream.Write(type);
        stream.Write(size);

        if (size > 0)
        {
            stream.WriteBytes(command.GetDataPtr(), size);
        }

        XCORE_ASSERT_MSG(!stream.HadError(), "Failed to write command to stream!");
    }


    fseek(mFile, mFilePos, SEEK_SET);
    fwrite(stream.GetDataPtr(), 1, stream.GetPos(), mFile);
    fflush(mFile);



    mFilePos += stream.GetPos();
    mCommands.clear();
}

/**
  \brief Reads the next frame of commands from the file into the queue. A frame that does not fit
         the data read marks the game as done (no more reads); at the end of the file the game
         loops from the header. Shipped: a command ending exactly at the end of the data read also
         counts as not fitting, so the file's last frame is never played (kept).
*/
// 0x82FCD458
#line 286
void RecordedGameProxy::ReadCommands()
{


    mCommands.clear();
    if (mReadError)
    {
        return;
    }

    fseek(mFile, mFilePos, SEEK_SET);
    const unsigned int bytesRead = fread(mPerframeBuffer, 1, eastl::min_alt<unsigned int>(MAX_SIZE_PER_FRAME, mFileSize - mFilePos), mFile);

    if (bytesRead == 0)
    {
        XCORE_SPAM("Recorded Game is Done\n");
        mReadError = true;
        return;
    }

    ByteStream stream;
    stream.Attach(mPerframeBuffer, bytesRead);

    // The frame: the command count, then each command's receiver, type, size and data.
    unsigned int commandCount = 0; stream.Read(commandCount);
    XCORE_ASSERT(commandCount < UCHAR_MAX);

    for (unsigned int i = 0; i < commandCount; ++i)
    {
        unsigned char id = 0;
        unsigned char type = 0;
        unsigned char size = 0;
        const char *data = NULL;

        stream.Read(id);
        stream.Read(type);
        stream.Read(size);
        const unsigned int end = stream.GetPos() + size;
        if (end >= bytesRead || stream.HadError())
        {
            // Does not fit the data read (shipped: nor when it ends exactly at its end; kept).
            mReadError = true;
            break;
        }
        if (size > 0)
        {
            // The data stays in the frame buffer; the command copies it.

            data = stream.GetDataPtr() + stream.GetPos(); stream.SetPos(end);
        }
        mCommands.push_back(Command(id, type, data, size));
    }

    if (mReadError)
    {
        XCORE_SPAM("Recorded Game is Done\n");
    }
    else
    {

        mFilePos += stream.GetPos();

        if (mFilePos == mFileSize)
        {
            XCORE_SPAM("Looping recorded game\n");
            ReadHeader();
        }
    }
}

} // namespace Sk8
