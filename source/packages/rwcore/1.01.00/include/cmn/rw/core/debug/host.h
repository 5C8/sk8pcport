// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::core::debug::host, the platform functions of the debug system: host file access, debug
/// output and breaking into the debugger.

#ifndef RW_CORE_DEBUG_HOST_H
#define RW_CORE_DEBUG_HOST_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace core {
namespace debug {
namespace host {

/// File open mode flags for Open; combine them with |.
enum HostMode
{
    HOST_READONLY = 1,  ///< Open the file for reading only.
    HOST_WRITEONLY = 2, ///< Open the file for writing only.
    HOST_READWRITE = 4, ///< Open the file for reading and writing.
    HOST_APPEND = 8,    ///< Open an existing file and append to it.
    HOST_CREATE = 16,   ///< Create the file if it does not exist.
    HOST_TRUNCATE = 32, ///< Open an existing file and truncate it to 0 bytes.
    HOST_BINARY = 64,   ///< Open the file in binary mode.
};

int Open(const char *path, unsigned int mode);

void Close(int fh);

unsigned int Read(int handle, void *p, unsigned int count);

unsigned int Write(int handle, const void *p, unsigned int count);

void PrintDebugString(const char *lpOutputString);

void BreakToDebugger();

} // namespace host
} // namespace debug
} // namespace core
} // namespace rw

#endif // RW_CORE_DEBUG_HOST_H
