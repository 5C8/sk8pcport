// M5 self test: swap twice = identity, per described type, across a data set.
#include "sk8conv/convert.h"
#include "sk8conv/renderengine.h"
#include "sk8conv/selftest.h"
#include "sk8conv/source.h"

#include <algorithm>
#include <atomic>
#include <map>
#include <mutex>

namespace sk8 {

TestResult test_swap(const std::string& root, const TestOptions& opt) {
    register_all_types();
    std::unique_ptr<DataSet> ds = DataSet::scan(root);
    struct TypeStat {
        uint64_t objects = 0, bytes = 0, changed = 0, roundtrip_fail = 0, issues = 0;
        std::string first_issue;
    };
    std::mutex m;
    std::map<uint32_t, TypeStat> stats;
    std::atomic<uint64_t> arenas{0}, whole_ok{0}, whole_roundtrip{0}, whole_fail{0}, failures{0}, masked{0}, masked_ok{0};
    std::string fail_text;

    WalkOptions wo;
    wo.threads = opt.threads;
    wo.progress = opt.progress;
    wo.stage = "swap-test";
    ds->for_each(wo, [&](const Blob& blob, unsigned) {
        if (!blob.is_arena || !blob.error.empty()) return;
        ++arenas;
        std::map<uint32_t, TypeStat> local;
        std::string local_fail;
        try {
            Arena a = Arena::parse(blob.data.data(), blob.data.size());
            std::vector<std::vector<uint8_t>> original(a.objects.size());
            for (const ArenaObject& ob : a.objects) original[ob.index] = ob.data;
            const Endian src = a.target->endian;

            ArenaSwap fwd(a, src);
            fwd.run(false);
            std::vector<std::vector<uint8_t>> swapped(a.objects.size());
            for (const ArenaObject& ob : a.objects) swapped[ob.index] = ob.data;
            for (const TypeIssue& i : fwd.issues()) {
                TypeStat& s = local[i.type_id];
                s.issues += i.objects;
                if (s.first_issue.empty()) s.first_issue = blob.path + ": " + i.what;
            }
            ArenaSwap back(a, src.other());
            back.run(false);
            for (const TypeIssue& i : back.issues()) {
                TypeStat& s = local[i.type_id];
                s.issues += i.objects;
                if (s.first_issue.empty()) s.first_issue = blob.path + ": (back) " + i.what;
            }
            for (const ArenaObject& ob : a.objects) {
                const TypeDesc* td = find_type(ob.type_id);
                bool described = td && td->cls == TypeClass::Described;
                if (ob.data != original[ob.index]) {
                    TypeStat& s = local[ob.type_id];
                    ++s.roundtrip_fail;
                    if (s.first_issue.empty())
                        s.first_issue = strf("%s: object #%u differs after BE->LE->BE", blob.path.c_str(), ob.index);
                }
                if (!described) continue;
                TypeStat& s = local[ob.type_id];
                ++s.objects;
                s.bytes += ob.data.size();
                s.changed += swapped[ob.index] != original[ob.index];
            }

            // The converter end to end on real containers: the same arena with every object
            // that has no description yet blanked to a NULL object (ids, offsets and sizes stay
            // as they are), so the described objects go through parse -> swap -> write -> parse
            // -> swap -> write in their real surroundings.
            {
                Arena m = Arena::parse(blob.data.data(), blob.data.size());
                unsigned kept = 0;
                for (ArenaObject& ob : m.objects) {
                    const TypeDesc* td = find_type(ob.type_id);
                    // GPU-data blocks stay: the renderengine objects own and convert them
                    if ((td && td->cls == TypeClass::Described) || is_base_resource_type(ob.type_id)) {
                        ++kept;
                        continue;
                    }
                    ob.type_id = kTypeNull;
                    ob.resource = ob.order_class = 0;
                    std::fill(ob.data.begin(), ob.data.end(), uint8_t(0));
                }
                if (kept) {
                    ++masked;
                    std::vector<uint8_t> be0 = m.write(target_xb2());
                    ArenaConvertResult le = convert_arena(be0.data(), be0.size(), target_w32());
                    ArenaConvertResult be1;
                    if (le.ok) be1 = convert_arena(le.out.data(), le.out.size(), target_xb2());
                    // the renderengine PC layout is one-way: sk8re test checks those arenas
                    if (le.ok && renderengine_is_pc(Arena::parse(le.out.data(), le.out.size()))) ++masked_ok;
                    else if (le.ok && be1.ok && be1.out == be0 && le.out != be0) ++masked_ok;
                    else local_fail = blob.path + ": masked arena conversion failed: " + (le.ok ? be1.text() : le.text()) + "\n";
                }
            }

            // whole arena through the converter, when every type is described
            ArenaConvertResult le = convert_arena(blob.data.data(), blob.data.size(), target_w32());
            if (le.ok && renderengine_is_pc(Arena::parse(le.out.data(), le.out.size()))) {
                ++whole_ok;
                ++whole_roundtrip;      // one-way PC layout: checked by sk8re test instead
            } else if (le.ok) {
                ++whole_ok;
                ArenaConvertResult be = convert_arena(le.out.data(), le.out.size(), target_xb2());
                if (be.ok && be.out == blob.data) ++whole_roundtrip;
                else local_fail = blob.path + ": converted arena does not convert back to the input\n";
            } else {
                ++whole_fail;
                if (!le.error.empty()) local_fail = blob.path + ": " + le.error + "\n";
            }
        } catch (const std::exception& e) {
            local_fail = blob.path + ": " + e.what() + "\n";
        }
        std::lock_guard<std::mutex> g(m);
        for (auto& kv : local) {
            TypeStat& s = stats[kv.first];
            s.objects += kv.second.objects;
            s.bytes += kv.second.bytes;
            s.changed += kv.second.changed;
            s.roundtrip_fail += kv.second.roundtrip_fail;
            s.issues += kv.second.issues;
            if (s.first_issue.empty()) s.first_issue = kv.second.first_issue;
        }
        if (!local_fail.empty()) {
            ++failures;
            if (fail_text.size() < 8000) fail_text += "FAIL " + local_fail;
        }
    });

    TestResult r;
    std::string t = "  type id    name                                  objects          bytes  changed-by-swap  round-trip-fail  issues\n";
    for (const auto& kv : stats) {
        const TypeStat& s = kv.second;
        r.failures += s.roundtrip_fail + s.issues;
        t += strf("  0x%08X %-36s %8llu %14llu %16llu %16llu %7llu%s\n", kv.first, rw_type_name(kv.first),
                  (unsigned long long)s.objects, (unsigned long long)s.bytes, (unsigned long long)s.changed,
                  (unsigned long long)s.roundtrip_fail, (unsigned long long)s.issues,
                  s.first_issue.empty() ? "" : ("   first: " + s.first_issue).c_str());
    }
    r.failures += failures;
    r.report = strf("swap-test: %llu arenas\n"
                    "  per described type, every object swapped BE -> LE -> BE and compared with the input:\n%s"
                    "  converter end to end on arenas with undescribed objects blanked (xb2 -> w32 -> xb2): %llu of %llu identical\n"
                    "  whole arenas convertible to RW4w32 today (all types described, all blocks claimed): %llu\n"
                    "    of those, xb2 -> w32 -> xb2 byte-identical: %llu\n"
                    "  arenas refused by the converter (undescribed types): %llu\n"
                    "  failures: %llu\n",
                    (unsigned long long)arenas.load(), t.c_str(), (unsigned long long)masked_ok.load(),
                    (unsigned long long)masked.load(), (unsigned long long)whole_ok.load(),
                    (unsigned long long)whole_roundtrip.load(), (unsigned long long)whole_fail.load(),
                    (unsigned long long)r.failures);
    r.report += fail_text;
    return r;
}


// ---------------------------------------------------------------------------------- synthetic

namespace {

const FieldDesc kElemFields[] = {
    SK8_FIELD("a", 0, U16),
    SK8_FIELD("b", 2, U8),
    SK8_FIELD("c", 3, U8),
    SK8_FIELD("d", 4, F32),
};
SK8_STRUCT_DESC(kElem, "Elem", 8, kElemFields, nullptr);
const FieldDesc kRootFields[] = {
    SK8_FIELD("count", 0, U32),
    SK8_PTR_OBJ_STRUCT("elems", 4, kElem, "count"),
    SK8_PTR_OBJ_STRUCT("elemsAgain", 8, kElem, "count"),     // second pointer to the same array
    SK8_FIELD("hash", 16, U64),
    SK8_ARRAY("name", 24, Bytes, 8),
};
SK8_STRUCT_DESC(kRoot, "Root", 32, kRootFields, nullptr);
const FieldDesc kBadFields[] = {
    SK8_FIELD("x", 0, U32),
    SK8_ARRAY("y", 2, U16, 2),      // overlaps x with another layout
};
SK8_STRUCT_DESC(kBad, "Bad", 8, kBadFields, nullptr);

} // namespace

TestResult test_typedesc_synthetic() {
    TestResult r;
    auto fail = [&](const std::string& s) {
        ++r.failures;
        r.report += "FAIL " + s + "\n";
    };
    {   // counts from a field, object-relative pointers, shared arrays, coverage
        Writer w(kBig);
        w.u32(3); w.u32(32); w.u32(32); w.u32(0);
        w.u64(0x0102030405060708ull);
        w.bytes(reinterpret_cast<const uint8_t*>("skate\0\0\0"), 8);
        for (int i = 0; i < 3; ++i) { w.u16(uint16_t(0x1100 + i)); w.u8(7); w.u8(9); w.u32(0x3F800000u + i); }
        std::vector<uint8_t> orig = w.buf, d = orig;
        SwapContext c(d.data(), d.size(), kBig);
        c.apply(kRoot, 0);
        uint64_t nz = 0;
        c.unclaimed(nullptr, &nz, nullptr);
        if (nz) fail("root: unclaimed bytes");
        if (le32(&d[0]) != 3 || le32(&d[4]) != 32 || le64(&d[16]) != 0x0102030405060708ull || le16(&d[32 + 8]) != 0x1101 ||
            le32(&d[32 + 20]) != 0x3F800002u || d[34] != 7 || memcmp(&d[24], "skate", 5) != 0)
            fail("root: wrong little-endian values");
        SwapContext c2(d.data(), d.size(), kLittle);
        c2.apply(kRoot, 0);
        if (d != orig) fail("root: swap twice is not the identity");
    }
    {   // conflicting descriptions must be detected
        std::vector<uint8_t> d(8, 1);
        SwapContext c(d.data(), d.size(), kBig);
        bool threw = false;
        try { c.apply(kBad, 0); } catch (const Error&) { threw = true; }
        if (!threw) fail("overlapping fields were not detected");
    }
    {   // a pointer past the object end must be detected
        Writer w(kBig);
        w.u32(1000); w.u32(32); w.u32(0); w.u32(0); w.u64(0); w.zeros(8);
        std::vector<uint8_t> d = w.buf;
        SwapContext c(d.data(), d.size(), kBig);
        bool threw = false;
        try { c.apply(kRoot, 0); } catch (const Error&) { threw = true; }
        if (!threw) fail("array past the object end was not detected");
    }
    {   // ARENALOCALATOMTABLE as StaticAtomTable lays it out (no shipped arena has one)
        Writer w(kBig);
        w.u32(4);                                   // table -> Members at 4
        w.u32(0x38); w.u32(0x43); w.u32(0x20); w.u32(0x30);   // names, tail, stringIndex, idArray
        w.u16(2); w.u16(2); w.u16(2);               // numAtomIDs, freeAtomIDs, nextAvailableID (to 0x1A)
        w.zeros(6);                                 // pad to 0x20
        for (uint32_t v : {0u, 6u, 0u, 0u}) w.u32(v);         // stringIndex[4] at 0x20
        for (uint16_t v : {uint16_t(0), uint16_t(1), uint16_t(0xFFFF), uint16_t(0xFFFF)}) w.u16(v);   // idArray[4] at 0x30
        w.bytes(reinterpret_cast<const uint8_t*>("skate\0board\0\0\0\0\0"), 16);                    // names at 0x38
        std::vector<uint8_t> orig = w.buf, d = orig;
        const TypeDesc* td = find_type(0x00010010);
        if (!td || !td->root) fail("atom table type is not registered");
        else {
            SwapContext c(d.data(), d.size(), kBig);
            c.apply(*td->root, 0);
            uint64_t nz = 0;
            c.unclaimed(nullptr, &nz, nullptr);
            if (nz) fail("atom table: unclaimed bytes");
            if (le32(&d[0]) != 4 || le32(&d[4]) != 0x38 || le16(&d[0x14]) != 2 || le32(&d[0x24]) != 6 || le16(&d[0x32]) != 1 ||
                memcmp(&d[0x38], "skate", 6) != 0)
                fail("atom table: wrong little-endian values");
            SwapContext c2(d.data(), d.size(), kLittle);
            c2.apply(*td->root, 0);
            if (d != orig) fail("atom table: swap twice is not the identity");
        }
    }
    r.report = strf("typedesc-test: 4 synthetic cases, failures: %llu\n", (unsigned long long)r.failures) + r.report;
    return r;
}

} // namespace sk8
