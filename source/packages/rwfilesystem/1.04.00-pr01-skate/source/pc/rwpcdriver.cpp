// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Implements rw::core::filesys::PcFileDeviceDriver, the device driver for the PC file system,
/// and its DeviceFileHandle; defines the platform's drivers (D:, CACHE:, NET:) that Manager::Init
/// registers.  The PC twin of xenon/rwxenondriver.cpp: same behaviour, with the device mapped to
/// a host directory by the platform layer (sk8pc/paths.h), and these differences:
///
///  * FOPEN_NOBUFFERING is not passed on: unbuffered Win32 I/O needs sector-aligned buffers and
///    offsets, which the game's requests (aligned for the DVD) do not guarantee on PC disks;
///  * every failed open is logged (path, host path, error; repeats of the same path at 1, 10,
///    100, ... failures), because the game polls some missing files forever without a word;
///  * an Xbox container name (.rx2, .xsf, .xsm, .xst, .xss, .xmm) that does not exist is opened
///    under its converted PC name (.rw4, .csf, ...) and the substitution is logged once: the code
///    that built the Xbox name needs a PC twin;
///  * FindEnd closes the search with FindClose (the console build used CloseHandle).

#include "private_rwpcdriver.h"
#include "source/private_rwhandle.h"
#include "rw/core/filesys/async.h"      // AsyncOp, FOPEN_*
#include "rw/core/filesys/profiler.h"   // FileSysProfiler, ProfilerEvent, ProfilerEventSeekStruct
#include "rw/core/filesys/directory.h"  // DirectoryEntry::DirectoryFlags
#include "eaassert/eaassert.h"

#include "sk8pc/log.h"
#include "sk8pc/paths.h"

#include <xtl.h>
#include <string.h>

namespace rw {
namespace core {
namespace filesys {

namespace {

/// Host paths can be longer than the game's FILESYS_MAX_PATH (the data root comes in front).
enum { kHostPathMax = 1024 };

/// Failure counts per path hash, so a path the game polls is not logged every frame.
struct FailureLog
{
    enum { kSlots = 512 };
    volatile LONG mLock;
    unsigned int mHash[kSlots];
    unsigned int mCount[kSlots];

    /// Counts one failure of the path; true when this one should be logged.
    bool Count(const char *path)
    {
        unsigned int h = 2166136261u;
        for (const char *p = path; *p; ++p)
        {
            char c = *p;
            if (c >= 'A' && c <= 'Z')
                c = (char)(c - 'A' + 'a');
            if (c == '/')
                c = '\\';
            h = (h ^ (unsigned char)c) * 16777619u;
        }
        if (h == 0)
            h = 1;
        while (InterlockedExchange(&mLock, 1) != 0)
            Sleep(0);
        unsigned int count = 0;
        for (unsigned int i = 0; i < kSlots; ++i)
        {
            const unsigned int slot = (h + i) % kSlots;
            if (mHash[slot] == h || mHash[slot] == 0)
            {
                mHash[slot] = h;
                count = ++mCount[slot];
                break;
            }
        }
        InterlockedExchange(&mLock, 0);
        if (count == 0)
            return true;   // table full: log everything
        for (unsigned int n = 1; n <= count; n *= 10)
            if (n == count)
                return true;
        return false;
    }
};

FailureLog sFailures;
FailureLog sSubstitutions;

/// Opens a host path (UTF-8) with CreateFileW.
HANDLE OpenHost(const char *hostPath, DWORD access, DWORD share, DWORD create, DWORD attributes)
{
    wchar_t wide[kHostPathMax];
    if (!sk8pc::Utf8ToWide(hostPath, wide, kHostPathMax))
    {
        SetLastError(ERROR_FILENAME_EXCED_RANGE);
        return INVALID_HANDLE_VALUE;
    }
    return CreateFileW(wide, access, share, NULL, create, attributes, NULL);
}

void FillFindData(const WIN32_FIND_DATAW &w, DeviceDriver::FindData *findData)
{
    findData->mCreationTime = (static_cast<unsigned __int64>(w.ftCreationTime.dwHighDateTime) << 32) | w.ftCreationTime.dwLowDateTime;
    findData->mAccessTime = (static_cast<unsigned __int64>(w.ftLastAccessTime.dwHighDateTime) << 32) | w.ftLastAccessTime.dwLowDateTime;
    findData->mModificationTime = (static_cast<unsigned __int64>(w.ftLastWriteTime.dwHighDateTime) << 32) | w.ftLastWriteTime.dwLowDateTime;
    findData->mSize = (static_cast<unsigned __int64>(w.nFileSizeHigh) << 32) | w.nFileSizeLow;
    if (WideCharToMultiByte(CP_UTF8, 0, w.cFileName, -1, findData->mName, FILESYS_MAX_PATH, NULL, NULL) <= 0)
        findData->mName[0] = 0;
    findData->mName[FILESYS_MAX_PATH - 1] = 0;

    findData->mFlags = 0;
    if ((w.dwFileAttributes & FILE_ATTRIBUTE_READONLY) != 0)
        findData->mFlags |= DirectoryEntry::FLAG_READONLY;
    if ((w.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0)
        findData->mFlags |= DirectoryEntry::FLAG_DIRECTORY;
}

} // namespace

/// DeviceFileHandle: what PcFileDeviceDriver keeps for an open file or a search (the Win32
/// handle, the current file position, and whether the handle is a FindFirstFile search).
/// Allocated through Manager::Allocate / Manager::Free.
class DeviceFileHandle
{
    void *mFileHandle;
    unsigned __int64 mCurrPos;
    bool mIsSearch;

public:
    static void *operator new(unsigned int size)
    {
        return Manager::Allocate(size);
    }

    static void operator delete(void *p)
    {
        Manager::Free(p);
    }

    DeviceFileHandle(void *FileHandle, bool isSearch = false)
        : mFileHandle(FileHandle), mCurrPos(0), mIsSearch(isSearch)
    {
    }

    void *GetHandle() const { return mFileHandle; }
    bool IsSearch() const { return mIsSearch; }
    void MovePointer(unsigned long amount) { mCurrPos += amount; }
    void SetPos(unsigned __int64 pos) { mCurrPos = pos; }
    unsigned __int64 GetPos() const { return mCurrPos; }
};

bool PcFileDeviceDriver::HostPath(const char *name, char *out, unsigned int outSize) const
{
    char local[kHostPathMax];
    if (name[0] == '/' || name[0] == '\\')
    {
        // A fully-qualified path without the device: it is on this device (see the console
        // driver's Open).
        strncpy(local, GetName(), sizeof(local) - 1);
        local[sizeof(local) - 1] = 0;
        strncat(local, name, sizeof(local) - strlen(local) - 1);
        name = local;
    }
    return sk8pc::MapGamePath(name, out, outSize);
}

/**
  \brief Opens a file.
  \param name    The path, on this device (with or without the device name).
  \param oflags  AsyncOp::OpenFlags.
  \return        The file's DeviceFileHandle, or NULL if the file could not be opened.
*/
void *PcFileDeviceDriver::Open(const char *name, unsigned int oflags, Handle ** /*pParentFileHandle*/)
{
    DWORD accessmode = GENERIC_READ;
    DWORD createmode = OPEN_EXISTING;
    DWORD attributes = FILE_ATTRIBUTE_NORMAL;

    if ((oflags & AsyncOp::FOPEN_READWRITE) == AsyncOp::FOPEN_READWRITE)
    {
        accessmode |= GENERIC_WRITE;
    }

    switch (oflags & (AsyncOp::FOPEN_CREATE | AsyncOp::FOPEN_OVERWRITE))
    {
    case 0:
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

    // FOPEN_NOBUFFERING is dropped (see the file comment).
    if ((oflags & AsyncOp::FOPEN_SEQUENTIAL) == AsyncOp::FOPEN_SEQUENTIAL)
        attributes |= FILE_FLAG_SEQUENTIAL_SCAN;

    char hostPath[kHostPathMax];
    if (!HostPath(name, hostPath, sizeof(hostPath)))
    {
        if (sFailures.Count(name))
            sk8pc::Logf("[sk8 fs] OPEN FAILED %s: device %s is not mapped on PC\n", name, GetName());
        return NULL;
    }

    const bool writing = (accessmode & GENERIC_WRITE) != 0 || createmode != OPEN_EXISTING;
    if (writing)
        sk8pc::CreateParentDirectories(hostPath);

    HANDLE hFile = OpenHost(hostPath, accessmode, FILE_SHARE_READ, createmode, attributes);
    DWORD error = hFile == INVALID_HANDLE_VALUE ? GetLastError() : 0;

    if (hFile == INVALID_HANDLE_VALUE && !writing && (error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND))
    {
        // Converted data: the Xbox container name may exist only under its PC name.
        char pcPath[kHostPathMax];
        if (sk8pc::PcAssetName(hostPath, pcPath, sizeof(pcPath)))
        {
            hFile = OpenHost(pcPath, accessmode, FILE_SHARE_READ, createmode, attributes);
            if (hFile != INVALID_HANDLE_VALUE && sSubstitutions.Count(name))
                sk8pc::Logf("[sk8 fs] %s opened as its PC name %s (the code that names it needs a PC twin)\n", name, pcPath);
        }
    }

    if (hFile != INVALID_HANDLE_VALUE)
    {
        return new DeviceFileHandle(hFile);
    }

    if (sFailures.Count(name))
        sk8pc::Logf("[sk8 fs] OPEN FAILED %s -> %s (error %lu%s)\n", name, hostPath, error,
                    error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND ? ": not found" : "");
    return NULL;
}

/**
  \brief Closes a file and frees its handle.
  \param fh  The file's DeviceFileHandle.
*/
void PcFileDeviceDriver::Close(void *fh)
{
    DeviceFileHandle *h = static_cast<DeviceFileHandle *>(fh);
    CloseHandle(h->GetHandle());
    delete h;
}

/**
  \brief Reads from the current position of a file. A failed read is reported to the Manager's
         error handler, if one is set; when the handler returns false, the calling (device) thread
         sleeps forever (as on the console; the failure is logged first).
  \param fh       The file's DeviceFileHandle.
  \param buf      Where the data goes.
  \param bufsize  The number of bytes to read.
  \return         The number of bytes read.
*/
unsigned int PcFileDeviceDriver::Read(void *fh, void *buf, unsigned int bufsize, DeviceDriver * /*ddParent*/,
                                      void * /*ddFileHandle*/)
{
    DeviceFileHandle *h = static_cast<DeviceFileHandle *>(fh);
    DWORD NumberOfBytesRead = 0;
    BOOL success = ReadFile(h->GetHandle(), buf, bufsize, &NumberOfBytesRead, NULL);

    if (!success)
    {
        const DWORD error = GetLastError();
        sk8pc::Logf("[sk8 fs] READ FAILED on %s: %u bytes at %llu, error %lu\n", GetName(), bufsize,
                    (unsigned long long)h->GetPos(), error);
        if (Manager::GetInstance()->GetErrorHandler() != NULL
            && !Manager::GetInstance()->GetErrorHandler()(error, error, GetName(), ""))
        {
            sk8pc::Log("[sk8 fs] the file error handler stops this device thread (as on the console)\n");
            Sleep(INFINITE);
        }
    }

    h->MovePointer(NumberOfBytesRead);
    return NumberOfBytesRead;
}

/**
  \brief Writes at the current position of a file.
  \param fh       The file's DeviceFileHandle.
  \param buf      The data.
  \param bufsize  The number of bytes to write.
  \return         The number of bytes written.
*/
unsigned int PcFileDeviceDriver::Write(void *fh, const void *buf, unsigned int bufsize, DeviceDriver * /*ddParent*/, void * /*ddFileHandle*/)
{
    DeviceFileHandle *h = static_cast<DeviceFileHandle *>(fh);
    DWORD NumberOfBytesWritten = 0;
    BOOL success = WriteFile(h->GetHandle(), buf, bufsize, &NumberOfBytesWritten, NULL);

    EA_ASSERT_FORMATTED(success, ("write failed.  GetLastError() returns %d", GetLastError()));

    h->MovePointer(NumberOfBytesWritten);
    return NumberOfBytesWritten;
}

/**
  \brief Moves the position of a file. While a profiler is set (Manager::SetEventProfiler), it
         receives a ProfilerEventSeek event with the old and new positions.
  \param fh      The file's DeviceFileHandle.
  \param offset  The new position.
  \param whence  FSEEK_BEGIN (the only origin supported).
  \return        The new position.
*/
unsigned __int64 PcFileDeviceDriver::Seek(void *fh, unsigned __int64 offset, int whence, DeviceDriver * /*ddParent*/, void * /*ddFileHandle*/)
{
    DeviceFileHandle *h = static_cast<DeviceFileHandle *>(fh);

    // The caller (the Async module) keeps track of the file position.
    EA_ASSERT(whence == FSEEK_BEGIN);

    if (offset == h->GetPos())
        return offset;

    LARGE_INTEGER requested;
    requested.QuadPart = static_cast<LONGLONG>(offset);
    LARGE_INTEGER newFilePointer;

    if (!SetFilePointerEx(h->GetHandle(), requested, &newFilePointer, FILE_BEGIN))
    {
        LARGE_INTEGER zero;
        zero.QuadPart = 0;
        if (!SetFilePointerEx(h->GetHandle(), zero, &newFilePointer, FILE_CURRENT))
            newFilePointer.QuadPart = static_cast<LONGLONG>(h->GetPos());
    }

    Manager *manager = Manager::GetInstance();
    FileSysProfiler *profiler = manager->GetEventProfiler();

    if (profiler != NULL)
    {
        ProfilerEventSeekStruct seek_info(static_cast<int>(reinterpret_cast<intptr_t>(h->GetHandle())), whence, h->GetPos(),
                                          newFilePointer.QuadPart);
        profiler->Callback(ProfilerEventSeek, GetName(), &seek_info, manager->GetEventProfilerContext());
    }

    h->SetPos(newFilePointer.QuadPart);
    return h->GetPos();
}

/**
  \brief Returns the size of a file.
  \param fh  The file's DeviceFileHandle.
  \return    The size in bytes, 0 if it could not be read.
*/
unsigned __int64 PcFileDeviceDriver::GetSize(void *fh)
{
    const DeviceFileHandle *h = static_cast<DeviceFileHandle *>(fh);
    LARGE_INTEGER fileSize;

    if (GetFileSizeEx(h->GetHandle(), &fileSize))
    {
        return static_cast<unsigned __int64>(fileSize.QuadPart);
    }

    return 0;
}

/**
  \brief Changes the size of a file; the file position is kept.
  \param fh       The file's DeviceFileHandle.
  \param newsize  The new size in bytes.
  \return         True on success.
*/
bool PcFileDeviceDriver::Resize(void *fh, unsigned __int64 newsize)
{
    DeviceFileHandle *h = static_cast<DeviceFileHandle *>(fh);
    HANDLE hFile = h->GetHandle();

    LARGE_INTEGER currentFilePosition;
    LARGE_INTEGER startFilePosition;
    startFilePosition.QuadPart = 0;
    LARGE_INTEGER size;
    size.QuadPart = static_cast<LONGLONG>(newsize);

    BOOL success = SetFilePointerEx(hFile, startFilePosition, &currentFilePosition, FILE_CURRENT);
    success = success && SetFilePointerEx(hFile, size, NULL, FILE_BEGIN);
    success = success && SetEndOfFile(hFile);
    success = success && SetFilePointerEx(hFile, currentFilePosition, NULL, FILE_BEGIN);

    if (success)
    {
        h->SetPos(static_cast<unsigned __int64>(currentFilePosition.QuadPart));
    }

    return success != FALSE;
}

/**
  \brief Deletes a file.
  \param filePath  The path.
  \return          True on success.
*/
bool PcFileDeviceDriver::Delete(const char *filePath)
{
    char hostPath[kHostPathMax];
    wchar_t wide[kHostPathMax];
    if (!HostPath(filePath, hostPath, sizeof(hostPath)) || !sk8pc::Utf8ToWide(hostPath, wide, kHostPathMax))
        return false;
    return DeleteFileW(wide) != FALSE;
}

/**
  \brief Renames (moves) a file.
  \param currentName  The current path.
  \param newName      The new path.
  \return             True on success.
*/
bool PcFileDeviceDriver::Move(const char *currentName, const char *newName)
{
    char hostCurr[kHostPathMax], hostNew[kHostPathMax];
    wchar_t wideCurr[kHostPathMax], wideNew[kHostPathMax];
    if (!HostPath(currentName, hostCurr, sizeof(hostCurr)) || !HostPath(newName, hostNew, sizeof(hostNew)))
        return false;
    if (!sk8pc::Utf8ToWide(hostCurr, wideCurr, kHostPathMax) || !sk8pc::Utf8ToWide(hostNew, wideNew, kHostPathMax))
        return false;
    return MoveFileW(wideCurr, wideNew) != FALSE;
}

/**
  \brief Starts a search for the files that match a pattern.
  \param filePattern  The pattern.
  \param findData     Receives the first match (may be NULL).
  \return             The search handle (a DeviceFileHandle) for FindNext and FindEnd, or NULL if
                      nothing matches.
*/
void *PcFileDeviceDriver::FindBegin(const char *filePattern, DeviceDriver::FindData *findData)
{
    char hostPattern[kHostPathMax];
    wchar_t wide[kHostPathMax];
    if (!HostPath(filePattern, hostPattern, sizeof(hostPattern)) || !sk8pc::Utf8ToWide(hostPattern, wide, kHostPathMax))
        return NULL;

    WIN32_FIND_DATAW localFindData;
    HANDLE hFind = FindFirstFileW(wide, &localFindData);
    if (hFind == INVALID_HANDLE_VALUE)
        return NULL;

    DeviceFileHandle *fileHandle = new DeviceFileHandle(hFind, true);
    if (findData != NULL)
        FillFindData(localFindData, findData);
    return fileHandle;
}

/**
  \brief Continues a search started by FindBegin.
  \param h         The search handle.
  \param findData  Receives the next match (may be NULL).
  \return          False when there is no further match.
*/
bool PcFileDeviceDriver::FindNext(void *h, DeviceDriver::FindData *findData)
{
    WIN32_FIND_DATAW localFindData;
    const DeviceFileHandle *fh = static_cast<const DeviceFileHandle *>(h);

    bool result = FindNextFileW(fh->GetHandle(), &localFindData) != FALSE;
    if (result && (findData != NULL))
        FillFindData(localFindData, findData);
    return result;
}

/**
  \brief Creates a directory.
  \param directory  The path.
  \return           True on success.
*/
bool PcFileDeviceDriver::DirectoryCreate(const char *directory)
{
    char hostPath[kHostPathMax];
    wchar_t wide[kHostPathMax];
    if (!HostPath(directory, hostPath, sizeof(hostPath)) || !sk8pc::Utf8ToWide(hostPath, wide, kHostPathMax))
        return false;
    return CreateDirectoryW(wide, NULL) != FALSE;
}

/**
  \brief Removes a directory.
  \param directory  The path.
  \return           True on success.
*/
bool PcFileDeviceDriver::DirectoryRemove(const char *directory)
{
    char hostPath[kHostPathMax];
    wchar_t wide[kHostPathMax];
    if (!HostPath(directory, hostPath, sizeof(hostPath)) || !sk8pc::Utf8ToWide(hostPath, wide, kHostPathMax))
        return false;
    return RemoveDirectoryW(wide) != FALSE;
}

/**
  \brief Ends a search started by FindBegin and frees its handle.
  \param h  The search handle.
  \return   True if the search handle could be closed.
*/
bool PcFileDeviceDriver::FindEnd(void *h)
{
    DeviceFileHandle *fh = static_cast<DeviceFileHandle *>(h);
    bool result = (fh->IsSearch() ? FindClose(fh->GetHandle()) : CloseHandle(fh->GetHandle())) != FALSE;
    delete fh;
    return result;
}

// The platform's devices, named as on the console: the game data (D:), the utility drive
// (CACHE:; never mounted on PC) and remote file sharing (NET:; not mapped on PC).
static PcFileDeviceDriver fdd_d("D:");
static PcFileDeviceDriver fdd_cache("CACHE:");
static PcFileDeviceDriver fdd_net("NET:");

// The drivers Manager::Init registers after the null device.
DeviceDriver *libdevice[3] = { &fdd_d, &fdd_cache, &fdd_net };

} // namespace filesys
} // namespace core
} // namespace rw
