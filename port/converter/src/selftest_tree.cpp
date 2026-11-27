// tables-test: every stream table and ATOC of the data set through the PC table writers.
#include "sk8conv/big.h"
#include "sk8conv/io.h"
#include "sk8conv/tree.h"

#include <cstring>

namespace sk8 {

TestResult test_tables(const std::string& root) {
    TestResult r;
    uint64_t files = 0, entries = 0, fails = 0;
    std::string msg;
    auto fail = [&](const std::string& s) {
        ++fails;
        if (msg.size() < 8000) msg += "  FAIL " + s + "\n";
    };
    auto check_atoc = [&](const std::string& what, const std::vector<uint8_t>& raw) {
        AssetMap t = AssetMap::parse(raw.data(), raw.size(), kBig, 5);
        if (t.build(kBig, 5) != raw) fail(what + ": Xbox ATOC does not rebuild");
        AssetMap pc = t;
        for (AssetMapEntry& e : pc.entries) e.desc = descriptor_xb2_to_pc(e.desc);
        std::vector<uint8_t> le = pc.build(kLittle, 4);
        if (le.size() != raw.size() - t.entries.size() * 8) fail(what + ": PC ATOC size");
        AssetMap back = AssetMap::parse(le.data(), le.size(), kLittle, 4);
        bool same = back.entries.size() == t.entries.size() && back.trailer == t.trailer;
        for (size_t i = 0; same && i < t.entries.size(); ++i) {
            same = back.entries[i].id == t.entries[i].id && back.entries[i].size == t.entries[i].size &&
                   back.entries[i].desc == pc.entries[i].desc && back.name_of(back.entries[i]) == t.name_of(t.entries[i]);
        }
        if (!same) fail(what + ": PC ATOC does not read back");
        entries += t.entries.size();
        ++files;
    };
    for (const FileInfo& fi : list_files(root)) {
        const std::string e = ext_of(fi.rel), full = path_join(root, fi.rel);
        try {
            if (e == ".xst") {
                check_atoc(fi.rel, read_file(full));
            } else if (e == ".xsm") {
                std::vector<uint8_t> raw = read_file(full);
                CollectionMap m = CollectionMap::parse(raw.data(), raw.size(), kBig);
                if (m.build(kBig) != raw) fail(fi.rel + ": does not rebuild");
                std::vector<uint8_t> le = m.build(kLittle);
                if (CollectionMap::parse(le.data(), le.size(), kLittle).build(kBig) != raw) fail(fi.rel + ": LE does not read back");
                entries += m.entries.size();
                ++files;
            } else if (e == ".xss" || e == ".xmm") {
                std::vector<uint8_t> raw = read_file(full);
                std::vector<uint64_t> a, b;
                auto sw = e == ".xss" ? swap_space_table : swap_minimap_table;
                std::vector<uint8_t> le = sw(raw.data(), raw.size(), kBig, &a);
                if (sw(le.data(), le.size(), kLittle, &b) != raw || a != b) fail(fi.rel + ": swap twice is not the identity");
                entries += a.size();
                ++files;
            } else if (e == ".big") {
                BigArchive big;
                big.open(full);
                for (size_t i = 0; i < big.entries.size(); ++i)
                    if (ext_of(big.entries[i].name) == ".toc") check_atoc(fi.rel + ":" + big.entries[i].name, big.read(i));
            }
        } catch (const std::exception& ex) {
            fail(fi.rel + ": " + ex.what());
        }
    }
    r.failures = fails;
    r.report = strf("tables-test: %llu tables (.xst .xsm .xss .xmm, .toc in archives), %llu entries: parse / rebuild exact, "
                    "PC form reads back: %llu failures\n",
                    (unsigned long long)files, (unsigned long long)entries, (unsigned long long)fails) + msg;
    return r;
}

} // namespace sk8
