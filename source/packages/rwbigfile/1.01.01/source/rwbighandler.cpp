// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Implements rw::core::BigHandler: the "big:" file system device that opens the member files of
/// the registered bigfiles and reads them (decompressing Refpack data) through the parent file.

#include "rw/core/bigfile/handler.h"
#include "eabase/eabase.h"      // uint32_t (an assert spells its expression with it, line 672)
#include "eaassert/eaassert.h"
#if defined(EA_PLATFORM_XENON)
#include "endian/big/endian.h"
#else
#include "endian/endian.h"      // the host's byte order (big/ or little/endian.h)
#endif
#include "rw/core/codec/refpack.h"
#include "rw/core/filesys/async.h"
#include "rw/core/filesys/directory.h"
#include "rw/core/filesys/scatterload.h"    // ScatterLoad::OVERALLOCATION_SIZE, GetLocation
#include "rw/core/stdc/string.h"
// AlignAddrUp and Min<T> come from the rwstdc version rwbigfile was built with (1.03.00-beta);
// the include roots find rwstdc 1.02.00's rw/core/stdc/util.h first.
#include "../../../rwstdc/1.03.00-beta/include/rw/core/stdc/util.h"

#include <stdio.h>      // sprintf
#include <stdlib.h>     // qsort
#include <string.h>     // strncmp, strchr, strncpy, strcmp, strlen

// Recommended read buffer alignment on this platform (later rwfilesystem versions define it in
// rw/core/filesys/manager.h).
#define RW_CORE_FILESYS_READ_BUFFER_ALIGNMENT 4

namespace rw {
namespace core {

// signature check for open handles
const int OPENFILESIGNATURE = static_cast<int>(EA::Endian::make_id32('O', 'P', 'E', 'N'));

// 0x833D4E48
BigHandler::BigFileStruct::BigFileStruct(filesys::Handle *handle, void *_header, char *_name, unsigned __int64 loc, unsigned __int64 _ofs)
: next(NULL), hFile(handle), header(_header), mBig(_header, NULL), name(_name),
  location(loc)
{
    headerformat = Big::GetHeaderType(_header);
}

// 0x833D31B0
BigHandler::MemberFileStruct::MemberFileStruct(BigFileStruct *bf, unsigned int _modeflags, unsigned __int64 _baseoffset, unsigned __int64 _length, unsigned __int64 _zLength)
: pBigfile(bf), modeflags(_modeflags), inf(NULL), tmpZbuf(NULL),
  baseoffset(_baseoffset), curroffset(0), length(_length), zLength(_zLength)
{
    signature = OPENFILESIGNATURE;
}

// 0x833D31E8
void BigHandler::BigFileList::PushTail(BigFileStruct *node)
{
    BigFileStruct *ls = tail;
    node->next = 0;
    tail = node;
    ++nNodes;

    if (ls == 0)
        head = node;
    else
        ls->next = node;
}

// 0x833D3220
bool BigHandler::BigFileList::Remove(BigFileStruct *node)
{
    bool foundit = false;

    if (node == head)
    {
        foundit = true;
        --nNodes;
        if (node == tail)
            tail = head = NULL;
        else
            head = static_cast<BigFileStruct *>(node->next);
    }
    else if (head != 0) // ensure there's at least one member in the list
    {
        BigFileStruct *prev = head;
        while (prev->next && prev->next != node)
            prev = static_cast<BigFileStruct *>(prev->next);

        if (prev->next && prev->next == node)
        {
            foundit = true;
            --nNodes;
            prev->next = node->next;
            if (node == tail)
                tail = prev;
        }
    }

    if (foundit)
    {
        node->next = 0;
    }

    return foundit;
}

/// \brief Construct a BigHandler object
///
/// After the object is created, register it with the library so it can be
/// used just any other physical devices with
/// rw::core::filesys::Manager::RegisterDevice.  The device's name is "big:".
///
/// Before any files can be opened with device, any files on this device,
/// use the AddArchiveFromFile method to add one or more bigfiles to the
/// device.
///
/// \param allocator Allocator object to be used for this class' allocations
/// and deallocations.
/// \sa ~BigHandler, AddArchiveFromFile, RemoveArchive
// 0x833D32F0
BigHandler::BigHandler(EA::Allocator::ICoreAllocator *allocator)
: filesys::DeviceDriver("big:"), mAllocator(allocator)
{
}

/// \brief Destroy a BigHandler object.
///
/// This function releases any resources allocated by the object.
///
/// Before destroying the object, all open subfiles should be closed
/// and all added bigfiles should be removed with RemoveArchive.  Also,
/// the bigfile device should be unregistered with the library so the
/// library can throw a helpful error message if the big: device is
/// referenced after it's been destroyed.
///
/// \sa BigHandler, AddArchiveFromFile, RemoveArchive
// 0x833D3358
BigHandler::~BigHandler()
{
    // every archive must have been removed (RemoveArchive) by now
    EA_ASSERT_MSG(mBigfileList.GetCount() == 0, "Remove all open archive files first.");
}

/// \brief Adds a bigfile archive to the search list
///
/// The header (the alternate .bh header with ADDFLAG_USE_ALTERNATE_HEADER, if
/// it exists) is read into memory, where it stays until RemoveArchive; the
/// member files are then read through the bigfile's own handle.
///
///
/// Adds the given bigfile to the list of searchable bigfiles.  The new bigfile
/// is added to the tail of the search list.
///
/// \param filename name of bigfile to add to the list
/// \param flags 0 or a combination of some of the AddOption flags
/// \return On success, a handle to the new archive is returned.  Use this
/// handle to remove the archive from the list when it is no longer needed.
/// If there was an error (such as file not found, unrecognized bigfile type),
/// NULL is returned.
///
/// \sa RemoveArchive
// 0x833D4F08
void *BigHandler::AddArchiveFromFile(const char *filename, unsigned int flags)
{
    const unsigned int DEFAULT_MAX_BIGFILE_HEADERSIZE = 16;    // sizeof(BigFileHeader): type, len, num, hlen
    char stackHeaderBuffer[DEFAULT_MAX_BIGFILE_HEADERSIZE + RW_CORE_FILESYS_READ_BUFFER_ALIGNMENT];
    filesys::AsyncOp fileOp;

    char headerName[256];
    stdc::StringCopy(headerName, filename);

    // substitute the extention with ".bh" if the caller is using an
    // alternate header.
    if ((flags & ADDFLAG_USE_ALTERNATE_HEADER) == ADDFLAG_USE_ALTERNATE_HEADER)
    {
        stdc::StringCopy(stdc::FindLastCharInString(headerName, '.'), ".bh");
    }

    fileOp.Open(headerName, filesys::AsyncOp::FOPEN_READONLY, NULL, NULL, 0);
    filesys::Handle *handle = fileOp.GetResultHandle();

    if ((handle == NULL) &&
        ((flags & ADDFLAG_USE_ALTERNATE_HEADER) == ADDFLAG_USE_ALTERNATE_HEADER))
    {
        // the alternate header file was not found.  Fall back on the
        // actual file
        stdc::StringCopy(headerName, filename);

        fileOp.Open(filename, filesys::AsyncOp::FOPEN_READONLY, NULL, NULL, 0);
        handle = fileOp.GetResultHandle();
    }

    if (handle == NULL)
    {
        return NULL;
    }

    void *alignedStackHeaderBuffer = stdc::AlignAddrUp(stackHeaderBuffer, RW_CORE_FILESYS_READ_BUFFER_ALIGNMENT);

    // read the first 16 bytes to get the size of the header.  GetHeaderSize
    // returns 0 if this is not a recognized bigfile format...
    fileOp.Read(handle, alignedStackHeaderBuffer, 0, DEFAULT_MAX_BIGFILE_HEADERSIZE, NULL, NULL, 0);
    unsigned int nread = static_cast<unsigned int>(fileOp.GetResultSize());

    EA_ASSERT_FORMATTED(nread == DEFAULT_MAX_BIGFILE_HEADERSIZE, ("Bigfile header must be at least 16 bytes"));

    unsigned int headerSize = Big::GetHeaderSize(alignedStackHeaderBuffer);

    // ... but we'll check anyway and return failure
    // if the file type is not recognized.
    if (headerSize == 0)
    {
        fileOp.Close(handle, NULL, NULL, 0);
        fileOp.Wait();
        return NULL;
    }

    // allocate memory for the header
    char allocNameString[512];
    sprintf(allocNameString, "rw::core::BigHandler::AddArchiveFromFile (%s)", filename);

    void *header = mAllocator->Alloc(headerSize, allocNameString,
        EA::Allocator::MEM_TEMP, RW_CORE_FILESYS_READ_BUFFER_ALIGNMENT, 0);
    EA_ASSERT(header != NULL);

    // copy the previously-read data into the header buffer
    stdc::MemCopy(header, alignedStackHeaderBuffer, DEFAULT_MAX_BIGFILE_HEADERSIZE);

    // read the rest of the header into the allocated buffer
    fileOp.Read(handle, static_cast<char *>(header) + DEFAULT_MAX_BIGFILE_HEADERSIZE,
        DEFAULT_MAX_BIGFILE_HEADERSIZE, headerSize - DEFAULT_MAX_BIGFILE_HEADERSIZE, NULL, NULL, 0);
    nread += static_cast<unsigned int>(fileOp.GetResultSize());
    EA_ASSERT_FORMATTED(nread == headerSize, ("incorrect # bytes read"));

    // Copy the name of the bigfile.  We need this for searching,
    // if the user ever wants to look in a specific bigfile for a
    // subfile.
    char *name = static_cast<char *>(mAllocator->Alloc(stdc::StringLength(filename) + 1,
        allocNameString, EA::Allocator::MEM_TEMP));
    EA_ASSERT(name != NULL);

    stdc::StringCopy(name, filename);

    if (stdc::StringCompare(filename, headerName) != 0)
    {
        // if the header came out of an alternate file, close that
        // handle and open the actual bigfile now.
        fileOp.Close(handle, NULL, NULL, 0);
        fileOp.Wait();
        fileOp.Open(filename, filesys::AsyncOp::FOPEN_READONLY, NULL, NULL, 0);
        handle = fileOp.GetResultHandle();
        nread = 0;
    }

    BigFileStruct *pBigHandle = new (mAllocator->Alloc(sizeof(BigFileStruct), "BigFileHandler", EA::Allocator::MEM_TEMP))
        BigFileStruct(handle, header, name, filesys::GetLocation(handle), nread);

    // put this newly-opened bigfile on the list of bigfiles to search when
    // this virtual device is asked to open a file.
    mBigfileList.PushTail(pBigHandle);

    // return the index into the newly-added bigfile (0 is a valid index)
    return static_cast<void *>(pBigHandle);
}

/// \brief Remove an archive from the bigfile search list.
///
/// The archive's header and name are released and its file is closed
/// before it is taken off the list.
///
/// This function removes an archive from the search list.  Before
/// removing the archive, all of its subfiles should be closed.
/// In debug configs, an assert will be thrown if this is not the
/// case.
///
/// \sa AddArchiveFromFile
// 0x833D33E8
void BigHandler::RemoveArchive(void *bighandle)
{
    BigFileStruct *pBigHandle = static_cast<BigFileStruct *>(bighandle);

    // release the header
    mAllocator->Free(pBigHandle->header, 0);

    // close the bigfile
    filesys::AsyncOp fileOp;
    fileOp.Close(pBigHandle->hFile, NULL, NULL, 0);
    fileOp.GetStatus(EA::Thread::kTimeoutNone);

    // take it off the search list
    int ret = mBigfileList.Remove(pBigHandle);
    EA_ASSERT_FORMATTED(ret == 1, ("This bigfile was not found in the active list"));

    // release memory
    mAllocator->Free(pBigHandle->name, 0);

    // clear out the structure data
    stdc::MemClear(pBigHandle, sizeof(BigFileStruct));

    delete pBigHandle;                      // no destructor; BigFileStruct::operator delete frees nothing
    mAllocator->Free(pBigHandle, 0);
}

/// \brief Get the bigfile header from a given archive handle.
///
/// \param archive archive handle you want to get the header for (the
/// return value of AddArchiveFromFile).
/// \return The bigfile header, as AddArchiveFromFile read it.
///
/// This function is really only useful for debugging purposes
/// (say you want to iterate over the bigfile index and print
/// out each member's information).
// 0x833D34F8
void *BigHandler::GetHeader(void *archive)
{
    return static_cast<BigFileStruct *>(archive)->header;
}

/// \brief Scans the registered Hash16 bigfiles for name hashes that collide.
// 0x833D5358
bool BigHandler::Hash16CollisionCheck(unsigned int flags)
{
    bool ret = true;

    BigFileStruct *Itr;

    int totalEntries = 0;

    for (Itr = mBigfileList.GetHead(); Itr != NULL; Itr = Itr->next)
    {
        if (Itr->headerformat == Big::BFTYPE_HASH16)
        {
            totalEntries += Itr->mBig.GetCount();
        }
    }

    unsigned int *entryArray = static_cast<unsigned int *>(mAllocator->Alloc(
        totalEntries * sizeof(unsigned int),
        "rw::core::BigHandler::Hash16CollisionCheck", EA::Allocator::MEM_TEMP));

    unsigned int *currEntry = entryArray;

    for (Itr = mBigfileList.GetHead(); Itr != NULL; Itr = Itr->next)
    {
        if (Itr->headerformat == Big::BFTYPE_HASH16)
        {
            for (int i = 0; i < Itr->mBig.GetCount(); ++i)
            {
                *currEntry++ = Itr->mBig.GetHashValueByIndex(i);
            }
        }
    }

    ::qsort(entryArray, static_cast<size_t>(totalEntries),
        sizeof(unsigned int), uint_cmp);

    unsigned int collisionValue(0);

    for (int i = 1; (i < totalEntries) && ret; ++i)
    {
        if (entryArray[i] == entryArray[i-1])
        {
            // a collision was found.
            collisionValue = entryArray[i];
            ret = false;
        }
    }

    mAllocator->Free(entryArray, 0);

    if (!ret && ((flags & HASH_COLLISION_CHECK_ASSERT) == HASH_COLLISION_CHECK_ASSERT))
    {
        // find the two bigfiles that had a collision (the search stops at the
        // first name with the colliding hash, so bigfile2 stays NULL)
        char *bigfile1 = NULL, *bigfile2 = NULL;

        for ( Itr = mBigfileList.GetHead();
            (Itr != NULL) &&
            (bigfile1 == NULL) &&
            (bigfile2 == NULL);
            Itr = Itr->next)
        {
            if (Itr->headerformat == Big::BFTYPE_HASH16)
            {
                for (int i = 0;
                    (i < Itr->mBig.GetCount()) &&
                    (bigfile1 == NULL) &&
                    (bigfile2 == NULL);
                    ++i)
                {
                    if (Itr->mBig.GetHashValueByIndex(i) == collisionValue)
                    {
                        if (bigfile1 == NULL)
                        {
                            bigfile1 = Itr->name;
                        }
                        else
                        {
                            bigfile2 = Itr->name;
                        }
                    }
                }
            }
        }

        EA_FAIL_FORMATTED(("Collision detected between bigfiles %s and %s (Name hash value 0x%08x)", bigfile1, bigfile2, collisionValue));
    }

    return ret;
}
// 0x833D3500
int BigHandler::uint_cmp(const void *pa, const void *pb)
{
    const unsigned __int64 a = *static_cast<const unsigned int *>(pa);
    const unsigned __int64 b = *static_cast<const unsigned int *>(pb);

    if (a > b)
        return 1;
    else if (a < b)
        return -1;
    else
        return 0;
}

// ---------------------------------------------------------------------------
// Non-public functions.  These are defined by the abstract DeviceDriver
// base class - see the docs on rw::core::filesys::DeviceDriver for
// information on how that class works.


// Open will search the list of added archives.  If a match is found, the
// Parent file handle is returned via pParentFileHandle.
// 0x833D5AA8
void *BigHandler::Open(const char *name, unsigned int modeflags, filesys::Handle **pParentFileHandle)
{
    unsigned __int64 offset = 0, size = 0, zSize = 0;
    bool searchall;
    char bigfn[256];

    // skip over the device name, if present.
    if (strncmp(name, "big:", 4) == 0)
        name += 4;

    // skip over the first / character.
    if (name[0] == '/' || name[0] == '\\')
        ++name;

    const char *fn = strchr(name, '|');   // locate unqualified portion

    // set up the bigfile search
    // BIG_name is the name of container file to search in
    // (if blank, all active bigfiles are searched)
    char *BIG_name = bigfn;

    // filename is the name of the subfile to search for
    const char *filename = name;

    // if file has a big file qualifier then extract it
    if (fn)
    {
        strncpy(BIG_name, name, fn - name);  // copy target big file's name
        BIG_name[fn - name] = '\0';          // null-terminate it
        filename = fn + 1;                   // select unqualified filename
        searchall = false;
    }
    else
    {
        BIG_name[0] = 0;
        searchall = true;
    }

    BigFileStruct *bf = NULL;
    BigFileStruct *Itr = mBigfileList.GetHead();

    while ((Itr != NULL) && (bf == NULL))
    {
        // Skip over any device name on the loaded bigfile
        char *filenameNoDevice = strchr(Itr->name, ':');
        if (filenameNoDevice == 0)
            filenameNoDevice = Itr->name;
        else
            filenameNoDevice++; // skip over ':'

        if (searchall || !strcmp(filenameNoDevice, BIG_name))
        {
            // either we are searching all big files, or this is the target big file
            if (Itr->headerformat == Big::BFTYPE_HASH16)
            {
                if (Itr->mBig.FindFileByName(filename, &offset, &size, &zSize, NULL))
                {
                    bf = Itr;
                }
            }
            else if (Itr->mBig.LocateEntry(filename, 0, &offset, &size, NULL, NULL))
            {
                bf = Itr;
            }
            else if (!searchall)
            {
                // The name asks for this bigfile, and the file is not in it
                // (only the hash16 search goes on to the other bigfiles,
                // as the original code does).
                return NULL;
            }
        }

        Itr = Itr->next;
    }

    if (bf != 0)
    {
        if (bf->headerformat != Big::BFTYPE_HASH16)
        {
            // read in the first 16 bytes of the target file, so we can
            // tell whether the file is compressed or not.
            char tmpHeaderBuffer[64];
            char *tmpHeaderBuf = static_cast<char *>(stdc::AlignAddrUp(tmpHeaderBuffer, RW_CORE_FILESYS_READ_BUFFER_ALIGNMENT));
            filesys::AsyncOp readOp;
            readOp.Read(bf->hFile, tmpHeaderBuf, offset, 16, NULL, NULL, 0);
            readOp.Wait();

            // Check whether the file is compressed
            codec::RefpackBuf refpack;
            zSize = refpack.GetDecompressedSize(tmpHeaderBuf);

            // if not, the size value returned by LocateEntry above is correct.
            // if so, update the size to be what is reported by GetOriginalSize.
            if (zSize != 0)
            {
                unsigned __int64 smallSize = 0;
                smallSize = size;
                size = zSize;
                zSize = smallSize;
            }
        }
        else
        {
            if (zSize == size)
            {
                // if the file is uncompressed, set zSize back to 0.
                zSize = 0;
            }
        }

        // A file that compresses to more than its original size (as
        // the TOC sizes or the Refpack header tell) cannot be
        // decompressed in place (the compressed data would not fit at the
        // end of the output buffer).
        if ((zSize != 0) && (zSize > size))
        {
            EA_ASSERT_MSG((modeflags & FOPEN_DECOMPRESS_IN_PLACE) != FOPEN_DECOMPRESS_IN_PLACE, ("In-place decompression cannot be used with files that compress to a larger size than the orginal data.\n"));
        }

        // we found a bigfile with the file name in it.
        MemberFileStruct *hSubF = new (mAllocator->Alloc(sizeof(MemberFileStruct),
            "BigFileHandler", EA::Allocator::MEM_TEMP))
            MemberFileStruct(bf, modeflags, offset, size, zSize);

        // This is a virtual device, so tell the library that it has a parent file
        *pParentFileHandle = bf->hFile;

        return reinterpret_cast<void *>(hSubF);
    }

    return NULL;
}
// 0x833D3590
void BigHandler::Close(void *vfh)
{
    MemberFileStruct *sfh = reinterpret_cast<MemberFileStruct *>(vfh);

    EA_ASSERT_FORMATTED(sfh->signature == OPENFILESIGNATURE, ("invalid signature"));

    if (sfh->inf != NULL)
    {
        delete sfh->inf; sfh->inf = NULL;
        mAllocator->Free(sfh->tmpZbuf, 0); sfh->tmpZbuf = NULL;
    }

    mAllocator->Free(sfh, 0);
}


// 0x833D3668
unsigned __int64 BigHandler::Seek(void *vfh, unsigned __int64 offset, int whence, filesys::DeviceDriver *ddParent, void *ddFileHandle)
{
    MemberFileStruct *sfh = reinterpret_cast<MemberFileStruct *>(vfh);
    EA_ASSERT_FORMATTED(sfh->signature == OPENFILESIGNATURE, ("invalid signature"));

    // parent file device driver will have code to
    // detect any seeks that are redundant and ignore them.

    // If we're seeking to the start of the file, or the file isn't compressed, this
    // is OK.
    if ((offset == 0) || (sfh->zLength == 0))
    {
        ddParent->Seek(ddFileHandle, sfh->baseoffset + offset, whence, NULL, NULL);

        // if the inflator object is already created, delete it as
        // we'll be starting a new stream that could have different
        // parameters for the read
        if (sfh->inf != NULL)
        {
            delete sfh->inf; sfh->inf = NULL;
            mAllocator->Free(sfh->tmpZbuf, 0); sfh->tmpZbuf = NULL;
        }

        sfh->curroffset = offset;
    }
    else
    {
        // We aren't going to support seeking on compressed files.
        // Assert that this is a redundant seek.  If not, the user
        // has screwed up, or perhaps wants to be able to perform
        // random seeks on compressed streams, which we are going
        // to disallow, because the performance would be horribly
        // slow
        EA_ASSERT_MSG(sfh->inf != NULL, "Bigfile streamed decompressor has gotten into a bad state.  Contact support");

        EA_ASSERT_MSG(offset == sfh->inf->GetTotalOut(), "This implementation does not support random seeks on compressed files.");

        // do the seek anyway, in case the read pointer got moved somewhere else.
        // In all other cases, this is redundant
        ddParent->Seek(ddFileHandle, sfh->baseoffset + sfh->curroffset,
            whence, NULL, NULL);
    }

    // return offset to the subfile, not the parent file
    return offset;
}

// 0x833D3FE0
unsigned int BigHandler::Read(void *vfh, void *pbuf, unsigned int bufsize, filesys::DeviceDriver *ddParent, void *ddFileHandle)
{
    MemberFileStruct *sfh = reinterpret_cast<MemberFileStruct *>(vfh);

    EA_ASSERT_FORMATTED(sfh->signature == OPENFILESIGNATURE, ("invalid signature"));

    unsigned int nread = 0;

    // data is not compressed
    if (sfh->zLength == 0)
    {
        // limit the number of bytes read to the length of the member file
        bufsize = stdc::Min(bufsize, static_cast<unsigned int>(sfh->length - sfh->curroffset));

        nread = ddParent->Read(ddFileHandle, pbuf, bufsize, NULL, NULL);
        sfh->curroffset += nread;
    }
    else
    {
        if (((sfh->modeflags & FOPEN_DECOMPRESS_IN_PLACE) == FOPEN_DECOMPRESS_IN_PLACE) &&
            // The caller wants to use in-place decompression, so lets ensure
            // the buffer is large enough to support that.  The amount of
            // space required is the size of the decompressed file plus
            // OVERALLOCATION_SIZE plus READ_BUFFER_ALIGNMENT
            (bufsize >= sfh->length +
                filesys::ScatterLoad::OVERALLOCATION_SIZE +
                RW_CORE_FILESYS_READ_BUFFER_ALIGNMENT))
        {
            // pZBuf is the location that the physical device will
            // read the compressed data into.  The data should be read to the
            // *end* of the user buffer, aligned down to
            // RW_CORE_FILESYS_READ_BUFFER_ALIGNMENT bytes; the rest of the
            // margin is the overlap the in-place decompression needs.
            void *pZBuf = static_cast<unsigned char *>(pbuf) +
                ((bufsize - sfh->zLength) & ~(RW_CORE_FILESYS_READ_BUFFER_ALIGNMENT-1));

            // now read the data from the physical
            // device to the *end* of the user buffer
            nread = ddParent->Read(ddFileHandle, pZBuf, static_cast<unsigned int>(sfh->zLength), NULL, NULL);
            sfh->curroffset += nread;

            // the return value should equal the size of the compressed
            // member file
            //
            EA_ASSERT_FORMATTED(nread == static_cast<uint32_t>(sfh->zLength), ("incorrect number of bytes read"));

            // Now decompress the data to the start of the buffer
            codec::RefpackBuf refpackBuf;

            // validate that the data will decompress to the same size
            // that the TOC said it would (refpackBuf reads the decompressed
            // size from the first bytes of the compressed data).
            EA_ASSERT_MSG(refpackBuf.GetDecompressedSize(pZBuf) == sfh->length, "Possible TOC corruption - TOC uncompressed size doesn't match file's actual size");

            nread = refpackBuf.Decompress(pbuf, pZBuf);
        }
        else
        {
            // Streamed decompression: the compressed data is read into a
            // temporary buffer, Z_TEMP_BUF_SIZE bytes at a time, and fed to
            // a RefpackInflate kept with the open file.
            unsigned __int64 Z_TEMP_BUF_SIZE = (32*1024);

            if (bufsize >= sfh->length)
            {
                // If the user's buffer is big enough to hold all the
                // output data, allocate a temp buffer that's large enough
                // to hold all the compressed input data.  Note that if you
                // don't do this, and you're using the refpack decompressor,
                // the data won't decompress properly because the decompressor
                // will use an invalid optimization path where it assumes all
                // the input data is also available.  By making this buffer
                // large enough to hold all the input data, that problem goes
                // away.  Use refpack's in-place decompression if this blows
                // your heap budget.
                Z_TEMP_BUF_SIZE = (sfh->zLength + 2048-1) & ~(2048-1);
            }

            if (sfh->inf == NULL)
            {
                sfh->inf = new codec::RefpackInflate(mAllocator);
                sfh->tmpZbuf = mAllocator->Alloc(static_cast<unsigned int>(Z_TEMP_BUF_SIZE),
                    "rw::core::BigHandler::temp Z buf", EA::Allocator::MEM_TEMP,
                    RW_CORE_FILESYS_READ_BUFFER_ALIGNMENT, 0);
            }

            codec::ICodec::Status status = codec::ICodec::STREAM_OK;
            unsigned int prevTotalOut = static_cast<unsigned int>(sfh->inf->GetTotalOut());

            EA_ASSERT_MSG(sfh->inf->GetOutputBytesAvailable() == 0, "Internal error in decompressor.  Contact support");

            sfh->inf->SetOutputBuffer(pbuf, bufsize);

            while ((status == codec::ICodec::STREAM_OK) &&
                (sfh->inf->GetOutputBytesAvailable() != 0))
            {
                // check to see whether we need to feed more data into the decompressor
                // We might have some left over from a previous iteration
                if (sfh->inf->GetInputBytesAvailable() == 0)
                {
                    // need some more source data.  limit the number of bytes
                    // read to the length of the member file
                    unsigned __int64 nBytesToRead = stdc::Min(
                        sfh->zLength - sfh->curroffset, Z_TEMP_BUF_SIZE);

                    // if no more data could be read, we're done (Exec then
                    // finishes with the input it still has).

                    if (nBytesToRead > 0)
                    {
                        nread = ddParent->Read(ddFileHandle, sfh->tmpZbuf, static_cast<unsigned int>(nBytesToRead), NULL, NULL);
                        sfh->curroffset += nread;

                        EA_ASSERT_MSG(nread == nBytesToRead, "Incorrect number of bytes were read");

                        sfh->inf->SetInputBuffer(sfh->tmpZbuf, static_cast<unsigned int>(nBytesToRead));
                    }
                }

                status = sfh->inf->Exec(0);
            }

            nread = static_cast<unsigned int>(sfh->inf->GetTotalOut()) - prevTotalOut;
        }
    }

    return nread;
}
// 0x833D3850
unsigned __int64 BigHandler::GetSize(void *vfh)
{
    MemberFileStruct *sfh = reinterpret_cast<MemberFileStruct *>(vfh);

    EA_ASSERT_FORMATTED(sfh->signature == OPENFILESIGNATURE, ("invalid signature"));
    return sfh->length;
}

// 0x833D38D0
unsigned __int64 BigHandler::QueryLocation(void *vfh)
{
    MemberFileStruct *sfh = reinterpret_cast<MemberFileStruct *>(vfh);

    EA_ASSERT_FORMATTED(sfh->signature == OPENFILESIGNATURE, ("invalid signature"));
    return sfh->pBigfile->location + sfh->baseoffset;
}

// 0x833D43F0
void *BigHandler::FindBegin(const char *pattern, filesys::DeviceDriver::FindData *findData)
{
    // Process the pattern, we don't want the initial device on it
    const char *patternPtr = strchr(pattern, ':');
    if( patternPtr == NULL )
    {
        // no device specifier, use whole pattern then
        patternPtr = pattern;
    }
    else
    {
        // Skip the :
        ++patternPtr;

        // Also skip initial \, so that big:\*.txt just
        // resolves to *.txt as our pattern matcher expects
        if( *patternPtr == '\\' || *patternPtr == '/' )
            ++patternPtr;
    }

    // Allocate a new findhandle structure
    FindStruct *bfh = new (mAllocator->Alloc(sizeof(FindStruct),
        "BigHandler::FindStruct", EA::Allocator::MEM_TEMP))
        FindStruct(patternPtr, mBigfileList.GetHead());

    bool bResult = FindNext(bfh, findData);
    if( !bResult )
    {
        // Didn't even find a first file, just FindEnd and clean up
        FindEnd(bfh);
        return NULL;
    }

    return bfh;
}


// 0x833D56C0
bool BigHandler::FindNext(void *hFind, filesys::DeviceDriver::FindData *findData)
{
    EA_ASSERT_MSG( hFind != NULL, "Find handle is NULL");
    EA_ASSERT_MSG( findData != NULL, "Internal error - findData is NULL");

    FindStruct *bfh = reinterpret_cast<FindStruct*>(hFind);

    if( bfh->pBigFile == NULL )
    {
        // no next file
        return false;
    }

    for (;;)
    {
        // Move the currentfile index on (hash16 bigfiles have no names
        // to match, they are skipped)
        while( ( ++bfh->fileIndex >= bfh->pBigFile->mBig.GetCount() ) ||
               ( bfh->pBigFile->headerformat == Big::BFTYPE_HASH16 ) )
        {
            // Move to the next big file in our list
            bfh->pBigFile = bfh->pBigFile->next;
            if( bfh->pBigFile == NULL )
            {
                // No more big files to search
                return false;
            }

            // reset the index values to
            bfh->fileIndex = -1;
            bfh->tocIdx = 0;
            bfh->tocPtr = NULL;
        }

        unsigned __int64 entrySize;
        char filename[256];

        stdc::StringCopy(filename, bfh->pBigFile->mBig.LocateEntry(
            NULL, bfh->fileIndex, NULL, &entrySize, &bfh->tocPtr, &bfh->tocIdx));

        CleanPath(filename);

        if( SearchStringMatches(filename, bfh->Pattern) )
        {
            // we just need the filename portion
            const char *pFile = filename + strlen(filename);
            while( pFile > filename && ( *(pFile-1)!='\\' && *(pFile-1)!='/' ) )
            {
                --pFile;
            }

            stdc::StringCopy(findData->mName, pFile);
            findData->mFlags = filesys::DirectoryEntry::FLAG_READONLY;
            findData->mSize = entrySize;
            return true;
        }
    }
}

// 0x833D3960
bool BigHandler::FindEnd(void *hFind)
{
    if( hFind != NULL )
    {
        FindStruct *bfh = reinterpret_cast<FindStruct*>(hFind);

        // Destruct ( it was inplace newed )
        bfh->~FindStruct();
        mAllocator->Free(bfh, 0);
        return true;
    }

    return false;
}

// - convert all backslashes to forward slashes
// - ensure the path doesn't end with a directory separator
// 0x833D39B8
void BigHandler::CleanPath( char *path )
{
    char *c = path;

    // convert any backslashes to forward slashes
    while( *c )
    {
        if( *c == '\\' )
            *c = '/';
        ++c;
    }

    // remove trailing dirsep
    while( (c > path) && (*(c-1)=='/') )
    {
        --c;
    }

    // NULL-terminate the path
    *c = 0;
}
/// \brief Matches s against a pattern of characters, '?' (any one) and '*' (any run).
// 0x833D3A18
bool BigHandler::SearchStringMatches(const char *s, const char *pattern)
{
    if(strlen(s) == 0)
    {
        if (strlen(pattern) == 0)
        {
            return true;
        }
        return false;
    }
    if (strlen(pattern) == 0)
    {
        return false;
    }
    const char *c1 = s;
    const char *c2 = pattern;
    while ((*c1 == *c2) || (*c2 == '?') || (*c2 == '*'))
    {
        if ((*c1 == *c2) || (*c2 == '?'))
        {
            ++c1;
            ++c2;
        }
        else if (*c2 == '*')
        {
            ++c2;
            if (*c2 == 0)
            {
                return true;
            }
            while (*c1 != 0)
            {
                if (SearchStringMatches(c1, c2))
                {
                    return true;
                }
                ++c1;
            }
        }
        if (*c1 == 0)
        {
            if (*c2 == 0)
            {
                return true;
            }
            return false;
        }
        if (*c2 == 0)
        {
            return false;
        }
    }

    return false;
}

// 0x833D3B90
BigHandler::FindStruct::FindStruct(const char *pattern, BigFileStruct *bigFile)
: pBigFile(bigFile), fileIndex(-1), tocIdx(0), tocPtr(NULL)
{
    stdc::StringCopy(Pattern, pattern);
    CleanPath(Pattern);
}

} // namespace core
} // namespace rw
