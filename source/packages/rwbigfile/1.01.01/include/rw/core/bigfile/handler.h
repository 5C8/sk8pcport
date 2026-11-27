// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::core::BigHandler: the file system device driver that serves the member files of registered
/// bigfiles (.big archives) as ordinary files.

#ifndef RW_CORE_BIGFILE_HANDLER_H
#define RW_CORE_BIGFILE_HANDLER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "coreallocator/icoreallocator.h"
#include "rw/core/filesys/device.h"

// rw::core::Big.

#include "rw/core/bigfile/bigfile.h"

namespace rw {
namespace core {

// forward-declare externally-referenced class
// so we don't need to include the header
namespace codec {
    class ICodec;
}

/**
  \brief This class implements a file system handler for Bigfiles.

  After the object has been registered with the file library, use
  BigHandler::AddArchiveFromFile to register one or more bigfiles with
  the device.  Files inside bigfiles can then be loaded as if they
  were on the normal file system.

  This class supports directory searches, but if you use that
  feature, the name strings must be available, otherwise no patterns
  will match.
*/
class BigHandler : public filesys::DeviceDriver
{
public:
    BigHandler(EA::Allocator::ICoreAllocator *allocator);

    virtual ~BigHandler();

    /// Flags for AddArchiveFromFile.
    enum AddOption
    {
        /// Use an alternate header instead of the one included in
        /// the bigfile.  The name should be "<bigfile>.bh".  If
        /// the alternate header is not available, the header inside
        /// the main bigfile will be used as a fallback.
        ADDFLAG_USE_ALTERNATE_HEADER = 0x01,
    };

    /// Flags for Open.
    enum OpenFlags
    {
        /// Use in-place decompression, if the output buffer is large
        /// enough.  This feature avoids the need for a temporary buffer
        /// to hold the compressed data.  Instead, the compressed data
        /// is read into the tail end of the output buffer, and
        /// decompressed to the start.  Requires that the buffer be a
        /// few bytes larger than the decompressed file size.  If this
        /// flag is not specified, or the buffer is not large enough to
        /// hold the file, the decompression will be done via streaming,
        /// which is not as fast and requires temporary buffers.
        FOPEN_DECOMPRESS_IN_PLACE = 0x10000,
    };

    void *AddArchiveFromFile(const char *filename, unsigned int flags = 0);

    void RemoveArchive(void *bighandle);

    void *GetHeader(void *archive);

    /// \brief Pass this flag if you want the Hash16CollisionCheck to
    /// throw an assert if it detects any collisions.
    static const unsigned int HASH_COLLISION_CHECK_ASSERT = 0x01;

    /*! \brief Scan any registered bigfiles that have Hash16
        headers looking for any collisions.

        This function is NOT thread-safe.  Do not call it from more
        than one thread at the same time.

        \param flags - 0 or HASH_COLLISION_CHECK_ASSERT if you want
        the function to throw an assert if a collision is found.
        \return true - No collisions found.  false - one or more
        names collided
    */
    bool Hash16CollisionCheck(unsigned int flags = 0);

    static int uint_cmp(const void *pa, const void *pb);

private:
    // Device Driver implementation functions
    virtual void *Open(const char *name, unsigned int modeflags, filesys::Handle **pParentFileHandle);
    virtual void Close(void *vfh);
    virtual unsigned int Read(void *vfh, void *pbuf, unsigned int bufsize, filesys::DeviceDriver *ddParent, void *ddFileHandle);
    virtual unsigned __int64 Seek(void *vfh, unsigned __int64 offset, int whence, filesys::DeviceDriver *ddParent, void *ddFileHandle);
    virtual unsigned __int64 GetSize(void *vfh);
    virtual unsigned __int64 QueryLocation(void *vfh);
    virtual void *FindBegin(const char *pattern, filesys::DeviceDriver::FindData *findData);
    virtual bool FindNext(void *hFind, filesys::DeviceDriver::FindData *findData);
    virtual bool FindEnd(void *hFind);

    // supporting functions, not part of the driver API.
    static void CleanPath(char *path);
    static bool SearchStringMatches(const char *s, const char *pattern);

    // brief Class implementation functions
    class BigFileStruct
    {
    public:
        BigFileStruct(filesys::Handle *handle, void *_header,
                      char *_name, unsigned __int64 loc, unsigned __int64 _ofs);

        static void *operator new(unsigned int /*size*/, void *p) { return p; }  // 0x833D30D0: placement new
        static void operator delete(void * /*ptr*/) {}    // 0x833D30D8: delete operator does NOT free the memory

        BigFileStruct *next;                // next bigfile in the chain
        filesys::Handle *hFile;             // physical file handle
        void *header;                       // bigfile header
        Big mBig;
        char *name;                         // name of container file
        unsigned __int64 location;          // physical location of the file on the device
        int headerformat;                   // header format
    };

    // subfile structure
    class MemberFileStruct
    {
    public:
        MemberFileStruct(BigFileStruct *bf, unsigned int _modeflags, unsigned __int64 _baseoffset, unsigned __int64 _length, unsigned __int64 _zLength);
        static void *operator new(unsigned int /*size*/, void *p) { return p; }  // 0x833D30E0
        static void operator delete(void *) {}

        BigFileStruct *pBigfile;            // pointer to container bigfile
        int signature;                      // debug signature check
        unsigned int modeflags;             // open mode flags
        codec::ICodec *inf;                 // for streamed codecs, this is the decompressor.
        void *tmpZbuf;                      // for streamed codecs, this buffer holds the compressed data
        unsigned __int64 baseoffset;        // offset to start of member data
        unsigned __int64 curroffset;        // current file offset from beginning of subfile.
                                            // If the file is compressed, this is number of
                                            // bytes read from the disk, it is not the
                                            // number bytes that have been decompressed.
        unsigned __int64 length;            // size of member file
        unsigned __int64 zLength;           // compressed size of member file; 0 = uncompressed
    };

    class BigFileList
    {
    public:
        BigFileList() : head(NULL), tail(NULL), nNodes(0) {}               // 0x833D30E8

        BigFileStruct *GetHead() const { return head; }                     // 0x833D3100
        unsigned int GetCount() const { return nNodes; }                    // 0x833D3108
        void PushTail(BigFileStruct *node);
        bool Remove(BigFileStruct *node);

    private:
        BigFileStruct *head;
        BigFileStruct *tail;
        unsigned int nNodes;
    };

    struct FindStruct
    {
        FindStruct(const char *pattern, BigFileStruct *bigFile);

        static void *operator new(unsigned int /*size*/, void *p) { return p; }  // 0x833D3110

        // bigfile containing a match for the given pattern
        BigFileStruct *pBigFile;

        // last match in the current bigfile; GetNextFile starts looking at one
        // past this location the next time it's called.
        int fileIndex;

        // last LocateEntry index values
        int tocIdx;
        void *tocPtr;

        // pattern to match, passed to OpenDirectory by caller
        char Pattern[256];
    };

    BigFileList mBigfileList;           // list of registered bigfiles
    EA::Allocator::ICoreAllocator *mAllocator;
};

} // namespace core
} // namespace rw

#endif // RW_CORE_BIGFILE_HANDLER_H
