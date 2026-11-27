// sk8convert: command line front end of the sk8conv library.
#include "sk8conv/arena.h"
#include "sk8conv/big.h"
#include "sk8conv/census.h"
#include "sk8conv/convert.h"
#include "sk8conv/refpack.h"
#include "sk8conv/selftest.h"
#include "sk8conv/source.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

using namespace sk8;

// cli/cc_commands.cpp: collision test, container / stream / tree commands. -1 = not one of them.
int cc_main(int argc, char** argv);
void cc_usage();
// cli/fmt_commands.cpp: non-arena formats (fileconv.h). -1 = not one of them.
int fmt_main(int argc, char** argv);
void fmt_usage();
// cli/src_commands.cpp: game sources (disc images). -1 = not one of them.
int src_main(int argc, char** argv);
void src_usage();
void mount_image_args(int argc, char** argv);
// cli/embedded_shaders.cpp: the PC shader containers built into this executable (none: false).
bool install_embedded_pc_shaders();
#ifdef SK8CONV_MOD_DATA   // mods: the mods' optional data steps (mods/sk8mods/convert/mod_data.h)
#include "sk8mods/convert/mod_data.h"
#endif

namespace {

void usage() {
    fputs(
        "sk8convert <command> [options]\n"
        "  census <root> [--out <dir>]         count object types in every arena (loose, .big, .xsf)\n"
        "  convert <in-root> <out-root> [--dry-run]\n"
        "                                      xb2 arenas -> RW4w32 .rw4; refuses arenas with\n"
        "                                      undescribed types and lists them\n"
        "  arena-info <file>                   dump one arena (any supported flavour)\n"
        "  arena-convert <in> <out> [--target xb2|w32]   convert one arena file\n"
        "  types                               list the registered type descriptions\n"
        "  big-list <archive.big>              list members\n"
        "  big-unpack <archive.big> <out-dir>  extract (decompressed)\n"
        "  refpack <c|d> <in> <out>            compress / decompress one file\n"
        "  big-test <root> [--temp <dir>]      M2 self test over every .big\n"
        "  arena-test <root>                   M3 self test over every arena\n"
        "  swap-test <root>                    M5 self test (swap twice) over every arena\n"
        "  refpack-test                        synthetic RefPack codec checks\n"
        "  typedesc-test                       synthetic field-description framework checks\n"
        "common options: --threads N, --quiet, --report <file> (also write the report there)\n",
        stderr);
    cc_usage();
    fmt_usage();
    src_usage();
#ifdef SK8CONV_MOD_DATA
    sk8mods_conv::mod_data_usage();
#endif
}

struct Args {
    std::vector<std::string> pos;
    std::string out, temp, report, target = "w32";
    unsigned threads = 0;
    bool quiet = false, dry_run = false;
};

ProgressFn make_progress(bool quiet) {
    if (quiet) return ProgressFn();
    auto last = std::make_shared<std::chrono::steady_clock::time_point>(std::chrono::steady_clock::now());
    return [last](const Progress& p) {
        auto now = std::chrono::steady_clock::now();
        if (p.done < p.total && now - *last < std::chrono::milliseconds(500)) return;
        *last = now;
        fprintf(stderr, "\r%s %5.1f%% (%llu / %llu MB)   ", p.stage, p.total ? 100.0 * double(p.done) / double(p.total) : 100.0,
                (unsigned long long)(p.done >> 20), (unsigned long long)(p.total >> 20));
        if (p.done >= p.total) fputc('\n', stderr);
        fflush(stderr);
    };
}

int finish(const Args& a, const std::string& report, uint64_t failures) {
    fputs(report.c_str(), stdout);
    if (!a.report.empty()) write_text(a.report, report);
    return failures ? 1 : 0;
}

int cmd_arena_info(const std::string& path) {
    std::vector<uint8_t> d = read_file(path);
    Arena a = Arena::parse(d.data(), d.size());
    printf("RW4 %s arena id=0x%08X objects=%zu subrefs=%zu file=%zu bytes\n", a.target->name, a.id, a.objects.size(),
           a.subrefs.size(), d.size());
    for (unsigned r = 0; r < a.target->num_resources; ++r)
        printf("  resource %u: size 0x%X align %u (used 0x%X)\n", r, a.res_size[r], a.res_align[r], a.res_used_size[r]);
    for (const ArenaObject& ob : a.objects)
        printf("  #%-4u 0x%08X %-34s res%u off=0x%06X size=0x%06X align=%-4u %s\n", ob.index, ob.type_id,
               rw_type_name(ob.type_id), ob.resource, ob.offset, ob.size, ob.align, type_status(ob.type_id));
    for (size_t i = 0; i < a.subrefs.size(); ++i)
        printf("  subref %zu: object 0x%X + 0x%X (type 0x%08X)\n", i, a.subrefs[i].object_id, a.subrefs[i].offset,
               a.subref_dict[i][5]);
    return 0;
}

} // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        usage();
        return 2;
    }
    mount_image_args(argc, argv);   // <image.iso>::<path> arguments read inside the disc image
    install_embedded_pc_shaders();  // used when no --pc-shaders <dir> is given
    {
#ifdef SK8CONV_MOD_DATA
        if (int rc = sk8mods_conv::mod_data_main(argc, argv); rc != -1) return rc;
#endif
        int rc = src_main(argc, argv);
        if (rc != -1) return rc;
        rc = cc_main(argc, argv);
        if (rc != -1) return rc;
        rc = fmt_main(argc, argv);
        if (rc != -1) return rc;
    }
    std::string cmd = argv[1];
    Args a;
    for (int i = 2; i < argc; ++i) {
        std::string s = argv[i];
        auto next = [&]() -> std::string {
            if (i + 1 >= argc) {
                fprintf(stderr, "%s needs a value\n", s.c_str());
                exit(2);
            }
            return argv[++i];
        };
        if (s == "--out") a.out = next();
        else if (s == "--temp") a.temp = next();
        else if (s == "--report") a.report = next();
        else if (s == "--target") a.target = next();
        else if (s == "--threads") a.threads = unsigned(atoi(next().c_str()));
        else if (s == "--quiet") a.quiet = true;
        else if (s == "--dry-run") a.dry_run = true;
        else a.pos.push_back(s);
    }
    auto need = [&](size_t n) {
        if (a.pos.size() < n) {
            usage();
            exit(2);
        }
    };
    try {
        TestOptions to;
        to.threads = a.threads;
        to.progress = make_progress(a.quiet);
        to.temp_dir = a.temp;
        if (cmd == "census") {
            need(1);
            CensusOptions co;
            co.threads = a.threads;
            co.progress = make_progress(a.quiet);
            co.out_dir = a.out;
            CensusResult r = run_census(a.pos[0], co);
            return finish(a, r.summary, r.failures);
        }
        if (cmd == "convert") {
            need(2);
            ConvertOptions co;
            co.threads = a.threads;
            co.progress = make_progress(a.quiet);
            co.dry_run = a.dry_run;
            ConvertReport r = convert_tree(a.pos[0], a.pos[1], co);
            return finish(a, r.text, r.failed);
        }
        if (cmd == "arena-info") {
            need(1);
            return cmd_arena_info(a.pos[0]);
        }
        if (cmd == "arena-convert") {
            need(2);
            std::vector<uint8_t> d = read_file(a.pos[0]);
            ArenaConvertResult r = convert_arena(d.data(), d.size(), a.target == "xb2" ? target_xb2() : a.target == "w32-5" ? target_w32() : target_pc());
            if (!r.ok) {
                fprintf(stderr, "NOT converted: %s\n", r.text().c_str());
                return 1;
            }
            write_file(a.pos[1], r.out);
            return 0;
        }
        if (cmd == "types") {
            for (const TypeDesc* t : all_types())
                printf("0x%08X  %-12s %-32s %s\n", t->type_id, type_class_name(t->cls), t->name, t->source);
            return 0;
        }
        if (cmd == "big-list") {
            need(1);
            BigArchive b;
            b.open(a.pos[0]);
            printf("%s %zu members, data alignment %u\n", b.type, b.entries.size(), b.data_align);
            for (const BigEntry& e : b.entries)
                printf("%10u %10u %c %s\n", e.stored_size, e.size, e.compressed ? 'c' : '-', e.name.c_str());
            return 0;
        }
        if (cmd == "big-unpack") {
            need(2);
            BigArchive b;
            b.open(a.pos[0]);
            parallel_for(b.entries.size(), a.threads, [&](size_t i, unsigned) {
                std::string name = b.entries[i].name;
                for (char& c : name)
                    if (c == '\\') c = '/';
                write_file(path_join(a.pos[1], name), b.read(i));
            });
            return 0;
        }
        if (cmd == "refpack") {
            need(3);
            std::vector<uint8_t> in = read_file(a.pos[1]), out;
            if (a.pos[0] == "c") refpack_compress(in.data(), in.size(), out);
            else refpack_decompress(in.data(), in.size(), out);
            write_file(a.pos[2], out);
            return 0;
        }
        if (cmd == "big-test") {
            need(1);
            TestResult r = test_bigs(a.pos[0], to);
            return finish(a, r.report, r.failures);
        }
        if (cmd == "arena-test") {
            need(1);
            TestResult r = test_arenas(a.pos[0], to);
            return finish(a, r.report, r.failures);
        }
        if (cmd == "swap-test") {
            need(1);
            TestResult r = test_swap(a.pos[0], to);
            return finish(a, r.report, r.failures);
        }
        if (cmd == "typedesc-test") {
            TestResult r = test_typedesc_synthetic();
            return finish(a, r.report, r.failures);
        }
        if (cmd == "refpack-test") {
            TestResult r = test_refpack_synthetic();
            return finish(a, r.report, r.failures);
        }
        usage();
        return 2;
    } catch (const std::exception& e) {
        fprintf(stderr, "error: %s\n", e.what());
        return 1;
    }
}
