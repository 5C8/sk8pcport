// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::core::filesys::NetFileDeviceDriver: a file system device whose files live on a host PC, reached
/// through an INetworkConnection.

#ifndef NETDRIVER_NETDRIVER_H
#define NETDRIVER_NETDRIVER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eathread/eathread_mutex.h"
#include "rw/core/filesys/device.h"
#include "rw/core/stdc/string.h"

namespace rw {
namespace core {
namespace filesys {

class INetworkConnection;

/// Device driver that forwards every file operation as an "EA.Network.FileSys.*" message to a file server
/// on the host PC; paths under the device name are mapped to the PC directory mPCName.
class NetFileDeviceDriver : public DeviceDriver
{
    char mPCName[256];
    INetworkConnection *mConnection;
    EA::Thread::Mutex mMutex;

public:
    NetFileDeviceDriver(const char *pName, const char *pPCName, INetworkConnection *connection)
        : DeviceDriver(pName)
        , mConnection(connection)
        , mMutex(NULL, true)
    {
        rw::core::stdc::StringnCopy(mPCName, pPCName, sizeof(mPCName));
        mPCName[sizeof(mPCName) - 1] = '\0';
    }

    virtual ~NetFileDeviceDriver()
    {
    }

    virtual void *Open(const char *name, unsigned int oflags, Handle **pParentFileHandle);

    virtual void Close(void *fh);

    virtual unsigned int Read(void *fh, void *buf, unsigned int bufSize, DeviceDriver *ddParent, void *ddFileHandle);

    virtual unsigned int Write(void *fh, const void *buf, unsigned int bufSize, DeviceDriver *ddParent, void *ddFileHandle);

    virtual unsigned __int64 Seek(void *fh, unsigned __int64 offset, int whence, DeviceDriver *ddParent, void *ddFileHandle);

    virtual unsigned __int64 GetSize(void *fh);

    virtual bool Resize(void *fh, unsigned __int64 newsize);

    virtual bool Delete(const char *filePath);

    virtual bool Move(const char *currentName, const char *newName);

    virtual void *FindBegin(const char *filePattern, DeviceDriver::FindData *findData);

    virtual bool FindNext(void *fh, DeviceDriver::FindData *findData);

    virtual bool FindEnd(void *fh);

    virtual bool DirectoryCreate(const char *directory);

    virtual bool DirectoryRemove(const char *directory);

private:
    char *SendMessageWithReply(const char *buffer, int bufSize, int replyHeaderSize, char *replyBuffer, int replySize);
};

} // namespace filesys
} // namespace core
} // namespace rw

#endif // NETDRIVER_NETDRIVER_H
