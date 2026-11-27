// World stream files (sk8/code/assets/collectionrequest.h, assetstreammanager.cpp), version 2.
//
//   .xsf "SFIL": 0x80-byte header {id[4], u32 version, u64 stamp, u32 headerSize, u32 numCollections,
//                u32 streamFormat}, then tCollectionAsset records
//                {u64 id; u32 size; u32 offset; u32 stride}: the payload is `size` bytes at
//                record + offset, the next record is at record + stride (all 0x80-aligned).
//                streamFormat 1 (kStreamFormat_Compressed): each payload is one RefPack stream
//                of the arena's base resources concatenated (main, disposable, physical).
//   .xst "ATOC": {id[4], u32 version, u64 stamp, u32 numAssets, u32 names} + tAssetMapEntry
//                {u64 id; u32 type; u32 size; ResourceDescriptor 5 x {size, align}; u32 name; u32 unused}.
// All big-endian in the shipped files.
#pragma once
#include "sk8conv/endian.h"
#include "sk8conv/io.h"

#include <string>
#include <vector>

namespace sk8 {

const uint32_t kAssetTypeArena = 0xAB329A6A;

struct XsfRecord {
    uint64_t id = 0;
    uint64_t record_offset = 0;     // of the tCollectionAsset header in the file
    uint32_t size = 0;              // stored payload bytes
    uint32_t offset = 0;            // payload = record_offset + offset
    uint32_t stride = 0;
};

struct XsfFile {
    uint32_t version = 0;
    uint64_t stamp = 0;
    uint32_t header_size = 0;
    uint32_t num_collections = 0;
    uint32_t format = 0;            // 0 raw, 1 RefPack
    std::vector<XsfRecord> records;
    uint64_t trailing_bytes = 0;    // bytes after the last well-formed record (0 in a clean file)

    // Walks the record headers only (20 bytes each).
    static XsfFile scan(const InputFile& f, Endian e = kBig);
    // The stored payload, and the asset bytes after decompression.
    std::vector<uint8_t> read_stored(const InputFile& f, const XsfRecord& r) const;
    std::vector<uint8_t> read_asset(const InputFile& f, const XsfRecord& r) const;
};

struct AtocEntry {
    uint64_t id = 0;
    uint32_t type = 0, size = 0;
    uint32_t res_size[5] = {}, res_align[5] = {};
    uint32_t name = 0, unused = 0;
};

struct AtocFile {
    uint32_t version = 0;
    uint64_t stamp = 0;
    uint32_t names = 0;
    std::vector<AtocEntry> entries;
    std::vector<uint8_t> trailer;       // name table etc. after the entries
    static AtocFile parse(const uint8_t* p, size_t n, Endian e = kBig);
    std::vector<uint8_t> build(Endian e) const;
};

} // namespace sk8
