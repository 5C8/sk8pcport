// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The hooks Path takes from the platform ("real") side: the abort, debug print, memory allocation and
/// free function types, and PathToICoreAllocator, which supplies the memory hooks from an EA
/// ICoreAllocator (PATH_setcoreallocator).
///
/// Recreated (misc28): the PDB module file list of Path's bulk build names include/path/pathtoreal.h (no
/// other module includes it), but the generator never wrote it, and this PDB has no type source-line
/// records. Its contents are a reconstruction: the PDB's PATHAbortMsgFunc, PATHDebugPrintFunc,
/// PATHMemAllocFunc and PATHMemFreeFunc typedefs, which no other header holds and whose signatures are
/// those of IPathToReal's message hooks and of Path::memalloc / memfree, and the allocator glue that only
/// the library itself uses.

#ifndef PATH_PATHTOREAL_H
#define PATH_PATHTOREAL_H

#if defined _MSC_VER
    #pragma once
#endif

namespace EA {
namespace Allocator {

class ICoreAllocator;

} // namespace Allocator
} // namespace EA

/// Abort message function (IPathToReal::SetAbortMessageFunc).
typedef void (*PATHAbortMsgFunc)(const char *, ...);

/// Debug and log print function (IPathToReal::SetDebugPrintFunc, SetLogPrintFunc).
typedef int (*PATHDebugPrintFunc)(const char *, ...);

/// Path's memory allocation function (Path::memalloc).
typedef void *(*PATHMemAllocFunc)(int);

/// Path's memory free function (Path::memfree).
typedef void (*PATHMemFreeFunc)(void *);

/// Memory interface of the Path library onto an EA ICoreAllocator (memimp): Alloc and Free use it, and Alloc aborts
/// with a message while no allocator is assigned.
class PathToICoreAllocator
{
public:
    static EA::Allocator::ICoreAllocator *memimp;
    static unsigned int memimpflags;

    static void *Alloc(int size);

    static void Free(void *pmem);
};

#endif // PATH_PATHTOREAL_H
