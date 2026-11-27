// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::core::filesys::NetFileDeviceDriver: a file system device whose files live on a host PC. Each
/// operation is a message to the PC's file server ("EA.Network.FileSys.<operation>") sent through the
/// driver's INetworkConnection; the reply starts with a 4-byte status (0: failed).

#include "coreallocator/icoreallocator_interface.h"
#include "eathread/eathread_mutex.h"
#include "netdriver/inetworkconnection.h"
#include "netdriver/netdriver.h"
#include "rw/core/debug/debug.h"
#include "rw/core/endian/endian.h"   // PutLittle, GetLittle, PutLittle64, GetLittle64
#include "rw/core/filesys/directory.h"   // DirectoryEntry::FLAG_READONLY, FLAG_DIRECTORY
#include "rw/core/filesys/manager.h"
#include "rw/core/stdc/string.h"

#include <string.h>

// Message format: the command name, then the arguments in order. Strings are a 4-byte length followed
// by the characters (no terminator); integers are 4 bytes and 64-bit values 8 bytes, all little endian.

enum
{
    kStatusReplySize = 4,       ///< Reply header holding just the status word.
    kValueReplySize = 12,       ///< Reply header: status word and a 64-bit value (position, size).
    kCloseReplySize = 100,      ///< Reply header Close reads.
    kOpenReplySize = 500,       ///< Reply header Open reads: status word and the PC-side file handle.
    kFindReplySize = 1024       ///< Reply header FindBegin/FindNext read: status, handle and a directory entry.
};

/// State the network file device driver (NetFileDeviceDriver) keeps for a file it opened on the host PC
/// ("EA.Network.FileSys.Open"): the PC-side file handle, the file name and the current position.
/// Allocated from the file system allocator ("FileSys::NetDeviceFileHandle").
class DeviceFileHandle
{
    int mFileHandle;
    char mFileName[256];
    unsigned __int64 mCurrPos;

public:
    static void *operator new(unsigned int size);

    static void operator delete(void *p);

    DeviceFileHandle(int FileHandle, const char *filename);

    int GetHandle() const;

    const char *GetName() const;

    void MovePointer(unsigned int amount);

    void SetPos(unsigned __int64 pos);

    unsigned __int64 GetPos() const;
};

#line 33

// The DeviceFileHandle members are inline (COMDAT, flagged inline in the linker map; their PDB lines are
// 22-41 of this file): the driver's functions inline them, operator new with its own literal.

/**
  \brief Allocates a handle from the file system allocator.
  \param size  Its size.
  \return      The memory.
*/
// 0x833B7FF0
inline void *DeviceFileHandle::operator new(unsigned int size)
{
    return rw::core::filesys::Manager::GetAllocator()->Alloc(size, "FileSys::NetDeviceFileHandle", 0);
}

/**
  \brief Returns a handle's memory to the file system allocator.
  \param p  The handle.
*/
// 0x833B8020
inline void DeviceFileHandle::operator delete(void *p)
{
    rw::core::filesys::Manager::GetAllocator()->Free(p, 0);
}

/**
  \brief Creates the handle of a file the PC opened, positioned at its start.
  \param FileHandle  The PC-side handle.
  \param filename    The file name.
*/
// 0x833B8048
inline DeviceFileHandle::DeviceFileHandle(int FileHandle, const char *filename)
{
    mFileHandle = FileHandle;
    mCurrPos = 0;
    rw::core::stdc::StringnCopy(mFileName, filename, sizeof(mFileName));
}

// 0x833B8098
inline int DeviceFileHandle::GetHandle() const
{
    return mFileHandle;
}

// 0x833B80A0
inline void DeviceFileHandle::MovePointer(unsigned int amount)
{
    mCurrPos += amount;
}

// 0x833B80B8
inline void DeviceFileHandle::SetPos(unsigned __int64 pos)
{
    mCurrPos = pos;
}

// 0x833B80C0
inline unsigned __int64 DeviceFileHandle::GetPos() const
{
    return mCurrPos;
}

namespace rw {
namespace core {
namespace filesys {

/**
  \brief Sends a message and reads the reply.
  \param buffer           The message.
  \param bufSize          Its size.
  \param replyHeaderSize  Size of the reply header to read.
  \param replyBuffer      Receives the rest of the reply (NULL: not read).
  \param replySize        Its size.
  \return                 The reply header (allocated; the caller frees it), or NULL when the exchange failed.
*/
// 0x833B80C8
char *NetFileDeviceDriver::SendMessageWithReply(const char *buffer, int bufSize, int replyHeaderSize, char *replyBuffer, int replySize)
{
    char *reply = (char *)Manager::GetAllocator()->Alloc(replyHeaderSize, "FileSys::NetDeviceReply", 0);

    if (mConnection->SendMessageWithReply(buffer, bufSize, reply, replyHeaderSize, replyBuffer, replySize) < 0)
    {
        Manager::GetAllocator()->Free(reply, 0);
        return NULL;
    }

    return reply;
}

/**
  \brief Opens a file on the PC. A name under the device, or an absolute path ('/' or '\' but not a
         "\\" network path), is made relative to the PC directory; '/' becomes '\'.
  \param name               The file name (converted in place when used as given).
  \param oflags             The open flags.
  \param pParentFileHandle  Unused.
  \return                   The new DeviceFileHandle, or NULL.
*/
// 0x833B8188
void *NetFileDeviceDriver::Open(const char *name, unsigned int oflags, Handle ** /*pParentFileHandle*/)
{
    EA::Thread::AutoMutex autoMutex(mMutex);

    int fileHandle = -1;
    char *fileName = (char *)name;
    char LocalFileName[256];

    if (rw::core::stdc::StringnCompare(mDeviceName, name, rw::core::stdc::StringLength(mDeviceName)) == 0)
    {
        rw::core::stdc::StringCopy(LocalFileName, mPCName);
        rw::core::stdc::StringCat(LocalFileName, &name[rw::core::stdc::StringLength(mDeviceName)]);
        fileName = LocalFileName;
    }

    if ((name[0] == '/' || name[0] == '\\') && name[1] != '\\')
    {
        rw::core::stdc::StringCopy(LocalFileName, mPCName);
        rw::core::stdc::StringCat(LocalFileName, name);
        fileName = LocalFileName;
    }

    for (char *p = fileName; *p != '\0'; ++p)
    {
        if (*p == '/')
            *p = '\\';
    }

    // Command, file name, open flags.
    const char *command = "EA.Network.FileSys.Open";
    int msgSize = rw::core::stdc::StringLength(command) + 12;
    msgSize += rw::core::stdc::StringLength(fileName);
    char *msg = (char *)Manager::GetAllocator()->Alloc(msgSize, "FileSys::NetDeviceFileHandle", 0);

    char *msgPtr = msg;
    unsigned int length = rw::core::stdc::StringLength(command);
    rw::core::endian::PutLittle(msgPtr, length, 4);
    msgPtr += 4;
    memcpy(msgPtr, command, length);
    msgPtr += length;

    length = rw::core::stdc::StringLength(fileName);
    rw::core::endian::PutLittle(msgPtr, length, 4);
    msgPtr += 4;
    memcpy(msgPtr, fileName, length);
    msgPtr += length;

    rw::core::endian::PutLittle(msgPtr, oflags, 4);

    // Reply: status, PC-side handle.
    char *reply = SendMessageWithReply(msg, msgSize, kOpenReplySize, NULL, 0);
    if (reply != NULL && rw::core::endian::GetLittle(reply, 4) != 0)
        fileHandle = rw::core::endian::GetLittle(reply + 4, 4);

    Manager::GetAllocator()->Free(msg, 0);
    if (reply != NULL)
        Manager::GetAllocator()->Free(reply, 0);

    // The handle records LocalFileName even when the name was used as given (LocalFileName unset).
    if (fileHandle != -1)
        return new DeviceFileHandle(fileHandle, LocalFileName);

    return NULL;
}

/**
  \brief Closes a file on the PC and frees its handle.
  \param fh  The DeviceFileHandle.
*/
// 0x833B84C0
void NetFileDeviceDriver::Close(void *fh)
{
    EA::Thread::AutoMutex autoMutex(mMutex);

    DeviceFileHandle *handle = (DeviceFileHandle *)fh;

    // Command, handle.
    const char *command = "EA.Network.FileSys.Close";
    int msgSize = rw::core::stdc::StringLength(command) + 8;
    char *msg = (char *)Manager::GetAllocator()->Alloc(msgSize, "FileSys::NetDeviceFileHandle", 0);

    char *msgPtr = msg;
    unsigned int length = rw::core::stdc::StringLength(command);
    rw::core::endian::PutLittle(msgPtr, length, 4);
    msgPtr += 4;
    memcpy(msgPtr, command, length);
    msgPtr += length;

    rw::core::endian::PutLittle(msgPtr, handle->GetHandle(), 4);

    char *reply = SendMessageWithReply(msg, msgSize, kCloseReplySize, NULL, 0);

    Manager::GetAllocator()->Free(msg, 0);
    if (reply != NULL)
        Manager::GetAllocator()->Free(reply, 0);

    delete handle;
}

/**
  \brief Reads from a file on the PC at its current position, which moves by the bytes read.
  \param fh            The DeviceFileHandle.
  \param buf           Receives the data.
  \param bufSize       The number of bytes to read.
  \param ddParent      Unused.
  \param ddFileHandle  Unused.
  \return              The number of bytes read.
*/
// 0x833B8620
unsigned int NetFileDeviceDriver::Read(void *fh, void *buf, unsigned int bufSize, DeviceDriver * /*ddParent*/, void * /*ddFileHandle*/)
{
    EA::Thread::AutoMutex autoMutex(mMutex);

    DeviceFileHandle *handle = (DeviceFileHandle *)fh;
    unsigned int bytesRead = 0;
    bool success = false;

    // Command, handle, byte count.
    const char *command = "EA.Network.FileSys.Read";
    int msgSize = rw::core::stdc::StringLength(command) + 12;
    char *msg = (char *)Manager::GetAllocator()->Alloc(msgSize, "FileSys::NetDeviceFileHandle", 0);

    char *msgPtr = msg;
    unsigned int length = rw::core::stdc::StringLength(command);
    rw::core::endian::PutLittle(msgPtr, length, 4);
    msgPtr += 4;
    memcpy(msgPtr, command, length);
    msgPtr += length;

    rw::core::endian::PutLittle(msgPtr, handle->GetHandle(), 4);
    rw::core::endian::PutLittle(msgPtr + 4, bufSize, 4);

    // Reply: the byte count (0: failed), then the data straight into buf.
    char *reply = SendMessageWithReply(msg, msgSize, kStatusReplySize, (char *)buf, bufSize);
    if (reply != NULL)
    {
        bytesRead = rw::core::endian::GetLittle(reply, 4);
        if (bytesRead != 0)
            success = true;
    }

    Manager::GetAllocator()->Free(msg, 0);
    if (reply != NULL)
        Manager::GetAllocator()->Free(reply, 0);

    if (!success)
    {
#line 283
        rwMESSAGE(("read failed.\n"));
    }

    handle->MovePointer(bytesRead);
    return bytesRead;
}

/**
  \brief Writes to a file on the PC.
  \param fh            The DeviceFileHandle.
  \param buf           The data.
  \param bufSize       Its size.
  \param ddParent      Unused.
  \param ddFileHandle  Unused.
  \return              The number of bytes written. The handle's position does not move.
*/
// 0x833B8810
unsigned int NetFileDeviceDriver::Write(void *fh, const void *buf, unsigned int bufSize, DeviceDriver * /*ddParent*/, void * /*ddFileHandle*/)
{
    EA::Thread::AutoMutex autoMutex(mMutex);

    DeviceFileHandle *handle = (DeviceFileHandle *)fh;
    unsigned int bytesWritten = 0;
    bool success = false;

    // Command, handle, byte count, the data.
    const char *command = "EA.Network.FileSys.Write";
    int msgSize = rw::core::stdc::StringLength(command) + bufSize + 12;
    char *msg = (char *)Manager::GetAllocator()->Alloc(msgSize, "FileSys::NetDeviceFileHandle", 0);

    char *msgPtr = msg;
    unsigned int length = rw::core::stdc::StringLength(command);
    rw::core::endian::PutLittle(msgPtr, length, 4);
    msgPtr += 4;
    memcpy(msgPtr, command, length);
    msgPtr += length;

    rw::core::endian::PutLittle(msgPtr, handle->GetHandle(), 4);
    msgPtr += 4;
    rw::core::endian::PutLittle(msgPtr, bufSize, 4);
    memcpy(msgPtr + 4, buf, bufSize);

    // Reply: the byte count (0: failed).
    char *reply = SendMessageWithReply(msg, msgSize, kStatusReplySize, NULL, 0);
    if (reply != NULL)
    {
        bytesWritten = rw::core::endian::GetLittle(reply, 4);
        if (bytesWritten != 0)
            success = true;
    }

    Manager::GetAllocator()->Free(msg, 0);
    if (reply != NULL)
        Manager::GetAllocator()->Free(reply, 0);

    if (!success)
    {
#line 355
        rwMESSAGE(("write failed.\n"));
    }

    return bytesWritten;
}

/**
  \brief Moves a file's position on the PC (only seeks from the start are supported). A seek to the
         current position sends nothing.
  \param fh            The DeviceFileHandle.
  \param offset        The new position.
  \param whence        Must be FSEEK_BEGIN.
  \param ddParent      Unused.
  \param ddFileHandle  Unused.
  \return              The new position (0 when the PC failed).
*/
// 0x833B8A08
unsigned __int64 NetFileDeviceDriver::Seek(void *fh, unsigned __int64 offset, int whence, DeviceDriver * /*ddParent*/, void * /*ddFileHandle*/)
{
    EA::Thread::AutoMutex autoMutex(mMutex);

    DeviceFileHandle *handle = (DeviceFileHandle *)fh;
    unsigned __int64 pos = 0;

#line 368
    rwASSERT(whence == FSEEK_BEGIN);

    if (offset == handle->GetPos())
        return offset;

    // Command, handle, position, whence.
    const char *command = "EA.Network.FileSys.Seek";
    int msgSize = rw::core::stdc::StringLength(command) + 20;
    char *msg = (char *)Manager::GetAllocator()->Alloc(msgSize, "FileSys::NetDeviceFileHandle", 0);

    char *msgPtr = msg;
    unsigned int length = rw::core::stdc::StringLength(command);
    rw::core::endian::PutLittle(msgPtr, length, 4);
    msgPtr += 4;
    memcpy(msgPtr, command, length);
    msgPtr += length;

    rw::core::endian::PutLittle(msgPtr, handle->GetHandle(), 4);
    msgPtr += 4;
    rw::core::endian::PutLittle64(msgPtr, offset, 8);
    msgPtr += 8;
    rw::core::endian::PutLittle(msgPtr, whence, 4);

    // Reply: status, the new position.
    char *reply = SendMessageWithReply(msg, msgSize, kValueReplySize, NULL, 0);
    if (reply != NULL && rw::core::endian::GetLittle(reply, 4) != 0)
    {
        const char *replyPtr = reply + 4;
        pos = rw::core::endian::GetLittle64(replyPtr, 8);
    }

    Manager::GetAllocator()->Free(msg, 0);
    if (reply != NULL)
        Manager::GetAllocator()->Free(reply, 0);

#line 425
    rwASSERT(pos == offset);

    handle->SetPos(pos);
    return pos;
}

/**
  \brief Asks the PC for a file's size.
  \param fh  The DeviceFileHandle.
  \return    The size (0 when the PC failed).
*/
// 0x833B8CC8
unsigned __int64 NetFileDeviceDriver::GetSize(void *fh)
{
    EA::Thread::AutoMutex autoMutex(mMutex);

    DeviceFileHandle *handle = (DeviceFileHandle *)fh;
    unsigned __int64 size = 0;

    // Command, handle.
    const char *command = "EA.Network.FileSys.GetSize";
    int msgSize = rw::core::stdc::StringLength(command) + 8;
    char *msg = (char *)Manager::GetAllocator()->Alloc(msgSize, "FileSys::NetDeviceFileHandle", 0);

    char *msgPtr = msg;
    unsigned int length = rw::core::stdc::StringLength(command);
    rw::core::endian::PutLittle(msgPtr, length, 4);
    msgPtr += 4;
    memcpy(msgPtr, command, length);
    msgPtr += length;

    rw::core::endian::PutLittle(msgPtr, handle->GetHandle(), 4);

    // Reply: status, the size.
    char *reply = SendMessageWithReply(msg, msgSize, kValueReplySize, NULL, 0);
    if (reply != NULL && rw::core::endian::GetLittle(reply, 4) != 0)
    {
        const char *replyPtr = reply + 4;
        size = rw::core::endian::GetLittle64(replyPtr, 8);
    }

    Manager::GetAllocator()->Free(msg, 0);
    if (reply != NULL)
        Manager::GetAllocator()->Free(reply, 0);

    return size;
}

/**
  \brief Changes a file's size on the PC.
  \param fh       The DeviceFileHandle.
  \param newsize  The new size.
  \return         Whether the PC reports the file at that size.
*/
// 0x833B8E70
bool NetFileDeviceDriver::Resize(void *fh, unsigned __int64 newsize)
{
    EA::Thread::AutoMutex autoMutex(mMutex);

    DeviceFileHandle *handle = (DeviceFileHandle *)fh;
    unsigned __int64 size = 0;

    // Command, handle, size.
    const char *command = "EA.Network.FileSys.ReSize";
    int msgSize = rw::core::stdc::StringLength(command) + 16;
    char *msg = (char *)Manager::GetAllocator()->Alloc(msgSize, "FileSys::NetDeviceFileHandle", 0);

    char *msgPtr = msg;
    unsigned int length = rw::core::stdc::StringLength(command);
    rw::core::endian::PutLittle(msgPtr, length, 4);
    msgPtr += 4;
    memcpy(msgPtr, command, length);
    msgPtr += length;

    rw::core::endian::PutLittle(msgPtr, handle->GetHandle(), 4);
    msgPtr += 4;
    rw::core::endian::PutLittle64(msgPtr, newsize, 8);

    // Reply: status, the resulting size.
    char *reply = SendMessageWithReply(msg, msgSize, kValueReplySize, NULL, 0);
    if (reply != NULL && rw::core::endian::GetLittle(reply, 4) != 0)
    {
        const char *replyPtr = reply + 4;
        size = rw::core::endian::GetLittle64(replyPtr, 8);
    }

    Manager::GetAllocator()->Free(msg, 0);
    if (reply != NULL)
        Manager::GetAllocator()->Free(reply, 0);

    return size == newsize;
}

/**
  \brief Deletes a file on the PC.
  \param filePath  The file (a name under the device is made relative to the PC directory).
  \return          Whether the PC deleted it.
*/
// 0x833B9070
bool NetFileDeviceDriver::Delete(const char *filePath)
{
    EA::Thread::AutoMutex autoMutex(mMutex);

    bool result = false;
    char filename[256];

    if (rw::core::stdc::StringnCompare(filePath, mDeviceName, rw::core::stdc::StringLength(mDeviceName)) == 0)
    {
        rw::core::stdc::StringCopy(filename, mPCName);
        rw::core::stdc::StringCat(filename, &filePath[rw::core::stdc::StringLength(mDeviceName)]);
    }
    else
    {
        rw::core::stdc::StringCopy(filename, filePath);
    }

    for (char *p = filename; *p != '\0'; ++p)
    {
        if (*p == '/')
            *p = '\\';
    }

    // Command, file name.
    const char *command = "EA.Network.FileSys.Delete";
    int msgSize = rw::core::stdc::StringLength(command) + 8;
    msgSize += rw::core::stdc::StringLength(filename);
    char *msg = (char *)Manager::GetAllocator()->Alloc(msgSize, "FileSys::NetFileDeviceDriver", 0);

    char *msgPtr = msg;
    unsigned int length = rw::core::stdc::StringLength(command);
    rw::core::endian::PutLittle(msgPtr, length, 4);
    msgPtr += 4;
    memcpy(msgPtr, command, length);
    msgPtr += length;

    length = rw::core::stdc::StringLength(filename);
    rw::core::endian::PutLittle(msgPtr, length, 4);
    msgPtr += 4;
    memcpy(msgPtr, filename, length);

    char *reply = SendMessageWithReply(msg, msgSize, kStatusReplySize, NULL, 0);
    if (reply != NULL && rw::core::endian::GetLittle(reply, 4) != 0)
        result = true;

    Manager::GetAllocator()->Free(msg, 0);
    if (reply != NULL)
        Manager::GetAllocator()->Free(reply, 0);

    return result;
}

/**
  \brief Renames or moves a file on the PC.
  \param currentName  The file (names under the device are made relative to the PC directory).
  \param newName      Its new name.
  \return             Whether the PC moved it.
*/
// 0x833B92A0
bool NetFileDeviceDriver::Move(const char *currentName, const char *newName)
{
    EA::Thread::AutoMutex autoMutex(mMutex);

    bool result = false;
    char curNameBuf[256];
    char newNameBuf[256];

    if (rw::core::stdc::StringnCompare(currentName, mDeviceName, rw::core::stdc::StringLength(mDeviceName)) == 0)
    {
        rw::core::stdc::StringCopy(curNameBuf, mPCName);
        rw::core::stdc::StringCat(curNameBuf, &currentName[rw::core::stdc::StringLength(mDeviceName)]);
    }
    else
    {
        rw::core::stdc::StringCopy(curNameBuf, currentName);
    }

    if (rw::core::stdc::StringnCompare(newName, mDeviceName, rw::core::stdc::StringLength(mDeviceName)) == 0)
    {
        rw::core::stdc::StringCopy(newNameBuf, mPCName);
        rw::core::stdc::StringCat(newNameBuf, &newName[rw::core::stdc::StringLength(mDeviceName)]);
    }
    else
    {
        rw::core::stdc::StringCopy(newNameBuf, newName);
    }

    char *p;

    for (p = newNameBuf; *p != '\0'; ++p)
    {
        if (*p == '/')
            *p = '\\';
    }

    for (p = curNameBuf; *p != '\0'; ++p)
    {
        if (*p == '/')
            *p = '\\';
    }

    // Command, current name, new name.
    const char *command = "EA.Network.FileSys.Move";
    int msgSize = rw::core::stdc::StringLength(command) + 12;
    msgSize += rw::core::stdc::StringLength(curNameBuf);
    msgSize += rw::core::stdc::StringLength(newNameBuf);
    char *msg = (char *)Manager::GetAllocator()->Alloc(msgSize, "FileSys::NetFileDeviceDriver", 0);

    char *msgPtr = msg;
    unsigned int length = rw::core::stdc::StringLength(command);
    rw::core::endian::PutLittle(msgPtr, length, 4);
    msgPtr += 4;
    memcpy(msgPtr, command, length);
    msgPtr += length;

    length = rw::core::stdc::StringLength(curNameBuf);
    rw::core::endian::PutLittle(msgPtr, length, 4);
    msgPtr += 4;
    memcpy(msgPtr, curNameBuf, length);
    msgPtr += length;

    length = rw::core::stdc::StringLength(newNameBuf);
    rw::core::endian::PutLittle(msgPtr, length, 4);
    msgPtr += 4;
    memcpy(msgPtr, newNameBuf, length);

    char *reply = SendMessageWithReply(msg, msgSize, kStatusReplySize, NULL, 0);
    if (reply != NULL && rw::core::endian::GetLittle(reply, 4) != 0)
        result = true;

    Manager::GetAllocator()->Free(msg, 0);
    if (reply != NULL)
        Manager::GetAllocator()->Free(reply, 0);

    return result;
}

/**
  \brief Starts a directory search on the PC.
  \param filePattern  The search pattern (a name under the device is made relative to the PC directory).
  \param findData     Receives the first entry (may be NULL).
  \return             The search's DeviceFileHandle, or NULL when nothing matched.
*/
// 0x833B95A0
void *NetFileDeviceDriver::FindBegin(const char *filePattern, DeviceDriver::FindData *findData)
{
    EA::Thread::AutoMutex autoMutex(mMutex);

    DeviceFileHandle *handle = NULL;
    char pattern[256];

    if (rw::core::stdc::StringnCompare(filePattern, mDeviceName, rw::core::stdc::StringLength(mDeviceName)) == 0)
    {
        rw::core::stdc::StringCopy(pattern, mPCName);
        rw::core::stdc::StringCat(pattern, &filePattern[rw::core::stdc::StringLength(mDeviceName)]);
    }
    else
    {
        rw::core::stdc::StringCopy(pattern, filePattern);
    }

    // Command, pattern (its slashes are sent as they are).
    const char *command = "EA.Network.FileSys.FindFirstFile";
    int msgSize = rw::core::stdc::StringLength(command) + 8;
    msgSize += rw::core::stdc::StringLength(pattern);
    char *msg = (char *)Manager::GetAllocator()->Alloc(msgSize, "FileSys::NetFileDeviceDriver", 0);

    char *msgPtr = msg;
    unsigned int length = rw::core::stdc::StringLength(command);
    rw::core::endian::PutLittle(msgPtr, length, 4);
    msgPtr += 4;
    memcpy(msgPtr, command, length);
    msgPtr += length;

    length = rw::core::stdc::StringLength(pattern);
    rw::core::endian::PutLittle(msgPtr, length, 4);
    msgPtr += 4;
    memcpy(msgPtr, pattern, length);

    // Reply: status, search handle, then the entry: name, size, creation, access and modification
    // times, read-only and directory flags.
    char *reply = SendMessageWithReply(msg, msgSize, kFindReplySize, NULL, 0);
    if (reply != NULL && rw::core::endian::GetLittle(reply, 4) != 0)
    {
        const char *replyPtr = reply + 4;
        int findHandle = rw::core::endian::GetLittle(replyPtr, 4);
        replyPtr += 4;

        // The handle keeps the pattern as the caller gave it.
        handle = new DeviceFileHandle(findHandle, filePattern);

        if (findData != NULL)
        {
            unsigned int nameLength = rw::core::endian::GetLittle(replyPtr, 4);
            replyPtr += 4;
            memcpy(findData->mName, replyPtr, nameLength);
            findData->mName[nameLength] = '\0';
            replyPtr += nameLength;

            findData->mSize = rw::core::endian::GetLittle64(replyPtr, 8);
            replyPtr += 8;
            findData->mCreationTime = rw::core::endian::GetLittle64(replyPtr, 8);
            replyPtr += 8;
            findData->mAccessTime = rw::core::endian::GetLittle64(replyPtr, 8);
            replyPtr += 8;
            findData->mModificationTime = rw::core::endian::GetLittle64(replyPtr, 8);
            replyPtr += 8;

            // The directory flag is read 4 bytes on only when the read-only flag is set: otherwise
            // the read-only word (0) is read again, so a directory that is not read-only is reported
            // as neither.
            findData->mFlags = 0;
            if (rw::core::endian::GetLittle(replyPtr, 4) != 0)
            {
                findData->mFlags = DirectoryEntry::FLAG_READONLY;
                replyPtr += 4;
            }
            if (rw::core::endian::GetLittle(replyPtr, 4) != 0)
                findData->mFlags |= DirectoryEntry::FLAG_DIRECTORY;
        }
    }

    Manager::GetAllocator()->Free(msg, 0);
    if (reply != NULL)
        Manager::GetAllocator()->Free(reply, 0);

    return handle;
}

/**
  \brief Reads the next entry of a directory search on the PC.
  \param fh        The search's DeviceFileHandle.
  \param findData  Receives the entry (may be NULL).
  \return          Whether there was another entry.
*/
// 0x833B9990
bool NetFileDeviceDriver::FindNext(void *fh, DeviceDriver::FindData *findData)
{
    EA::Thread::AutoMutex autoMutex(mMutex);

    DeviceFileHandle *handle = (DeviceFileHandle *)fh;
    bool result = false;

    // Command, search handle.
    const char *command = "EA.Network.FileSys.FindNextFile";
    int msgSize = rw::core::stdc::StringLength(command) + 8;
    char *msg = (char *)Manager::GetAllocator()->Alloc(msgSize, "FileSys::NetFileDeviceDriver", 0);

    char *msgPtr = msg;
    unsigned int length = rw::core::stdc::StringLength(command);
    rw::core::endian::PutLittle(msgPtr, length, 4);
    msgPtr += 4;
    memcpy(msgPtr, command, length);
    msgPtr += length;

    rw::core::endian::PutLittle(msgPtr, handle->GetHandle(), 4);

    // Reply: status, then the entry as for FindBegin.
    char *reply = SendMessageWithReply(msg, msgSize, kFindReplySize, NULL, 0);
    if (reply != NULL && rw::core::endian::GetLittle(reply, 4) != 0)
    {
        const char *replyPtr = reply + 4;
        result = true;

        if (findData != NULL)
        {
            unsigned int nameLength = rw::core::endian::GetLittle(replyPtr, 4);
            replyPtr += 4;
            memcpy(findData->mName, replyPtr, nameLength);
            findData->mName[nameLength] = '\0';
            replyPtr += nameLength;

            findData->mSize = rw::core::endian::GetLittle64(replyPtr, 8);
            replyPtr += 8;
            findData->mCreationTime = rw::core::endian::GetLittle64(replyPtr, 8);
            replyPtr += 8;
            findData->mAccessTime = rw::core::endian::GetLittle64(replyPtr, 8);
            replyPtr += 8;
            findData->mModificationTime = rw::core::endian::GetLittle64(replyPtr, 8);
            replyPtr += 8;

            // As in FindBegin, the directory flag is found only after a set read-only flag.
            findData->mFlags = 0;
            if (rw::core::endian::GetLittle(replyPtr, 4) != 0)
            {
                findData->mFlags = DirectoryEntry::FLAG_READONLY;
                replyPtr += 4;
            }
            if (rw::core::endian::GetLittle(replyPtr, 4) != 0)
                findData->mFlags |= DirectoryEntry::FLAG_DIRECTORY;
        }
    }

    Manager::GetAllocator()->Free(msg, 0);
    if (reply != NULL)
        Manager::GetAllocator()->Free(reply, 0);

    return result;
}

/**
  \brief Ends a directory search on the PC and frees its handle.
  \param fh  The search's DeviceFileHandle.
  \return    Whether the PC closed the search.
*/
// 0x833B9C88
bool NetFileDeviceDriver::FindEnd(void *fh)
{
    EA::Thread::AutoMutex autoMutex(mMutex);

    DeviceFileHandle *handle = (DeviceFileHandle *)fh;
    bool result = false;

    // Command, search handle.
    const char *command = "EA.Network.FileSys.FindClose";
    int msgSize = rw::core::stdc::StringLength(command) + 8;
    char *msg = (char *)Manager::GetAllocator()->Alloc(msgSize, "FileSys::NetFileDeviceDriver", 0);

    char *msgPtr = msg;
    unsigned int length = rw::core::stdc::StringLength(command);
    rw::core::endian::PutLittle(msgPtr, length, 4);
    msgPtr += 4;
    memcpy(msgPtr, command, length);
    msgPtr += length;

    rw::core::endian::PutLittle(msgPtr, handle->GetHandle(), 4);

    char *reply = SendMessageWithReply(msg, msgSize, kStatusReplySize, NULL, 0);
    if (reply != NULL)
    {
        if (rw::core::endian::GetLittle(reply, 4) != 0)
            result = true;
    }

    Manager::GetAllocator()->Free(msg, 0);
    if (reply != NULL)
        Manager::GetAllocator()->Free(reply, 0);

    delete handle;
    return result;
}

/**
  \brief Creates a directory on the PC.
  \param directory  The directory (a name under the device is made relative to the PC directory).
  \return           Whether the PC created it.
*/
// 0x833B9E28
bool NetFileDeviceDriver::DirectoryCreate(const char *directory)
{
    EA::Thread::AutoMutex autoMutex(mMutex);

    bool result = false;
    char dirPath[256];

    if (rw::core::stdc::StringnCompare(directory, mDeviceName, rw::core::stdc::StringLength(mDeviceName)) == 0)
    {
        rw::core::stdc::StringCopy(dirPath, mPCName);
        rw::core::stdc::StringCat(dirPath, &directory[rw::core::stdc::StringLength(mDeviceName)]);
    }
    else
    {
        rw::core::stdc::StringCopy(dirPath, directory);
    }

    for (char *p = dirPath; *p != '\0'; ++p)
    {
        if (*p == '/')
            *p = '\\';
    }

    // Command, directory.
    const char *command = "EA.Network.FileSys.CreateDirectory";
    int msgSize = rw::core::stdc::StringLength(command) + 8;
    msgSize += rw::core::stdc::StringLength(dirPath);
    char *msg = (char *)Manager::GetAllocator()->Alloc(msgSize, "FileSys::NetFileDeviceDriver", 0);

    char *msgPtr = msg;
    unsigned int length = rw::core::stdc::StringLength(command);
    rw::core::endian::PutLittle(msgPtr, length, 4);
    msgPtr += 4;
    memcpy(msgPtr, command, length);
    msgPtr += length;

    length = rw::core::stdc::StringLength(dirPath);
    rw::core::endian::PutLittle(msgPtr, length, 4);
    msgPtr += 4;
    memcpy(msgPtr, dirPath, length);

    char *reply = SendMessageWithReply(msg, msgSize, kStatusReplySize, NULL, 0);
    if (reply != NULL && rw::core::endian::GetLittle(reply, 4) != 0)
        result = true;

    Manager::GetAllocator()->Free(msg, 0);
    if (reply != NULL)
        Manager::GetAllocator()->Free(reply, 0);

    return result;
}

/**
  \brief Removes a directory on the PC.
  \param directory  The directory (a name under the device is made relative to the PC directory).
  \return           Whether the PC removed it.
*/
// 0x833BA058
bool NetFileDeviceDriver::DirectoryRemove(const char *directory)
{
    EA::Thread::AutoMutex autoMutex(mMutex);

    bool result = false;
    char dirPath[256];

    if (rw::core::stdc::StringnCompare(directory, mDeviceName, rw::core::stdc::StringLength(mDeviceName)) == 0)
    {
        rw::core::stdc::StringCopy(dirPath, mPCName);
        rw::core::stdc::StringCat(dirPath, &directory[rw::core::stdc::StringLength(mDeviceName)]);
    }
    else
    {
        rw::core::stdc::StringCopy(dirPath, directory);
    }

    for (char *p = dirPath; *p != '\0'; ++p)
    {
        if (*p == '/')
            *p = '\\';
    }

    // Command, directory.
    const char *command = "EA.Network.FileSys.RemoveDirectory";
    int msgSize = rw::core::stdc::StringLength(command) + 8;
    msgSize += rw::core::stdc::StringLength(dirPath);
    char *msg = (char *)Manager::GetAllocator()->Alloc(msgSize, "FileSys::NetFileDeviceDriver", 0);

    char *msgPtr = msg;
    unsigned int length = rw::core::stdc::StringLength(command);
    rw::core::endian::PutLittle(msgPtr, length, 4);
    msgPtr += 4;
    memcpy(msgPtr, command, length);
    msgPtr += length;

    length = rw::core::stdc::StringLength(dirPath);
    rw::core::endian::PutLittle(msgPtr, length, 4);
    msgPtr += 4;
    memcpy(msgPtr, dirPath, length);

    char *reply = SendMessageWithReply(msg, msgSize, kStatusReplySize, NULL, 0);
    if (reply != NULL && rw::core::endian::GetLittle(reply, 4) != 0)
        result = true;

    Manager::GetAllocator()->Free(msg, 0);
    if (reply != NULL)
        Manager::GetAllocator()->Free(reply, 0);

    return result;
}

} // namespace filesys
} // namespace core
} // namespace rw
