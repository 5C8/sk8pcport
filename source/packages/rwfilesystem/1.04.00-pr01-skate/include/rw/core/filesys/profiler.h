// (c) Electronic Arts. All Rights Reserved.
/// \file
/// File system profiler event data passed to the callback set by Manager::SetEventProfiler.

#ifndef RW_CORE_FILESYS_PROFILER_H
#define RW_CORE_FILESYS_PROFILER_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace core {
namespace filesys {

/// ProfilerEventReadStruct: the read information when a read is issued, passed as the event data
/// of the profiler callback.
struct ProfilerEventReadStruct
{
    int handle;
    unsigned __int64 ofs;
    unsigned __int64 nbytes;
    void *raddr;

    // 0x833D5E58
    ProfilerEventReadStruct(int _handle, unsigned __int64 _ofs, unsigned __int64 _nbytes, void *_raddr)
        : handle(_handle), ofs(_ofs), nbytes(_nbytes), raddr(_raddr)
    {
    }
};

/// ProfilerEventSeekStruct: the seek information (origin, offsets before and after) when a seek is
/// issued, passed as the event data of the profiler callback.
struct ProfilerEventSeekStruct
{
    int handle;
    int whence;
    unsigned __int64 prevOffset;
    unsigned __int64 newOffset;

    // 0x833D5E70
    ProfilerEventSeekStruct(int _handle, int _whence, unsigned __int64 _prevOffset, unsigned __int64 _newOffset)
        : handle(_handle), whence(_whence), prevOffset(_prevOffset), newOffset(_newOffset)
    {
    }
};

/// File system event reported to a FileSysProfiler.
enum ProfilerEvent
{
    ProfilerEventOpen = 0,
    ProfilerEventOpenComplete = 1,
    ProfilerEventClose = 2,
    ProfilerEventCloseComplete = 3,
    ProfilerEventRead = 4,
    ProfilerEventReadComplete = 5,
    ProfilerEventWrite = 6,
    ProfilerEventWriteComplete = 7,
    ProfilerEventSeek = 8,
};

/// FileSysProfiler: interface notified (Callback) of file system events for profiling.
class FileSysProfiler
{
public:
    virtual void Callback(ProfilerEvent, const char *, void *, void *) = 0;

    FileSysProfiler();

    virtual ~FileSysProfiler();
};

} // namespace filesys
} // namespace core
} // namespace rw

#endif // RW_CORE_FILESYS_PROFILER_H
