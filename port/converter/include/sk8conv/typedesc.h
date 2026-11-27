// Per-type field descriptions: one declarative table per arena object type says where every
// scalar and pointer is. The table drives the byte swap today (xb2 -> RW4w32 and back) and
// carries what a later pointer-widening pass (RW4w64) needs: which fields are pointers and of
// what kind.
//
// Adding a type: see README.md "Adding a type description". In short, write a FieldDesc table
// and a StructDesc in a src/types_<lane>.cpp, register it with register_type() from that file's
// register_types_<lane>(), and call that from register_all_types() (typedesc.cpp).
#pragma once
#include "sk8conv/arena.h"
#include "sk8conv/endian.h"

#include <memory>
#include <string>
#include <vector>

namespace sk8 {

enum class FieldKind : uint8_t {
    U8,             // also char / bool: never swapped, but claimed
    U16,
    U32,
    U64,
    F32,
    F64,
    ObjectId,       // u32 arena object id ((section << 22) | index), a pointer after fixup
    OffsetObject,   // u32 offset from the start of the object, a pointer after fixup
    OffsetArena,    // u32 offset from the start of the arena, a pointer after fixup
    PointerSlot,    // pointer-sized slot that holds a plain number in the file (an enum or index
                    // the fixup replaces by a pointer): 32 bits here, widens with the pointer size
    Bytes,          // opaque bytes: claimed, not swapped
    Struct,         // nested struct described by `sub`
};

unsigned field_width(FieldKind k);          // bytes of one element in the 32-bit layout (0 for Struct)
bool field_is_pointer(FieldKind k);

struct StructDesc;
class SwapContext;

// Element counts: a literal, or a reference to a u8/u16/u32 field of the same struct.
struct Count {
    uint32_t fixed = 1;
    const char* field = nullptr;            // name of the sibling field that holds the count
    bool to_end = false;                    // as many whole elements as fit before the object's end
    constexpr Count() = default;
    constexpr Count(uint32_t n) : fixed(n) {}
    constexpr Count(int n) : fixed(uint32_t(n)) {}
    constexpr Count(const char* f) : fixed(0), field(f) {}
};
constexpr Count to_end() {
    Count c;
    c.to_end = true;
    return c;
}

struct FieldDesc {
    const char* name;
    uint32_t offset;                // from the start of the struct (32-bit layout)
    FieldKind kind;
    Count count;                    // elements stored inline at `offset`
    const StructDesc* sub;          // Struct elements
    // For OffsetObject / OffsetArena fields: what the offset points at (an array of `target_kind`
    // or of `target_sub` structs). FieldKind::Bytes with a zero count = not followed (the
    // pointee is described elsewhere or by the custom hook).
    FieldKind target_kind;
    Count target_count;
    const StructDesc* target_sub;
};

struct StructDesc {
    const char* name;
    uint32_t size;                  // sizeof in the 32-bit layout (stride of arrays of it)
    const FieldDesc* fields;
    uint32_t num_fields;
    // Optional hook for what a table cannot say (variable layouts, unions, data owned in another
    // object). Runs after the fields; `offset` is the struct's offset in the object.
    void (*custom)(SwapContext& ctx, uint32_t offset);
};

// Field table helpers. Offsets are written out explicitly: they are checked against the header
// by eye, and the same tables will later be re-based for 64-bit layouts.
#define SK8_FIELD(name, off, kind) {name, off, sk8::FieldKind::kind, sk8::Count(1), nullptr, sk8::FieldKind::Bytes, sk8::Count(0), nullptr}
#define SK8_ARRAY(name, off, kind, count) {name, off, sk8::FieldKind::kind, sk8::Count(count), nullptr, sk8::FieldKind::Bytes, sk8::Count(0), nullptr}
#define SK8_TO_END(name, off, kind) {name, off, sk8::FieldKind::kind, sk8::to_end(), nullptr, sk8::FieldKind::Bytes, sk8::Count(0), nullptr}
#define SK8_STRUCT(name, off, desc, count) {name, off, sk8::FieldKind::Struct, sk8::Count(count), &desc, sk8::FieldKind::Bytes, sk8::Count(0), nullptr}
#define SK8_STRUCT_TO_END(name, off, desc) {name, off, sk8::FieldKind::Struct, sk8::to_end(), &desc, sk8::FieldKind::Bytes, sk8::Count(0), nullptr}
// pointer to `count` scalars / structs, relative to the object or the arena
#define SK8_PTR_OBJ(name, off, tkind, tcount) {name, off, sk8::FieldKind::OffsetObject, sk8::Count(1), nullptr, sk8::FieldKind::tkind, sk8::Count(tcount), nullptr}
#define SK8_PTR_OBJ_STRUCT(name, off, desc, tcount) {name, off, sk8::FieldKind::OffsetObject, sk8::Count(1), nullptr, sk8::FieldKind::Struct, sk8::Count(tcount), &desc}
#define SK8_PTR_OBJ_OPAQUE(name, off) {name, off, sk8::FieldKind::OffsetObject, sk8::Count(1), nullptr, sk8::FieldKind::Bytes, sk8::Count(0), nullptr}
#define SK8_PTR_ARENA_OPAQUE(name, off) {name, off, sk8::FieldKind::OffsetArena, sk8::Count(1), nullptr, sk8::FieldKind::Bytes, sk8::Count(0), nullptr}
#define SK8_STRUCT_DESC(var, name, size, fields, custom) \
    static const sk8::StructDesc var = {name, size, fields, uint32_t(sizeof(fields) / sizeof(fields[0])), custom}

enum class TypeClass : uint8_t {
    Described,      // `root` describes the whole object
    NoData,         // objects of this type carry no bytes to convert (NULL)
    Container,      // not a dictionary object: handled by the arena container code (sections)
    OwnerDriven,    // typeless bytes (RAW, base resources): the objects that reference a block
                    // must claim its bytes; unclaimed non-zero bytes are an error
};

struct TypeDesc {
    uint32_t type_id;
    const char* name;
    TypeClass cls;
    const StructDesc* root;         // Described only
    const char* source;             // where the layout / fixup is in the game source
};

// Registry. register_all_types() is idempotent and thread-safe to call before any worker starts.
void register_type(const TypeDesc& t);
void register_all_types();
const TypeDesc* find_type(uint32_t type_id);
std::vector<const TypeDesc*> all_types();
const char* type_class_name(TypeClass c);
// "described", "owner-driven", "container", "no-data" or "UNDESCRIBED"
const char* type_status(uint32_t type_id);

// Lane registration functions (one per src/types_*.cpp).
void register_types_core();
void register_types_simple();
void register_types_renderengine();  // src/types_renderengine.cpp
void register_types_collision();    // src/types_collision.cpp
void register_types_pegasus();      // src/types_pegasus.cpp (calls the src/types_pegasus_*.cpp files)

class ArenaSwap;

// Swaps one object in place and tracks which bytes have been accounted for.
class SwapContext {
public:
    SwapContext(uint8_t* data, size_t size, Endian from, ArenaSwap* arena = nullptr, uint32_t object_index = 0);
    size_t size() const { return size_; }
    Endian from() const { return from_; }
    ArenaSwap* arena() const { return arena_; }
    uint32_t object_index() const { return index_; }

    // Values as they are in the source byte order, whether or not the bytes were swapped already.
    uint8_t r8(uint32_t off) const;
    uint16_t r16(uint32_t off) const;
    uint32_t r32(uint32_t off) const;

    // Swap `count` elements of `width` bytes at `off` and claim them. Claiming a byte twice is an
    // error unless the second claim is identical (same width, same element boundaries): two
    // pointers to one array are legal.
    void swap(uint32_t off, unsigned width, uint64_t count = 1);
    void claim(uint32_t off, uint64_t n);                    // opaque bytes
    // Swap a 32-bit slot that holds an offset from the start of the arena and record it on the
    // object (ArenaObject::arena_ptrs), so Arena::write can re-target it when objects move.
    // FieldKind::OffsetArena fields do this by themselves; hooks call it for pointers they find.
    void arena_pointer(uint32_t off);
    void apply(const StructDesc& d, uint32_t off, uint64_t count = 1);
    void apply_field_array(FieldKind kind, const StructDesc* sub, uint32_t off, uint64_t count);

    bool claimed(uint32_t off) const { return mark_[off] != 0; }
    // Bytes nothing claimed. Zero bytes are harmless (the same in either byte order) and are
    // counted separately from non-zero ones, which mean the description is incomplete.
    void unclaimed(uint64_t* zero_bytes, uint64_t* nonzero_bytes, uint32_t* first_nonzero) const;
    uint64_t swapped_bytes() const { return swapped_; }
private:
    void need(uint32_t off, uint64_t n, const char* what) const;
    uint8_t* p_;
    size_t size_;
    Endian from_;
    ArenaSwap* arena_;
    uint32_t index_;
    std::vector<uint8_t> mark_;     // 0 free, 1/2/4/8 swapped element width (bit 7: element start), 0x40 opaque
    uint64_t swapped_ = 0;
};

struct TypeIssue {
    uint32_t type_id = 0;
    uint32_t objects = 0;
    std::string what;
};

// Swaps the object contents of a parsed arena from byte order `from` to the other one.
class ArenaSwap {
public:
    ArenaSwap(Arena& arena, Endian from);
    Arena& arena() { return arena_; }
    // Context of an object (created on first use), for hooks that claim bytes in a block they own.
    SwapContext& object(uint32_t index);
    // Resolves an object id of this arena: section 0 = dictionary index, section 2 = subreference.
    // Returns false for ids of other arenas / null ids.
    bool resolve(uint32_t object_id, uint32_t* index, uint32_t* offset) const;

    // Runs every described object, then checks owner-driven blocks and unclaimed bytes.
    // strict = true: undescribed types and unclaimed owner-driven data are issues (the converter).
    // strict = false: they are skipped and left untouched (the per-type self test).
    void run(bool strict);
    const std::vector<TypeIssue>& issues() const { return issues_; }
    bool ok() const { return issues_.empty(); }
    std::string issues_text() const;
    // per-type statistics of this run: objects swapped
    struct Stat {
        uint32_t type_id;
        uint32_t objects;
        uint64_t bytes;
    };
    const std::vector<Stat>& stats() const { return stats_; }
private:
    void issue(uint32_t type_id, const std::string& what);
    Arena& arena_;
    Endian from_;
    std::vector<std::unique_ptr<SwapContext>> ctx_;
    std::vector<TypeIssue> issues_;
    std::vector<Stat> stats_;
};

} // namespace sk8
