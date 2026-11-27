// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RemoteFileManager: the Juice manager for files on the Juice server's machine. Writes go out as
/// messages; reads and status requests wait (running the Juice update) for the server's answer.

#include "fileio/juiceremotefilemanager.h"

#include "juicecore/juicecom.h"
#include "juicecore/juicecomstreamreader.h"
#include "juicecore/juicecore.h"
#include "juicecore/juiceextension.h"
#include "juicecore/juicemgraccess.h"

#include <string.h>

namespace Juice {

RemoteFileManager *(*RemoteFileManager::Activate)() = RemoteFileManager::InstanceFunction;

/// How long to yield to other threads (IExtension::ThreadYield) while waiting for the server.
enum { kServerWaitYield = 20 };

/// REMOTE_FILE_FLUSH: flush the given file, or every file.
enum { kFlushFile = 0, kFlushAllFiles = 1 };

/**
  \brief Starts initialized and enabled with the shared stream reader, no file information, and
         registers the manager in JuiceMgrAccess.
*/
// 0x83718840
RemoteFileManager::RemoteFileManager()
{
    mInitialized = true;
    mRemoteFileMutex.Create();
    mFileID = 0;
    mEnabled = true;

    static JuiceComStreamReader streamer;
    mRemoteFileReader = &streamer;

    InitFileInfo();
    JuiceMgrAccess::pJuiceRemoteFileMgr = this;
}

/**
  \brief Destroys the mutex.
*/
// 0x83718930
RemoteFileManager::~RemoteFileManager()
{
    mRemoteFileMutex.Destroy();
}

/**
  \brief Returns the remote file manager, constructing it on first use.
*/
// 0x83718978
RemoteFileManager *RemoteFileManager::InstanceFunction()
{
    static RemoteFileManager remoteFileManagerInstance;
    return &remoteFileManagerInstance;
}

/**
  \brief Forgets the last file status: UNKNOWN until the server answers.
*/
// 0x837189E8
void RemoteFileManager::InitFileInfo()
{
    mFileInfo.mRemoteFileMode = UNKNOWN_MODE;
    mFileInfo.mRemoteFileSize = 0;
    mFileInfo.mRemoteFileStatus = UNKNOWN;
    mFileInfo.mRemoteFileType = INVALID;
}

/**
  \brief Handles a message from the server: file data goes to the stream reader, a file status
         into mFileInfo.
  \param message  A Command of the remote file block.
*/
// 0x83718A20
void RemoteFileManager::ProcessMessage(const int message)
{
    switch (message)
    {
        case REMOTE_FILE_INCOMING_DATA:
            mRemoteFileReader->Receive();
            break;

        case REMOTE_FILE_STATUS:
            mFileInfo.mRemoteFileStatus = static_cast<JuiceFileStatus>(mCom->GetInt());
            mFileInfo.mRemoteFileSize = mCom->GetInt();
            mFileInfo.mRemoteFileMode = static_cast<JuiceFileMode>(mCom->GetInt());
            mFileInfo.mRemoteFileType = static_cast<JuiceFileType>(mCom->GetInt());
            break;
    }
}

/**
  \brief Takes the communicator and sets the stream reader up on mRemoteFileBuf (it asks for more
         data with REMOTE_FILE_REQUEST_FOR_DATA).
  \param communicator  The Juice communicator.
*/
// 0x83718AD8
void RemoteFileManager::Initialize(cJuiceCom *communicator)
{
    Processor::Initialize(communicator);
    mRemoteFileReader->InitReader(mRemoteFileBuf, REMOTE_FILE_BUFFER_SIZE, mCom, REMOTE_FILE_REQUEST_FOR_DATA);
}

/**
  \brief Nothing to turn off.
*/
// 0x83718B30
void RemoteFileManager::Disable()
{
}

/**
  \brief Asks the server to open a file (sent with the next send).
  \param name  The file's name.
  \param mode  How to open it.
  \param type  Data or text.
  \return      The new file's handle.
*/
// 0x83718B38
int RemoteFileManager::OpenFile(char *name, JuiceFileMode mode, JuiceFileType type)
{
    ++mFileID;
    mCom->NewMsg(REMOTE_FILE_OPEN);
    mCom->PutInt(mFileID);
    mCom->PutString(name);
    mCom->PutInt(mode);
    mCom->PutInt(type);
    mCom->EndMsg();
    return mFileID;
}

/**
  \brief Writes to a file, in as many REMOTE_FILE_WRITE messages as the write buffer needs,
         running the Juice update after each (stops when the hook disconnects).
  \param handle  The file.
  \param length  How many bytes.
  \param data    The bytes.
*/
// 0x83718BE0
void RemoteFileManager::Write(int handle, int length, char *data)
{
    int dataRemaining = length;
    int offset = 0;
    int transferAmount = 0;

    while (dataRemaining > 0 && JuiceHook::Instance()->IsConnected())
    {
        mCom->NewMsg(REMOTE_FILE_WRITE);
        mCom->PutInt(handle);

        // What fits after PutBytes' length word.
        int maxLength = mCom->WriteBufferRemaining();
        maxLength -= sizeof(int);

        if (dataRemaining > maxLength)
            transferAmount = maxLength;
        else
            transferAmount = dataRemaining;

        mCom->PutBytes(transferAmount, data + offset);
        dataRemaining -= transferAmount;
        offset += transferAmount;
        mCom->EndMsg();

        IExtension::ActiveExtension()->ThreadYield(kServerWaitYield);
        JuiceHook::Instance()->JuiceUpdate();
    }
}

/**
  \brief Asks the server to flush a file (sent with the next send).
  \param handle  The file.
*/
// 0x83718D38
void RemoteFileManager::FileFlush(int handle)
{
    mCom->NewMsg(REMOTE_FILE_FLUSH);
    mCom->PutInt(kFlushFile);
    mCom->PutInt(handle);
    mCom->EndMsg();
}

/**
  \brief Asks the server to flush every file (sent with the next send).
*/
// 0x83718D98
void RemoteFileManager::FileFlushAll()
{
    mCom->NewMsg(REMOTE_FILE_FLUSH);
    mCom->PutInt(kFlushAllFiles);
    mCom->EndMsg();
}

/**
  \brief Reads from a file: asks the server for its status, then (when it is open) receives the
         bytes through the stream reader in chunks of at most REMOTE_FILE_BUFFER_SIZE, running the
         Juice update while waiting (stops when the hook disconnects).
  \param handle    The file.
  \param data      Where the bytes go (cleared first).
  \param numBytes  How many (no more than the file holds after offset).
  \param offset    Where in the file.
  \return          The file's JuiceFileStatus: INVALID_ARG for a negative numBytes or offset,
                   INVALID_FILE_HANDLE once disconnected.
*/
// 0x83718DE8
int RemoteFileManager::Read(int handle, char *data, int numBytes, int offset)
{
    if (numBytes < 0 || offset < 0)
        return INVALID_ARG;

    mRemoteFileMutex.Lock();
    RemoteFileUpdateInfo(handle, offset);

    if (mFileInfo.mRemoteFileStatus == OPENED)
    {
        memset(data, 0, numBytes);
        mRemoteFileReader->ResetReadBuffer();
        mRemoteFileReader->Enable();

        int index = 0;
        int data_remaining = (numBytes + offset > mFileInfo.mRemoteFileSize) ? mFileInfo.mRemoteFileSize - offset : numBytes;
        int data_chunk_size = (data_remaining < REMOTE_FILE_BUFFER_SIZE) ? data_remaining : REMOTE_FILE_BUFFER_SIZE;

        while (data_remaining > 0 && JuiceHook::Instance()->IsConnected())
        {
            IExtension::ActiveExtension()->ThreadYield(kServerWaitYield);
            JuiceHook::Instance()->JuiceUpdate();

            if (mRemoteFileReader->HasNBytes(data_chunk_size, 0))
            {
                memcpy(data + index, mRemoteFileReader->GetNBytes(data_chunk_size), data_chunk_size);
                index += data_chunk_size;
                data_remaining -= data_chunk_size;
                data_chunk_size = (data_remaining < REMOTE_FILE_BUFFER_SIZE) ? data_remaining : REMOTE_FILE_BUFFER_SIZE;
            }
        }

        mRemoteFileReader->Disable();
    }

    if (!JuiceHook::Instance()->IsConnected())
        mFileInfo.mRemoteFileStatus = INVALID_FILE_HANDLE;

    mRemoteFileMutex.Unlock();
    return mFileInfo.mRemoteFileStatus;
}

/**
  \brief Asks the server to close a file (sent with the next send).
  \param handle  The file.
*/
// 0x83719058
void RemoteFileManager::Close(int handle)
{
    mCom->NewMsg(REMOTE_FILE_CLOSE);
    mCom->PutInt(handle);
    mCom->EndMsg();
}

/**
  \brief Nothing to update.
*/
// 0x837190A8
void RemoteFileManager::Update()
{
}

/**
  \brief Asks the server for a file's status and waits (running the Juice update) until it
         answers or the extension's heartbeat time-out passes.
  \param fileHandle  The file.
  \param offset      The read position the status is for.
  \return            The file's information (status UNKNOWN when the server did not answer).
*/
// 0x837190B0
tJuiceRemoteFileInfo RemoteFileManager::RemoteFileUpdateInfo(int fileHandle, int offset)
{
    InitFileInfo();
    mCom->NewMsg(REMOTE_FILE_STATUS_REQUEST);
    mCom->PutInt(fileHandle);
    mCom->PutInt(offset);
    mCom->EndMsg();

    unsigned int timeDiff = 0;
    unsigned int startTime = JuiceHook::Instance()->GetCurrentSystemTime();
    unsigned int timeToWait = IExtension::ActiveExtension()->GetHeartBeatTimeOut();

    // ProcessMessage fills mFileInfo when REMOTE_FILE_STATUS arrives.
    while (mFileInfo.mRemoteFileStatus == UNKNOWN && timeDiff < timeToWait)
    {
        IExtension::ActiveExtension()->ThreadYield(kServerWaitYield);
        JuiceHook::Instance()->JuiceUpdate();
        timeDiff += JuiceHook::Instance()->GetTimeElapsed(startTime);
    }

    return mFileInfo;
}

} // namespace Juice
