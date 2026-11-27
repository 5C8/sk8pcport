// sk8convert commands for game sources (disc images / folders): source-info, tree-hash, and the
// convert input "<image.iso>::data" (a disc image is mounted by these commands and by convert).
#include "sk8conv/import.h"
#include "sk8conv/io.h"
#include "sk8conv/job.h"
#include "sk8conv/source.h"
#include "sk8conv/xiso.h"
#include "sk8conv/endian.h"

#include <cstdio>
#include <atomic>
#include <cstdlib>
#include <iostream>
#include <thread>
#include <mutex>
#include <string>
#include <vector>

using namespace sk8;

namespace {

// 64-bit FNV-1a over 8-byte little-endian words (tail bytewise): only for comparing trees.
uint64_t hash_file(const std::string& path, uint64_t* size) {
    InputFile f;
    f.open(path);
    *size = f.size();
    std::vector<uint8_t> buf(size_t(8) << 20);
    uint64_t h = 0xCBF29CE484222325ull;
    for (uint64_t at = 0; at < f.size();) {
        const size_t n = size_t(std::min<uint64_t>(buf.size(), f.size() - at));
        f.read_at(at, buf.data(), n);
        size_t i = 0;
        for (; i + 8 <= n; i += 8) h = (h ^ le64(buf.data() + i)) * 0x100000001B3ull;
        for (; i < n; ++i) h = (h ^ buf[i]) * 0x100000001B3ull;
        at += n;
    }
    return h;
}

} // namespace

void src_usage() {
    fputs("  source-info <iso|folder>            identify an Xbox 360 or PS3 game source (disc image or folder)\n"
          "  ps3-iso info <iso>                  PS3 disc image: region table, encryption, disc key, file count\n"
          "  ps3-iso aes-test                    AES-128 known-answer checks of the PS3 disc decryption\n"
          "  ps3-iso encrypt-copy <plain.iso> <out.iso> <32 hex key> [--threads N]\n"
          "                                      test helper: writes a pressed-disc style (encrypted) copy of a\n"
          "                                      decrypted PS3 image plus <out>.dkey\n"
          "  import <iso|folder> <out-dir> [--pc-shaders <dir>] [--threads N]\n"
          "                                      first-run import (sk8conv/import.h): check, convert, verify, marker;\n"
          "                                      shaders from <dir> or else the ones built into sk8convert;\n"
          "                                      machine-readable lines on stdout; a \"cancel\" line or the end of\n"
          "                                      stdin cancels (the game's first-run window runs this)\n"
          "  tree-hash <root> [--out <file>] [--exclude <dir>]\n"
          "                                      size + hash of every file (root may be <image.iso>::<dir>)\n"
          "  disc images: any <root> / <in-root> may be written <image.iso>::<path inside the disc>\n",
          stderr);
}

// Mounts the image named by "<image>::..." arguments (idempotent).
void mount_image_args(int argc, char** argv) {
    for (int i = 2; i < argc; ++i) {
        std::string s = argv[i];
        size_t k = s.find("::");
        if (k == std::string::npos || k < 2) continue;
        std::string img = s.substr(0, k);
        if (!file_exists(img) || is_image_path(s)) continue;
        try {
            if (is_ps3_disc_image(img)) mount_ps3_iso(img);   // PS3 disc (ISO 9660)
            else mount_xiso(img);
        } catch (const std::exception& e) {
            fprintf(stderr, "cannot mount %s: %s\n", img.c_str(), e.what());
        }
    }
}

// `import`: the helper process of the game's first-run window (port/firstrun). Protocol, one line each, flushed:
//   SOURCE <0|1 disc image>\t<build>\t<description>    PROGRESS <files done> <total> <bytes done> <total>
//   <elapsed s> <eta s> <phase>\t<current>             LOG <text>
//   RESULT OK <files> <seconds> | RESULT CANCELLED <text> | RESULT FAILED <text>
// stdin: a line "cancel", or its end (the game went away), cancels.
int import_main(int argc, char** argv) {
    std::vector<std::string> pos;
    ImportOptions o;
    for (int i = 2; i < argc; ++i) {
        std::string s = argv[i];
        if (s == "--pc-shaders" && i + 1 < argc) o.shader_root = argv[++i];
        else if (s == "--threads" && i + 1 < argc) o.threads = unsigned(atoi(argv[++i]));
        else pos.push_back(s);
    }
    if (pos.size() < 2) return 2;
    o.source = pos[0];
    o.out_dir = pos[1];
    static std::atomic<bool> cancel{false};
    o.cancel = &cancel;
    std::thread([] {
        std::string line;
        while (std::getline(std::cin, line))
            if (line.compare(0, 6, "cancel") == 0) break;
        cancel = true;
    }).detach();
    auto one_line = [](std::string s) {
        for (char& c : s)
            if (c == '\n' || c == '\r') c = ' ';
        return s;
    };
    double last = -1;
    o.event = [&](const ImportEvent& e) {
        switch (e.kind) {
        case ImportEvent::Source:
            printf("SOURCE %d\t%s\t%s\n", e.disc_image ? 1 : 0, e.build.c_str(), one_line(e.text).c_str());
            break;
        case ImportEvent::Log:
            printf("LOG %s\n", one_line(e.text).c_str());
            break;
        case ImportEvent::Progress: {
            const TreeProgress& p = e.progress;
            if (p.elapsed_s - last < 0.2 && p.files_done < p.files_total) return;
            last = p.elapsed_s;
            printf("PROGRESS %llu %llu %llu %llu %.1f %.1f %s\t%s\n", (unsigned long long)p.files_done, (unsigned long long)p.files_total,
                   (unsigned long long)p.bytes_done, (unsigned long long)p.bytes_total, p.elapsed_s, p.eta_s,
                   p.phase.empty() ? "scanning" : one_line(p.phase).c_str(), one_line(p.current).c_str());
            break;
        }
        }
        fflush(stdout);
    };
    ImportResult r = import_game(o);
    if (r.status == ImportResult::Ok) printf("RESULT OK %llu %.0f\n", (unsigned long long)r.files, r.seconds);
    else printf("RESULT %s %s\n", r.status == ImportResult::Cancelled ? "CANCELLED" : "FAILED", one_line(r.message).c_str());
    fflush(stdout);
    // the stdin reader may still block: leave without waiting for it
    std::_Exit(r.status == ImportResult::Ok ? 0 : r.status == ImportResult::Cancelled ? 4 : 3);
}
int ps3iso_main(int argc, char** argv);
int src_main(int argc, char** argv) {
    const std::string cmd = argv[1];
    if (cmd == "ps3-iso") return ps3iso_main(argc, argv);
    if (cmd == "import") return import_main(argc, argv);
    if (cmd != "source-info" && cmd != "tree-hash") return -1;
    std::vector<std::string> pos;
    std::string out, exclude;
    unsigned threads = 0;
    for (int i = 2; i < argc; ++i) {
        std::string s = argv[i];
        if (s == "--out" && i + 1 < argc) out = argv[++i];
        else if (s == "--exclude" && i + 1 < argc) exclude = argv[++i];
        else if (s == "--threads" && i + 1 < argc) threads = unsigned(atoi(argv[++i]));
        else pos.push_back(s);
    }
    if (pos.empty()) return 2;
    try {
        if (cmd == "source-info") {
            std::string err;
            uint64_t part = 0;
            if (file_exists(pos[0]) && !is_image_path(pos[0]) && !is_ps3_disc_image(pos[0])) {
                try {
                    std::string m = mount_xiso(pos[0], &part);
                    unmount_image(m);
                    printf("game partition at 0x%llX\n", (unsigned long long)part);
                } catch (const std::exception&) {
                }
            }
            std::unique_ptr<GameSource> g = open_game_source(pos[0], &err);
            if (!g) {
                printf("NOT ACCEPTED: %s\n", err.c_str());
                return 1;
            }
            printf("%s\n", g->description().c_str());
            printf("data root: %s\n", g->data_root.c_str());
            return 0;
        }
        // tree-hash
        mount_image_args(argc, argv);
        std::vector<FileInfo> files = list_files(pos[0]);
        if (!exclude.empty()) {
            std::vector<FileInfo> keep;
            const std::string ex = lower(exclude) + "/";
            for (FileInfo& f : files)
                if (lower(f.rel).compare(0, ex.size(), ex) != 0) keep.push_back(std::move(f));
            files.swap(keep);
        }
        std::vector<uint64_t> h(files.size()), sz(files.size());
        std::vector<std::string> err(files.size());
        parallel_for(files.size(), threads, [&](size_t i, unsigned) {
            try {
                h[i] = hash_file(path_join(pos[0], files[i].rel), &sz[i]);
            } catch (const std::exception& e) {
                err[i] = e.what();
            }
        });
        std::string text;
        uint64_t total = 0, bad = 0;
        for (size_t i = 0; i < files.size(); ++i) {
            if (!err[i].empty()) {
                ++bad;
                text += files[i].rel + "\tERROR\t" + err[i] + "\n";
                continue;
            }
            total += sz[i];
            text += strf("%s\t%llu\t%016llX\n", files[i].rel.c_str(), (unsigned long long)sz[i], (unsigned long long)h[i]);
        }
        if (!out.empty()) write_text(out, text);
        else fputs(text.c_str(), stdout);
        fprintf(stderr, "%zu files, %.1f MB, %llu errors\n", files.size(), double(total) / 1048576.0, (unsigned long long)bad);
        return bad ? 1 : 0;
    } catch (const std::exception& e) {
        fprintf(stderr, "error: %s\n", e.what());
        return 1;
    }
}

// `ps3-iso`: PS3 disc image tools (ps3iso.h).
int ps3iso_main(int argc, char** argv) {
    if (argc < 3) return 2;
    const std::string sub = argv[2];
    try {
        if (sub == "aes-test") {
            const std::string e = ps3_aes_selftest();
            printf("%s\n", e.empty() ? "AES OK" : e.c_str());
            return e.empty() ? 0 : 1;
        }
        if (sub == "info" && argc >= 4) {
            Ps3ImageInfo info;
            const std::string m = mount_ps3_iso(argv[3], &info);
            const std::vector<FileInfo> files = list_files(m);
            uint64_t bytes = 0;
            for (const FileInfo& f : files) bytes += f.size;
            printf("%s\nplain ranges %u, encrypted sectors %llu, decrypted image %s, key %s\n%zu files, %.1f MB\n",
                   info.description().c_str(), info.plain_ranges, (unsigned long long)info.encrypted_sectors,
                   info.decrypted_image ? "yes" : "no", info.key_file.empty() ? "-" : info.key_file.c_str(), files.size(),
                   double(bytes) / 1048576.0);
            unmount_image(m);
            return 0;
        }
        if (sub == "encrypt-copy" && argc >= 6) {
            unsigned threads = 0;
            for (int i = 6; i + 1 < argc; ++i)
                if (std::string(argv[i]) == "--threads") threads = unsigned(atoi(argv[i + 1]));
            const std::string in = argv[3], out = argv[4], hex = argv[5];
            uint8_t key[16];
            if (hex.size() != 32) throw Error("the key must be 32 hexadecimal digits");
            for (int i = 0; i < 16; ++i) key[i] = uint8_t(strtoul(hex.substr(size_t(2 * i), 2).c_str(), nullptr, 16));
            InputFile f;
            f.open(in);
            uint8_t s0[2048];
            f.read_at(0, s0, sizeof s0);
            const uint32_t n = be32(s0);
            if (n == 0 || n > 255) throw Error("no PS3 region table in sector 0");
            std::vector<std::pair<uint64_t, uint64_t>> plain;
            for (uint32_t i = 0; i < n; ++i) plain.push_back({be32(s0 + 8 + 8 * i), uint64_t(be32(s0 + 12 + 8 * i)) + 1});
            const uint64_t total = f.size() / 2048;
            const uint64_t chunk = 2048;   // sectors per job (4 MB)
            const size_t jobs = size_t((total + chunk - 1) / chunk);
            FILE* o = fopen(out.c_str(), "wb");
            if (!o) throw Error("cannot create " + out);
            fclose(o);
            std::mutex wm;
            std::atomic<uint64_t> done{0};
            parallel_for(jobs, threads, [&](size_t j, unsigned) {
                const uint64_t first = uint64_t(j) * chunk, cnt = std::min(chunk, total - first);
                std::vector<uint8_t> b = f.read_vec(first * 2048, size_t(cnt * 2048));
                for (uint64_t s = first; s < first + cnt; ++s) {
                    bool enc = true;
                    for (const auto& r : plain)
                        if (s >= r.first && s < r.second) enc = false;
                    if (enc) ps3_encrypt_sectors(key, s, b.data() + (s - first) * 2048, 1);
                }
                std::lock_guard<std::mutex> g(wm);
                FILE* w = fopen(out.c_str(), "r+b");
                if (!w) throw Error("cannot write " + out);
#ifdef _WIN32
                _fseeki64(w, int64_t(first * 2048), SEEK_SET);
#else
                fseeko(w, off_t(first * 2048), SEEK_SET);
#endif
                fwrite(b.data(), 1, b.size(), w);
                fclose(w);
                const uint64_t d = done.fetch_add(cnt) + cnt;
                if ((d / chunk) % 256 == 0) fprintf(stderr, "%.1f%%\r", 100.0 * double(d) / double(total));
            });
            write_text(replace_ext(out, ".dkey"), hex + "\n");
            printf("wrote %s (%llu sectors) and %s\n", out.c_str(), (unsigned long long)total, replace_ext(out, ".dkey").c_str());
            return 0;
        }
    } catch (const std::exception& e) {
        fprintf(stderr, "error: %s\n", e.what());
        return 1;
    }
    return 2;
}
