// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Implements rw::core::filesys::XenonFileDeviceDriver, the device driver for the Xbox 360 file
/// system (Win32 file API), and its DeviceFileHandle; defines the platform's drivers (D:, CACHE:,
/// NET:) that Manager::Init registers.
/// The functions with asserts sit on the lines the binary passes as __LINE__ (#line).

#include "private_rwxenondriver.h"
#include "source/private_rwhandle.h"
#include "rw/core/filesys/async.h"      // AsyncOp, FOPEN_*
#include "rw/core/filesys/profiler.h"   // FileSysProfiler, ProfilerEvent, ProfilerEventSeekStruct
#include "rw/core/filesys/directory.h"  // DirectoryEntry::DirectoryFlags
#include "eaassert/eaassert.h"

#include <xtl.h>
#include <string.h>

namespace rw {
namespace core {
namespace filesys {

/// DeviceFileHandle: what XenonFileDeviceDriver keeps for an open file (the Win32 file handle and
/// the current file position); the void * file handle the driver hands out points at one of these.
/// Allocated through Manager::Allocate / Manager::Free.
class DeviceFileHandle
{
    void *mFileHandle;
    unsigned __int64 mCurrPos;

public:
    static void *operator new(unsigned int size);

    static void operator delete(void *p);

    DeviceFileHandle(void *FileHandle);

    void *GetHandle() const;

    void MovePointer(unsigned long amount);

    void SetPos(unsigned __int64 pos);

    unsigned __int64 GetPos() const;
};

#line 24
// 0x833D7AD8
/**
  \brief Allocates a file handle with the file system's allocator.
  \param size  sizeof(DeviceFileHandle).
  \return      The memory.
*/
void *DeviceFileHandle::operator new(unsigned int size)
{
    return Manager::Allocate(size);
}

// 0x833D7B10
/**
  \brief Frees a file handle's memory.
  \param p  The memory.
*/
void DeviceFileHandle::operator delete(void *p)
{
    Manager::Free(p);
}

// 0x833D7B38
/**
  \brief Constructs the handle of a file just opened, at position 0.
  \param FileHandle  The Win32 file handle.
*/
DeviceFileHandle::DeviceFileHandle(void *FileHandle)
    : mFileHandle(FileHandle), mCurrPos(0)
{
}

// 0x833D7B48
/** \brief Returns the Win32 file handle. */
void *DeviceFileHandle::GetHandle() const
{
    return mFileHandle;
}

// 0x833D7B50
/**
  \brief Advances the file position.
  \param amount  The number of bytes read or written.
*/
void DeviceFileHandle::MovePointer(unsigned long amount)
{
    mCurrPos += amount;
}

// 0x833D7B68
/**
  \brief Sets the file position.
  \param pos  The new position.
*/
void DeviceFileHandle::SetPos(unsigned __int64 pos)
{
    mCurrPos = pos;
}

// 0x833D7B70
/** \brief Returns the file position. */
unsigned __int64 DeviceFileHandle::GetPos() const
{
    return mCurrPos;
}

// 0x833DA470
/**
  \brief Opens a file.
  \param name    The path, on this device (with or without the device name).
  \param oflags  AsyncOp::OpenFlags.
  \return        The file's DeviceFileHandle, or NULL if the file could not be opened.
*/
void *XenonFileDeviceDriver::Open(const char *name, unsigned int oflags, Handle ** /*pParentFileHandle*/)
{
    DWORD accessmode = GENERIC_READ;
    DWORD createmode = OPEN_EXISTING;
    DWORD attributes = FILE_ATTRIBUTE_NORMAL;

    // Choose the access, creation and attributes.
    if ((oflags & AsyncOp::FOPEN_READWRITE) == AsyncOp::FOPEN_READWRITE)
    {
        accessmode |= GENERIC_WRITE;
    }

    switch (oflags & (AsyncOp::FOPEN_CREATE | AsyncOp::FOPEN_OVERWRITE))
    {
    case 0:
        // createmode is already correct
        break;

    case AsyncOp::FOPEN_CREATE:
        createmode = CREATE_NEW;
        break;

    case AsyncOp::FOPEN_OVERWRITE:
        createmode = TRUNCATE_EXISTING;
        break;

    case AsyncOp::FOPEN_CREATE | AsyncOp::FOPEN_OVERWRITE:
        createmode = CREATE_ALWAYS;
        break;
    }

    if ((oflags & AsyncOp::FOPEN_NOBUFFERING) == AsyncOp::FOPEN_NOBUFFERING)
        attributes |= FILE_FLAG_NO_BUFFERING;

    if ((oflags & AsyncOp::FOPEN_SEQUENTIAL) == AsyncOp::FOPEN_SEQUENTIAL)
        attributes |= FILE_FLAG_SEQUENTIAL_SCAN;

    char LocalFileName[FILESYS_MAX_PATH];

    if (name[0] == '/' || name[0] == '\\')
    {
        // If the path name does not include a device specifier but is fully-qualified (begins
        // with a directory-separator character), the device name must be prepended to the path.
        // If this is not done, CreateFile will assume you are trying to open a file in the root
        // directory of the device where the current working directory is, when what you really
        // want is the root directory of this device.
        strcpy(LocalFileName, GetName());
        strcat(LocalFileName, name);
    }
    else
    {
        strcpy(LocalFileName, name);
    }

    HANDLE hFile = CreateFile(ReplaceSlash(LocalFileName, NULL), accessmode, FILE_SHARE_READ, NULL, createmode, attributes, NULL);

    if (hFile != INVALID_HANDLE_VALUE)
    {
        return new DeviceFileHandle(hFile);
    }

    return NULL;
}

// 0x833D7B78
/**
  \brief Closes a file and frees its handle.
  \param fh  The file's DeviceFileHandle.
*/
void XenonFileDeviceDriver::Close(void *fh)
{
    DeviceFileHandle *h = static_cast<DeviceFileHandle *>(fh);
    CloseHandle(h->GetHandle());
    delete h;
}

// 0x833D7BC8
/**
  \brief Reads from the current position of a file. A failed read is reported to the Manager's
         error handler, if one is set; when the handler returns false, the calling (device) thread
         sleeps forever.
  \param fh       The file's DeviceFileHandle.
  \param buf      Where the data goes.
  \param bufsize  The number of bytes to read.
  \return         The number of bytes read.
*/
unsigned int XenonFileDeviceDriver::Read(void *fh, void *buf, unsigned int bufsize, DeviceDriver * /*ddParent*/,
                                         void * /*ddFileHandle*/)
{
    DeviceFileHandle *h = static_cast<DeviceFileHandle *>(fh);
    DWORD NumberOfBytesRead;
    BOOL success = ReadFile(h->GetHandle(), buf, bufsize, &NumberOfBytesRead, NULL);

    // The handler gets the error code twice, and no file name (the handle has none).
    if (!success && Manager::GetInstance()->GetErrorHandler() != NULL
        && !Manager::GetInstance()->GetErrorHandler()(GetLastError(), GetLastError(), GetName(), ""))
    {
        Sleep(INFINITE);
    }

    h->MovePointer(NumberOfBytesRead);
    return NumberOfBytesRead;
}

// 0x833D7C70
/**
  \brief Writes at the current position of a file.
  \param fh       The file's DeviceFileHandle.
  \param buf      The data.
  \param bufsize  The number of bytes to write.
  \return         The number of bytes written.
*/
#line 145
unsigned int XenonFileDeviceDriver::Write(void *fh, const void *buf, unsigned int bufsize, DeviceDriver * /*ddParent*/, void * /*ddFileHandle*/)
{
    DeviceFileHandle *h = static_cast<DeviceFileHandle *>(fh);
    DWORD NumberOfBytesWritten;
    BOOL success = WriteFile(h->GetHandle(), buf, bufsize, &NumberOfBytesWritten, NULL);

    EA_ASSERT_FORMATTED(success, ("write failed.  GetLastError() returns %d", GetLastError()));

    h->MovePointer(NumberOfBytesWritten);
    return NumberOfBytesWritten;
}

// 0x833D7D20
/**
  \brief Moves the position of a file. While a profiler is set (Manager::SetEventProfiler), it
         receives a ProfilerEventSeek event with the old and new positions.
  \param fh      The file's DeviceFileHandle.
  \param offset  The new position.
  \param whence  FSEEK_BEGIN (the only origin supported).
  \return        The new position.
*/
#line 157
unsigned __int64 XenonFileDeviceDriver::Seek(void *fh, unsigned __int64 offset, int whence, DeviceDriver * /*ddParent*/, void * /*ddFileHandle*/)
{
    DeviceFileHandle *h = static_cast<DeviceFileHandle *>(fh);

    // The driver only needs to handle seeks from the origin, because the caller (the Async
    // module) keeps track of the file position.
    EA_ASSERT(whence == FSEEK_BEGIN);

    // Don't bother doing anything if we're already at the correct position.
    if (offset == h->GetPos())
        return offset;

    LARGE_INTEGER newFilePointer;

    if (!SetFilePointerEx(h->GetHandle(), *reinterpret_cast<LARGE_INTEGER *>(&offset), &newFilePointer, FILE_BEGIN))
    {
        // If we failed to set the file pointer using SetFilePointerEx, get the current file
        // pointer position.
        newFilePointer.QuadPart = SetFilePointer(h->GetHandle(), 0, NULL, FILE_CURRENT);
    }

    Manager *manager = Manager::GetInstance();
    FileSysProfiler *profiler = manager->GetEventProfiler();

    if (profiler != NULL)
    {
        ProfilerEventSeekStruct seek_info(reinterpret_cast<int>(h->GetHandle()), whence, h->GetPos(),
                                          newFilePointer.QuadPart);
        profiler->Callback(ProfilerEventSeek, GetName(), &seek_info, manager->GetEventProfilerContext());
    }

    h->SetPos(newFilePointer.QuadPart);
    return h->GetPos();
}

// 0x833D7E38
/**
  \brief Returns the size of a file.
  \param fh  The file's DeviceFileHandle.
  \return    The size in bytes, 0 if it could not be read.
*/
unsigned __int64 XenonFileDeviceDriver::GetSize(void *fh)
{
    const DeviceFileHandle *h = static_cast<DeviceFileHandle *>(fh);
    LARGE_INTEGER fileSize;

    if (GetFileSizeEx(h->GetHandle(), &fileSize) == TRUE)
    {
        return static_cast<unsigned __int64>(fileSize.QuadPart);
    }

    return 0;
}

// 0x833D7E70
/**
  \brief Changes the size of a file; the file position is kept.
  \param fh       The file's DeviceFileHandle.
  \param newsize  The new size in bytes.
  \return         True on success.
*/
bool XenonFileDeviceDriver::Resize(void *fh, unsigned __int64 newsize)
{
    DeviceFileHandle *h = static_cast<DeviceFileHandle *>(fh);
    HANDLE hFile = h->GetHandle();

    LARGE_INTEGER currentFilePosition;
    LARGE_INTEGER startFilePosition;
    startFilePosition.QuadPart = 0;

    // Get the current file position (move by 0 from it), set the end of the file at the new
    // size, then go back to the position.
    BOOL success = SetFilePointerEx(hFile, startFilePosition, &currentFilePosition, FILE_CURRENT);
    success = success && SetFilePointerEx(hFile, *reinterpret_cast<LARGE_INTEGER *>(&newsize), NULL, FILE_BEGIN);
    success = success && SetEndOfFile(hFile);
    success = success && SetFilePointerEx(hFile, currentFilePosition, NULL, FILE_BEGIN);

    if (success)
    {
        h->SetPos(static_cast<unsigned __int64>(currentFilePosition.QuadPart));
    }

    return success == TRUE;
}

// 0x833DA648
/**
  \brief Deletes a file.
  \param filePath  The path.
  \return          True on success.
*/
bool XenonFileDeviceDriver::Delete(const char *filePath)
{
    char drvPath[FILESYS_MAX_PATH];

    return DeleteFile(ReplaceSlash(drvPath, filePath)) == TRUE;
}

// 0x833DA680
/**
  \brief Renames (moves) a file.
  \param currentName  The current path.
  \param newName      The new path.
  \return             True on success.
*/
bool XenonFileDeviceDriver::Move(const char *currentName, const char *newName)
{
    char drvCurrName[FILESYS_MAX_PATH], drvNewName[FILESYS_MAX_PATH];

    return MoveFile(ReplaceSlash(drvCurrName, currentName), ReplaceSlash(drvNewName, newName)) == TRUE;
}

// 0x833DA6D8
/**
  \brief Starts a search for the files that match a pattern.
  \param filePattern  The pattern.
  \param findData     Receives the first match (may be NULL).
  \return             The search handle (a DeviceFileHandle) for FindNext and FindEnd, or NULL if
                      nothing matches.
*/
void *XenonFileDeviceDriver::FindBegin(const char *filePattern, DeviceDriver::FindData *findData)
{
    WIN32_FIND_DATA localFindData;
    HANDLE hFile = INVALID_HANDLE_VALUE;
    DeviceFileHandle *fileHandle = NULL;
    char drvFilePattern[FILESYS_MAX_PATH];

    hFile = FindFirstFile(ReplaceSlash(drvFilePattern, filePattern), &localFindData);
    if (hFile != INVALID_HANDLE_VALUE)
    {
        fileHandle = new DeviceFileHandle(hFile);
        if (findData != NULL)
        {
            // FILETIME holds its high word first on this platform: it reads as one 64-bit value.
            findData->mCreationTime = *reinterpret_cast<const unsigned __int64 *>(&localFindData.ftCreationTime);
            findData->mAccessTime = *reinterpret_cast<const unsigned __int64 *>(&localFindData.ftLastAccessTime);
            findData->mModificationTime = *reinterpret_cast<const unsigned __int64 *>(&localFindData.ftLastWriteTime);
            findData->mSize = (static_cast<unsigned __int64>(localFindData.nFileSizeHigh) << 32) | localFindData.nFileSizeLow;
            strncpy(findData->mName, localFindData.cFileName, FILESYS_MAX_PATH);
            findData->mName[FILESYS_MAX_PATH - 1] = 0;

            findData->mFlags = 0;

            if ((localFindData.dwFileAttributes & FILE_ATTRIBUTE_READONLY) != 0)
            {
                findData->mFlags |= DirectoryEntry::FLAG_READONLY;
            }

            if ((localFindData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0)
            {
                findData->mFlags |= DirectoryEntry::FLAG_DIRECTORY;
            }
        }
    }

    return fileHandle;
}

// 0x833D7F28
/**
  \brief Continues a search started by FindBegin.
  \param h         The search handle.
  \param findData  Receives the next match (may be NULL).
  \return          False when there is no further match.
*/
bool XenonFileDeviceDriver::FindNext(void *h, DeviceDriver::FindData *findData)
{
    WIN32_FIND_DATA localFindData;
    const DeviceFileHandle *fh = static_cast<const DeviceFileHandle *>(h);

    bool result = FindNextFile(fh->GetHandle(), &localFindData) == TRUE;
    if (result && (findData != NULL))
    {
        findData->mCreationTime = *reinterpret_cast<const unsigned __int64 *>(&localFindData.ftCreationTime);
        findData->mAccessTime = *reinterpret_cast<const unsigned __int64 *>(&localFindData.ftLastAccessTime);
        findData->mModificationTime = *reinterpret_cast<const unsigned __int64 *>(&localFindData.ftLastWriteTime);
        findData->mSize = (static_cast<unsigned __int64>(localFindData.nFileSizeHigh) << 32) | localFindData.nFileSizeLow;
        strncpy(findData->mName, localFindData.cFileName, FILESYS_MAX_PATH);
        findData->mName[FILESYS_MAX_PATH - 1] = 0;

        findData->mFlags = 0;

        if ((localFindData.dwFileAttributes & FILE_ATTRIBUTE_READONLY) != 0)
        {
            findData->mFlags |= DirectoryEntry::FLAG_READONLY;
        }

        if ((localFindData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0)
        {
            findData->mFlags |= DirectoryEntry::FLAG_DIRECTORY;
        }
    }
    return result;
}

// 0x833DA800
/**
  \brief Creates a directory.
  \param directory  The path.
  \return           True on success.
*/
bool XenonFileDeviceDriver::DirectoryCreate(const char *directory)
{
    char localDir[FILESYS_MAX_PATH];
    return CreateDirectoryA(ReplaceSlash(localDir, directory), NULL) == TRUE;
}

// 0x833DA840
/**
  \brief Removes a directory.
  \param directory  The path.
  \return           True on success.
*/
bool XenonFileDeviceDriver::DirectoryRemove(const char *directory)
{
    char localDir[FILESYS_MAX_PATH];
    return RemoveDirectoryA(ReplaceSlash(localDir, directory)) == TRUE;
}

// 0x833D8008
/**
  \brief Ends a search started by FindBegin and frees its handle.
  \param h  The search handle.
  \return   True if the search handle could be closed.
*/
bool XenonFileDeviceDriver::FindEnd(void *h)
{
    DeviceFileHandle *fh = static_cast<DeviceFileHandle *>(h);
    // CloseHandle, not FindClose, as shipped.
    bool result = CloseHandle(fh->GetHandle()) == TRUE;
    delete fh;
    return result;
}

// 0x833D8070
/**
  \brief Copies a path, converting its forward slashes to backslashes.
  \param dst  The destination buffer.
  \param src  The path; NULL converts dst in place.
  \return     dst.
*/
char *XenonFileDeviceDriver::ReplaceSlash(char *dst, const char *src)
{
    char *ret = dst;

    if (src == NULL)
        src = dst;

    while ((*dst = *src) != '\0')
    {
        if (*dst == '/')
            *dst = '\\';

        ++src;
        ++dst;
    }

    return ret;
}

// The platform's devices: the DVD, the utility drive and remote file sharing.
// 0x841FAFA0: dynamic initializer
static XenonFileDeviceDriver fdd_d("D:");
// 0x841FAFF8: dynamic initializer
static XenonFileDeviceDriver fdd_cache("CACHE:");
// 0x841FB050: dynamic initializer
static XenonFileDeviceDriver fdd_net("NET:");

// The drivers Manager::Init registers after the null device.
DeviceDriver *libdevice[3] = { &fdd_d, &fdd_cache, &fdd_net };

} // namespace filesys
} // namespace core
} // namespace rw
