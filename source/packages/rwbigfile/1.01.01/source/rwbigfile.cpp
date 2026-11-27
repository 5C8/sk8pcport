// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Implements rw::core::Big: finds the member files of a bigfile in memory from its table of
/// contents (glump BIGn and legacy 24-bit headers by name or index, bighead hash16 headers by the
/// hash of the name).

#include "rw/core/bigfile/bigfile.h"

#include "eaassert/eaassert.h"
#if defined(EA_PLATFORM_XENON)
#include "endian/big/endian.h"
#else
#include "endian/endian.h"      // the host's byte order (big/ or little/endian.h)
#endif
#include "rw/core/stdc/string.h"    // stdc::StringNoCaseCompare

#include <string.h>                 // strlen, strcpy

// Layout: the functions and assertions below sit on the lines of the original source (the PDB's
// line numbers), so that the __LINE__ each EA_ASSERT, EA_ASSERT_FORMATTED and EA_FAIL_MSG passes
// to the failure callback is the binary's (125, 132, 274, 400-401, 475-477, 507-509).
// Adding or removing a line above an assertion moves it: keep the line count, and check the
// layout with _tests/refs15_lines.py and _tests/refs15_bigfile_lines.txt (function braces and
// assertion lines against the PDB).

namespace rw {
namespace core {

#ifndef MAKEID
#define MAKEID(a,b,c,d) (((static_cast<int>(a))<<24)|((static_cast<int>(b))<<16)|((static_cast<int>(c))<<8)|static_cast<int>(d))
#endif

// Big file ID's for new and old formats.
#define BIGHEAD_HASH16ID MAKEID('V','i','v','4')    // Bighead Hash16 (32-bit)
#define BIGNID  MAKEID('B','I','G','0')             // BigFile 8, 16, 24, 32, 40-bit
#define BIG24ID 0xc0fb                              // legacy 24-bit

// Old and new big file formats. Big file header is followed by a
// table of contents entry for each file in the big file.
// Note that all fields are stored in Big-endian format, so this
// must be taken into consideration whenever anything is read from
// the bigfile data (the Xbox 360 is big-endian: they are read as is).
//
// The glump formats (BFTYPE_N, BFTYPE_24) have variable-length entries: an offset and a length
// of 2 to 5 bytes each, then the null-terminated name of the file. glump may end the header with
// 8 bytes of debug info (a letter and the three digits of its version: GetDebugInfo).
//
// The bighead hash16 format (BFTYPE_HASH16) has fixed-size entries (BIGENTRYHASH16) that keep a
// hash of the name instead of the name, and a compressed and an uncompressed size: its files are
// found with FindFileByName, FindFileByHash and FindFileByIndex.

/**
  \brief 16-byte hashed name format, created by the bighead tool with the -hash16 flag: one table
         of contents entry of a BFTYPE_HASH16 bigfile.
*/
struct BIGENTRYHASH16
{
    unsigned int offset;    ///< Offset from the start of the bigfile.
    unsigned int zSize;     ///< Compressed file size (the size of the stored data).
    unsigned int size;      ///< Uncompressed size (if 0, the file is not compressed).
    unsigned int nameHash;  ///< 32-bit DJB2 hash of the input name (GetDJB2HashBigEndian).
};

/**
  \brief Header of the BFTYPE_N and BFTYPE_HASH16 formats; the table of contents follows it.
*/
struct BigFileHeader
{
    unsigned int type;  ///< BIGNID (N=2,3,4,5 or 'F') for a big file, BIGHEAD_HASH16ID for bighead.
    unsigned int len;   ///< Length of the file in bytes.
    unsigned int num;   ///< Number of files in the big file.
    unsigned int hlen;  ///< Header length (*including* this structure).
};

/**
  \brief Legacy 24-bit big file header format (BFTYPE_24).

  Not in the PDB (no variable has this type); the reference definition, which the binary's reads
  match: hlen at offset 2, num at offset 4, entries from offset 6.
*/
struct BigFileHeaderLegacy
{
    unsigned short type;  ///< BIG24ID.
    unsigned short hlen;  ///< Header length (*excluding* the type and hlen fields).
    unsigned short num;   ///< Number of files in the big file.
};

/**
  \brief Constructs a Big object from a memory image.

  It is not necessary that the entire bigfile be loaded; just the header. An alternate header
  (for example a hash16 header made by bighead for a glump bigfile) is searched instead of the
  bigfile's own one.
  \param bigFilePtr     Buffer containing the loaded bigfile (or bigfile header).
  \param bigfileHeader  Buffer containing an alternate header (optional, may be NULL).
*/
// 0x833D4500
Big::Big(const void *bigFilePtr, const void *bigfileHeader)
{
    // set the member data via SetFile instead of an initializer list
    SetFile(bigFilePtr, bigfileHeader);
}

/**
  \brief Sets a new bigfile to operate on (only its header needs to be loaded).
  \param bigFilePtr     Buffer containing the loaded bigfile (or bigfile header).
  \param bigfileHeader  Buffer containing an alternate header (optional, may be NULL).
*/
// 0x833D3C20
void Big::SetFile(const void *bigFilePtr, const void *bigfileHeader)
{
    mBigFileData = static_cast<const BigFileHeader *>(bigFilePtr);

    if (bigfileHeader != NULL)
    {
        // Alternate header is being used
        mBigFileHeader = static_cast<const BigFileHeader *>(bigfileHeader);
    }
    else
    {
        // otherwise the header is at the start of the bigfile data
        mBigFileHeader = mBigFileData;
    }

    // Lets do a bit of validation
    BigfileType bfType = GetHeaderType(mBigFileHeader);

    EA_ASSERT_FORMATTED((bfType == BFTYPE_N) || (bfType == BFTYPE_24) || (bfType == BFTYPE_HASH16), ("Unrecognized bigfile format 0x%08x", bfType));

    if (mBigFileHeader != mBigFileData)
    {
        // if the caller passed a second bigfile header, lets try to
        // ensure there's a good chance it's for the same bigfile
        // (both must count the same number of files)
        EA_ASSERT_FORMATTED(mBigFileHeader->num == mBigFileData->num, ("BigFile headers do not match"));
    }
}

/**
  \brief Calculates a DJB2 hash of a string, the hash bighead stores for the names of the files of
         a hash16 bigfile.

  Reference: http://www.cs.yorku.ca/~oz/hash.html
  \param string  Input string to hash.
  \param hash    Starting hash value (DEFAULT_HASH_SEED for bighead's names).
  \return        32-bit hash of the input string, as stored (big-endian) in BIGENTRYHASH16.
*/
// 0x833D2FD8
unsigned int Big::GetDJB2HashBigEndian(const char *string, unsigned int hash)
{
    const unsigned char *s = reinterpret_cast<const unsigned char *>(string);
    int c;

    while ((c = *s++) != 0)
    {
        hash = ((hash << 5) + hash) + c; // hash * 33 + c
    }

    return hash;
}

/**
  \brief Gets the size of a big file header.

  Returns the size in bytes of a big file header. This information is contained in the first 16
  bytes of the header, so you don't need to read the entire header into memory if you just want to
  get the complete header size. This function is static so it can be used before the bigfile object
  has been constructed.

  The BFTYPE_N and BFTYPE_HASH16 headers give the size in their hlen field; the legacy 24-bit
  header gives it without its first two fields (4 bytes), which are added.

  \param bigFilePtr  The bigfile (or its header).
  \return            Size in bytes of the bigfile header (the table of contents and the debug info
                     included). If it is not a recognized big file type, 0 is returned.
  \sa GetHeaderType, LocateEntry
*/
// 0x833D3D40
unsigned int Big::GetHeaderSize(const void *bigFilePtr)
{
    unsigned int size = 0;

    switch (GetHeaderType(bigFilePtr))
    {
    case BFTYPE_N:
    case BFTYPE_HASH16:
        size = EA::Endian::big_get(&static_cast<const BigFileHeader *>(bigFilePtr)->hlen, 4);
        break;

    case BFTYPE_24:
        // First two fields are *not* included in this
        // header format, so add 4 bytes for them.
        size = EA::Endian::big_get(&static_cast<const BigFileHeaderLegacy *>(bigFilePtr)->hlen, 2) + 4;
        break;

    case BFTYPE_UNKNOWN:
    default:
        break;
    }

    return size;
}

/**
  \brief Finds a member file of a BFTYPE_N or BFTYPE_24 bigfile by name or by number.

  The LocateEntry function searches a big file directory for the specified file and returns the
  offset and size of the file. If paramName is not NULL then a case-insensitive search for that
  file name is performed, otherwise the entrynum-th file in the big file is located. The returned
  offset is from the start of the bigfile.

  Note that the path directory separator character must be consistent with what was used when the
  bigfile was produced: a path with forward slashes does not find an entry stored with backslashes.

  Hash16 headers have no names in their table of contents: this asserts on them, and the
  FindFileBy... functions are to be used instead.

  \param paramName    Name of the member file to search for (can be NULL).
  \param entrynum     If paramName is NULL, the number of the file to return; ignored otherwise.
  \param entryoffset  Receives the offset of the requested file (0 if not found); may be NULL.
  \param entrysize    Receives the size in bytes of the requested file (0 if not found); may be NULL.
  \param tocptr       Optional: a hint to begin searching part way through the index rather than at
                      the beginning (the entry a previous search returned); receives the entry found.
  \param tocindex     Optional: the number of the tocptr entry; must be set when tocptr is. An entry
                      before it is not found. Receives the number of the entry found.
  \return             A pointer to the name of the member file in the index, or NULL if the
                      requested file was not found. The offset and size are returned via the
                      pointers entryoffset and entrysize.
  \sa GetHeaderSize, GetCount, GetHeaderType, FindFileByName, FindFileByHash, FindFileByIndex
*/
// 0x833D4530
const char *Big::LocateEntry(const char *paramName, int entrynum, unsigned __int64 *entryoffset, unsigned __int64 *entrysize, void **tocptr, int *tocindex) const
{
    // determine where to start Locate - start of file, or from last toc entry
    int i = -1;
    const unsigned char *bigentry = NULL;

    if (tocindex)   i = *tocindex;
    if (tocptr)     bigentry = static_cast<const unsigned char *>(*tocptr);

    if (i <= 0 || entrynum < i)    // start at beginning?
    {
        i = 0;
        bigentry = reinterpret_cast<const unsigned char *>(mBigFileData) + sizeof(BigFileHeader);
    }

    int version;
    int infosize = GetDebugInfo(version);

    // Locate end of header (the index ends where the debug info, if any, begins).
    const unsigned char *hend = reinterpret_cast<const unsigned char *>(mBigFileData) + GetHeaderSize(mBigFileData) - infosize;

    int sizeofoffset = 4;
    int sizeoflen = 4;

    // Intentionally using mBigFileData here, rather than mBigFileHeader: a separate header could be
    // in hash16 format, which has no names.
    switch (GetHeaderType(mBigFileData))
    {
    case BFTYPE_N:
        // The fourth character of the id is the size of the offset fields; the length fields
        // have at most 4 bytes. 'BIGF' has 4-byte fields.
        sizeofoffset = reinterpret_cast<const char *>(mBigFileData)[3] - '0'; // 'BIG2'..'BIG7'
        if (sizeofoffset == ('F' - '0')) sizeofoffset = 4;
        sizeoflen = sizeofoffset; if (sizeoflen > 4) sizeoflen = 4;
        break;

    case BFTYPE_24: // legacy
        bigentry = reinterpret_cast<const unsigned char *>(mBigFileData) + sizeof(BigFileHeaderLegacy);
        sizeofoffset = 3;
        sizeoflen = 3;
        break;

    case BFTYPE_HASH16:
        // The search below still runs (with 4-byte fields) after the failure is reported, on an
        // index that has no names: it finds nothing sensible.
        EA_FAIL_MSG("Use the Big::FindFileBy... functions with hash16 headers");
        break;

    case BFTYPE_UNKNOWN:
        break;
    }

    if (paramName)
    {
        int strlen_name = static_cast<int>(strlen(paramName));

        while (bigentry < hend)
        {
            const char *bigentryname = reinterpret_cast<const char *>(bigentry) + sizeofoffset + sizeoflen;
            int strlen_bigentryname = static_cast<int>(strlen(bigentryname));

            if (strlen_bigentryname == strlen_name)        // prune on length of string for performance
            {
                if (!stdc::StringNoCaseCompare(bigentryname, paramName))
                {
                    if (entryoffset) *entryoffset = EA::Endian::big_get(bigentry, sizeofoffset);
                    if (entrysize)   *entrysize =   EA::Endian::big_get(bigentry + sizeofoffset, sizeoflen);
                    if (tocptr)      *tocptr =      const_cast<unsigned char *>(bigentry);
                    if (tocindex)    *tocindex =    i;
                    return bigentryname;
                }
            }
            bigentry = reinterpret_cast<const unsigned char *>(bigentryname) + strlen_bigentryname + 1;
            ++i;
        }
    }
    else // index search
    {
        while (bigentry < hend)
        {
            const char *bigentryname = reinterpret_cast<const char *>(bigentry) + sizeofoffset + sizeoflen;
            if (i == entrynum)
            {
                if (entryoffset) *entryoffset = EA::Endian::big_get64(bigentry, sizeofoffset);
                if (entrysize)   *entrysize =   EA::Endian::big_get64(bigentry + sizeofoffset, sizeoflen);
                if (tocptr)      *tocptr =      const_cast<unsigned char *>(bigentry);
                if (tocindex)    *tocindex =    i;
                return bigentryname;
            }
            bigentry = reinterpret_cast<const unsigned char *>(bigentryname) + strlen(bigentryname) + 1;
            ++i;
        }
    }

    if (entryoffset) *entryoffset = 0;
    if (entrysize)   *entrysize = 0;

    return NULL;
}

/**
  \brief Searches for a member file by name.

  Calls GetDJB2HashBigEndian to get a hash value of the fileName, then calls FindFileByHash with
  this value. Refer to that function for further details and an explanation of the parameters.

  \param fileName     Name of the file to search for, exactly as it appears in the bigfile header.
                      It is case-sensitive, unlike legacy format searches. NULL searches for hash 0.
  \param entryoffset  Receives the offset of the member file (0 if not found); may be NULL.
  \param entrysize    Receives the uncompressed size of the member file (0 if not found); may be NULL.
  \param zipSize      Receives the compressed size of the member file (0 if not found); may be NULL.
  \param tocindex     Optional: the record to start the search from; receives the record found (-1
                      if none).
  \return             true if the file was found, false if not.
  \sa FindFileByHash, GetDJB2HashBigEndian, FindFileByIndex
*/
// 0x833D5970
bool Big::FindFileByName(const char *fileName, unsigned __int64 *entryoffset, unsigned __int64 *entrysize, unsigned __int64 *zipSize, int *tocindex) const
{
    // If the caller passed in a name, get its hash value
    unsigned int nameHash;
    if (fileName != NULL)
        nameHash = GetDJB2HashBigEndian(fileName, DEFAULT_HASH_SEED);
    else
        nameHash = 0;

    return FindFileByHash(nameHash, entryoffset, entrysize, zipSize, tocindex);
}

/**
  \brief Searches for a member file by hash value.

  This function searches for the given subfile in the header. The header must be in BFTYPE_HASH16
  format (asserted).

  The index of a hash16 bigfile is searched linearly, from the first record or from tocindex.
  Several files can have the same hash; with tocindex they can be found one after the other (pass
  the record found plus one to continue after it).

  The offsets are from the start of the bigfile (mBigFileData), whichever header is searched.

  \param hashedName   32-bit DJB2 hash of the name to search for (GetDJB2HashBigEndian with
                      DEFAULT_HASH_SEED).
  \param entryoffset  A 64-bit buffer to receive the offset of the member file.
                      May be NULL. If the file is not found, 0 will be
                      filled in.
  \param entrysize    A 64-bit buffer to receive the uncompressed size of the member file.
                      May be NULL. If the file is not found, 0 will be
                      filled in.
  \param zipSize      A 64-bit buffer to receive the compressed size of the member file (its size
                      in the bigfile). May be NULL. If the file is not found, 0 will be
                      filled in.
  \param tocindex     A pointer to an integer to start the search from. May be NULL. If set and
                      non-zero, the search will start at that record and continue until a matching
                      name is found or until the last record is checked. Records prior to the
                      tocindex will NOT be checked for a matching name. If a match is found,
                      tocindex is updated with that record index. If no match is found, tocindex is
                      set to -1. Basically, this parameter can speed up the linear search by allowing
                      the search to ignore all records before tocindex, and lets several files with
                      the same hash be found one after the other.
  \return             true if the file was found, false if not.
  \sa FindFileByName, GetDJB2HashBigEndian, FindFileByIndex
*/
// 0x833D4888
bool Big::FindFileByHash(unsigned int hashedName, unsigned __int64 *entryoffset, unsigned __int64 *entrysize, unsigned __int64 *zipSize, int *tocindex) const
{
    bool found = false;
    // determine where to start Locate - start of file, or from last toc entry
    int i = tocindex != NULL ? *tocindex : 0;

    // Only the hash16 format has hashed names
    EA_ASSERT(mBigFileHeader != NULL);
    EA_ASSERT(GetHeaderType(mBigFileHeader) == BFTYPE_HASH16);

    const BIGENTRYHASH16 *toc = reinterpret_cast<const BIGENTRYHASH16 *>(mBigFileHeader + 1);
    int numEntries = GetCount();
    while (i < numEntries)
    {
        if (hashedName == toc[i].nameHash)
        {
            // found it
            found = true;
            toc += i;
            break;
        }
        ++i;
    }

    if (found)
    {
        if (entryoffset != NULL)
        {
            *entryoffset = toc->offset;
        }
        if (entrysize != NULL)
        {
            // toc->size is 0 for uncompressed files.
            // When that is the case, use zSize instead.
            *entrysize = toc->size != 0 ? static_cast<unsigned __int64>(toc->size) : toc->zSize;
        }
        if (zipSize != NULL)
        {
            *zipSize = toc->zSize;
        }
        if (tocindex != NULL)
        {
            *tocindex = i;
        }
    }
    else
    {
        if (entryoffset != NULL)
        {
            *entryoffset = 0;
        }
        if (entrysize != NULL)
        {
            *entrysize = 0;
        }
        if (zipSize != NULL)
        {
            *zipSize = 0;
        }
        if (tocindex != NULL)
        {
            *tocindex = -1;
        }
    }

    return found;
}

/**
  \brief Gets the offset and sizes of a member file of a BFTYPE_HASH16 bigfile by its number
         (asserted to be a valid one).
  \param entryNum     Number of the file in the table of contents, below GetCount().
  \param entryoffset  Receives the offset of the file from the start of the bigfile; may be NULL.
  \param entrysize    Receives the uncompressed size of the file; may be NULL.
  \param zipSize      Receives the compressed size of the file (its size in the bigfile); may be
                      NULL.
  The sizes are equal for a file that is stored uncompressed.
  \sa FindFileByHash, GetHashValueByIndex
*/
// 0x833D4A60
void Big::FindFileByIndex(int entryNum, unsigned __int64 *entryoffset, unsigned __int64 *entrysize, unsigned __int64 *zipSize) const
{
    EA_ASSERT(mBigFileHeader != NULL);
    EA_ASSERT(GetHeaderType(mBigFileHeader) == BFTYPE_HASH16);
    EA_ASSERT(entryNum < GetCount());

    const BIGENTRYHASH16 *toc = reinterpret_cast<const BIGENTRYHASH16 *>(mBigFileHeader + 1) + entryNum;

    if (entryoffset != NULL)
    {
        *entryoffset = toc->offset;
    }
    if (entrysize != NULL)
    {
        // toc->size is 0 for uncompressed files.
        // When that is the case, use zSize instead.
        *entrysize = toc->size != 0 ? static_cast<unsigned __int64>(toc->size) : toc->zSize;
    }
    if (zipSize != NULL)
    {
        *zipSize = toc->zSize;
    }
}

/**
  \brief Gets the name hash of a member file of a BFTYPE_HASH16 bigfile by its number (the
         header has no names).
  \param i  Number of the file in the table of contents, below GetCount().
  \return   The DJB2 hash of the file's name.
  \sa FindFileByHash, FindFileByIndex
*/
// 0x833D4BC8
unsigned int Big::GetHashValueByIndex(int i) const
{
    EA_ASSERT(mBigFileHeader != NULL);
    EA_ASSERT(GetHeaderType(mBigFileHeader) == BFTYPE_HASH16);
    EA_ASSERT(i < GetCount());

    return (reinterpret_cast<const BIGENTRYHASH16 *>(mBigFileHeader + 1) + i)->nameHash;
}

/**
  \brief Gets the number of files in a bigfile.

  Returns the number of files contained in a big file. The type is taken from the header, the
  count from the bigfile data (they are the same when no alternate header was given; SetFile
  asserts that an alternate header counts as many files).

  \return Number of files lumped together in the bigfile. 0 is returned if this isn't a valid
          bigfile.
  \sa LocateEntry, GetHeaderSize
*/
// 0x833D3DC0
int Big::GetCount() const
{
    unsigned int count = 0;

    switch (GetHeaderType(mBigFileHeader))
    {
    case BFTYPE_N:
    case BFTYPE_HASH16:
        count = EA::Endian::big_get(&mBigFileData->num, 4);
        break;

    case BFTYPE_24:
        count = EA::Endian::big_get(&reinterpret_cast<const BigFileHeaderLegacy *>(mBigFileData)->num, 2);
        break;

    case BFTYPE_UNKNOWN:
    default:
        break;
    }

    return static_cast<int>(count);
}

/**
  \brief Returns the type of bigfile that this is, from its first bytes.
  \param bigFilePtr  The bigfile (or its header).
  \return            BFTYPE_HASH16 ("Viv4"), BFTYPE_N ("BIG" and any fourth character), BFTYPE_24
                     (0xC0FB), or BFTYPE_UNKNOWN.
  \sa GetHeaderSize, GetCount
*/
// 0x833D3010
Big::BigfileType Big::GetHeaderType(const void *bigFilePtr)
{
    BigfileType type = BFTYPE_UNKNOWN;
    unsigned int legacyHeaderSig = EA::Endian::big_get(bigFilePtr, 4);

    // This library does not support hash8 or hash12 formats at
    // this time.  Support for these formats will be added upon
    // request by a game team.
    if (legacyHeaderSig == BIGHEAD_HASH16ID)
    {
        type = BFTYPE_HASH16;
    }
    else if ((legacyHeaderSig & 0xffffff00) == (BIGNID & 0xffffff00))
    {
        // new BIG*
        type = BFTYPE_N;
    }
    else if (EA::Endian::big_get(bigFilePtr, 2) == BIG24ID)
    {
        type = BFTYPE_24;
    }

    return type;
}

/**
  \brief Gets the version of the glump tool that created the bigfile.

  It is read from the debug info glump appends to the header (see GetDebugInfo). This version
  number does not imply a change to the format, however.

  \return The version of the big file creator as an integer. 0 if version information is not
          attached.
*/
// 0x833D4CE8
int Big::GetVersion() const
{
    int infovenom;
    Big::GetDebugInfo(infovenom);
    return infovenom;
}

/**
  \brief Returns a pointer to the given file.

  Legacy function: returns a pointer to a file in a bigfile by getting an offset from
  FindFileByIndex (hash16 headers) or LocateEntry, and adding the offset to the bigfile
  data.

  \param number  Index of the member file to get a pointer to.
  \return        A pointer to the file is returned if the file is found in the bigfile (which must
                 be loaded in whole). If the file is not found, the return value is NULL.
  \sa FindFileByIndex, LocateEntry
*/
// 0x833D4D10
void *Big::GetPointer(int number) const
{
    unsigned __int64 bigoffset = 0;

    if (GetHeaderType(mBigFileHeader) == BFTYPE_HASH16)
    {
        FindFileByIndex(number, &bigoffset, NULL, NULL);
    }
    else
    {
        LocateEntry(NULL, number, &bigoffset, NULL, NULL, NULL);
    }

    if (bigoffset != 0)
    {
        return const_cast<char *>(reinterpret_cast<const char *>(mBigFileData) + bigoffset);
    }

    return NULL;
}

/**
  \brief Locates a file by name and returns a pointer to it.

  Legacy function: a file at offset 0 cannot be told from one that is not found.
  \param name  Name of the subfile to search for (by hash for hash16 headers: FindFileByName;
               otherwise case-insensitively: LocateEntry).
  \return      A pointer to the file is returned if the file is found in the bigfile (which must be
               loaded in whole). If the file was not found, NULL is returned.
  \sa FindFileByName, LocateEntry, GetPointer
*/
// 0x833D59B8
void *Big::Locate(const char *name) const
{
    unsigned __int64 bigoffset = 0;

    if (GetHeaderType(mBigFileHeader) == BFTYPE_HASH16)
    {
        FindFileByName(name, &bigoffset, NULL, NULL, NULL);
    }
    else
    {
        LocateEntry(name, 0, &bigoffset, NULL, NULL, NULL);
    }

    if (bigoffset != 0)
    {
        return const_cast<char *>(reinterpret_cast<const char *>(mBigFileData) + bigoffset);
    }

    return NULL;
}

/**
  \brief Gets the name of the index-th file in a bigfile.

  Legacy function supporting BFTYPE_N and BFTYPE_24 formats. Does not work with BFTYPE_HASH16
  headers, which have no names.

  Uses LocateEntry to find the name in the index.

  \param index  Index of the member file to get the name of.
  \param name   Buffer to copy the name into. It is the caller's responsibility to ensure this
                buffer is large enough to hold the complete name. If not, a buffer overrun will
                occur. Set to "" if the file does not exist.
  \return       Pointer to the supplied string buffer, or NULL if there is no such file.
  \sa LocateEntry
*/
// 0x833D4DB8
char *Big::GetName(int index, char *name) const
{
    const char *filenameptr = LocateEntry(NULL, index, NULL, NULL, NULL, NULL);
    if (filenameptr)
    {
        strcpy(name, filenameptr);
        return name;
    }

    name[0] = '\0';
    return NULL;
}

/// Size of the debug info (glump's version stamp) at the end of a header that has one.
const int LUMPY_DEBUGINFO = 8;

/// Whether c is an ASCII letter.
// 0x833D3068
bool inline isalpha(char c)
{ return ((c>='A') && (c<='Z')) || ((c>='a') && (c<='z')); }
// 0x833D30A8
bool inline isdigit(char c)
{ return (c>='0') && (c<='9'); }

/// Returns the number of debug info bytes at the end of the header (LUMPY_DEBUGINFO, or 0 if there
/// is none: a letter and three digits) and sets version to the number they give (or 0).
// 0x833D3E48
int Big::GetDebugInfo(int &version) const
{
    int infosize;
    const char *venomptr = reinterpret_cast<const char *>(mBigFileData) + GetHeaderSize(mBigFileData) - LUMPY_DEBUGINFO;

    if (isalpha(venomptr[0]) && isdigit(venomptr[1]) && isdigit(venomptr[2]) && isdigit(venomptr[3]))
    {
        infosize = LUMPY_DEBUGINFO;
        version = (venomptr[1] - '0') * 100 + (venomptr[2] - '0') * 10 + (venomptr[3] - '0');
    }
    else
    {
        infosize = 0;
        version = 0;
    }

    return infosize;
}

} // namespace core
} // namespace rw
