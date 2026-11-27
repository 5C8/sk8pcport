// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Header file for hashing support: 32- and 64-bit FNV-1 hashes of integers, buffers and strings.

#ifndef RW_CORE_HASH_HASH_H
#define RW_CORE_HASH_HASH_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {

/**
Initial hash value for 32 bit unsigned int hashing function
*/
extern const unsigned int RWHASH32_INIT;

/**
Initial hash value for 64 bit unsigned int hashing function
*/
extern const unsigned __int64 RWHASH64_INIT;

unsigned int RwHash32UInt32(unsigned int integer, unsigned int hashValue);

unsigned int RwHash32Buffer(const unsigned char *buffer, unsigned int length, unsigned int hashValue);

unsigned int RwHash32String(const char *str, unsigned int hashValue);

unsigned __int64 RwHash64Buffer(const unsigned char *buffer, unsigned int length, unsigned __int64 hashValue);

unsigned __int64 RwHash64String(const char *str, unsigned __int64 hashValue);

} // namespace rw

#endif // RW_CORE_HASH_HASH_H
