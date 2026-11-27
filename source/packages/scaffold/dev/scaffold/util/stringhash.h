// (c) Electronic Arts. All Rights Reserved.

/// \file
/// stringhash32 and stringhash64: 32-bit and 64-bit hashes of strings and memory blocks.

#ifndef SCAFFOLD_UTIL_STRINGHASH_H
#define SCAFFOLD_UTIL_STRINGHASH_H

#if defined _MSC_VER
    #pragma once
#endif

unsigned int stringhash32(const char *k);

unsigned int stringhash32(const void *k, unsigned int bytes);

unsigned int stringhash32(const void *k, unsigned int bytes, unsigned int seed);

unsigned __int64 stringhash64(const char *k);

unsigned __int64 stringhash64(const void *k, unsigned int bytes);

unsigned __int64 stringhash64(const void *k, unsigned int bytes, unsigned __int64 seed);

// 0x837784E0
inline unsigned int stringhash(const char *k)
{
    return stringhash32(k);
}

#endif // SCAFFOLD_UTIL_STRINGHASH_H
