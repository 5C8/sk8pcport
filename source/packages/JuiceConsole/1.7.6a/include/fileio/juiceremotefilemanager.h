// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RemoteFileManager: the Juice processor for files on the Juice server's machine.

#ifndef FILEIO_JUICEREMOTEFILEMANAGER_H
#define FILEIO_JUICEREMOTEFILEMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "juice/inireader.h"
#include "juicecore/juicemutex.h"
#include "juicecore/juiceprocessor.h"

namespace Juice {

class JuiceComStreamReader;
class cJuiceCom;

/// Singleton processor that opens, writes, flushes, reads and closes files on the Juice server's
/// machine; file data comes back through mRemoteFileReader, streamed into mRemoteFileBuf, and the
/// server's status replies are kept in mFileInfo.
class RemoteFileManager : public Processor
{
public:
    static RemoteFileManager *(*Activate)();
private:
    JuiceMutex mRemoteFileMutex;
    tJuiceRemoteFileInfo mFileInfo;
    int mFileID;
    static const int REMOTE_FILE_BUFFER_SIZE = 1024;
    JuiceComStreamReader *mRemoteFileReader;
    char mRemoteFileBuf[1024];

public:
    static RemoteFileManager *InstanceFunction();

    virtual void ProcessMessage(const int message);

    virtual void Initialize(cJuiceCom *communicator);

    virtual void Update();

    virtual void Disable();

    int OpenFile(char *name, JuiceFileMode mode, JuiceFileType type);

    void Write(int handle, int length, char *data);

    void FileFlush(int handle);

    void FileFlushAll();

    int Read(int handle, char *data, int numBytes, int offset);

    void Close(int handle);

    tJuiceRemoteFileInfo RemoteFileUpdateInfo(int fileHandle, int offset);

private:
    RemoteFileManager();

    virtual ~RemoteFileManager();

    void InitFileInfo();
};

} // namespace Juice

#endif // FILEIO_JUICEREMOTEFILEMANAGER_H
