// RW4 arena container (rw::core::arena): parse any 32-bit layout, write any 32-bit layout.
//
// An arena file is its base resources concatenated. Resource 0 (main memory) holds
//   ArenaFileHeader (28) + Arena (0x44 + 20*N + 4, N = base resource classes)
//   section manifest + Types / ExternalArenas / Subreferences / Atoms sections
//   the main-memory objects
//   the dictionary (24 bytes per object), subreference records, subreference dictionary
// followed by resources 1..N-1 (on xbox2: disposable, physical = GPU data).
// Struct layouts: docs/survey_assets.md section 1.4; game code: packages/rwarena_base.
//
// The model keeps every container field as a host integer and every object as a byte block, so
// write() can emit a different byte order and lay objects out again after sizes or alignments
// change. Object *contents* are not touched here: convert.h / typedesc.h swap them.
#pragma once
#include "sk8conv/endian.h"

#include <array>
#include <string>
#include <vector>

namespace sk8 {

enum : uint32_t {
    kTypeNull = 0x00000000,
    kTypeNA = 0x00010000,
    kTypeRaw = 0x00010002,
    kTypeSectionManifest = 0x00010004,
    kTypeSectionTypes = 0x00010005,
    kTypeSectionExternalArenas = 0x00010006,
    kTypeSectionSubreferences = 0x00010007,
    kTypeSectionAtoms = 0x00010008,
    kTypeBaseResourceStart = 0x00010030,     // class i > 0 has type id 0x10030 + i - 1
    kTypeBaseResourceEnd = 0x0001003F,
};

const unsigned kMaxResources = 8;
const uint32_t kDictEntrySize = 24;          // 32-bit layouts
const uint32_t kObjectIndexBits = 22;        // object id = (section << 22) | index

inline bool is_base_resource_type(uint32_t t) { return t >= kTypeBaseResourceStart && t <= kTypeBaseResourceEnd; }

// One on-disc arena flavour.
struct ArenaTarget {
    char tag[4];            // platform tag in the magic, 3 chars + NUL
    Endian endian;
    uint8_t pointer_bits;
    uint8_t pointer_align;
    unsigned num_resources;
    const char* name;
};
const ArenaTarget& target_xb2();     // Xbox 360: "xb2", big-endian, 32-bit, 5 base resource classes
const ArenaTarget& target_w32();     // RW4w32: "w32", little-endian, 32-bit, 5 classes (xbox2 set)
// Experimental: "w32" with the 4 classes of EA's own PC RW4 (Spore). Not used by the converter
// yet; see README.md "Base resource classes". Needs a ResourceRemap.
const ArenaTarget& target_w32_4();
// PS3: "ps3", big-endian, 32-bit, 6 base resource classes. Read only (convert_arena normalises it to the Xbox
// model with ps3_to_xb2, renderengine.h, before the Xbox -> PC path).
const ArenaTarget& target_ps3();
// The PC output format (docs/DECISIONS.md, last row): authentic PC RW4 = "w32" with 4 base
// resource descriptors + 5 target resources (Arena struct 0x98, as Spore's PC files). Every
// converter output path writes this; target_w32() (Xbox class set) is for round-trip tests only.
inline const ArenaTarget& target_pc() { return target_w32_4(); }
// Xbox classes -> PC classes: PHYSICAL (2, type 0x10031) joins DISPOSABLE (1, type 0x10030).
// Throws when the arena uses Xbox classes 1, 3 or 4 (non-zero size, used size or objects): the
// shipped data never does, and their data would collide with the GPU data. No-op on a 4-class arena.
struct Arena;
void remap_xb2_to_pc(Arena& a);
// Target of an arena file: magic, endian / pointer bytes, and the class count implied by the
// Arena struct size (sections offset). nullptr if it is not a supported flavour.
const ArenaTarget* target_of(const uint8_t* file, size_t n);

// How base resource classes of one target map onto another's (index = source class). Class 0
// (main memory) must map to 0; no other class may map to 0, because a main-memory object needs a
// real object type.
struct ResourceRemap {
    uint8_t to[kMaxResources];
};
// xbox2 {main, disposable, physical, uninitialized, disposable uninitialized} onto a 4-class
// {main, disposable, uninitialized, disposable uninitialized}: physical data joins disposable.
const ResourceRemap& remap_xb2_to_4();

bool is_arena(const uint8_t* p, size_t n);   // magic prefix and suffix only

struct ArenaObject {
    uint32_t index = 0;
    uint32_t offset = 0;        // from the start of its resource
    uint32_t reloc = 0;
    uint32_t size = 0;
    uint32_t align = 0;
    uint32_t type_index = 0;
    uint32_t type_id = 0;
    unsigned resource = 0;
    unsigned order_class = 0;   // layout sort key ahead of `offset` (the class it was read from)
    std::vector<uint8_t> data;  // the object's bytes (size may be changed before write())
    std::vector<uint8_t> tail;  // non-zero bytes between this object and the next, kept with it
    int64_t gap = -1;           // >= 0: explicit distance from the previous object's end (the
                                // original layout did not follow the alignment rule)
    bool in_file = true;        // false: lies past the end of its resource (definition arenas)
    // Pointers inside `data` that hold an offset from the start of the arena (main memory). The
    // content swap records them (FieldKind::OffsetArena, SwapContext::arena_pointer) together
    // with the byte order the slot is in afterwards; write() re-targets them when objects move.
    struct ArenaPointer {
        uint32_t at = 0;        // offset of the 32-bit slot in `data`
        bool big = true;        // byte order of the slot
    };
    std::vector<ArenaPointer> arena_ptrs;
    void note_arena_pointer(uint32_t at, bool big);     // adds or updates the record for `at`
};

struct SubrefRecord {
    uint32_t object_id = 0, offset = 0;
};

struct Arena {
    const ArenaTarget* target = nullptr;
    // ArenaFileHeader
    std::array<uint8_t, 4> major{}, minor{};
    uint32_t build_no = 0;
    // Arena
    uint32_t id = 0, num_entries = 0, num_used = 0, alignment = 0, virt = 0;
    uint32_t dict_offset = 0, sections_offset = 0, base = 0, unfix_context = 0, fix_context = 0;
    uint32_t res_size[kMaxResources] = {}, res_align[kMaxResources] = {};
    uint32_t res_used_size[kMaxResources] = {}, res_used_align[kMaxResources] = {};
    uint32_t res_ptr[kMaxResources] = {};
    uint32_t arena_group = 0;
    // Sections
    std::vector<uint32_t> types;                 // Types section: type ids
    uint32_t ext_reserved[3] = {};               // ExternalArenas: arena id, 0xFFB00000, arena id
    std::vector<uint32_t> ext_arenas;            // all slots, including the 3 reserved zero ones
    uint32_t subref_after_refix[2] = {};         // m_dictAfterRefix, m_recordsAfterRefix
    uint32_t subref_num_entries = 0;
    uint32_t subref_dict_offset = 0, subref_records_offset = 0;
    std::vector<SubrefRecord> subrefs;
    std::vector<std::array<uint32_t, 6>> subref_dict;   // dictionary entries of the subreferences
    uint32_t atoms_num_entries = 0, atom_table = 0;
    // Objects, in dictionary order
    std::vector<ArenaObject> objects;
    // Layout details kept for exact rebuilds
    std::vector<uint8_t> res0_tail;              // non-zero bytes after the subreference dictionary
    uint32_t res_end_align[kMaxResources] = {};  // alignment that reproduces a resource's end padding
    uint32_t res_end_pad[kMaxResources] = {};    // ... or a byte count when no alignment does
    std::vector<uint8_t> file_tail;              // bytes after the last resource
    bool definition_arena = false;               // has objects past the end of a resource
    uint32_t file_size = 0;

    unsigned resource_of(uint32_t type_id) const;
    // Throws sk8::Error with a description when the data is not a well-formed arena.
    static Arena parse(const uint8_t* data, size_t n);
    // Serialises for `t` (same pointer size and class count; see remap_resources). Lays every object out again; with unchanged
    // objects and the source target the output equals the input byte for byte.
    std::vector<uint8_t> write(const ArenaTarget& t);
    // Re-targets the model to a flavour with different base resource classes: base-resource
    // objects get the type id of their new class, descriptors are re-indexed. Follow with write(t).
    void remap_resources(const ArenaTarget& t, const ResourceRemap& map);
    // Appends an object and returns its index (= its object id in section 0).
    uint32_t add_object(uint32_t type_id, std::vector<uint8_t> data, uint32_t align);
};

const char* rw_type_name(uint32_t type_id);      // "?" when unknown

} // namespace sk8
