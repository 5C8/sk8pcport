// Pegasus bookkeeping types that sit in (nearly) every arena: TABLEOFCONTENTS, VERSIONDATA,
// STATSDATA. Layouts from packages/pegasus/0.0.22 (include/pegasus/*.h, src/*.cpp); every
// statement about the shipped data was checked on all instances (tests/pegasus).
#include "pegasus_util.h"

namespace sk8 {

namespace {

using namespace peg;

// ---- RWOBJECTTYPE_TABLEOFCONTENTS (0xEB000B)
// pegasus::tTableOfContents, include/pegasus/tableofcontents.h:30-66; fixup src/tableofcontents.cpp:100-137:
// m_pTypeMap, m_pArray, m_pNames are offsets from the table; per entry m_pObject is an arena object
// id (ReplaceIdWithObject) and m_Name, when not 0, an offset from the table.
//   0x00 u32 m_uiItemsCount
//   0x04 tTOCEntry* m_pArray        -> m_uiItemsCount entries (always 0x14 in the shipped data)
//   0x08 tStringPtr m_pNames        -> the names, NUL-terminated, one after another
//   0x0C u32 m_uiTypeCount
//   0x10 tTypeMap* m_pTypeMap       -> m_uiTypeCount x {RwObjectType m_Type; u32 m_uiIndex}
// tTOCEntry (24 bytes; the u64 gives the struct 8-byte alignment although the array starts at 0x14):
//   0x00 tStringPtr m_Name; 0x04 4 bytes padding (uninitialised: 0xFEFFFFFF or 0x7C0F1678 in the
//   shipped files); 0x08 u64 m_uiGuid; 0x10 RwObjectType m_Type (an rw type id, or for textures a
//   hash: 0xAC462E4A / 0x2D6D1D93); 0x14 void* m_pObject
// Shipped layout (all 58,831): header, entries, names, type map, and nothing else.
void toc_custom(SwapContext& c, uint32_t base) {
    const uint32_t n = c.r32(base + 0x00), entries = c.r32(base + 0x04), names = c.r32(base + 0x08);
    const uint32_t ntypes = c.r32(base + 0x0C), type_map = c.r32(base + 0x10);
    expect(entries == 0x14, "tTableOfContents: entry array is not at 0x14");
    expect(names == entries + 24ull * n, "tTableOfContents: names do not follow the entries");
    expect(type_map >= names && type_map + 8ull * ntypes == c.size(), "tTableOfContents: type map does not end the object");
    claim_strings(c, names, type_map, "tTableOfContents names");
    // (the padding between the last name and the 4-aligned type map is uninitialised memory)
    for (uint32_t i = 0; i < n; ++i) {
        const uint32_t e = entries + 24 * i;
        const uint32_t name = c.r32(e);
        if (name) check_string_ref(c, name, names, type_map, "tTOCEntry.m_Name");
        check_object_id(c, e + 0x14, false, "tTOCEntry.m_pObject", {});
        // a base resource type id would have to follow the PC class numbering (0x10031 -> 0x10030);
        // none ships (TOC entries name dictionary objects), so it is refused rather than guessed
        expect(!is_base_resource_type(c.r32(e + 0x10)), "tTOCEntry.m_Type is a base resource type id");
    }
    for (uint32_t i = 0; i < ntypes; ++i)
        expect(c.r32(type_map + 8 * i + 4) <= n, "tTypeMap: first-entry index past the entry count");
}
const FieldDesc kTocEntryFields[] = {
    SK8_FIELD("m_Name", 0x00, OffsetObject),
    SK8_ARRAY("pad", 0x04, Bytes, 4),
    SK8_FIELD("m_uiGuid", 0x08, U64),
    SK8_FIELD("m_Type", 0x10, U32),
    SK8_FIELD("m_pObject", 0x14, ObjectId),
};
SK8_STRUCT_DESC(kTocEntry, "tTOCEntry", 24, kTocEntryFields, nullptr);
const FieldDesc kTocTypeMapFields[] = {
    SK8_FIELD("m_Type", 0x00, U32),
    SK8_FIELD("m_uiIndex", 0x04, U32),
};
SK8_STRUCT_DESC(kTocTypeMap, "tTableOfContents::tTypeMap", 8, kTocTypeMapFields, nullptr);
const FieldDesc kTocFields[] = {
    SK8_FIELD("m_uiItemsCount", 0x00, U32),
    SK8_PTR_OBJ_STRUCT("m_pArray", 0x04, kTocEntry, "m_uiItemsCount"),
    SK8_PTR_OBJ_OPAQUE("m_pNames", 0x08),               // claimed by toc_custom
    SK8_FIELD("m_uiTypeCount", 0x0C, U32),
    SK8_PTR_OBJ_STRUCT("m_pTypeMap", 0x10, kTocTypeMap, "m_uiTypeCount"),
};
SK8_STRUCT_DESC(kToc, "tTableOfContents", 20, kTocFields, toc_custom);

// ---- RWOBJECTTYPE_VERSIONDATA (0xEB0008)
// pegasus::tVersionData, include/pegasus/versiondata.h:33-44 {u32 m_uiVersion; u32 m_uiRevision};
// fixup src/versiondata.cpp:117 (nothing). Shipped: 8 bytes, or 16 with 8 zero bytes after the
// struct (5,734 arenas); revision 0 everywhere; version 22 (tVersionData::VERSION) except three
// stale arenas the game itself refuses (CheckArenaVersion, versiondata.cpp:190):
// content/missing_model.rx2 and content/textures/missingtexture.rx2 (19) and
// aipaths.big AIPATH_Challenge_fp_u3_tutorial03.rx2 (21). They are converted like the others: the
// objects in them pass the same layout checks as the version 22 ones.
void version_custom(SwapContext& c, uint32_t base) {
    expect(c.size() == 8 || c.size() == 16, "tVersionData: size is not 8 or 16");
    const uint32_t v = c.r32(base);
    expect(v == 22 || v == 21 || v == 19, "tVersionData: unknown pegasus data version");
    claim_zero(c, base + 8, c.size() - 8, "tVersionData");
}
const FieldDesc kVersionFields[] = {
    SK8_FIELD("m_uiVersion", 0x00, U32),
    SK8_FIELD("m_uiRevision", 0x04, U32),
};
SK8_STRUCT_DESC(kVersion, "tVersionData", 8, kVersionFields, version_custom);

// ---- RWOBJECTTYPE_STATSDATA (0xEB0015)
// pegasus::tStatsData, include/pegasus/statsdata.h:126-127 {int m_iNumStats; int* m_pStats};
// fixup src/statsdata.cpp:148-170: m_pStats is an offset from the object. Initialize
// (statsdata.cpp:98) puts the table right after the struct. Shipped: m_pStats == 8 and the
// object is exactly 8 + 4 * m_iNumStats bytes (77 stats; one arena has 49).
void stats_custom(SwapContext& c, uint32_t base) {
    expect(c.r32(base + 4) == 8, "tStatsData: table is not at offset 8");
    expect(8 + 4ull * c.r32(base) == c.size(), "tStatsData: stat count does not match the object size");
}
const FieldDesc kStatsFields[] = {
    SK8_FIELD("m_iNumStats", 0x00, U32),
    SK8_PTR_OBJ("m_pStats", 0x04, U32, "m_iNumStats"),
};
SK8_STRUCT_DESC(kStats, "tStatsData", 8, kStatsFields, stats_custom);

} // namespace

void register_types_pegasus_core() {
    register_type({0x00EB000B, "TABLEOFCONTENTS", TypeClass::Described, &kToc,
                   "pegasus tableofcontents.h:30-66, tableofcontents.cpp:100"});
    register_type({0x00EB0008, "VERSIONDATA", TypeClass::Described, &kVersion,
                   "pegasus versiondata.h:33-44, versiondata.cpp:117"});
    register_type({0x00EB0015, "STATSDATA", TypeClass::Described, &kStats,
                   "pegasus statsdata.h:126-127, statsdata.cpp:148"});
}

} // namespace sk8
