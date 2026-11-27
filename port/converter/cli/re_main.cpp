// sk8re: renderengine lane tools of the sk8conv library (census, self tests, DDS samples).
#include "sk8conv/io.h"
#include "sk8conv/renderengine.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

using namespace sk8;

namespace {

void usage() {
    fputs("sk8re <command> <data root> [options]\n"
          "  census         histograms: texture formats / sizes / mips / types, vertex layouts, block owners\n"
          "  test           every arena: swap twice, PC layout, DDS and relayout checks, block ownership\n"
          "  vertex-stats   sanity statistics of the converted vertex buffers per vertex layout\n"
          "  sample --out <dir> [--sample N]   converted DDS + Xbox source dumps for tests/re_compare.py\n"
          "options: --threads N, --quiet, --report <file>\n",
          stderr);
}

} // namespace

int main(int argc, char** argv) {
    if (argc < 3) {
        usage();
        return 2;
    }
    std::string cmd = argv[1], root = argv[2], report;
    ReToolOptions opt;
    bool quiet = false;
    for (int i = 3; i < argc; ++i) {
        std::string s = argv[i];
        auto next = [&]() -> std::string {
            if (i + 1 >= argc) {
                fprintf(stderr, "%s needs a value\n", s.c_str());
                exit(2);
            }
            return argv[++i];
        };
        if (s == "--out") opt.out_dir = next();
        else if (s == "--report") report = next();
        else if (s == "--threads") opt.threads = unsigned(atoi(next().c_str()));
        else if (s == "--sample") opt.sample = unsigned(atoi(next().c_str()));
        else if (s == "--quiet") quiet = true;
        else {
            usage();
            return 2;
        }
    }
    if (!quiet) {
        auto last = std::make_shared<std::chrono::steady_clock::time_point>(std::chrono::steady_clock::now());
        opt.progress = [last](const Progress& p) {
            auto now = std::chrono::steady_clock::now();
            if (p.done < p.total && now - *last < std::chrono::milliseconds(2000)) return;
            *last = now;
            fprintf(stderr, "\r%s %5.1f%% (%llu / %llu MB)   ", p.stage, p.total ? 100.0 * double(p.done) / double(p.total) : 100.0,
                    (unsigned long long)(p.done >> 20), (unsigned long long)(p.total >> 20));
            if (p.done >= p.total) fputc('\n', stderr);
            fflush(stderr);
        };
    }
    try {
        TestResult r;
        if (cmd == "census") r = re_census(root, opt);
        else if (cmd == "test") r = re_test(root, opt);
        else if (cmd == "vertex-stats") r = re_vertex_stats(root, opt);
        else if (cmd == "sample") r = re_sample(root, opt);
        else {
            usage();
            return 2;
        }
        fputs(r.report.c_str(), stdout);
        if (!report.empty()) write_text(report, r.report);
        return r.failures ? 1 : 0;
    } catch (const std::exception& e) {
        fprintf(stderr, "error: %s\n", e.what());
        return 1;
    }
}
