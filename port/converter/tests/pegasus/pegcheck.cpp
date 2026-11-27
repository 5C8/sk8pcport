// pegcheck <dump dir> [type id hex ...]: runs the registered description of every object in a
// pegdump extraction: BE -> LE, then every byte must be claimed (zero or not), then LE -> BE must
// give the input back. Fast inner loop for writing descriptions (the whole-data-set check is
// `sk8convert swap-test`, which also resolves object ids against the arena).
#include "sk8conv/io.h"
#include "sk8conv/typedesc.h"

#include <cstdio>
#include <cstdlib>
#include <map>

using namespace sk8;

int main(int argc, char** argv) {
    if (argc < 2) {
        fputs("pegcheck <dump dir> [type id hex ...]\n", stderr);
        return 2;
    }
    int bad_types = 0;
    for (const TypeDesc* td : all_types()) {
        if (td->cls != TypeClass::Described) continue;
        if ((td->type_id >> 16) != 0xEB && td->type_id != 0x00EC0010) continue;
        if (argc > 2) {
            bool want = false;
            for (int i = 2; i < argc; ++i) want |= strtoul(argv[i], nullptr, 16) == td->type_id;
            if (!want) continue;
        }
        std::vector<uint8_t> b;
        try {
            b = read_file(strf("%s/%08X.bin", argv[1], td->type_id));
        } catch (const std::exception&) {
            printf("0x%08X %-28s no shipped instance\n", td->type_id, td->name);
            continue;
        }
        uint64_t objects = 0, errors = 0, unclaimed_zero = 0, unclaimed_nz = 0, objs_unclaimed = 0, rt_fail = 0, bytes = 0,
                 swapped = 0;
        std::map<std::string, std::pair<uint64_t, std::string>> msgs;
        for (size_t p = 0; p + 12 <= b.size();) {
            uint32_t arena = le32(&b[p]), index = le32(&b[p + 4]), n = le32(&b[p + 8]);
            p += 12;
            std::vector<uint8_t> orig(b.begin() + p, b.begin() + p + n), d = orig;
            p += n;
            ++objects;
            bytes += n;
            try {
                SwapContext c(d.data(), d.size(), kBig);
                c.apply(*td->root, 0, 1);
                uint64_t z = 0, nz = 0;
                uint32_t first = 0;
                c.unclaimed(&z, &nz, &first);
                unclaimed_zero += z;
                unclaimed_nz += nz;
                swapped += c.swapped_bytes();
                if (z || nz) {
                    ++objs_unclaimed;
                    auto& m = msgs[nz ? "unclaimed non-zero bytes" : "unclaimed zero bytes"];
                    if (!m.first++) {
                        uint32_t fz = 0;
                        while (fz < n && c.claimed(fz)) ++fz;
                        m.second = strf("arena %u object %u size 0x%X first unclaimed 0x%X first non-zero 0x%X", arena, index, n, fz, first);
                    }
                }
                SwapContext c2(d.data(), d.size(), kLittle);
                c2.apply(*td->root, 0, 1);
                if (d != orig) {
                    ++rt_fail;
                    auto& m = msgs["swap twice is not the identity"];
                    if (!m.first++) m.second = strf("arena %u object %u", arena, index);
                }
            } catch (const std::exception& e) {
                ++errors;
                std::string w = e.what();
                std::string key;        // group by the message without its numbers
                for (char ch : w) key += ((ch >= '0' && ch <= '9') || (ch >= 'A' && ch <= 'F')) ? '#' : ch;
                auto& m = msgs[key];
                if (!m.first++) m.second = strf("arena %u object %u size 0x%X: %s", arena, index, n, w.c_str());
            }
        }
        bool ok = !errors && !unclaimed_zero && !unclaimed_nz && !rt_fail;
        bad_types += !ok;
        printf("0x%08X %-28s objects %7llu bytes %10llu swapped %10llu errors %llu unclaimed-objs %llu (zero %llu, non-zero %llu) "
               "round-trip-fail %llu %s\n",
               td->type_id, td->name, (unsigned long long)objects, (unsigned long long)bytes, (unsigned long long)swapped,
               (unsigned long long)errors, (unsigned long long)objs_unclaimed, (unsigned long long)unclaimed_zero,
               (unsigned long long)unclaimed_nz, (unsigned long long)rt_fail, ok ? "OK" : "FAIL");
        for (auto& kv : msgs)
            printf("    x%llu %s   [%s]\n", (unsigned long long)kv.second.first, kv.first.c_str(), kv.second.second.c_str());
    }
    return bad_types ? 1 : 0;
}
