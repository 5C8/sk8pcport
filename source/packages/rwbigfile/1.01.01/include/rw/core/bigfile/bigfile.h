// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::core::Big: reads the table of contents of a bigfile (an archive of files packed by glump or
/// bighead) held in memory, to find its member files by name, hash or index.
///
/// Holds what the generator put in source\rwbigfile.h (hp3, pre-final header placement): the PDB file lists name
/// include\rw\core\bigfile\bigfile.h (30 modules, with handler.h) and no rwbigfile.h, and the rwbigfile reference
/// (Code\fifa\systems\extern\rwbigfile\1.05.02-fifa.01 include\rw\core\bigfile\bigfile.h) declares rw::core::Big
/// there.

#ifndef RWBIGFILE_BIGFILE_BIGFILE_H
#define RWBIGFILE_BIGFILE_BIGFILE_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace core {

struct BigFileHeader;

/**
  \brief A bigfile in memory (at least its header): finds the member files in its table of contents.

  Legacy glump formats (BFTYPE_N, BFTYPE_24) list offset, size and name per file and are searched
  with LocateEntry; bighead hash16 headers (BFTYPE_HASH16) list offset, sizes and a DJB2 hash of the
  name and are searched with FindFileByName / FindFileByHash / FindFileByIndex.
*/
class Big
{
public:
    /// The bigfile header formats this version reads.
    enum BigfileType
    {
        BFTYPE_N = 0,        ///< glump: "BIGn" ("BIGF"), N-byte offset and size fields per entry.
        BFTYPE_24 = 1,       ///< Legacy glump -24: 0xC0FB, 24-bit offset and size fields.
        BFTYPE_HASH16 = 2,   ///< bighead -hash16: "Viv4", 16-byte entries with a 32-bit name hash.
        BFTYPE_UNKNOWN = 3,  ///< Not a recognized bigfile.
    };

    /// Seed of the DJB2 name hashes (the bighead tool's).
    static const int DEFAULT_HASH_SEED = 5381;
private:
    const BigFileHeader *mBigFileData;
    const BigFileHeader *mBigFileHeader;

public:
    Big(const void *bigFilePtr, const void *bigfileHeader);

    static unsigned int GetHeaderSize(const void *bigFilePtr);

    static Big::BigfileType GetHeaderType(const void *bigFilePtr);

    void SetFile(const void *bigFilePtr, const void *bigfileHeader);

    const char *LocateEntry(const char *paramName, int entrynum, unsigned __int64 *entryoffset, unsigned __int64 *entrysize, void **tocptr, int *tocindex) const;

    int GetCount() const;

    int GetVersion() const;

    void *GetPointer(int number) const;

    void *Locate(const char *name) const;

    char *GetName(int index, char *name) const;

    static unsigned int GetDJB2HashBigEndian(const char *string, unsigned int hash);

    bool FindFileByName(const char *fileName, unsigned __int64 *entryoffset, unsigned __int64 *entrysize, unsigned __int64 *zipSize, int *tocindex) const;

    bool FindFileByHash(unsigned int hashedName, unsigned __int64 *entryoffset, unsigned __int64 *entrysize, unsigned __int64 *zipSize, int *tocindex) const;

    void FindFileByIndex(int entryNum, unsigned __int64 *entryoffset, unsigned __int64 *entrysize, unsigned __int64 *zipSize) const;

    unsigned int GetHashValueByIndex(int i) const;

private:
    int GetDebugInfo(int &version) const;
};

} // namespace core
} // namespace rw

#endif // RWBIGFILE_BIGFILE_BIGFILE_H
