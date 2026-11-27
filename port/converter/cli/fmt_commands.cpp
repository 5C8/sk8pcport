// sk8convert commands of the non-arena formats (include/sk8conv/fileconv.h).
#include "sk8conv/fileconv.h"
#include "sk8conv/io.h"
#include "sk8conv/selftest.h"

#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

using namespace sk8;

void fmt_usage() {
    fputs("  fmt-test <root> [--only <format>] [--pc-shaders <dir>] [--report <file>]\n"
          "                                      every file / archive member of a registered non-arena\n"
          "                                      format: convert + verify (round trip, plausibility)\n"
          "  fmt-convert <in> <out> [--pc-shaders <dir>]   convert one non-arena file\n"
          "  fmt-list                            registered non-arena formats\n",
          stderr);
}

int fmt_main(int argc, char** argv) {
    const std::string cmd = argv[1];
    if (cmd != "fmt-test" && cmd != "fmt-convert" && cmd != "fmt-list") return -1;
    std::vector<std::string> pos;
    std::string only, report;
    unsigned threads = 0;
    for (int i = 2; i < argc; ++i) {
        std::string s = argv[i];
        auto next = [&]() -> std::string {
            if (i + 1 >= argc) {
                fprintf(stderr, "%s needs a value\n", s.c_str());
                exit(2);
            }
            return argv[++i];
        };
        if (s == "--only") only = next();
        else if (s == "--report") report = next();
        else if (s == "--threads") threads = unsigned(atoi(next().c_str()));
        else if (s == "--pc-shaders") file_conv_config().pc_shader_root = next();
        else pos.push_back(s);
    }
    try {
        if (cmd == "fmt-list") {
            for (const FileFormat* f : all_file_formats()) printf("%-10s %s\n           reader: %s\n", f->name, f->reason, f->source);
            return 0;
        }
        if (cmd == "fmt-test") {
            if (pos.size() < 1) return 2;
            TestOptions o;
            o.threads = threads;
            TestResult r = test_file_formats(pos[0], o, only);
            fputs(r.report.c_str(), stdout);
            if (!report.empty()) write_text(report, r.report);
            return r.failures ? 1 : 0;
        }
        if (cmd == "fmt-convert") {
            if (pos.size() < 2) return 2;
            std::vector<uint8_t> d = read_file(pos[0]);
            const FileFormat* f = find_file_format(pos[0], d.data(), std::min<size_t>(64, d.size()));
            if (!f) {
                fprintf(stderr, "no registered format matches %s\n", pos[0].c_str());
                return 1;
            }
            FileConvInput in;
            in.rel = pos[0];
            in.data = &d;
            const std::string dir = dir_of(pos[0]);
            in.sibling = [&](const std::string& n, std::vector<uint8_t>* out) {
                std::string base = n.substr(n.find_last_of("/\\") == std::string::npos ? 0 : n.find_last_of("/\\") + 1);
                const std::string q = path_join(dir, base);
                if (!file_exists(q)) return false;
                *out = read_file(q);
                return true;
            };
            FileConvResult r = f->convert(in);
            if (r.status != FileConvResult::Converted) {
                fprintf(stderr, "%s: pending: %s\n", f->name, r.why.c_str());
                return 1;
            }
            if (f->verify) {
                std::string v = f->verify(in, r);
                if (!v.empty()) {
                    fprintf(stderr, "%s: verify failed: %s\n", f->name, v.c_str());
                    return 1;
                }
            }
            write_file(pos[1], r.out);
            printf("%s: converted (%zu -> %zu bytes)%s%s\n", f->name, d.size(), r.out.size(), r.why.empty() ? "" : ": ", r.why.c_str());
            return 0;
        }
    } catch (const std::exception& e) {
        fprintf(stderr, "error: %s\n", e.what());
        return 1;
    }
    return 2;
}
