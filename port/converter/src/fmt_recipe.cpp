// CAC / character recipe data (content/*.big: data/content/recipe/<category>/...).
//
//   recipe   <name>.recipe: a CharacterSchema packed by CharacterSchema::Pack into a Sk8::ByteStream.
//            ByteStream copies values in host order (sk8network Util/ByteStream.h: "no byte
//            swapping"), so the Xbox file is big-endian and unaligned. Reader:
//            sk8/code/recipes/schemamanager.cpp:633-648 -> CharacterSchema::Unpack
//            (characterschema.cpp:1985-2118). Strings: u32 length + characters (ByteStream.cpp:146).
//   parts    big_cac.parts: PartsFileHeader {u32 totalParts; u32 count[14]; u32 offsets[14]} then, at
//            the next 16-byte boundary, CACPart[totalParts] (80 bytes, cacpart.h:21-50), raw casts
//            (cacpartdb.cpp:1264-1294). The 8-bit bit-fields of CACPart keep their byte positions
//            under both bit-field orders (top-bit-first on Xbox, low-bit-first on PC), so they are
//            bytes; mPadding:24 must be zero.
//   strings  big_cac.strings: {u32 count; u32 unused} then StringInfo {u32 hash; u32 offset}[count]
//            sorted by hash, then the characters; raw casts, offsets made pointers at load
//            (cacpartdb.cpp:1296-1330).
#include "fmt_util.h"

#include <cstring>

namespace sk8 {

namespace {

bool is_text(const uint8_t* p, size_t n) {
    for (size_t i = 0; i < n; ++i)
        if (p[i] < 0x20 || p[i] == 0x7F) return false;
    return true;
}

// ------------------------------------------------------------------ .recipe (ByteStream)

const uint32_t kSchemaPackVersion = 4;   // characterschema.cpp:38

struct Cursor {
    FlatSwap& s;
    size_t pos = 0;
    uint32_t u32() {
        s.sw(pos, 4);
        uint32_t v = s.u32(pos);
        pos += 4;
        return v;
    }
    uint64_t u64() {
        s.sw(pos, 8);
        uint64_t v = s.u64(pos);
        pos += 8;
        return v;
    }
    uint8_t u8() {
        s.bytes(pos, 1);
        return s.u8(pos++);
    }
    // ReadString: u32 length, characters (Unpack's buffers hold 255; a longer one is cut there and
    // the rest left in the stream, which would desynchronise the walk: refuse it)
    std::string str(const char* what) {
        const uint32_t n = u32();
        if (n > 255) throw Error(strf("%s: string length %u at 0x%zX", what, n, pos - 4));
        s.bytes(pos, n);
        if (!is_text(s.src() + pos, n)) throw Error(strf("%s: string at 0x%zX is not text", what, pos));
        std::string r(reinterpret_cast<const char*>(s.src() + pos), n);
        pos += n;
        return r;
    }
};

void recipe_walk(FlatSwap& s) {
    Cursor c{s};
    const uint32_t version = c.u32();
    if (version != kSchemaPackVersion) throw Error(strf("schema pack version %u, the game asserts %u", version, kSchemaPackVersion));
    c.str("schema name");
    const uint32_t category = c.u32();
    if (category >= 6 || category == 4) throw Error(strf("category %u", category));
    c.u32();                                     // memory category
    c.u32();                                     // clone type
    const uint32_t comps = c.u32();
    if (comps > 64) throw Error(strf("%u components", comps));
    for (uint32_t ci = 0; ci < comps; ++ci) {
        c.str("component name");
        const uint32_t models = c.u32();
        if (models > 4096) throw Error(strf("%u models", models));
        for (uint32_t mi = 0; mi < models; ++mi) {
            c.u64();                             // model id
            const uint32_t lods = c.u32();
            if (lods > 16) throw Error(strf("%u LODs", lods));
            for (uint32_t li = 0; li < lods; ++li) {
                c.u8();                          // LOD index
                c.u64();                         // tInstance asset id
                c.u64();                         // arena asset id
                const uint32_t mats = c.u32();
                if (mats > 256) throw Error(strf("%u material instances", mats));
                for (uint32_t ma = 0; ma < mats; ++ma) {
                    const uint32_t vars = c.u32();
                    if (vars > 4096) throw Error(strf("%u material variants", vars));
                    for (uint32_t va = 0; va < vars; ++va) {
                        c.u64();                 // material variant asset id
                        const uint32_t params = c.u32();
                        if (params > 256) throw Error(strf("%u shader params", params));
                        for (uint32_t pa = 0; pa < params; ++pa) {
                            c.str("shader parameter channel");
                            c.u64();             // shader parameter asset id
                        }
                    }
                }
            }
        }
    }
    const size_t end = c.pos;
    const uint32_t diff = c.u32();
    if (diff != end) throw Error(strf("trailing size %u != stream position %zu (Unpack asserts)", diff, end));
    if (c.pos != s.size()) throw Error(strf("%zu bytes after the packed schema", s.size() - c.pos));
}

bool recipe_match(const std::string&, const std::string&, const std::string& ext, const uint8_t*, size_t) { return ext == ".recipe"; }
FileConvResult recipe_convert(const FileConvInput& in) {
    try {
        return fmt_converted(flat_convert(*in.data, recipe_walk, "recipe"));
    } catch (const std::exception& e) {
        return fmt_pending(std::string("recipe: ") + e.what());
    }
}
std::string recipe_verify(const FileConvInput& in, const FileConvResult& r) { return flat_roundtrip(*in.data, r.out, recipe_walk, "recipe"); }

// ------------------------------------------------------------------ .parts

const unsigned kSlots = 14;
const size_t kPartsHeader = 4 + 4 * kSlots * 2, kPartSize = 80;

void parts_walk(FlatSwap& s) {
    s.sw(0, 4, 1 + 2 * kSlots);
    const uint32_t total = s.u32(0);
    const size_t first = align_up(uint32_t(kPartsHeader), 16);
    if (first + uint64_t(total) * kPartSize != s.size()) throw Error(strf("%u parts do not fill the file (%zu bytes)", total, s.size()));
    for (uint32_t i = 0; i < total; ++i) {
        const size_t o = first + size_t(i) * kPartSize;
        s.sw(o, 8, 2);                   // mModelID, mMaterialVariantID
        s.sw(o + 16, 4, 12);             // lock group .. skate shop
        s.bytes(o + 64, 13);             // 8-bit bit-fields mSlot .. mSupportsWristItems
        if (s.u8(o + 77) || s.u8(o + 78) || s.u8(o + 79)) throw Error(strf("part %u: mPadding is not zero", i));
        s.bytes(o + 77, 3);
    }
}
std::string parts_plausible(const std::vector<uint8_t>& le) {
    Bytes b(le.data(), le.size(), kLittle);
    const uint32_t total = b.u32(0);
    uint64_t sum = 0;
    for (unsigned k = 0; k < kSlots; ++k) {
        const uint32_t n = b.u32(4 + 4 * k), off = b.u32(4 + 4 * kSlots + 4 * k);
        if (off != sum) return strf("slot %u: offset %u, expected %llu", k, off, (unsigned long long)sum);
        sum += n;
    }
    if (sum != total) return strf("slot counts add up to %llu, total %u", (unsigned long long)sum, total);
    const size_t first = align_up(uint32_t(kPartsHeader), 16);
    for (unsigned k = 0, i = 0; k < kSlots; ++k)
        for (uint32_t j = 0; j < b.u32(4 + 4 * k); ++j, ++i)
            if (le[first + size_t(i) * kPartSize + 64] >= kSlots) return strf("part %u: slot byte %u", i, le[first + size_t(i) * kPartSize + 64]);
    return "";
}
bool parts_match(const std::string&, const std::string&, const std::string& ext, const uint8_t*, size_t) { return ext == ".parts"; }
FileConvResult parts_convert(const FileConvInput& in) {
    try {
        return fmt_converted(flat_convert(*in.data, parts_walk, "parts"));
    } catch (const std::exception& e) {
        return fmt_pending(std::string("parts: ") + e.what());
    }
}
std::string parts_verify(const FileConvInput& in, const FileConvResult& r) {
    std::string e = flat_roundtrip(*in.data, r.out, parts_walk, "parts");
    return e.empty() ? parts_plausible(r.out) : e;
}

// ------------------------------------------------------------------ .strings

void strings_walk(FlatSwap& s) {
    s.sw(0, 4, 2);
    const uint32_t n = s.u32(0);
    const size_t table = 8, data = table + size_t(n) * 8;
    if (data > s.size()) throw Error(strf("%u string records do not fit", n));
    s.sw(table, 4, size_t(n) * 2);
    s.bytes(data, s.size() - data);
}
std::string strings_plausible(const std::vector<uint8_t>& le) {
    Bytes b(le.data(), le.size(), kLittle);
    const uint32_t n = b.u32(0);
    const size_t data = 8 + size_t(n) * 8;
    uint32_t prev = 0;
    for (uint32_t i = 0; i < n; ++i) {
        const uint32_t h = b.u32(8 + 8 * i), off = b.u32(12 + 8 * i);
        if (i && h <= prev) return strf("record %u: hashes not strictly ascending (binary search)", i);
        prev = h;
        if (data + off >= le.size()) return strf("record %u: offset %u out of range", i, off);
        const uint8_t* p = le.data() + data + off;
        const uint8_t* z = static_cast<const uint8_t*>(memchr(p, 0, le.size() - data - off));
        if (!z) return strf("record %u: string not terminated", i);
    }
    return "";
}
bool strings_match(const std::string&, const std::string&, const std::string& ext, const uint8_t*, size_t) { return ext == ".strings"; }
FileConvResult strings_convert(const FileConvInput& in) {
    try {
        std::vector<uint8_t> out = flat_convert(*in.data, strings_walk, "strings");
        std::string p = strings_plausible(out);
        if (!p.empty()) return fmt_pending("strings: " + p);
        return fmt_converted(std::move(out));
    } catch (const std::exception& e) {
        return fmt_pending(std::string("strings: ") + e.what());
    }
}
std::string strings_verify(const FileConvInput& in, const FileConvResult& r) {
    std::string e = flat_roundtrip(*in.data, r.out, strings_walk, "strings");
    return e.empty() ? strings_plausible(r.out) : e;
}

} // namespace

void register_fmt_recipe() {
    register_file_format({"recipe", "packed character schema (ByteStream, host order): swapped field by field",
                          "sk8/code/recipes/characterschema.cpp:1985-2118, schemamanager.cpp:633; recipe-v1", recipe_match, recipe_convert,
                          recipe_verify});
    register_file_format({"parts", "CAC parts database (raw casts): swapped", "sk8/code/be/cac/cacpartdb.cpp:1264, cacpart.h:21; parts-v1",
                          parts_match, parts_convert, parts_verify});
    register_file_format({"strings", "CAC string table (raw casts): swapped", "sk8/code/be/cac/cacpartdb.cpp:1296; strings-v1",
                          strings_match, strings_convert, strings_verify});
}

} // namespace sk8
