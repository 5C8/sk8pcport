// EA .big archives as shipped with Skate 1: BIGF / BIG4 (names in the table, big-endian
// offsets and sizes, members optionally RefPack-compressed) plus the .bh "Viv4" hash index.
// Skate 1 ships no "EB" archives (checked: all 47 archives are BIGF or BIG4), so that variant is
// not implemented; open() names the magic if one ever turns up.
//
// Game-side reader: packages/rwbigfile/1.01.01/source/rwbigfile.cpp, rwbighandler.cpp.
#pragma once
#include "sk8conv/endian.h"
#include "sk8conv/io.h"

#include <functional>
#include <string>
#include <vector>

namespace sk8 {

uint32_t djb2(const std::string& s);       // seed 5381, h = h*33 + c: the .bh name hash

struct BigEntry {
    std::string name;          // as stored (Skate 1 uses '\' separators)
    uint32_t offset = 0;
    uint32_t stored_size = 0;  // bytes in the archive
    uint32_t size = 0;         // after decompression (== stored_size when not compressed)
    bool compressed = false;   // RefPack signature at the start of the member
};

struct BhEntry {
    uint32_t offset = 0, stored_size = 0, size = 0, hash = 0;
};

// .bh: "Viv4", u32le file size, u32be count, u32be header size (again the file size), then
// {offset, zSize, size, nameHash} per member (big-endian in the shipped files, but the game reads
// these 16-byte records with a raw cast, so the PC build needs them little-endian), then the .big
// data size and 12 zero bytes.
struct BhIndex {
    std::vector<BhEntry> entries;
    uint32_t big_size = 0;
    static BhIndex parse(const uint8_t* p, size_t n, Endian entry_endian = kBig);
    std::vector<uint8_t> build(Endian entry_endian = kBig) const;
};

class BigArchive {
public:
    void open(const std::string& path);
    const std::string& path() const { return file_.path(); }
    uint64_t file_size() const { return file_.size(); }

    char type[5] = {0, 0, 0, 0, 0};           // "BIGF" or "BIG4"
    std::vector<BigEntry> entries;
    // Layout details kept so an archive can be rebuilt exactly.
    uint32_t arc_size_field = 0;               // u32le at 4
    uint32_t header_size = 0;                  // u32be at 12
    std::vector<uint8_t> trailer;              // bytes between the last table entry and header_size
    uint32_t data_align = 64;
    uint32_t data_end = 0;                     // end of the last member
    std::vector<uint8_t> tail;                 // bytes after the last member

    std::vector<uint8_t> read_stored(size_t i) const;
    std::vector<uint8_t> read_head(size_t i, size_t n) const;      // first min(n, stored) bytes
    const InputFile& file() const { return file_; }
    std::vector<uint8_t> read(size_t i) const;         // decompressed
private:
    InputFile file_;
};

// Output target for the writer: a file or memory.
class Sink {
public:
    virtual ~Sink() {}
    virtual void write(const uint8_t* p, size_t n) = 0;       // append
    virtual void write_at(uint64_t off, const uint8_t* p, size_t n) = 0;   // overwrite
    virtual uint64_t size() const = 0;
};
class MemorySink : public Sink {
public:
    std::vector<uint8_t> data;
    void write(const uint8_t* p, size_t n) override { if (n) data.insert(data.end(), p, p + n); }
    void write_at(uint64_t off, const uint8_t* p, size_t n) override { if (n) memcpy(&data[size_t(off)], p, n); }
    uint64_t size() const override { return data.size(); }
};
class FileSink : public Sink {
public:
    explicit FileSink(const std::string& path);
    ~FileSink() override;
    void write(const uint8_t* p, size_t n) override;
    void write_at(uint64_t off, const uint8_t* p, size_t n) override;
    uint64_t size() const override { return size_; }
    void close();
private:
    void* f_ = nullptr;
    uint64_t size_ = 0;
    std::string path_;
};

struct BigMember {
    std::string name;                  // stored name
    std::vector<uint8_t> data;         // payload
    bool stored = false;               // true: `data` is already in archive form (maybe RefPack),
                                       //       unpacked_size says what it decompresses to
    uint32_t unpacked_size = 0;        // only for stored == true and compressed
    bool stored_compressed = false;
    bool offset_zero = false;          // empty member recorded at offset 0 (some EA tools do this)
};

struct BigWriteOptions {
    char type[5] = {'B', 'I', 'G', '4', 0};
    uint32_t data_align = 64;
    bool compress = true;              // RefPack members that get smaller (never for stored ones)
    int effort = 8;
    unsigned threads = 0;
    std::vector<uint8_t> trailer = {'L', '2', '8', '2', 0x15, 0x05, 0, 0};
    bool fix_trailer_flag = false;     // set trailer[7] from "any member compressed" (new archives)
    std::vector<uint8_t> tail;         // bytes appended after the last member
    // Order in which member data is laid out (indices into the table); empty = table order.
    std::vector<uint32_t> data_order;
    Endian bh_entry_endian = kBig;
};

struct BigWriteResult {
    std::vector<BigEntry> entries;     // final table
    BhIndex bh;
    uint64_t packed_bytes = 0, unpacked_bytes = 0;
};

// Writes an archive with `names.size()` members. `fetch(i)` is called from worker threads, once
// per member. The table lists members in index order.
BigWriteResult write_big(Sink& out, const std::vector<std::string>& names,
                         const std::function<BigMember(size_t)>& fetch, const BigWriteOptions& opt);

} // namespace sk8
