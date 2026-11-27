// pegdump <data root> <out dir>: writes every object of the pegasus types (0xEBxxxx) and
// EA::ArenaDictionary (0xEC0010) to <out dir>/<type id>.bin, and the arena tables to arenas.bin,
// for tests/pegasus/*.py. All integers little-endian; object bytes as stored (big-endian).
//   arenas.bin: per arena  u32 arena#, u32 path length, path, u32 objects, {u32 type, u32 size} per object,
//                          u32 subrefs, {u32 object id, u32 offset} per subref
//   <type>.bin: per object u32 arena#, u32 object index, u32 size, bytes
#include "sk8conv/arena.h"
#include "sk8conv/source.h"

#include <cstdio>
#include <map>
#include <mutex>

using namespace sk8;

static void put32(std::vector<uint8_t>& v, uint32_t x) {
    for (int i = 0; i < 4; ++i) v.push_back(uint8_t(x >> (8 * i)));
}

int main(int argc, char** argv) {
    if (argc < 3) {
        fputs("pegdump <data root> <out dir>\n", stderr);
        return 2;
    }
    try {
        std::unique_ptr<DataSet> ds = DataSet::scan(argv[1]);
        std::string out = argv[2];
        std::mutex m;
        std::map<uint32_t, FILE*> files;
        FILE* fa = fopen((out + "/arenas.bin").c_str(), "wb");
        if (!fa) throw Error("cannot write to " + out);
        WalkOptions wo;
        ds->for_each(wo, [&](const Blob& blob, unsigned) {
            if (!blob.is_arena || !blob.error.empty()) return;
            Arena a = Arena::parse(blob.data.data(), blob.data.size());
            std::vector<uint8_t> rec;
            put32(rec, uint32_t(blob.info->index));
            put32(rec, uint32_t(blob.path.size()));
            rec.insert(rec.end(), blob.path.begin(), blob.path.end());
            put32(rec, uint32_t(a.objects.size()));
            for (const ArenaObject& ob : a.objects) {
                put32(rec, ob.type_id);
                put32(rec, ob.size);
            }
            put32(rec, uint32_t(a.subrefs.size()));
            for (const SubrefRecord& s : a.subrefs) {
                put32(rec, s.object_id);
                put32(rec, s.offset);
            }
            std::lock_guard<std::mutex> g(m);
            fwrite(rec.data(), 1, rec.size(), fa);
            for (const ArenaObject& ob : a.objects) {
                if ((ob.type_id >> 16) != 0xEB && ob.type_id != 0x00EC0010) continue;
                FILE*& f = files[ob.type_id];
                if (!f) f = fopen(strf("%s/%08X.bin", out.c_str(), ob.type_id).c_str(), "wb");
                std::vector<uint8_t> h;
                put32(h, uint32_t(blob.info->index));
                put32(h, ob.index);
                put32(h, uint32_t(ob.data.size()));
                fwrite(h.data(), 1, h.size(), f);
                fwrite(ob.data.data(), 1, ob.data.size(), f);
            }
        });
        fclose(fa);
        for (auto& kv : files) fclose(kv.second);
    } catch (const std::exception& e) {
        fprintf(stderr, "pegdump: %s\n", e.what());
        return 1;
    }
    return 0;
}
