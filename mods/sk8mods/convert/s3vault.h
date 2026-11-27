// mods/sk8mods/convert/s3vault.h - read-only access to AttribSys load-and-go vaults (.vlt + .bin pairs): Skate 3's
// db.big vaults (skaterschema + skatercollections) and Skate 1's skater.vlt / skater.bin (Xbox or PC byte order).
//
// C++ port of SkateToolkit's skate_toolkit/formats/vault.py (Vault, Database, Names, string_hash64) and
// vault_build.py decompile_row, which the mods' Python data tools use: same lookups, same results, so ports of those
// tools give byte-identical output. Shared by the mods' data steps (OffBoard vault / camera / audio, High Cam).
//
// File layout (both files of a pair use one byte order; Xbox = big-endian, Skate1PC's converted data = little):
//   .vlt = chunks {fourcc, u32 size, payload}: Vers, DepN, StrN, DatN (the records), ExpN (exports), PtrN (fixups)
//     ExpN: u64 count, {u64 object id, u64 type, u32 size, u32 offset}[count]
//     PtrN: {u32 location, u16 kind, u16 dependency, u64 argument}...; kind 2 selects the buffer the following
//           locations are in (0 = .vlt, 1 = .bin), 3 = pointer to (dependency buffer, argument), 1 = null, 0 ends
//   .bin = "StrE" {u32 size} over NUL-separated strings, then the data blocks the pointers reach
//   Class record (ClassLoadData, 40 B): u64 key, u32 rows, u32 definitions, definitions*, u32 static size,
//     static*, u32 layout size, u16, u16
//   Definition (24 B): u64 key, u64 type key, u16 layout offset, u16 size, u16 max count, u8 flags, u8 align (log2)
//     flags: 0x1 array, 0x2 in the row's layout block, 0x10 static (class-wide)
//   Collection record (a row): u64 key, u64 class, u64 parent, u32 reserve, u32 key shift, u32 entries,
//     u16 types used, u16 type slots, layout* (+40), u32, u64 types[slots], entries {u64 key, u32 value* or inline
//     word (node flag 0x40), u16 type index, u8 node flags, u8 entry flags}
// Names: Attrib::StringHash64 (lookup8, seed 0xABCDEF0011223344) of the UTF-8 name.
//
// Values are returned as the bytes stored in the file (file byte order): with Skate 3's vaults that is Xbox order,
// which is what the Python tools compare and write.
//
// Typical use:
//   s3vault::Names names;                 // add the names you know (tables): lookups print unknown keys as hex
//   s3vault::Database db = s3vault::load_skate3_db(*ctx.skate3, names);
//   const uint64_t cls = s3vault::hash("camera_shots"), row = s3vault::hash("offboard");
//   for (const s3vault::Field& f : db.fields(cls)) {
//       s3vault::RawValue v = db.raw_value(cls, row, f);      // own entry, then parents, then static / layout
//       if (v.found && v.has_bytes) ... v.bytes ...
//   }
#pragma once
#include "sk8conv/endian.h"

#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <tuple>
#include <unordered_map>
#include <utility>
#include <vector>

namespace sk8mods_conv {
struct Skate3Copy;
}

namespace s3vault {

// ---- names -------------------------------------------------------------------------------------------------------

// Attrib::StringHash64 of the bytes (pass UTF-8: vault.py hashes str.encode("utf-8")). "" -> 0.
uint64_t hash(const std::string& utf8);
// Vault strings are Latin-1 bytes (vault.py decodes them so); this gives the UTF-8 text vault.py hashes.
std::string latin1_to_utf8(const std::string& latin1);
// Export object id of a row: hash("<class>/<row>").
uint64_t collection_object_id(const std::string& class_name, const std::string& row_name);
// "%016x".
std::string hex16(uint64_t h);

constexpr uint64_t kDatabaseType = 0x0B38846845E9C175ull;     // Attrib::DatabaseLoadData
constexpr uint64_t kClassType = 0x2A7895AC4A876152ull;        // Attrib::ClassLoadData
constexpr uint64_t kCollectionType = 0xAD303B8F42B3307Eull;   // Attrib::CollectionLoadData

// Hash -> name dictionary (vault.py Names): the first name added for a hash stays.
class Names {
public:
    void add(const std::string& utf8);
    template <class It> void add_many(It b, It e) {
        for (; b != e; ++b) add(*b);
    }
    const std::string* find(uint64_t h) const;
    std::string operator()(uint64_t h) const;   // the name, else hex16(h)
    size_t size() const { return map_.size(); }

private:
    std::unordered_map<uint64_t, std::string> map_;
};

// ---- one vault -----------------------------------------------------------------------------------------------------

struct Export {
    uint64_t id = 0, type = 0;
    uint32_t size = 0, offset = 0;
};
struct Fixup {          // a PtrN record as stored
    uint32_t delta = 0;
    uint16_t kind = 0, dep = 0;
    uint64_t arg = 0;
};
struct Pointer {        // a kind 3 (or 4) fixup: points into buffers[dep] at arg
    uint16_t kind = 0, dep = 0;
    uint64_t arg = 0;
};
struct Chunk {
    uint32_t tag = 0;   // fourcc as a number ('Vers' = 0x56657273)
    uint32_t offset = 0, size = 0;
};

class Vault {
public:
    Vault(std::vector<uint8_t> vlt, std::vector<uint8_t> bin, std::string name, sk8::Endian e = sk8::kBig);

    const std::string& name() const { return name_; }
    sk8::Endian endian() const { return e_; }
    const std::vector<uint8_t>& vlt() const { return vlt_; }
    const std::vector<uint8_t>& bin() const { return bin_; }
    const std::vector<uint8_t>& buffer(int i) const { return i == 0 ? vlt_ : bin_; }

    // Bounds-checked reads in the vault's byte order (throw sk8::Error past the end).
    uint16_t u16(int buf, size_t off) const;
    uint32_t u32(int buf, size_t off) const;
    uint64_t u64(int buf, size_t off) const;

    const std::vector<Chunk>& chunks() const { return chunks_; }
    const Chunk* chunk(uint32_t tag) const;                  // the last chunk of that tag
    const std::vector<uint64_t>& dep_ids() const { return dep_ids_; }
    const std::vector<std::string>& dep_names() const { return dep_names_; }
    const std::vector<Export>& exports() const { return exports_; }
    const std::vector<Fixup>& fixups() const { return fixups_; }   // up to the first unknown kind, as stored
    // The pointer stored at (buffer, offset) (kind 3 or 4), or null. Later fixups of one slot win (vault.py).
    const Pointer* pointer(int buf, uint32_t off) const;
    // A direct pointer (kind 3) stored in the .vlt at `off`: true + (buffer, offset).
    bool ptr(uint32_t off, int* buf, uint32_t* to) const;
    // All kind 3 pointers: (location buffer, location) -> pointer.
    const std::unordered_map<uint64_t, Pointer>& pointers() const { return pointers_; }

    // .bin strings of the StrE chunk (Latin-1 bytes, non-empty ones, in order).
    const std::vector<std::string>& strings() const { return strings_; }
    // Records by export: class key -> offset, (class, row) -> offset (last export wins), database record (-1: none).
    const std::map<uint64_t, uint32_t>& classes() const { return classes_; }
    const std::map<std::pair<uint64_t, uint64_t>, uint32_t>& collections() const { return collections_; }
    const std::vector<std::pair<uint64_t, uint64_t>>& collection_order() const { return coll_order_; }   // first seen
    int64_t database() const { return database_; }

    // vault_build._strings_in: the text pointers located in buffers[buf][start, end): (offset - start, text) for
    // pointers to the start of a string, (offset - start, text, delta) for pointers into one (an end pointer).
    void strings_in(int buf, uint32_t start, uint32_t end, std::vector<std::pair<uint32_t, std::string>>* strings,
                    std::vector<std::tuple<uint32_t, std::string, uint32_t>>* inner) const;
    // Export object id of the collection record at `off` (last export there), 0 if none.
    uint64_t collection_export_id(uint32_t off) const;

private:
    std::string name_;
    sk8::Endian e_;
    std::vector<uint8_t> vlt_, bin_;
    std::vector<Chunk> chunks_;
    std::vector<uint64_t> dep_ids_;
    std::vector<std::string> dep_names_;
    std::vector<Export> exports_;
    std::vector<Fixup> fixups_;
    std::unordered_map<uint64_t, Pointer> pointers_;     // key (buf << 32) | location; kind 3 and 4
    std::vector<std::string> strings_;
    std::map<uint64_t, uint32_t> classes_;
    std::map<std::pair<uint64_t, uint64_t>, uint32_t> collections_;
    std::vector<std::pair<uint64_t, uint64_t>> coll_order_;
    int64_t database_ = -1;
    // strings_in caches (built on first use)
    mutable bool idx_built_ = false;
    mutable std::vector<std::pair<int, uint64_t>> targets_;                       // sorted kind 3 targets
    mutable std::vector<std::vector<std::pair<uint32_t, Pointer>>> by_loc_;       // per location buffer, sorted
    mutable std::unordered_map<uint32_t, uint64_t> export_at_;
    void build_index() const;
};

// ---- a database of vaults -------------------------------------------------------------------------------------------

struct Field {
    uint64_t key = 0;
    std::string name;       // Names lookup (or hex)
    uint64_t type_id = 0;
    std::string type;       // type name from the database's type table (or hex)
    uint16_t offset = 0, size = 0, max = 0;
    uint8_t flags = 0, align = 0;
};

struct EntryRef {
    uint32_t slot = 0;      // vlt offset of the value word
    uint32_t word = 0;      // the word as a number in the vault's byte order
    uint16_t tidx = 0;
    uint8_t nflags = 0, eflags = 0;
};
struct CollectionHeader {
    const Vault* v = nullptr;
    uint32_t off = 0;
    uint64_t id = 0, cls = 0, parent = 0;
    std::vector<uint64_t> types;                         // all type slots
    std::vector<std::pair<uint64_t, EntryRef>> entries;  // in record order
    const EntryRef* entry(uint64_t key) const;           // the last entry of that key
};

struct RawValue {
    bool found = false;     // false: no entry on the row or its parents, and no static / layout value
    enum Source { kNone, kInline, kEntry, kStatic, kLayout } source = kNone;
    bool has_bytes = false; // kEntry with a null data pointer: found, but no bytes
    std::vector<uint8_t> bytes;
    const char* source_name() const;   // "inline", "entry", "static", "layout"
};

class Database {
public:
    // The vaults are read together (a later vault's class / row of the same key wins). Adds every vault string and
    // type name to `names` (kept by reference: Field names are looked up there).
    Database(std::vector<std::shared_ptr<Vault>> vaults, Names& names);

    const std::vector<std::shared_ptr<Vault>>& vaults() const { return vaults_; }
    Names& names() const { return *names_; }

    // The type table of the (first) database record: [(name, size)] in order; type key -> name.
    const std::vector<std::pair<std::string, uint32_t>>& type_table() const { return type_table_; }
    const std::unordered_map<uint64_t, std::string>& type_names() const { return type_names_; }

    bool has_class(uint64_t cid) const { return classes_.count(cid) != 0; }
    // (vault, class record offset); throws when missing.
    std::pair<const Vault*, uint32_t> class_record(uint64_t cid) const;
    uint32_t class_layout_size(uint64_t cid) const;   // ClassLoadData +0x1C
    std::vector<Field> fields(uint64_t cid) const;    // definitions in stored order
    const Field* field(const std::vector<Field>& fs, const std::string& name_or_hex) const;

    bool has_collection(uint64_t cid, uint64_t kid) const { return colls_.count({cid, kid}) != 0; }
    std::pair<const Vault*, uint32_t> collection_record(uint64_t cid, uint64_t kid) const;
    std::vector<uint64_t> class_collections(uint64_t cid) const;   // vault.py order (first seen)
    CollectionHeader collection_header(uint64_t cid, uint64_t kid) const;
    uint32_t key_shift(uint64_t cid, uint64_t kid) const;         // CollectionLoadData +0x1C
    // The rows from `kid` up through its parents (kid first).
    std::vector<uint64_t> lineage(uint64_t cid, uint64_t kid) const;

    // A field's raw bytes as the game resolves it: own entry, then the parents' entries, then the class static data,
    // then the row's layout block (vault.py Database.raw_value). Arrays come with their 8-byte header.
    RawValue raw_value(uint64_t cid, uint64_t kid, const Field& f) const;

private:
    std::vector<std::shared_ptr<Vault>> vaults_;
    Names* names_;
    std::vector<std::pair<std::string, uint32_t>> type_table_;
    std::unordered_map<uint64_t, std::string> type_names_;
    std::map<uint64_t, std::pair<const Vault*, uint32_t>> classes_;
    std::map<std::pair<uint64_t, uint64_t>, std::pair<const Vault*, uint32_t>> colls_;
    std::vector<std::pair<uint64_t, uint64_t>> coll_order_;
    void read_types(const Vault& v);
};

// Skate 3 db.big: data/db/skaterschema.vlt/.bin + skatercollections.vlt/.bin of the player's copy (vault.py
// load_skate3).
Database load_skate3_db(const sk8mods_conv::Skate3Copy& s3, Names& names);
// A vault pair from files (e.g. Skate 1's <data>/db/skater.vlt + skater.bin; PC = sk8::kLittle).
std::shared_ptr<Vault> load_vault_files(const std::string& vlt_path, const std::string& bin_path, const std::string& name,
                                        sk8::Endian e);

// ---- rows as records (vault_build.py decompile_row) ---------------------------------------------------------------

// A value block: raw bytes as stored + the text pointers inside it.
struct Value {
    std::vector<uint8_t> raw;
    std::vector<std::pair<uint32_t, std::string>> strings;                 // (offset, Latin-1 text)
    std::vector<std::tuple<uint32_t, std::string, uint32_t>> inner;        // (offset, text, delta into the text)
    std::vector<std::pair<uint32_t, std::vector<uint8_t>>> blobs;          // Attrib::Blob data (offset of the ptr)
};
struct RowEntry {
    uint64_t key = 0, type_id = 0;
    Value value;
    bool inline_ = false;
    uint8_t node_flags = 0, entry_flags = 0;
    uint32_t align = 0;          // 1 << the field's align when the class defines the key, else 0
};
struct Row {
    uint64_t class_id = 0, id = 0, parent = 0;
    uint64_t export_id = 0;      // 0: none
    uint32_t key_shift = 0;
    std::vector<uint64_t> types; // the types in use
    std::vector<RowEntry> entries;
    bool has_layout = false;
    Value layout;                // padded with zeros to the class layout size
    uint32_t layout_align = 0, layout_used = 0;
};
Row decompile_row(const Database& db, uint64_t cid, uint64_t kid);

} // namespace s3vault
