#include "sk8conv/selftest.h"
#include "sk8conv/arena.h"
#include "sk8conv/big.h"
#include "sk8conv/refpack.h"
#include "sk8conv/source.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <map>
#include <mutex>
#include <numeric>

namespace sk8 {

namespace {

double now_s() {
    using namespace std::chrono;
    return duration<double>(steady_clock::now().time_since_epoch()).count();
}

// The game's whole-buffer decoder, transcribed from
// packages/rwcodec/dev/source/rwrefpackinflatebuf.cpp (RefpackBuf::Decompress) with its original
// control flow: an independent check that our encoder's output is what the game expects. The
// caller supplies an output buffer with slack; returns the number of bytes produced.
size_t game_refpack_decompress(uint8_t* outputBuf, const uint8_t* inputBuf) {
    unsigned char first, second, third, fourth;
    const unsigned char* s = inputBuf;
    unsigned char* d = outputBuf;
    unsigned int type = *s++;
    type = (type << 8) + *s++;
    if (type & 0x8000) {
        if (type & 0x100) s += 4;
        s += 4;
    } else {
        if (type & 0x100) s += 3;
        s += 3;
    }
    for (;;) {
        unsigned char* ref;
        unsigned int run;
        first = *s++;
        if (!(first & 0x80)) {
            second = *s++;
            run = (unsigned int)(first & 3);
            while (run--) *d++ = *s++;
            ref = d - 1 - (((first & 0x60) << 3) + second);
            run = (unsigned int)((first & 0x1c) >> 2) + 3 - 1;
            do { *d++ = *ref++; } while (run--);
            continue;
        }
        if (!(first & 0x40)) {
            second = *s++;
            third = *s++;
            run = (unsigned int)(second >> 6);
            while (run--) *d++ = *s++;
            ref = d - 1 - (((second & 0x3f) << 8) + third);
            run = (unsigned int)(first & 0x3f) + 4 - 1;
            do { *d++ = *ref++; } while (run--);
            continue;
        }
        if (!(first & 0x20)) {
            second = *s++;
            third = *s++;
            fourth = *s++;
            run = (unsigned int)(first & 3);
            while (run--) *d++ = *s++;
            ref = d - 1 - (((first & 0x10) >> 4 << 16) + (second << 8) + third);
            run = (unsigned int)((first & 0x0c) >> 2 << 8) + fourth + 5 - 1;
            do { *d++ = *ref++; } while (run--);
            continue;
        }
        run = (unsigned int)(((first & 0x1f) << 2) + 4);
        if (run <= 112) {
            while (run--) *d++ = *s++;
            continue;
        }
        run = (unsigned int)first & 3;
        while (run--) *d++ = *s++;
        break;
    }
    return size_t(d - outputBuf);
}

// Checks one compressed stream against the transcribed game decoder.
bool game_decoder_agrees(const std::vector<uint8_t>& packed, const std::vector<uint8_t>& expect) {
    std::vector<uint8_t> out(expect.size() + 2048);
    size_t got = game_refpack_decompress(out.data(), packed.data());
    return got == expect.size() && memcmp(out.data(), expect.data(), got) == 0;
}

// A sink that compares what is written with an existing file instead of storing it.
class CompareSink : public Sink {
public:
    explicit CompareSink(const InputFile& f) : f_(f) {}
    void write(const uint8_t* p, size_t n) override {
        if (first_) {
            // the writer's header placeholder; the real header arrives through write_at
            first_ = false;
            placeholder_ = n;
        } else {
            compare(pos_, p, n);
        }
        pos_ += n;
    }
    void write_at(uint64_t off, const uint8_t* p, size_t n) override {
        compare(off, p, n);
        if (off == 0 && n < placeholder_) {
            std::vector<uint8_t> z(placeholder_ - n, 0);
            compare(n, z.data(), z.size());
        }
    }
    uint64_t size() const override { return pos_; }
    bool same() const { return mismatch_ < 0 && pos_ == f_.size(); }
    std::string describe() const {
        if (mismatch_ >= 0) return strf("first difference at 0x%llX", (long long)mismatch_);
        if (pos_ != f_.size())
            return strf("size %llu, original %llu", (unsigned long long)pos_, (unsigned long long)f_.size());
        return "identical";
    }
private:
    void compare(uint64_t off, const uint8_t* p, size_t n) {
        if (!n || mismatch_ >= 0) return;
        if (off + n > f_.size()) {
            mismatch_ = int64_t(f_.size());
            return;
        }
        std::vector<uint8_t> o = f_.read_vec(off, n);
        if (memcmp(o.data(), p, n) != 0) {
            size_t k = 0;
            while (o[k] == p[k]) ++k;
            mismatch_ = int64_t(off + k);
        }
    }
    const InputFile& f_;
    uint64_t pos_ = 0;
    size_t placeholder_ = 0;
    bool first_ = true;
    int64_t mismatch_ = -1;
};

struct Lines {
    std::mutex m;
    std::string text;
    std::atomic<uint64_t> failures{0};
    void fail(const std::string& s) {
        std::lock_guard<std::mutex> g(m);
        ++failures;
        if (failures <= 200) text += "FAIL " + s + "\n";
    }
    void note(const std::string& s) {
        std::lock_guard<std::mutex> g(m);
        text += s + "\n";
    }
};

} // namespace

// ---------------------------------------------------------------------------------- M2

TestResult test_bigs(const std::string& root, const TestOptions& opt) {
    Lines L;
    std::vector<FileInfo> files = list_files(root);
    bool single = files.size() == 1 && !is_directory(root);
    uint64_t total_bytes = 0;
    for (const FileInfo& f : files)
        if (ext_of(f.rel) == ".big") total_bytes += f.size;
    ProgressReporter rep("big-test", total_bytes, opt.progress);

    uint64_t n_arch = 0, n_bigf = 0, n_big4 = 0, n_bh = 0, n_members = 0, n_comp = 0;
    uint64_t stored = 0, unpacked = 0, repacked = 0, exact_big = 0, exact_bh = 0, members_ok = 0, game_dec_ok = 0;
    double t_pack = 0, t_unpack = 0;
    std::string temp = opt.temp_dir.empty() ? std::string(".") : opt.temp_dir;
    make_dirs(temp);
    std::string table = "archive\ttype\tmembers\tcompressed\tstored_bytes\tunpacked_bytes\trepacked_bytes\trebuild\tbh\n";

    for (const FileInfo& fi : files) {
        if (ext_of(fi.rel) != ".big") continue;
        std::string full = single ? root : path_join(root, fi.rel);
        ++n_arch;
        const uint64_t fails_before = L.failures;
        try {
            BigArchive a;
            a.open(full);
            (memcmp(a.type, "BIGF", 4) == 0 ? n_bigf : n_big4)++;
            const size_t n = a.entries.size();
            n_members += n;
            uint64_t a_stored = 0, a_unpacked = 0, a_comp = 0;
            for (const BigEntry& e : a.entries) {
                a_stored += e.stored_size;
                a_unpacked += e.size;
                a_comp += e.compressed;
            }

            // --- .bh index against the table
            std::string bh_path = replace_ext(full, ".bh");
            bool has_bh = file_exists(bh_path);
            std::vector<uint8_t> bh_bytes;
            std::string bh_state = "-";
            if (has_bh) {
                ++n_bh;
                bh_bytes = read_file(bh_path);
                BhIndex bh = BhIndex::parse(bh_bytes.data(), bh_bytes.size());
                if (bh.entries.size() != n) {
                    L.fail(fi.rel + ": .bh lists " + std::to_string(bh.entries.size()) + " members, table " + std::to_string(n));
                } else {
                    for (size_t i = 0; i < n; ++i) {
                        const BigEntry& e = a.entries[i];
                        const BhEntry& b = bh.entries[i];
                        if (b.offset != e.offset || b.stored_size != e.stored_size || b.hash != djb2(e.name))
                            L.fail(fi.rel + ":" + e.name + ": .bh entry disagrees with the table");
                        // size field: decompressed size, 0 = stored raw
                        if (e.stored_size && b.size != (e.compressed ? e.size : 0))
                            L.fail(strf("%s:%s: .bh size %u, RefPack header says %u (compressed=%d)", fi.rel.c_str(),
                                        e.name.c_str(), b.size, e.size, int(e.compressed)));
                    }
                }
            }

            // --- exact rebuild from the stored members
            {
                std::vector<std::string> names(n);
                for (size_t i = 0; i < n; ++i) names[i] = a.entries[i].name;
                BigWriteOptions wo;
                memcpy(wo.type, a.type, 5);
                wo.data_align = a.data_align;
                wo.trailer = a.trailer;
                wo.tail = a.tail;
                wo.threads = opt.threads;
                wo.data_order.resize(n);
                std::iota(wo.data_order.begin(), wo.data_order.end(), 0u);
                std::stable_sort(wo.data_order.begin(), wo.data_order.end(), [&](uint32_t x, uint32_t y) {
                    return a.entries[x].offset < a.entries[y].offset;
                });
                CompareSink cmp(a.file());
                BigWriteResult wr = write_big(cmp, names, [&](size_t i) {
                    BigMember m;
                    m.name = a.entries[i].name;
                    m.data = a.read_stored(i);
                    m.stored = true;
                    m.stored_compressed = a.entries[i].compressed;
                    m.unpacked_size = a.entries[i].size;
                    m.offset_zero = a.entries[i].offset == 0;
                    return m;
                }, wo);
                bool same = cmp.same();
                if (same) ++exact_big;
                else L.fail(fi.rel + ": rebuild from stored members differs: " + cmp.describe());
                if (has_bh) {
                    if (wr.bh.build() == bh_bytes) {
                        ++exact_bh;
                        bh_state = "exact";
                    } else {
                        bh_state = "DIFF";
                        L.fail(fi.rel + ": rebuilt .bh differs from the shipped one");
                    }
                }
                table += strf("%s\t%s\t%zu\t%llu\t%llu\t%llu\t", fi.rel.c_str(), a.type, n, (unsigned long long)a_comp,
                              (unsigned long long)a_stored, (unsigned long long)a_unpacked);
                table += "";
                // (repacked size appended below)
                (void)same;
            }

            // --- full repack with our encoder, re-open, compare
            std::string tmp_path = path_join(temp, "sk8conv_bigtest.tmp.big");
            uint64_t a_repacked = 0;
            {
                std::vector<std::string> names(n);
                for (size_t i = 0; i < n; ++i) names[i] = a.entries[i].name;
                BigWriteOptions wo;
                memcpy(wo.type, a.type, 5);
                wo.data_align = a.data_align;
                wo.threads = opt.threads;
                wo.effort = opt.effort;
                wo.compress = true;
                wo.fix_trailer_flag = true;
                FileSink sink(tmp_path);
                double t0 = now_s();
                BigWriteResult wr = write_big(sink, names, [&](size_t i) {
                    BigMember m;
                    m.name = a.entries[i].name;
                    m.data = a.read(i);        // throws on a bad stream or a size mismatch
                    return m;
                }, wo);
                t_pack += now_s() - t0;
                sink.close();
                a_repacked = wr.packed_bytes;

                BigArchive b;
                b.open(tmp_path);
                if (b.entries.size() != n) L.fail(fi.rel + ": repacked archive lists a different member count");
                double t1 = now_s();
                std::atomic<uint64_t> ok{0}, gok{0};
                parallel_for(std::min(n, b.entries.size()), opt.threads, [&](size_t i, unsigned) {
                    try {
                        std::vector<uint8_t> orig = a.read(i);
                        std::vector<uint8_t> neu = b.read(i);
                        if (b.entries[i].name != a.entries[i].name || orig != neu) {
                            L.fail(fi.rel + ":" + a.entries[i].name + ": repacked member differs");
                            return;
                        }
                        ++ok;
                        if (b.entries[i].compressed) {
                            if (game_decoder_agrees(b.read_stored(i), orig)) ++gok;
                            else L.fail(fi.rel + ":" + a.entries[i].name + ": game decoder disagrees on our stream");
                        }
                        // a member the game would sniff as compressed must be compressed
                        if (!b.entries[i].compressed && refpack_parse_header(neu.data(), neu.size(), nullptr))
                            L.fail(fi.rel + ":" + a.entries[i].name + ": raw member starts with a RefPack signature");
                    } catch (const std::exception& e) {
                        L.fail(fi.rel + ":" + a.entries[i].name + ": " + e.what());
                    }
                });
                t_unpack += now_s() - t1;
                members_ok += ok;
                game_dec_ok += gok;
            }
            remove(tmp_path.c_str());
            table += strf("%llu\t%s\t%s\n", (unsigned long long)a_repacked,
                          L.failures == fails_before ? "exact" : "FAIL", bh_state.c_str());
            n_comp += a_comp;
            stored += a_stored;
            unpacked += a_unpacked;
            repacked += a_repacked;
        } catch (const std::exception& e) {
            L.fail(fi.rel + ": " + e.what());
        }
        rep.advance(fi.size, fi.rel);
    }

    TestResult r;
    r.failures = L.failures;
    r.report = strf("big-test: %llu archives (%llu BIGF, %llu BIG4, 0 EB), %llu .bh indexes\n"
                    "  members: %llu (%llu RefPack-compressed), stored %llu bytes, unpacked %llu bytes\n"
                    "  rebuilt from stored members: %llu/%llu .big byte-identical, %llu/%llu .bh byte-identical\n"
                    "  repacked with our encoder (effort %d): %llu bytes; re-read %llu/%llu members identical;\n"
                    "    transcribed game decoder agreed on %llu compressed members\n"
                    "  repack %.1f s (decompress + compress + write), verify %.1f s\n"
                    "  failures: %llu\n",
                    (unsigned long long)n_arch, (unsigned long long)n_bigf, (unsigned long long)n_big4,
                    (unsigned long long)n_bh, (unsigned long long)n_members, (unsigned long long)n_comp,
                    (unsigned long long)stored, (unsigned long long)unpacked, (unsigned long long)exact_big,
                    (unsigned long long)n_arch, (unsigned long long)exact_bh, (unsigned long long)n_bh, opt.effort,
                    (unsigned long long)repacked, (unsigned long long)members_ok, (unsigned long long)n_members,
                    (unsigned long long)game_dec_ok, t_pack, t_unpack, (unsigned long long)r.failures);
    r.report += L.text + "\n" + table;
    return r;
}

// ---------------------------------------------------------------------------------- M3

namespace {

// Grows and re-aligns objects, writes, re-parses and checks nothing was lost.
std::string relayout_check(const std::vector<uint8_t>& original, const ArenaTarget& t) {
    Arena a = Arena::parse(original.data(), original.size());
    std::vector<std::vector<uint8_t>> expect(a.objects.size());
    std::vector<uint32_t> want_align(a.objects.size());
    unsigned changed = 0;
    for (ArenaObject& ob : a.objects) {
        // every base-resource block (texture / vertex data will change size) and every 3rd other object
        bool grow = ob.resource != 0 || ob.index % 3 == 0;
        if (grow && ob.type_id != kTypeNull) {
            size_t add = 5 + (ob.index * 37) % 211;
            for (size_t k = 0; k < add; ++k) ob.data.push_back(uint8_t(0xA5 ^ k ^ ob.index));
            if (ob.align < 4096) ob.align = ob.align ? ob.align * 2 : 4;
            ++changed;
        }
        expect[ob.index] = ob.data;
        want_align[ob.index] = ob.align;
    }
    std::vector<uint8_t> out = a.write(t);
    Arena b = Arena::parse(out.data(), out.size());
    if (b.objects.size() != expect.size()) return "object count changed";
    uint64_t sum = 0;
    for (unsigned r = 0; r < t.num_resources; ++r) sum += b.res_size[r];
    if (sum + b.file_tail.size() != out.size()) return "resource sizes do not add up to the file size";
    for (const ArenaObject& ob : b.objects) {
        if (ob.data != expect[ob.index]) return strf("object #%u bytes changed", ob.index);
        if (ob.align != want_align[ob.index]) return strf("object #%u alignment lost", ob.index);
        if (ob.align > 1 && ob.offset % ob.align != 0) return strf("object #%u misaligned", ob.index);
        if (ob.type_id != a.objects[ob.index].type_id) return strf("object #%u type changed", ob.index);
    }
    if (b.subrefs.size() != a.subrefs.size()) return "subreferences lost";
    (void)changed;
    return "";
}

} // namespace

TestResult test_arenas(const std::string& root, const TestOptions& opt) {
    Lines L;
    std::unique_ptr<DataSet> ds = DataSet::scan(root);
    for (const DataSet::Container& c : ds->containers)
        if (!c.error.empty()) L.fail(c.rel + ": " + c.error);
    std::atomic<uint64_t> arenas{0}, identity{0}, le_roundtrip{0}, relayout{0}, remap4{0}, bytes{0}, objects{0};
    std::atomic<uint64_t> per_kind[3];
    for (auto& k : per_kind) k = 0;
    WalkOptions wo;
    wo.threads = opt.threads;
    wo.progress = opt.progress;
    wo.stage = "arena-test";
    ds->for_each(wo, [&](const Blob& blob, unsigned) {
        if (!blob.error.empty()) {
            L.fail(blob.path + ": " + blob.error);
            return;
        }
        if (!blob.is_arena) return;
        ++arenas;
        ++per_kind[int(blob.info->kind)];
        bytes += blob.data.size();
        try {
            Arena a = Arena::parse(blob.data.data(), blob.data.size());
            objects += a.objects.size();
            // 1. identity
            std::vector<uint8_t> be = a.write(target_xb2());
            if (be != blob.data) {
                size_t k = 0;
                while (k < be.size() && k < blob.data.size() && be[k] == blob.data[k]) ++k;
                L.fail(strf("%s: xb2 rewrite differs at 0x%zX (sizes %zu / %zu)", blob.path.c_str(), k, be.size(),
                            blob.data.size()));
                return;
            }
            ++identity;
            // 2. container swap round trip
            std::vector<uint8_t> le = a.write(target_w32());
            if (le.size() != blob.data.size() || le[12] != 0 || memcmp(&le[4], target_w32().tag, 3) != 0) {
                L.fail(blob.path + ": w32 output has the wrong size or header");
                return;
            }
            Arena b = Arena::parse(le.data(), le.size());
            bool same_model = b.objects.size() == a.objects.size() && b.id == a.id && b.types == a.types &&
                              b.dict_offset == a.dict_offset && b.subrefs.size() == a.subrefs.size();
            for (size_t i = 0; same_model && i < a.objects.size(); ++i)
                same_model = b.objects[i].data == a.objects[i].data && b.objects[i].offset == a.objects[i].offset &&
                             b.objects[i].type_id == a.objects[i].type_id;
            std::vector<uint8_t> back = b.write(target_xb2());
            if (!same_model || back != blob.data) {
                L.fail(blob.path + ": xb2 -> w32 -> xb2 container round trip differs");
                return;
            }
            ++le_roundtrip;
            // 3. relayout
            for (const ArenaTarget* t : {&target_xb2(), &target_w32()}) {
                std::string err = relayout_check(blob.data, *t);
                if (!err.empty()) {
                    L.fail(blob.path + ": relayout (" + t->name + "): " + err);
                    return;
                }
            }
            ++relayout;
            // 4. the experimental 4-class PC layout (physical data joins disposable)
            {
                Arena c = Arena::parse(blob.data.data(), blob.data.size());
                c.remap_resources(target_w32_4(), remap_xb2_to_4());
                std::vector<uint8_t> o4 = c.write(target_w32_4());
                Arena d = Arena::parse(o4.data(), o4.size());
                bool ok4 = d.target->num_resources == 4 && d.objects.size() == a.objects.size();
                for (size_t i = 0; ok4 && i < a.objects.size(); ++i) {
                    const ArenaObject &x = a.objects[i], &y = d.objects[i];
                    uint32_t want = x.type_id;
                    if (is_base_resource_type(want))
                        want = kTypeBaseResourceStart + remap_xb2_to_4().to[x.resource] - 1;
                    ok4 = y.data == x.data && y.type_id == want && y.type_index < d.types.size() &&
                          d.types[y.type_index] == y.type_id && (y.align <= 1 || y.offset % y.align == 0);
                }
                if (!ok4) {
                    L.fail(blob.path + ": 4-class remap lost or moved object data");
                    return;
                }
                ++remap4;
            }
        } catch (const std::exception& e) {
            L.fail(blob.path + ": " + e.what());
        }
    });
    TestResult r;
    r.failures = L.failures;
    r.report = strf("arena-test: %llu arenas (%llu loose, %llu in .big, %llu in .xsf), %llu objects, %llu bytes\n"
                    "  parse + xb2 rewrite byte-identical:        %llu\n"
                    "  xb2 -> w32 -> xb2 container round trip:    %llu\n"
                    "  relayout (grow + re-align, both targets):  %llu\n"
                    "  5 -> 4 base resource class remap, re-read:  %llu\n"
                    "  failures: %llu\n",
                    (unsigned long long)arenas.load(), (unsigned long long)per_kind[0].load(),
                    (unsigned long long)per_kind[1].load(), (unsigned long long)per_kind[2].load(),
                    (unsigned long long)objects.load(), (unsigned long long)bytes.load(),
                    (unsigned long long)identity.load(), (unsigned long long)le_roundtrip.load(),
                    (unsigned long long)relayout.load(), (unsigned long long)remap4.load(),
                    (unsigned long long)r.failures);
    r.report += L.text;
    return r;
}

// ---------------------------------------------------------------------------------- RefPack

TestResult test_refpack_synthetic() {
    Lines L;
    uint32_t seed = 12345;
    auto rnd = [&]() {
        seed = seed * 1664525u + 1013904223u;
        return seed >> 8;
    };
    unsigned cases = 0;
    auto check = [&](const std::vector<uint8_t>& src, const char* what) {
        for (int effort : {1, 8, 64}) {
            ++cases;
            std::vector<uint8_t> packed, out;
            refpack_compress(src.data(), src.size(), packed, effort);
            try {
                size_t used = 0;
                refpack_decompress(packed.data(), packed.size(), out, &used);
                if (out != src) L.fail(std::string(what) + ": round trip differs");
                if (used != packed.size()) L.fail(std::string(what) + ": trailing bytes after the end command");
            } catch (const std::exception& e) {
                L.fail(std::string(what) + ": " + e.what());
            }
            if (!game_decoder_agrees(packed, src)) L.fail(std::string(what) + ": game decoder disagrees");
        }
    };
    for (size_t n : {size_t(0), size_t(1), size_t(2), size_t(3), size_t(4), size_t(5), size_t(111), size_t(112),
                     size_t(113), size_t(1027), size_t(1028), size_t(1029), size_t(70000), size_t(300000)}) {
        std::vector<uint8_t> zeros(n, 0), noise(n), text(n), far(n);
        for (size_t i = 0; i < n; ++i) {
            noise[i] = uint8_t(rnd());
            text[i] = uint8_t("skate.RW4 arena "[(i + (rnd() % 3 == 0)) % 16]);
            far[i] = uint8_t(rnd());
        }
        // long-distance repeats: exercises the 17-bit offsets up to the 131071 limit
        if (n > 140000)
            for (size_t i = 131071; i < n; ++i) far[i] = far[i - 131071 + (i % 7 == 0 ? 3 : 0)];
        check(zeros, "zeros");
        check(noise, "noise");
        check(text, "text");
        check(far, "far");
    }
    {   // above 16 MB: the 4-byte size header
        std::vector<uint8_t> big(size_t(17) << 20);
        for (size_t i = 0; i < big.size(); ++i) big[i] = uint8_t((i >> 9) ^ (i * 7));
        std::vector<uint8_t> packed, out;
        refpack_compress(big.data(), big.size(), packed, 1);
        ++cases;
        if (packed[0] != 0x90 || packed[1] != 0xFB) L.fail("17 MB: expected the 0x90FB header");
        refpack_decompress(packed.data(), packed.size(), out);
        if (out != big) L.fail("17 MB: round trip differs");
        if (!game_decoder_agrees(packed, big)) L.fail("17 MB: game decoder disagrees");
    }
    TestResult r;
    r.failures = L.failures;
    r.report = strf("refpack-test: %u synthetic cases, failures: %llu\n", cases, (unsigned long long)r.failures) + L.text;
    return r;
}

} // namespace sk8
