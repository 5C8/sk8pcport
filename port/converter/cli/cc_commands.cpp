// sk8convert commands of the collision lane and the container / stream / tree stage.
#include "sk8conv/collision.h"
#include "sk8conv/fileconv.h"
#include "sk8conv/io.h"
#include "sk8conv/tree.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
#include <vector>

using namespace sk8;

namespace {

struct Args {
    std::vector<std::string> pos;
    std::string out, report, temp;
    unsigned threads = 0, limit = 0;
    int effort = 8;
    bool quiet = false, verify = false, force = false, dry_run = false;
};

ProgressFn bar(bool quiet) {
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

TreeProgressFn tree_bar(bool quiet) {
    if (quiet) return TreeProgressFn();
    auto last = std::make_shared<double>(-1.0);
    return [last](const TreeProgress& p) {
        if (p.elapsed_s - *last < 0.5 && p.files_done < p.files_total) return;
        *last = p.elapsed_s;
        std::string cur = p.current.size() > 48 ? "..." + p.current.substr(p.current.size() - 45) : p.current;
        std::string eta = p.eta_s < 0 ? std::string("?") : strf("%.0f s", p.eta_s);
        fprintf(stderr, "\r%6llu/%llu files %7.0f/%.0f MB %6.0f s  ETA %-7s %-48s", (unsigned long long)p.files_done,
                (unsigned long long)p.files_total, double(p.bytes_done) / 1048576.0, double(p.bytes_total) / 1048576.0, p.elapsed_s,
                eta.c_str(), cur.c_str());
        if (p.files_done >= p.files_total) fputc('\n', stderr);
        fflush(stderr);
    };
}

int finish(const Args& a, const std::string& report, uint64_t failures) {
    fputs(report.c_str(), stdout);
    if (!a.report.empty()) write_text(a.report, report);
    return failures ? 1 : 0;
}

} // namespace

void cc_usage() {
    fputs("  cmesh-test <root> [--out <dir>] [--limit N]\n"
          "                                      every ClusteredMesh through the typed walker; --out dumps\n"
          "                                      the meshes and an index for the Python cross-check\n"
          "  convert <in-root> <out-root> [--verify] [--force] [--dry-run] [--effort N]\n"
          "                                      whole tree -> PC tree (replaces the arena-only convert):\n"
          "                                      archives, streams + tables, TOCs, copies, pending report;\n"
          "                                      resumable (state in <out>/.sk8convert); --verify re-reads all\n"
          "                                      --pc-shaders <dir>: PC shader tree (port/shaders/out)\n"
          "  tables-test <root>                  stream tables and ATOCs: Xbox rebuild + PC read-back\n",
          stderr);
}

int cc_main(int argc, char** argv) {
    const std::string cmd = argv[1];
    if (cmd != "cmesh-test" && cmd != "convert" && cmd != "tables-test") return -1;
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
        else if (s == "--threads") a.threads = unsigned(atoi(next().c_str()));
        else if (s == "--limit") a.limit = unsigned(atoi(next().c_str()));
        else if (s == "--effort") a.effort = atoi(next().c_str());
        else if (s == "--quiet") a.quiet = true;
        else if (s == "--verify") a.verify = true;
        else if (s == "--force") a.force = true;
        else if (s == "--dry-run") a.dry_run = true;
        else if (s == "--pc-shaders") file_conv_config().pc_shader_root = next();
        else a.pos.push_back(s);
    }
    try {
        if (cmd == "convert") {
            if (a.pos.size() < 2) return 2;
            TreeOptions to;
            to.threads = a.threads;
            to.verify = a.verify;
            to.force = a.force;
            to.dry_run = a.dry_run;
            to.effort = a.effort;
            to.progress = tree_bar(a.quiet);
            TreeReport r = convert_data_tree(a.pos[0], a.pos[1], to);
            return finish(a, r.text, r.failures);
        }
        if (cmd == "tables-test") {
            if (a.pos.size() < 1) return 2;
            TestResult r = test_tables(a.pos[0]);
            return finish(a, r.report, r.failures);
        }
        if (cmd == "cmesh-test") {
            if (a.pos.size() < 1) return 2;
            CollisionTestOptions co;
            co.threads = a.threads;
            co.progress = bar(a.quiet);
            co.dump_dir = a.out;
            co.dump_limit = a.limit;
            TestResult r = test_collision(a.pos[0], co);
            return finish(a, r.report, r.failures);
        }
    } catch (const std::exception& e) {
        fprintf(stderr, "error: %s\n", e.what());
        return 1;
    }
    return -1;
}
