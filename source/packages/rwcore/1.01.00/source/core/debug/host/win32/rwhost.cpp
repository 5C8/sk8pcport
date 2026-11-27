// (c) Electronic Arts. All Rights Reserved.
// PC port: Windows twin of the xbox2 file of the same name (the tree shipped with the Xenon
// configuration only). Function address comments are those of the Xbox 360 binary.

/// \file
/// host namespace implementation for Xbox2: CRT low-level file I/O, debug output, debugger break.

#include <io.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <string.h>
#include <malloc.h> // alloca

#include <xtl.h>

#include "rw/core/debug/host.h"
#include "rw/core/debug/debug.h"

namespace rw {
namespace core {
namespace debug {
namespace host {

/** \brief Opens a file on the host; a path that does not start with D:\ or net:\ is opened on D:.
    \param path  The file path.
    \param mode  A combination of HostMode flags.
    \return      A handle to the file, or a negative integer when it could not be opened. */
// 0x833C0048
int Open(const char *path, unsigned int mode)
{
    int openMode = 0;
    int permission = 0;

    if ((mode & HOST_READONLY) != 0)
        openMode |= _O_RDONLY;
    if ((mode & HOST_WRITEONLY) != 0)
        openMode |= _O_WRONLY;
    if ((mode & HOST_READWRITE) != 0)
        openMode |= _O_RDWR;
    if ((mode & HOST_APPEND) != 0)
        openMode |= _O_APPEND;
    if ((mode & HOST_CREATE) != 0)
    {
        openMode |= _O_CREAT;
        permission = _S_IWRITE;
    }
    if ((mode & HOST_TRUNCATE) != 0)
        openMode |= _O_TRUNC;
    if ((mode & HOST_BINARY) != 0)
        openMode |= _O_BINARY;

    // The console prepends D:\ (the game disc) to paths without a device. On Windows a path is
    // used as given: relative paths resolve against the current directory, which the PC entry
    // point sets to the game's data root.
    const char *actualPath = path;

    if (permission != 0)
        return _open(actualPath, openMode, permission);
    else
        return _open(actualPath, openMode);
}

/** \brief Closes a file opened with Open. \param handle  Its handle. */
// 0x833C01C0
void Close(int handle)
{
    _close(handle);
}

/** \brief Reads up to count bytes of a file into p. \return The number of bytes read. */
// 0x833C01C8
unsigned int Read(int handle, void *p, unsigned int count)
{
    return static_cast<unsigned int>(_read(handle, p, count));
}

/** \brief Writes count bytes from p to a file. \return The number of bytes written. */
// 0x833C01D0
#line 83
unsigned int Write(int handle, const void *p, unsigned int count)
{
    return static_cast<unsigned int>(_write(handle, p, count));
}

/** \brief Prints a string to the debugger output. \param s  The string. */
// 0x833C01D8
#line 89
void PrintDebugString(const char *s)
{
    OutputDebugString(s);
}

/** \brief Breaks into the debugger. */
// 0x833C01E0
void BreakToDebugger()
{
    rwBREAK();
}

} // namespace host
} // namespace debug
} // namespace core
} // namespace rw
