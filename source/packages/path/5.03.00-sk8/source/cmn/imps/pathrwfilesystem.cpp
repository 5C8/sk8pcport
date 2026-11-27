// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Path's platform implementation on RenderWare (PathToRWFileSystem): the millisecond timer, the one
/// asynchronous file load at a time, the service thread, and Path's memory from an ICoreAllocator.

#include "source/cmn/pathi.h"
#include "path/pathtorwfilesystem.h"
#include "coreallocator/icoreallocator_interface.h"
#include "rw/core/filesys/directory.h"
#include "rw/core/timer/stopwatch.h"
#include "eathread/eathread_thread.h"

#include <stdio.h>

/// fileop value LoadFile leaves after a synchronous load: LoadFileDone reports it as done at once.
enum
{
    kPathFileOpDone = 0xBEEFDEAF
};

/// How long the service thread sleeps between two service passes, in milliseconds.
enum
{
    kPathServiceThreadSleep = 50
};

/// Cleared by ~PathToRWFileSystem to end the service thread.
static volatile int keepRunning = 1;

EA::Allocator::ICoreAllocator *PathToICoreAllocator::memimp;
unsigned int PathToICoreAllocator::memimpflags;

/**
  \brief Makes PathToRWFileSystem Path's platform implementation (IPathToReal::realimp), replacing
         the previous one.
  \param threadParameters  EA::Thread::ThreadParameters of the service thread, or NULL.
*/
// 0x8375DE88
void PATH_vectortorwfilesystem(void *threadParameters)
{
    if (Path::IPathToReal::realimp != NULL)
        delete Path::IPathToReal::realimp;

    // Waits until no Path call is running (the lock is released at once).
    if (PATHI_lock(__FUNCTION__, kPathLockWaitForever))
        PATHI_unlock();

    Path::IPathToReal::realimp = new Path::PathToRWFileSystem(threadParameters);
}

/**
  \brief Takes Path's memory from an ICoreAllocator from now on.
  \param allocator  The allocator.
  \param flags      Allocation flags passed with every allocation.
*/
// 0x83755F98
void PATH_setcoreallocator(EA::Allocator::ICoreAllocator *allocator, unsigned int flags)
{
    PathToICoreAllocator::memimp = allocator;
    PathToICoreAllocator::memimpflags = flags;
    Path::memalloc = PathToICoreAllocator::Alloc;
    Path::memfree = PathToICoreAllocator::Free;
}

/**
  \brief Returns the allocator PATH_setcoreallocator set.
  \return  The allocator, or NULL.
*/
// 0x8374FB00
EA::Allocator::ICoreAllocator *PATH_getcoreallocator()
{
    return PathToICoreAllocator::memimp;
}

/**
  \brief Allocates Path memory from the core allocator ("Path"); aborts without one.
  \param size  Bytes to allocate.
  \return      The memory, or NULL.
*/
// 0x8374FB10
void *PathToICoreAllocator::Alloc(int size)
{
    if (memimp != NULL)
        return memimp->Alloc(size, "Path", memimpflags);

    // The message has no format for the size the call passes.
#line 101
    PATHI_ABORT("PATHI_memalloc - no coreallocator assigned.", size);
    return NULL;
}

/**
  \brief Frees Path memory to the core allocator; aborts without one (the message names Alloc),
         then calls the allocator anyway.
  \param pmem  The memory.
*/
// 0x8374FBA0
void PathToICoreAllocator::Free(void *pmem)
{
    if (memimp == NULL)
    {
#line 108
        PATHI_ABORT("PathToICoreAllocator::Alloc - no allocator assigned.");
    }

    memimp->Free(pmem, 0);
}

/**
  \brief The service thread: runs PATHI_servicetask every 50 milliseconds until the file system
         implementation is destroyed.
  \param context  The PathToRWFileSystem (unused).
  \return         0.
*/
// 0x8375DBC0
int ServiceTaskThreadFunc(void *context)
{
    while (keepRunning)
    {
        PATHI_servicetask();
        EA::Thread::ThreadSleep(kPathServiceThreadSleep);
    }

    return 0;
}

namespace Path {

/**
  \brief The abort message function this implementation installs: does nothing.
  \param format  printf format of the message.
*/
// 0x8374FC20
void PathToRWFileSystem::Abort(const char *format, ...)
{
}

/**
  \brief Allocates the implementation from Path's memory.
  \param size  Size of the object.
  \return      The memory.
*/
// 0x8374FC28
void *PathToRWFileSystem::operator new(unsigned int size)
{
    return PATHI_memalloc(size);
}

/**
  \brief Frees the implementation to Path's memory.
  \param ptr  The object's memory.
*/
// 0x8374FC30
void PathToRWFileSystem::operator delete(void *ptr)
{
    PATHI_memfree(ptr);
}

/**
  \brief Installs the message functions (Abort, printf, no log), starts the millisecond stopwatch
         and the service thread.
  \param threadParameters  EA::Thread::ThreadParameters of the service thread, or NULL for the
                           defaults.
*/
// 0x8375DC88
PathToRWFileSystem::PathToRWFileSystem(void *threadParameters)
{
    SetAbortMessageFunc(Abort);
    SetDebugPrintFunc(printf);
    SetLogPrintFunc(NULL);

    mpRwAudioCoreSystem = rw::audio::core::System::GetInstance();
#line 160
    PATHI_ASSERT(mpRwAudioCoreSystem);

    stopWatch = new (PATHI_memalloc(sizeof(rw::core::timer::Stopwatch)))
        rw::core::timer::Stopwatch(rw::core::timer::Stopwatch::UnitsMilliseconds, false);
    stopWatch->Stop();
    stopWatch->Start();

    keepRunning = 1;
    syncTaskThread = new (PATHI_memalloc(sizeof(EA::Thread::Thread))) EA::Thread::Thread();
    // The thread gets this object as its context only with explicit parameters.
    if (threadParameters != NULL)
        syncTaskThread->Begin(ServiceTaskThreadFunc, this, (const EA::Thread::ThreadParameters *)threadParameters);
    else
        syncTaskThread->Begin(ServiceTaskThreadFunc);
}

/**
  \brief Removes the message functions, stops the service thread and frees it and the stopwatch.
*/
// 0x83755FD0
PathToRWFileSystem::~PathToRWFileSystem()
{
    SetAbortMessageFunc(NULL);
    SetDebugPrintFunc(NULL);
    SetLogPrintFunc(NULL);

    keepRunning = 0;
    syncTaskThread->WaitForEnd();
    syncTaskThread->~Thread();
    PATHI_memfree(syncTaskThread);

    stopWatch->Stop();
    stopWatch->~Stopwatch();
    PATHI_memfree(stopWatch);
}

/**
  \brief Returns the smallest stream buffer this implementation works with.
  \param requests  Number of queued requests (unused).
  \return          0x2000 bytes.
*/
// 0x8374FC40
int PathToRWFileSystem::GetMinStreamBufferSize(int requests)
{
    return 0x2000;
}

/**
  \brief Returns the stopwatch's time.
  \return  Milliseconds since the implementation was created (low 32 bits).
*/
// 0x8374FC48
unsigned int PathToRWFileSystem::GetMilliseconds()
{
    return (unsigned int)stopWatch->GetElapsedTime();
}

/**
  \brief Tells whether a file exists.
  \param filename  The file.
  \return          Nonzero if it exists.
*/
// 0x8374FC70
int PathToRWFileSystem::FileExists(const char *filename)
{
    return rw::core::filesys::Exists(filename);
}

/**
  \brief Returns a file's size.
  \param filename  The file.
  \return          Its size in bytes.
*/
// 0x8374FC98
int PathToRWFileSystem::FileSize(const char *filename)
{
    return rw::core::filesys::GetSize(filename);
}

/**
  \brief Starts loading a whole file into memory from Path's allocator; in the synchronous mode
         waits for the load (fileop is then kPathFileOpDone). One load runs at a time.
  \param filepath  The file.
  \param fileop    Receives the operation's ID for LoadFileDone.
  \param filesize  The file's size, or 0 or less to ask the file system.
  \return          The buffer the file is read into, or NULL if busy or the size is invalid.
*/
// 0x83756080
char *PathToRWFileSystem::LoadFile(const char *filepath, int &fileop, int filesize)
{
    if (asyncOp.busy)
    {
        if (debugchannels & (kPathDebugWarnings | kPathDebugFiles))
            PATHI_printf("PathToRWFileSystem::LoadFile busy. Can only load 1 file at a time.\n");
        return NULL;
    }

    asyncOp.busy = 1;
    if (filesize <= 0)
    {
        filesize = rw::core::filesys::GetSize(filepath);
        if (filesize <= 0)
        {
            if (debugchannels & kPathDebugWarnings)
                PATHI_printf("LoadFile: invalid filesize %d\n", filesize);
            asyncOp.busy = 0;
            return NULL;
        }
    }

    if (debugchannels & kPathDebugFiles)
        PATHI_printf("Calling filesys::AsyncOp::OpenFile(%s)\n", filepath);
    char *filedata = (char *)PATHI_memalloc(filesize);
    asyncOp.OpenFile(filepath, filesize);
    fileop = asyncOp.fileop;

    if (GetSynchMode() == FILELOAD_SYNC)
    {
        while (!LoadFileDone(fileop, filedata))
            EA::Thread::ThreadSleep(EA::Thread::kTimeoutImmediate);
        fileop = kPathFileOpDone;
        asyncOp.busy = 0;
    }

    return filedata;
}

/**
  \brief Advances the load LoadFile started: once the file is open, starts reading it into filedata;
         once read, closes it; once closed, the load is done.
  \param fileop    The operation's ID from LoadFile.
  \param filedata  The buffer LoadFile returned.
  \return          Nonzero when the load is done (or failed, or fileop is not the current load).
*/
// 0x8374FCC0
int PathToRWFileSystem::LoadFileDone(int fileop, char *&filedata)
{
    if (fileop == kPathFileOpDone)
        return 1;

    if (fileop != asyncOp.fileop)
    {
        if (debugchannels & (kPathDebugWarnings | kPathDebugFiles))
            PATHI_printf("PathToRWFileSystem::LoadFileDone invalid fileop %d, expected %d.\n", fileop, asyncOp.fileop);
        asyncOp.busy = 0;
        return 1;
    }

    int status = asyncOp.GetStatus(EA::Thread::kTimeoutImmediate);
    if (status == rw::core::filesys::AsyncOp::OPSTATUS_FAILED)
    {
        if (debugchannels & kPathDebugFiles)
            PATHI_printf("File operation failed %x\n", asyncOp.filehandle);
        return 1;
    }

    if (asyncOp.opening)
    {
        if (status == rw::core::filesys::AsyncOp::OPSTATUS_COMPLETE)
        {
            if (debugchannels & kPathDebugFiles)
                PATHI_printf("File open, calling filesys::AsyncOp::Read(filehandle %x, bytes %d\n", fileop, asyncOp.filesize);
            asyncOp.filehandle = asyncOp.GetResultHandle();
            asyncOp.Read(asyncOp.filehandle, filedata, 0, asyncOp.filesize, NULL, NULL, 0);
            asyncOp.opening = 0;
            asyncOp.reading = 1;
        }
        return 0;
    }

    if (asyncOp.reading && status == rw::core::filesys::AsyncOp::OPSTATUS_COMPLETE)
    {
        if (debugchannels & kPathDebugFiles)
            PATHI_printf("File read, calling filesys::AsyncOp::Close(%x)\n", fileop);
        asyncOp.Close(asyncOp.filehandle, NULL, NULL, 0);
        asyncOp.reading = 0;
        asyncOp.closing = 1;
        return 0;
    }

    if (asyncOp.closing && status == rw::core::filesys::AsyncOp::OPSTATUS_COMPLETE)
    {
        asyncOp.filehandle = NULL;
        asyncOp.closing = 0;
        asyncOp.busy = 0;
        return status;
    }

    return 0;
}

/**
  \brief Loads a whole file in the synchronous mode.
  \param filepath  The file.
  \param filesize  The file's size, or 0 or less to ask the file system.
  \return          The file's data, or NULL.
*/
// 0x8374FE98
char *PathToRWFileSystem::LoadFileSync(const char *filepath, int filesize)
{
    int fileop = 0;
    SynchMode oldmode = GetSynchMode();
    SetSynchMode(FILELOAD_SYNC);
    char *filedata = LoadFile(filepath, fileop, filesize);
    SetSynchMode(oldmode);
    return filedata;
}

/**
  \brief Creates the load state with no load in progress.
*/
// 0x83756210
RWCoreAsyncOp::RWCoreAsyncOp()
{
    Clear();
}

/**
  \brief Forgets any load: not busy, no operation, file or stage, size -1.
*/
// 0x8374FF30
void RWCoreAsyncOp::Clear()
{
    busy = 0;
    fileop = 0;
    filesize = -1;
    filehandle = NULL;
    opening = 0;
    reading = 0;
    closing = 0;
}

/**
  \brief Starts opening a file and enters the opening stage under a new random operation ID.
  \param inFilePath  The file.
  \param inFileSize  Its size, read once it is open.
*/
// 0x8374FF58
void RWCoreAsyncOp::OpenFile(const char *inFilePath, int inFileSize)
{
    Open(inFilePath, 0, NULL, NULL, 0);
    fileop = PATHI_random();
    filesize = inFileSize;
    reading = 0;
    opening = 1;
    closing = 0;
}

/**
  \brief Allocates a load state from Path's memory (name and flags unused).
  \param size   Size of the object.
  \param name   Allocation name (unused).
  \param flags  Allocation flags (unused).
  \return       The memory.
*/
// 0x8374FFC0
void *RWCoreAsyncOp::operator new(unsigned int size, const char *name, unsigned int flags)
{
    return PATHI_memalloc(size);
}

/**
  \brief Frees a load state to Path's memory.
  \param ptr  The object's memory.
*/
// 0x8374FFC8
void RWCoreAsyncOp::operator delete(void *ptr)
{
    PATHI_memfree(ptr);
}

} // namespace Path
