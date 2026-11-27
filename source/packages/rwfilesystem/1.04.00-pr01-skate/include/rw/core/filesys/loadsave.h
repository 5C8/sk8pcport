// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Synchronous file system helpers: save a memory block to a file, delete and move (rename) files.

#ifndef RW_CORE_FILESYS_LOADSAVE_H
#define RW_CORE_FILESYS_LOADSAVE_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace core {
namespace filesys {

bool Move(const char *currentName, const char *newName);

bool Delete(const char *filePath);

void Save(const char *filePath, const void *addr, unsigned __int64 bytes);

} // namespace filesys
} // namespace core
} // namespace rw

#endif // RW_CORE_FILESYS_LOADSAVE_H
