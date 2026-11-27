// mods/sk8mods/convert/mod_data.cpp - the mods' optional data steps (mod_data.h): the Skate 3 copy, the step
// registry and `sk8convert --skate3`.
#include "sk8mods/convert/mod_data.h"

#include "sk8conv/big.h"
#include "sk8conv/endian.h"
#include "sk8conv/io.h"
#include "sk8conv/ps3iso.h"
#include "sk8conv/refpack.h"
#include "sk8conv/xiso.h"

#include <chrono>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <system_error>

namespace fs = std::filesystem;

namespace sk8mods_conv {

namespace {

// ---- known Skate 3 versions ----
// Every file a step reads, as the version has it. The retail disc (NTSC, May 2010): its title update (TU3, the only
// one examined: default.xexp + webkit\EAWebkit.xexp) replaces no data file, so a disc and an updated copy are the same
// here. db.big must be the unmodified file (mod tools such as SkateToolkit rewrite it).
struct KnownVersion {
    const char* id;
    const char* name;
    const char* label;   // short, for the first-run window ("retail, May 2010")
    std::vector<Skate3File> files;
};
const std::vector<KnownVersion>& known_versions() {
    static const std::vector<KnownVersion> v = {
        {"retail-2010-05", "Skate 3 retail (Xbox 360, May 2010)", "retail, May 2010",
         {
             {"big/miscload.big", 44920384ull, "aa8afec1f0d9bc74700a1dea9125404f9a27e7b0"},
             {"big/db.big", 2615040ull, "a432b4a9ab6357efc33240ae7f1a71f2180da2b2"},
             {"audio/audiofiles.big", 104748800ull, "6ae9ce609aad9ffa86dbf3d47be701fe27704cfc"},
         }},
    };
    return v;
}

// ---- SHA-1 (FIPS 180-4) ----
struct Sha1 {
    uint32_t h[5] = {0x67452301u, 0xEFCDAB89u, 0x98BADCFEu, 0x10325476u, 0xC3D2E1F0u};
    uint8_t buf[64];
    size_t n = 0;
    uint64_t total = 0;
    static uint32_t rol(uint32_t x, int k) { return (x << k) | (x >> (32 - k)); }
    void block(const uint8_t* p) {
        uint32_t w[80];
        for (int i = 0; i < 16; ++i) w[i] = uint32_t(p[4 * i]) << 24 | uint32_t(p[4 * i + 1]) << 16 | uint32_t(p[4 * i + 2]) << 8 | p[4 * i + 3];
        for (int i = 16; i < 80; ++i) w[i] = rol(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
        uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4];
        for (int i = 0; i < 80; ++i) {
            uint32_t f, k;
            if (i < 20) f = (b & c) | (~b & d), k = 0x5A827999u;
            else if (i < 40) f = b ^ c ^ d, k = 0x6ED9EBA1u;
            else if (i < 60) f = (b & c) | (b & d) | (c & d), k = 0x8F1BBCDCu;
            else f = b ^ c ^ d, k = 0xCA62C1D6u;
            const uint32_t t = rol(a, 5) + f + e + k + w[i];
            e = d, d = c, c = rol(b, 30), b = a, a = t;
        }
        h[0] += a, h[1] += b, h[2] += c, h[3] += d, h[4] += e;
    }
    void add(const uint8_t* p, size_t len) {
        total += len;
        while (len) {
            if (n == 0 && len >= 64) {
                block(p);
                p += 64, len -= 64;
                continue;
            }
            const size_t k = std::min(len, 64 - n);
            memcpy(buf + n, p, k);
            n += k, p += k, len -= k;
            if (n == 64) block(buf), n = 0;
        }
    }
    std::string hex() {
        const uint64_t bits = total * 8;
        const uint8_t one = 0x80, zero = 0;
        add(&one, 1);
        while (n != 56) add(&zero, 1);
        uint8_t len[8];
        for (int i = 0; i < 8; ++i) len[i] = uint8_t(bits >> (56 - 8 * i));
        add(len, 8);
        char s[41];
        for (int i = 0; i < 5; ++i) snprintf(s + 8 * i, 9, "%08x", h[i]);
        return s;
    }
};

std::string file_sha1(const std::string& path, uint64_t size) {
    sk8::InputFile f;
    f.open(path);
    Sha1 s;
    std::vector<uint8_t> b(size_t(4) << 20);
    for (uint64_t off = 0; off < size;) {
        const size_t k = size_t(std::min<uint64_t>(b.size(), size - off));
        f.read_at(off, b.data(), k);
        s.add(b.data(), k);
        off += k;
    }
    return s.hex();
}

std::string norm_member(std::string s) {
    for (char& c : s) c = c == '\\' ? '/' : char(tolower((unsigned char)c));
    return s;
}

std::vector<ModDataStep>& registry() {
    static std::vector<ModDataStep> r;
    return r;
}

std::string exe_dir(const char* argv0) {
    std::error_code ec;
    fs::path p = fs::absolute(fs::u8path(argv0), ec);
    return p.parent_path().u8string();
}

// A folder this tool made (never a link / junction: it is not followed or removed).
bool remove_own_dir(const fs::path& p, std::string* why) {
    std::error_code ec;
    const fs::file_status st = fs::symlink_status(p, ec);
    if (ec || st.type() == fs::file_type::not_found) return true;
    if (st.type() != fs::file_type::directory) {
        *why = p.u8string() + " is not a plain folder (a link?): not removed";
        return false;
    }
    fs::remove_all(p, ec);
    if (ec) {
        *why = "cannot remove " + p.u8string() + ": " + ec.message();
        return false;
    }
    return true;
}

} // namespace

// ---- Skate3Copy ----

std::string Skate3Copy::description() const {
    return sk8::strf("%s, %s %s (title id %08X, default.xex %s)", version.c_str(), mount.empty() ? "folder" : "disc image",
                     input.c_str(), title_id, xex_version.empty() ? "-" : xex_version.c_str());
}

std::string Skate3Copy::path(const std::string& rel) const { return sk8::path_join(data, rel); }

std::vector<uint8_t> Skate3Copy::read(const std::string& rel) const { return sk8::read_file(path(rel)); }

namespace {

// Skate 3's own archives are EB v3 (sk8conv's BigArchive reads Skate 1's BIGF / BIG4 only). Layout as SkateToolkit's
// formats/big.py _open_eb: header 0x30 (u16 version 3 at 2, u32 count at 4, u8 offset shift at 10, u32 names offset /
// size at 12 / 16, u8 name / dir entry sizes at 0x14 / 0x15, u16 dir count at 0x16), then {u32 offset >> shift, u32
// packed size, u32 size, u32 hash}[count], u8 method[count]; names = {u16 dir index, name\0}[count] in entries of
// name_es bytes, then (16-aligned) the dir names. Method 0 = stored, 1 = RefPack.
struct EbEntry {
    std::string name;
    uint64_t offset = 0;
    uint32_t pack = 0, size = 0;
    uint8_t method = 0;
};

bool is_eb(const sk8::InputFile& f) {
    uint8_t h[4] = {0, 0, 0, 0};
    if (f.size() < 0x30) return false;
    f.read_at(0, h, 4);
    return h[0] == 'E' && h[1] == 'B';
}

std::vector<EbEntry> eb_entries(const sk8::InputFile& f) {
    uint8_t h[0x30];
    f.read_at(0, h, sizeof h);
    const std::string& path = f.path();
    if (sk8::be16(h + 2) != 3) throw sk8::Error(path + ": EB archive version " + std::to_string(sk8::be16(h + 2)) + " is not supported");
    const uint32_t num = sk8::be32(h + 4), shift = h[10], names_off = sk8::be32(h + 12), names_size = sk8::be32(h + 16);
    const uint32_t name_es = h[0x14], dir_es = h[0x15], num_dirs = sk8::be16(h + 0x16);
    if (!names_off || !names_size || name_es < 3) throw sk8::Error(path + ": EB archive without a name table");
    const std::vector<uint8_t> tab = f.read_vec(0x30, size_t(num) * 17);
    const std::vector<uint8_t> names = f.read_vec(names_off, names_size);
    const size_t dirs_off = (size_t(num) * name_es + 15) & ~size_t(15);
    std::vector<std::string> dirs;
    if (num_dirs && dir_es) {
        if (dirs_off + size_t(num_dirs) * dir_es > names.size()) throw sk8::Error(path + ": EB dir table out of range");
        for (uint32_t i = 0; i < num_dirs; ++i) {
            const char* p = reinterpret_cast<const char*>(names.data()) + dirs_off + size_t(i) * dir_es;
            dirs.emplace_back(p, strnlen(p, dir_es));
        }
    }
    if (size_t(num) * name_es > names.size()) throw sk8::Error(path + ": EB name table out of range");
    std::vector<EbEntry> out(num);
    for (uint32_t i = 0; i < num; ++i) {
        const uint8_t* e = tab.data() + size_t(i) * 16;
        const uint8_t* n = names.data() + size_t(i) * name_es;
        const uint32_t di = sk8::be16(n);
        const char* fn = reinterpret_cast<const char*>(n) + 2;
        const std::string fname(fn, strnlen(fn, name_es - 2));
        const std::string d = di < dirs.size() ? dirs[di] : "";
        EbEntry& x = out[i];
        x.name = (d.empty() || d == ".") ? fname : d + "/" + fname;
        x.offset = uint64_t(sk8::be32(e)) << shift;
        x.pack = sk8::be32(e + 4);
        x.size = sk8::be32(e + 8);
        x.method = tab[size_t(num) * 16 + i];
    }
    return out;
}

std::vector<uint8_t> eb_read(const sk8::InputFile& f, const EbEntry& e, const std::string& big_rel) {
    if (e.method == 0) return f.read_vec(e.offset, e.size);
    if (e.method != 1)
        throw sk8::Error(sk8::strf("Skate 3 %s member %s uses EB compression method %u (only 0 = stored and 1 = RefPack "
                                   "are supported)", big_rel.c_str(), e.name.c_str(), unsigned(e.method)));
    const std::vector<uint8_t> raw = f.read_vec(e.offset, e.pack);
    std::vector<uint8_t> out;
    sk8::refpack_decompress(raw.data(), raw.size(), out);
    if (out.size() != e.size)
        throw sk8::Error("Skate 3 " + big_rel + " member " + e.name + ": unpacked size differs from the table");
    return out;
}

} // namespace

std::vector<uint8_t> Skate3Copy::read_member(const std::string& big_rel, const std::string& member) const {
    const std::string want = norm_member(member);
    sk8::InputFile f;
    f.open(path(big_rel));
    if (is_eb(f)) {
        const std::vector<EbEntry> es = eb_entries(f);
        for (const EbEntry& e : es)
            if (norm_member(e.name) == want) return eb_read(f, e, big_rel);
        throw sk8::Error("Skate 3 " + big_rel + " has no member " + member);
    }
    f.close();
    sk8::BigArchive b;
    b.open(path(big_rel));
    for (size_t i = 0; i < b.entries.size(); ++i)
        if (norm_member(b.entries[i].name) == want) return b.read(i);
    throw sk8::Error("Skate 3 " + big_rel + " has no member " + member);
}

std::vector<std::string> Skate3Copy::member_names(const std::string& big_rel) const {
    std::vector<std::string> out;
    sk8::InputFile f;
    f.open(path(big_rel));
    if (is_eb(f)) {
        for (const EbEntry& e : eb_entries(f)) out.push_back(e.name);
        return out;
    }
    f.close();
    sk8::BigArchive b;
    b.open(path(big_rel));
    for (const sk8::BigEntry& e : b.entries) out.push_back(e.name);
    return out;
}

bool open_skate3(const std::string& path, Skate3Copy* out, std::string* error) {
    using namespace sk8;
    Skate3Copy c;
    c.input = path;
    try {
        std::string root;
        if (is_directory(path)) {
            if (file_exists(path_join(path, "default.xex"))) root = path;
            else if (is_directory(path_join(path, "big")) && is_directory(path_join(path, "audio"))) c.data = path;
            else {
                *error = "This folder is not a Skate 3 game folder: pick the folder that holds default.xex and data (or the "
                         "data folder itself), or the Skate 3 disc image (.iso).";
                return false;
            }
        } else if (file_exists(path)) {
            try {
                c.mount = mount_xiso(path);
            } catch (const std::exception& e) {
                if (is_ps3_disc_image(path)) {
                    *error = "This is a PlayStation 3 disc image. The mods need Skate 3 for Xbox 360 (its disc image or "
                             "game folder).";
                    return false;
                }
                *error = "This file is not an Xbox 360 disc image (" + std::string(e.what()) + ").";
                return false;
            }
            root = c.mount;
        } else {
            *error = "Cannot open " + path + ".";
            return false;
        }
        if (!root.empty()) {
            const std::string xex = path_join(root, "default.xex");
            if (!file_exists(xex)) {
                *error = "There is no default.xex in " + path + ": this is not an Xbox 360 game.";
                return false;
            }
            XexInfo x = read_xex(xex);
            if (!x.ok) {
                *error = "default.xex cannot be read: " + x.error + ".";
                return false;
            }
            c.title_id = x.title_id;
            c.xex_version = x.version_text();
            if (x.title_id != kSkate3TitleId) {
                *error = x.title_id == 0x45410813
                             ? "This is Skate (the first game), not Skate 3. The mods need a Skate 3 copy for Xbox 360."
                             : strf("This is another game (title id %08X), not Skate 3 for Xbox 360 (title id %08X).",
                                    x.title_id, kSkate3TitleId);
                return false;
            }
            c.data = path_join(root, "data");
        }
        // the version: every file of a known version, by size and SHA-1
        std::string first_mismatch;
        for (const KnownVersion& v : known_versions()) {
            std::string bad;
            for (const Skate3File& f : v.files) {
                const std::string p = c.path(f.rel);
                if (!file_exists(p)) {
                    bad = std::string("data/") + f.rel + " is missing";
                    break;
                }
                InputFile in;
                in.open(p);
                const uint64_t size = in.size();
                if (size != f.size) {
                    bad = strf("data/%s has %llu bytes, %s has %llu", f.rel, (unsigned long long)size, v.name,
                               (unsigned long long)f.size);
                    break;
                }
                const std::string h = file_sha1(p, size);
                if (h != f.sha1) {
                    bad = std::string("data/") + f.rel + " differs from " + v.name + "'s (SHA-1 " + h + ")";
                    break;
                }
            }
            if (bad.empty()) {
                c.version = v.id;
                c.version_label = v.label;
                *out = c;
                return true;
            }
            if (first_mismatch.empty()) first_mismatch = bad;
        }
        *error = "This Skate 3 copy is not a version the mods know: " + first_mismatch +
                 ". Known: Skate 3 retail for Xbox 360 (disc, with or without its title update) with unmodified files. "
                 "If a mod tool changed the copy (for example db.big), use the original files.";
        return false;
    } catch (const std::exception& e) {
        *error = std::string("Reading the Skate 3 copy failed: ") + e.what();
        return false;
    }
}

// ---- registry / helpers ----

int register_step(const ModDataStep& step) {
    registry().push_back(step);
    return int(registry().size()) - 1;
}

const std::vector<ModDataStep>& steps() { return registry(); }

std::string sha1_hex(const uint8_t* p, size_t n) {
    Sha1 s;
    s.add(p, n);
    return s.hex();
}

void write_out(const std::string& dir, const std::string& rel, const std::vector<uint8_t>& data) {
    const std::string p = sk8::path_join(dir, rel);
    sk8::make_dirs(sk8::dir_of(p));
    sk8::write_file(p, data);
}

void write_out(const std::string& dir, const std::string& rel, const std::string& text) {
    write_out(dir, rel, std::vector<uint8_t>(text.begin(), text.end()));
}

void write_index(const std::string& dir, const char* mod, const std::vector<std::string>& game_paths) {
    std::string t;
    for (std::string p : game_paths) {
        for (char& c : p) c = c == '\\' ? '/' : char(tolower((unsigned char)c));
        t += p + "\n";
    }
    write_out(dir, std::string(mod) + ".index", t);
}

// ---- CLI ----

void mod_data_usage() {
    fputs("  --skate3 <Skate 3 .iso | folder> [--game <folder>] [--only <mod>] [--keep]\n"
          "                                      builds the data of the mods that need Skate 3 (OffBoard, High Cam)\n"
          "                                      from your Skate 3 copy into <folder>\\data\\mods (default: this\n"
          "                                      program's folder, which holds the converted Skate 1 data\\)\n"
          "  skate3-info <Skate 3 .iso | folder>  checks a Skate 3 copy (game, version, unmodified files)\n"
          "  skate3-steps                         lists the mods that need Skate 3 (lines STEP <mod> <label>)\n",
          stderr);
}

int mod_data_main(int argc, char** argv) {
    if (argc < 2) return -1;
    const std::string cmd = argv[1];
    if (cmd == "skate3-steps") {   // for the first-run window (mods/sk8mods/firstrun): the mods that need Skate 3
        int n = 0;
        for (const ModDataStep& st : steps())
            if (strcmp(st.needs, "skate3") == 0) printf("STEP %s\t%s\n", st.mod, st.label), ++n;
        printf("RESULT OK %d\n", n);
        return 0;
    }
    if (cmd != "--skate3" && cmd != "skate3" && cmd != "skate3-info") return -1;
    std::string src, game, only;
    bool keep = false;
    for (int i = 2; i < argc; ++i) {
        const std::string s = argv[i];
        if (s == "--game" && i + 1 < argc) game = argv[++i];
        else if (s == "--only" && i + 1 < argc) only = argv[++i];
        else if (s == "--keep") keep = true;
        else if (src.empty()) src = s;
        else {
            fprintf(stderr, "unexpected argument %s\n", s.c_str());
            return 2;
        }
    }
    if (src.empty()) {
        mod_data_usage();
        return 2;
    }
    auto t0 = std::chrono::steady_clock::now();
    Skate3Copy s3;
    std::string err;
    printf("Skate 3 copy: %s\n", src.c_str());
    fflush(stdout);
    if (!open_skate3(src, &s3, &err)) {
        printf("RESULT FAILED %s\n", err.c_str());
        return 1;
    }
    printf("Skate 3: %s\n", s3.description().c_str());
    // for the first-run window (mods/sk8mods/firstrun): SKATE3 <disc 0|1>\t<version id>\t<version label>\t<input>
    printf("SKATE3 %d\t%s\t%s\t%s\n", s3.mount.empty() ? 0 : 1, s3.version.c_str(), s3.version_label.c_str(), s3.input.c_str());
    if (cmd == "skate3-info") {
        printf("RESULT OK\n");
        return 0;
    }
    if (game.empty()) game = exe_dir(argv[0]);
    const std::string skate1 = sk8::path_join(game, "data");
    if (!sk8::is_directory(sk8::path_join(skate1, "big")) || !sk8::is_directory(sk8::path_join(skate1, "db"))) {
        printf("RESULT FAILED %s holds no converted Skate 1 data (data\\big, data\\db): run the game once to import "
               "Skate, or pass --game <the game's folder>.\n",
               game.c_str());
        return 1;
    }
    int ran = 0, failed = 0;
    for (const ModDataStep& st : steps()) {
        if (strcmp(st.needs, "skate3") != 0) continue;
        if (!only.empty() && only != st.mod) continue;
        ++ran;
        const fs::path mods = fs::u8path(sk8::path_join(skate1, "mods"));
        const fs::path dst = mods / st.mod, tmp = mods / (std::string(st.mod) + ".building"),
                       old = mods / (std::string(st.mod) + ".old"), work = mods / (std::string(st.mod) + ".work");
        printf("%s: building ...\n", st.label);
        fflush(stdout);
        std::string why;
        if (!remove_own_dir(tmp, &why) || !remove_own_dir(work, &why) || !remove_own_dir(old, &why)) {
            printf("%s: FAILED %s\n", st.label, why.c_str());
            ++failed;
            continue;
        }
        ModDataContext ctx;
        ctx.skate3 = &s3;
        ctx.game = game;
        ctx.skate1 = skate1;
        ctx.out = tmp.u8string();
        ctx.scratch = work.u8string();
        sk8::make_dirs(ctx.out);
        sk8::make_dirs(ctx.scratch);
        ctx.log = [&](const std::string& s) {
            printf("  %s\n", s.c_str());
            fflush(stdout);
        };
        auto ts = std::chrono::steady_clock::now();
        bool ok = false;
        try {
            ok = st.run(ctx, &why);
        } catch (const std::exception& e) {
            why = e.what();
        }
        if (ok && !sk8::file_exists(sk8::path_join(ctx.out, std::string(st.mod) + ".index"))) ok = false, why = "no index written";
        if (!ok) {
            printf("%s: FAILED %s\n", st.label, why.c_str());
            ++failed;
            remove_own_dir(tmp, &why);
            if (!keep) remove_own_dir(work, &why);
            continue;
        }
        write_out(ctx.out, "skate3_source.txt", "built from " + s3.description() + "\n");
        std::error_code ec;
        if (fs::exists(fs::symlink_status(dst, ec))) {
            if (!remove_own_dir(dst, &why)) {
                printf("%s: FAILED %s\n", st.label, why.c_str());
                ++failed;
                continue;
            }
        }
        fs::rename(tmp, dst, ec);
        if (ec) {
            printf("%s: FAILED cannot install %s: %s\n", st.label, dst.u8string().c_str(), ec.message().c_str());
            ++failed;
            continue;
        }
        if (!keep) remove_own_dir(work, &why);
        printf("%s: OK -> %s (%.1f s)\n", st.label, dst.u8string().c_str(),
               std::chrono::duration<double>(std::chrono::steady_clock::now() - ts).count());
        fflush(stdout);
    }
    if (!ran) {
        printf("RESULT FAILED no mod in this build uses Skate 3 data%s\n", only.empty() ? "" : (" (--only " + only + ")").c_str());
        return 1;
    }
    const double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    if (failed) {
        printf("RESULT FAILED %d of %d mods (%.1f s)\n", failed, ran, secs);
        return 1;
    }
    printf("RESULT OK %d mods (%.1f s)\n", ran, secs);
    return 0;
}

} // namespace sk8mods_conv
