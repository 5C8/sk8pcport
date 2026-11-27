// rw::core types (packages/rwarena_base, rwcore objecttypes.h): the ones every arena is made of.
#include "sk8conv/typedesc.h"

namespace sk8 {

namespace {

// ---- RWOBJECTTYPE_ARENALOCALATOMTABLE (0x10010)
// rw::core::atom::StaticAtomTable (include/cmn/rw/core/atom/staticatomtable.h:38-54, fixup
// source/atom/staticatomtable.cpp:510-532 RefixMembers). The object is the table's whole memory
// block: `Members* table` at 0, an offset from the object like the four pointers inside Members.
//   Members { char* atomNames; char* atomNameTail; u32* stringIndex; u16* idArray;
//             u16 numAtomIDs, freeAtomIDs, nextAvailableID; }
// stringIndex and idArray hold numAtomIDs + freeAtomIDs entries (the table's capacity); the
// names are bytes from atomNames to the end of the block.
void atom_table_custom(SwapContext& c, uint32_t base) {
    uint32_t members = c.r32(base);
    if (!members) return;
    uint32_t names = c.r32(members + 0), tail = c.r32(members + 4);
    uint32_t string_index = c.r32(members + 8), id_array = c.r32(members + 12);
    uint32_t capacity = uint32_t(c.r16(members + 16)) + c.r16(members + 18);
    c.swap(members, 4, 4);
    c.swap(members + 16, 2, 3);
    if (string_index) c.swap(string_index, 4, capacity);
    if (id_array) c.swap(id_array, 2, capacity);
    if (names) {
        if (tail < names) throw Error("atom table: name tail before the names");
        // the name block runs to whichever array or the object end follows it
        uint32_t end = uint32_t(c.size());
        for (uint32_t other : {string_index, id_array, members})
            if (other > names && other < end) end = other;
        c.claim(names, end - names);
    }
}
const FieldDesc kAtomTableFields[] = {
    SK8_PTR_OBJ_OPAQUE("table", 0x00),          // -> Members, walked by atom_table_custom
};
SK8_STRUCT_DESC(kAtomTable, "StaticAtomTable", 4, kAtomTableFields, atom_table_custom);

// ---- RWOBJECTTYPE_BITTABLE (0x1000F)
// rw::BitTable (packages/rwarena_base/1.00.01/include/cmn/rw/core/bittable/bittable.h; fixup
// source/bittable/rwbittable.cpp:208 does nothing: no pointers). Layout: see kBitTableFields.
// Described in types_simple.cpp only if the census shows it ships; it does not (0 objects).

} // namespace

void register_types_core() {
    // Not dictionary objects, or objects without bytes.
    register_type({0x00000000, "NULL", TypeClass::NoData, nullptr, "rwarena.cpp:1459 (rwArenaOpen): passthrough"});
    register_type({0x00010004, "SECTIONMANIFEST", TypeClass::Container, nullptr, "rwarenasections.cpp; converter: arena.cpp"});
    register_type({0x00010005, "SECTIONTYPES", TypeClass::Container, nullptr, "rwarenasections.cpp; converter: arena.cpp"});
    register_type({0x00010006, "SECTIONEXTERNALARENAS", TypeClass::Container, nullptr, "rwarenasections.cpp; converter: arena.cpp"});
    register_type({0x00010007, "SECTIONSUBREFERENCES", TypeClass::Container, nullptr, "rwarenasections.cpp; converter: arena.cpp"});
    register_type({0x00010008, "SECTIONATOMS", TypeClass::Container, nullptr, "rwarenasections.cpp; converter: arena.cpp"});
    // Typeless blocks: the object that references one knows what is in it.
    register_type({0x00010000, "NA", TypeClass::OwnerDriven, nullptr, "rwarena.cpp:1459: passthrough"});
    register_type({0x00010002, "RAW", TypeClass::OwnerDriven, nullptr, "rwarena.cpp:1459: passthrough; survey_assets.md 2.6"});
    static const char* const kResNames[15] = {
        "BASERESOURCE_DISPOSABLE", "BASERESOURCE_PHYSICAL", "BASERESOURCE_UNINITIALIZED", "BASERESOURCE_DISPOSABLE_UNINIT",
        "BASERESOURCE_5", "BASERESOURCE_6", "BASERESOURCE_7", "BASERESOURCE_8", "BASERESOURCE_9",
        "BASERESOURCE_10", "BASERESOURCE_11", "BASERESOURCE_12", "BASERESOURCE_13", "BASERESOURCE_14",
        "BASERESOURCE_15"};
    for (uint32_t i = 0; i < 15; ++i)
        register_type({0x00010030 + i, kResNames[i], TypeClass::OwnerDriven, nullptr,
                       "rwarenabaseresources.cpp:79: passthrough; survey_assets.md 2.1"});
    register_type({0x00010010, "ARENALOCALATOMTABLE", TypeClass::Described, &kAtomTable,
                   "staticatomtable.h:38-54, staticatomtable.cpp:510-532"});
}

} // namespace sk8
