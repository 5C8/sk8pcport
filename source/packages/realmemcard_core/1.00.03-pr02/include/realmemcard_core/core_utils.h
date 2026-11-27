// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcCore utilities: the CRC-32 the memory-card files are signed with.
/// The library shipped without debug info: this header was rebuilt from the binary (unmangled C names) and the
/// Skate 2 PDB (parameter types and names).

#ifndef REALMEMCARD_CORE_CORE_UTILS_H
#define REALMEMCARD_CORE_CORE_UTILS_H

#if defined _MSC_VER
    #pragma once
#endif

#ifdef __cplusplus
extern "C" {
#endif

unsigned int Crc32(const void *buf, unsigned int bufsize);

unsigned int AppendCrc32(unsigned int result, const void *buf, unsigned int bufsize);

#ifdef __cplusplus
}
#endif

#endif // REALMEMCARD_CORE_CORE_UTILS_H
