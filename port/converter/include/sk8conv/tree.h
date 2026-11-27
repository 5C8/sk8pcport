// Container stage and whole-tree driver: Xbox data tree -> PC data tree.
//
//   .big + .bh        rewritten with converted members (BIG table / header stay big-endian: the
//                     game reads them with big_get; .bh entries little-endian: read with a raw cast)
//   .xsf -> .csf      records rewritten (little-endian headers), payloads re-compressed
//   .xsm .xst .xss .xmm -> .csm .cst .css .cmm   little-endian, offsets / sizes / descriptors new
//   .toc (ATOC)       little-endian, descriptors of the converted arenas, 4 classes
//   .rx2 -> .rw4      RW4w32 (target_pc(): 4 descriptors + 5 target resources)
// Table structs: sk8/code/assets/collectionrequest.h:59-245 (all read with raw casts:
// assetstreammanager.cpp:560-625, assetstreamsystem.cpp:1048,1205,1324, assettocloader.cpp:52-95).
#pragma once
#include "sk8conv/arena.h"
#include "sk8conv/endian.h"
#include "sk8conv/job.h"
#include "sk8conv/selftest.h"
#include "sk8conv/stream.h"

#include <atomic>
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace sk8 {

// ---- tables with a resource descriptor of N classes (N = 5 Xbox, 4 PC)

struct ResDesc {
    unsigned n = 0;
    uint32_t size[kMaxResources] = {}, align[kMaxResources] = {};
    bool operator==(const ResDesc& o) const;
    bool operator!=(const ResDesc& o) const { return !(*this == o); }
    std::string text() const;
};
ResDesc arena_descriptor(const Arena& a);            // m_resourceDescriptor of an arena
// Xbox 5-class descriptor -> PC 4-class (class 2 joins class 1); throws when classes 1, 3 or 4
// are in use, like remap_xb2_to_pc.
ResDesc descriptor_xb2_to_pc(const ResDesc& d);

struct AssetMapEntry {         // tAssetMapEntry
    uint64_t id = 0;
    uint32_t type = 0, size = 0;
    ResDesc desc;
    uint32_t name = 0, unused = 0;
};
struct AssetMap {              // .xst / .toc "ATOC"
    uint32_t version = 0;
    uint64_t stamp = 0;
    uint32_t names = 0;        // offset of the name table from the file start (0: none)
    std::vector<AssetMapEntry> entries;
    std::vector<uint8_t> trailer;      // name table
    static AssetMap parse(const uint8_t* p, size_t n, Endian e, unsigned classes);
    // Moves `names` with the entry size and writes the table.
    std::vector<uint8_t> build(Endian e, unsigned classes) const;
    std::string name_of(const AssetMapEntry& en) const;   // "" when there is no name table
};
uint32_t asset_map_entry_size(unsigned classes);        // 64 (Xbox) / 56 (PC)

struct CollectionMapEntry {    // tCollectionMapEntry, 40 bytes
    uint64_t id = 0, parent = 0;
    uint32_t offset = 0, size = 0, num_assets = 0, name = 0, pad = 0;
};
struct CollectionMap {         // .xsm "CMAP", header 32 bytes
    uint32_t version = 0, format = 0, name_table = 0, pad = 0;
    uint64_t stamp = 0;
    std::vector<CollectionMapEntry> entries;
    std::vector<uint8_t> trailer;
    static CollectionMap parse(const uint8_t* p, size_t n, Endian e);
    std::vector<uint8_t> build(Endian e) const;
};

// .xss "CSPA" (header 24, entries {u64 id; u8 LOD; u8 pad[7]; 16 floats} = 80) and .xmm "MMAP"
// (header 24, entries {u64 id; float x, y} = 16): one u64 then 32-bit words per entry.
std::vector<uint8_t> swap_space_table(const uint8_t* p, size_t n, Endian from, std::vector<uint64_t>* ids);
std::vector<uint8_t> swap_minimap_table(const uint8_t* p, size_t n, Endian from, std::vector<uint64_t>* ids);

// ---- tree driver

enum class ItemKind : uint8_t { Arena, Big, Stream, Toc, Copy, Pending, Drop, Companion,
                                Convert };   // Convert: a registered non-arena format (fileconv.h)
const char* item_kind_name(ItemKind k);

// Why a file is pending / copied / dropped, from its extension and contents.
struct FileFormat;
struct Classification {
    ItemKind kind;
    const char* reason;
    const FileFormat* format = nullptr;   // ItemKind::Convert
};
Classification classify(const std::string& rel, const uint8_t* head, size_t head_len);

struct TreeProgress {
    uint64_t files_done = 0, files_total = 0;     // top-level files of the tree
    uint64_t bytes_done = 0, bytes_total = 0;     // input bytes
    std::string current;                          // item being worked on / just finished
    std::string phase;                            // "scanning", "loose files", "streams", "archives", "tables"
    double elapsed_s = 0, eta_s = -1;             // -1: not known yet
};
using TreeProgressFn = std::function<void(const TreeProgress&)>;   // never called concurrently

struct TreeOptions {
    unsigned threads = 0;
    TreeProgressFn progress;
    bool verify = false;         // re-read every output container / table and compare (tests)
    bool force = false;          // ignore up-to-date state
    bool dry_run = false;        // classify and plan only
    int effort = 8;              // RefPack effort
    // Set (from any thread) to stop: no new item starts, running archives / streams stop at their
    // next member; TreeReport::cancelled is then true. Outputs already finished stay (resumable).
    const std::atomic<bool>* cancel = nullptr;
};

struct TreeReport {
    std::string text;
    uint64_t failures = 0;       // verification failures / write errors
    uint64_t incomplete = 0;     // outputs written with members not yet convertible
    double seconds = 0;
    bool cancelled = false;
    uint64_t files = 0;                       // top-level input files
    uint64_t arenas_failed = 0;              // arenas that are not convertible (not written / carried over)
    uint64_t tables_failed = 0;              // asset tables with entries whose arena is not converted
    std::map<std::string, uint64_t> pending; // "ext reason" -> files / members not converted
    std::map<std::string, uint64_t> dropped; // "ext reason" -> files / members left out (not assets)
};

// Converts <in_root> into <out_root>. Resumable: state lives in <out_root>/.sk8convert/; an
// output whose input size / time and converter stamp are unchanged and which was complete is
// skipped. Outputs are written through temporary names.
TreeReport convert_data_tree(const std::string& in_root, const std::string& out_root, const TreeOptions& opt);

// A string that changes whenever the converter's output for some input could change (format
// version + the registered type descriptions).
std::string converter_stamp();

} // namespace sk8

namespace sk8 {
// Every .xst / .xsm / .xss / .xmm and every .toc inside an archive: Xbox parse rebuilds byte for
// byte, the PC (little-endian, 4-class) form reads back to the same values.
TestResult test_tables(const std::string& root);
} // namespace sk8
