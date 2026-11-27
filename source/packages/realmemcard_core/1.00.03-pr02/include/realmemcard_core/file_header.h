// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcCore::FileHeader: the header of a memory card file.

#ifndef REALMEMCARD_CORE_FILE_HEADER_H
#define REALMEMCARD_CORE_FILE_HEADER_H

#if defined _MSC_VER
    #pragma once
#endif

namespace RealmcCore {

/// Header the memory card library writes in front of each saved file: format version, sizes and signatures of the
/// user's header and body, and the header's own signature.
struct FileHeader
{
    unsigned int mFileHeaderVersion;
    unsigned int mFileSize;
    unsigned int mUserHeaderSize;
    unsigned int mUserBodySize;
    unsigned int mUserHeaderSignature;
    unsigned int mUserBodySignature;
    unsigned int mFileHeaderSignature;

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    static void *operator new[](unsigned int, void *);

    static void *operator new[](unsigned int);

    static void operator delete[](void *, void *);

    static void operator delete[](void *, unsigned int);

    // 0x83A5C730
    FileHeader()
    {
        // Stored in Clear's order, not the members' (no initializer list).
        Clear();
    }

    // 0x83A5C510
    void Clear()
    {
        mFileHeaderVersion = 0;
        mUserHeaderSize = 0;
        mUserBodySize = 0;
        mFileSize = 0;
        mUserHeaderSignature = 0;
        mUserBodySignature = 0;
        mFileHeaderSignature = 0;
    }

    // 0x83A5D860
    void Init(unsigned int userHeaderSize, unsigned int userBodySize, unsigned int fileSize, unsigned int userHeaderSignature, unsigned int userBodySignature)
    {
        mFileHeaderVersion = 0x4D433032; // 'MC02'
        mUserHeaderSize = userHeaderSize;
        mUserBodySize = userBodySize;
        mFileSize = fileSize;
        mUserHeaderSignature = userHeaderSignature;
        mUserBodySignature = userBodySignature;
        mFileHeaderSignature = 0;
    }
};

} // namespace RealmcCore

#endif // REALMEMCARD_CORE_FILE_HEADER_H
