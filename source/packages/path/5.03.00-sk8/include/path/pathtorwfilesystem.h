// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Path::PathToRWFileSystem: Path's platform implementation on the RenderWare file system and timer.

#ifndef PATH_PATHTORWFILESYSTEM_H
#define PATH_PATHTORWFILESYSTEM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ipathtoreal.h"
#include "rw/core/filesys/async.h"

namespace rw {
namespace core {
namespace timer {

class Stopwatch;

} // namespace timer
} // namespace core
} // namespace rw

namespace Path {

/// State of the one file load that PathToRWFileSystem::LoadFile runs at a time, on rw::core::filesys::AsyncOp:
/// the operation in progress (open, read, close), the file size and handle, and the flags of the stage it is in.
class RWCoreAsyncOp : public rw::core::filesys::AsyncOp
{
public:
    int fileop;
    int filesize;
    rw::core::filesys::Handle *filehandle;
    int busy;
    int opening;
    int reading;
    int closing;

    RWCoreAsyncOp();

    static void *operator new(unsigned int size, const char *name, unsigned int flags);

    static void operator delete(void *ptr);

    void Clear();

    void OpenFile(const char *inFilePath, int inFileSize);
};

/// What the Path audio library needs from the platform, on RenderWare: GetMilliseconds reads a millisecond Stopwatch, files are
/// loaded one at a time through rw::core::filesys (LoadFile starts the load into asyncOp, LoadFileDone polls it, LoadFileSync
/// runs LoadFile in the synchronous mode; FileExists and FileSize ask the file system), and the stream buffers are 0x2000
/// bytes. The constructor starts a service thread (syncTaskThread) that the destructor stops; Abort is installed as the abort
/// message function and does nothing. Path's memory comes from PATHI_memalloc (operator new and delete).
class PathToRWFileSystem : public IPathToReal
{
protected:
    EA::Thread::Thread *syncTaskThread;
    rw::core::timer::Stopwatch *stopWatch;
    RWCoreAsyncOp asyncOp;
    rw::audio::core::System *mpRwAudioCoreSystem;

public:
    static void *operator new(unsigned int size);

    static void operator delete(void *ptr);

    static void Abort(const char *format, ...);

    PathToRWFileSystem(void *threadParameters);

    virtual ~PathToRWFileSystem();

    virtual int GetMinStreamBufferSize(int requests);

    virtual unsigned int GetMilliseconds();

    virtual char *LoadFile(const char *filepath, int &fileop, int filesize);

    virtual int LoadFileDone(int fileop, char *&filedata);

    virtual char *LoadFileSync(const char *filepath, int filesize);

    virtual int FileExists(const char *filename);

    virtual int FileSize(const char *filename);
};

} // namespace Path

#endif // PATH_PATHTORWFILESYSTEM_H
