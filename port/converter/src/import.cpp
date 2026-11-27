// First-run import: import.h, docs/first_run_import.md.
#include "sk8conv/import.h"

#include "sk8conv/fileconv.h"
#include "sk8conv/io.h"
#include "sk8conv/source.h"

#include <algorithm>
#include <ctime>
#include <filesystem>
#include <memory>
#include <mutex>

namespace fs = std::filesystem;

namespace sk8 {

const char kPcDataMarker[] = "sk8_data.txt";
const char kOldPcDataMarker[] = "sk8pc_data.txt";

namespace {

const char kSourceNote[] = "import_source.txt";   // in <out>/.sk8convert: what the folder is being made from

fs::path u8(const std::string& s) { return fs::u8path(s); }
std::string u8s(const fs::path& p) { return p.u8string(); }

std::string read_text(const std::string& path) {
    try {
        const std::vector<uint8_t> v = read_file(path);
        return std::string(v.begin(), v.end());
    } catch (const std::exception&) {
        return "";
    }
}

std::string field(const std::string& text, const std::string& key) {
    const std::string k = key + "\t";
    size_t at = 0;
    while (at < text.size()) {
        size_t nl = text.find('\n', at);
        if (nl == std::string::npos) nl = text.size();
        if (text.compare(at, k.size(), k) == 0) return text.substr(at + k.size(), nl - at - k.size());
        at = nl + 1;
    }
    return "";
}

std::string gb(uint64_t bytes) { return strf("%.1f GB", double(bytes) / (1024.0 * 1024.0 * 1024.0)); }

std::string utc_now() {
    time_t t = time(nullptr);
    struct tm g;
#ifdef _WIN32
    gmtime_s(&g, &t);
#else
    gmtime_r(&t, &g);
#endif
    char b[40];
    strftime(b, sizeof b, "%Y-%m-%d %H:%M:%S UTC", &g);
    return b;
}

// Pending items a complete import may have; anything else not converted fails the import, so an import never
// produces data the game would misread.
bool pending_allowed(const std::string& key) {
    // data/progression/modified_progress.sp (in both builds): an older record layout the game never loads
    // (port/converter/README.md "Pending")
    return key.compare(0, 4, ".sp ") == 0 && key.find("record size 976 is not sizeof(cImportedChallengeWrapper)") != std::string::npos;
}

} // namespace

PcDataState check_pc_data(const std::string& data_dir, std::string* note) {
    const fs::path data = u8(data_dir);
    std::error_code ec;
    if (!fs::exists(data, ec)) return PcDataState::Missing;
    std::string m = read_text(u8s(data / kPcDataMarker));
    if (m.empty()) m = read_text(u8s(data / kOldPcDataMarker));
    if (!m.empty()) {
        const std::string stamp = field(m, "converter");
        if (stamp == converter_stamp()) {
            *note = "imported " + field(m, "date") + ", build " + field(m, "build") + ", from " + field(m, "source");
            return PcDataState::Valid;
        }
        *note = "made by another converter version (" + stamp + "; this one is " + converter_stamp() + ")";
        return PcDataState::Outdated;
    }
    if (fs::is_directory(data / "big", ec) && fs::exists(data / "content" / "textures" / "globaltextures.rw4", ec)) {
        *note = "PC data without an import marker (made by sk8convert or by hand): used as it is";
        return PcDataState::Valid;
    }
    if (fs::is_empty(data, ec)) return PcDataState::Missing;
    *note = "the folder holds no converted PC data";
    return PcDataState::Foreign;
}

void safe_remove_tree(const std::string& path) {
    const fs::path p = u8(path);
    std::error_code ec;
    const fs::file_status st = fs::symlink_status(p, ec);
    if (ec || st.type() == fs::file_type::not_found) return;
    if (st.type() == fs::file_type::directory) {   // a junction / link is not "directory" here: never entered
        std::vector<fs::path> kids;
        for (fs::directory_iterator it(p, ec), end; !ec && it != end; it.increment(ec)) kids.push_back(it->path());
        for (const fs::path& k : kids) safe_remove_tree(u8s(k));
    }
    fs::remove(p, ec);
}

ImportResult import_game(const ImportOptions& opt) {
    ImportResult res;
    std::mutex m;
    auto emit = [&](const ImportEvent& e) {
        if (!opt.event) return;
        std::lock_guard<std::mutex> g(m);
        opt.event(e);
    };
    auto log = [&](const std::string& s) {
        ImportEvent e;
        e.kind = ImportEvent::Log;
        e.text = s;
        emit(e);
    };
    auto fail = [&](const std::string& s) {
        res.status = ImportResult::Failed;
        res.message = s;
        return res;
    };
    try {
        std::string err;
        std::unique_ptr<GameSource> src = open_game_source(opt.source, &err);
        if (!src) return fail(err);
        {
            ImportEvent e;
            e.kind = ImportEvent::Source;
            e.text = src->description();
            e.build = src->build;
            e.disc_image = src->kind == GameSource::Kind::DiscImage;
            emit(e);
        }
        std::error_code ec;
        file_conv_config().pc_shader_root = opt.shader_root;
        {
            std::vector<uint8_t> probe;
            if (!read_pc_shader("data/render/shaders/final/basic.psh.o", &probe))
                return fail(opt.shader_root.empty()
                                ? std::string("The converter has no shaders built in. Copy the complete game folder again.")
                                : "The PC shader files are missing (" + opt.shader_root + ").");
        }

        // Resume an interrupted import of the same source; anything else in out_dir goes first.
        const fs::path out = u8(opt.out_dir);
        const std::string note = u8s(out / ".sk8convert" / kSourceNote);
        const std::string desc = src->description();
        const std::string identity = src->input + "\n" + desc.substr(0, desc.find("; data ")) + "\n";
        const bool exists = fs::exists(out, ec);
        const bool resume = exists && read_text(note) == identity;
        if (exists && !resume) {
            log("the unfinished import there was made from another source: starting over");
            safe_remove_tree(opt.out_dir);
        }
        // Disk space: the PC data is a little smaller than the Xbox data; what was already written counts.
        uint64_t have = 0;
        if (resume)
            for (fs::recursive_directory_iterator it(out, ec), end; !ec && it != end; it.increment(ec))
                if (it->is_regular_file(ec)) have += it->file_size(ec);
        const uint64_t need = src->data_bytes + (512ull << 20);
        fs::path probe = out.parent_path();
        const fs::space_info space = fs::space(probe, ec);
        if (!ec && space.available + have < need)
            return fail(strf("Not enough free disk space for the game data: about %s is needed on %s, %s is free.",
                             gb(need - std::min(need, have)).c_str(), u8s(probe.root_name() / probe.root_directory()).c_str(),
                             gb(space.available).c_str()));
        log(strf("%s -> %s (%s free, %s)", src->data_root.c_str(), opt.out_dir.c_str(), gb(space.available).c_str(),
                 resume ? "resuming an interrupted import" : "new"));
        make_dirs(u8s(out / ".sk8convert"));
        write_text(note, identity);

        TreeOptions to;
        to.threads = opt.threads;
        to.cancel = opt.cancel;
        to.progress = [&](const TreeProgress& p) {
            ImportEvent e;
            e.kind = ImportEvent::Progress;
            e.progress = p;
            emit(e);
        };
        TreeReport rep = convert_data_tree(src->data_root, opt.out_dir, to);
        res.files = rep.files;
        res.seconds = rep.seconds;
        write_text(u8s(out / ".sk8convert" / "import_report.txt"), desc + "\n" + rep.text);
        if (rep.cancelled) {
            res.status = ImportResult::Cancelled;
            res.message = "Import cancelled. What was converted so far is kept; the next import of the same game continues from there.";
            return res;
        }
        std::string bad;
        if (rep.failures) bad += strf("%llu file(s) failed to convert. ", (unsigned long long)rep.failures);
        bool pending_ok = true;   // an archive is incomplete when a member stayed pending
        for (const auto& kv : rep.pending) {
            if (pending_allowed(kv.first)) continue;
            pending_ok = false;
            bad += strf("Not converted: %llu x %s. ", (unsigned long long)kv.second, kv.first.c_str());
        }
        if (rep.incomplete && !pending_ok)
            bad += strf("%llu archive(s) have members that could not be converted. ", (unsigned long long)rep.incomplete);
        if (rep.arenas_failed) bad += strf("%llu asset(s) could not be converted. ", (unsigned long long)rep.arenas_failed);
        if (rep.tables_failed) bad += strf("%llu asset table(s) are incomplete. ", (unsigned long long)rep.tables_failed);
        if (!bad.empty()) {
            if (bad.size() > 600) bad = bad.substr(0, 600) + "...";
            return fail("The game data could not be converted completely: " + bad + "Details: " +
                        u8s(out / ".sk8convert" / "import_report.txt"));
        }
        // Complete: the resume state (one .state file per source file, ~120 MB) and the report are only
        // needed while an import can still be continued. The report goes to the game's log, then the
        // bookkeeping folder goes, so the installed data folder holds game data only.
        {
            const std::string report = desc + "\n" + rep.text;
            for (size_t a = 0; a < report.size();) {   // one log event per line (the helper protocol is line based)
                size_t b = report.find('\n', a);
                if (b == std::string::npos) b = report.size();
                if (b > a) log(report.substr(a, b - a));
                a = b + 1;
            }
        }
        safe_remove_tree(u8s(out / ".sk8convert"));
        // The marker, last.
        std::string marker = "Skate game data, made by the first-run import (docs/first_run_import.md)\n";
        marker += "converter\t" + converter_stamp() + "\n";
        marker += "build\t" + src->build + "\n";
        marker += "source\t" + desc + "\n";
        marker += strf("files\t%llu\n", (unsigned long long)rep.files);
        marker += strf("seconds\t%.0f\n", rep.seconds);
        marker += "date\t" + utc_now() + "\n";
        write_text(u8s(out / kPcDataMarker), marker);
        res.status = ImportResult::Ok;
        return res;
    } catch (const std::exception& e) {
        return fail(std::string("The conversion stopped: ") + e.what());
    }
}

} // namespace sk8
