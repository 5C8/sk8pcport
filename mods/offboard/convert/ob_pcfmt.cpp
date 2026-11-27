// mods/offboard/convert/ob_pcfmt.cpp - see ob_pcfmt.h. The format converters come from the copies pcfmt.cmake makes
// of port/converter/src/fmt_abin.cpp / fmt_vault.cpp: their register_fmt_* functions are renamed, and their
// register_file_format call hands the FileFormat to ob_capture_file_format below instead of the converter's registry
// (the import never sees them).
#include "offboard/convert/ob_pcfmt.h"

#include "sk8conv/fileconv.h"

namespace sk8 {
void ob_register_fmt_abin();
void ob_register_fmt_vault();
namespace {
FileFormat g_captured;
}
void ob_capture_file_format(const FileFormat& f) { g_captured = f; }
} // namespace sk8

namespace offboard_conv {
namespace {

const sk8::FileFormat& format(bool vault) {
    static sk8::FileFormat abin, vlt;
    static bool done = false;
    if (!done) {
        sk8::ob_register_fmt_abin();
        abin = sk8::g_captured;
        sk8::ob_register_fmt_vault();
        vlt = sk8::g_captured;
        done = true;
    }
    return vault ? vlt : abin;
}

bool run(const sk8::FileFormat& f, const std::string& rel, const std::vector<uint8_t>& data, sk8::SiblingReader sib,
         std::vector<uint8_t>* pc, std::string* why) {
    sk8::FileConvInput in;
    in.rel = rel;
    in.data = &data;
    in.sibling = std::move(sib);
    std::string lname = rel.substr(rel.find_last_of("/\\") + 1);
    for (char& c : lname) c = char(tolower((unsigned char)c));
    const std::string ext = lname.find('.') == std::string::npos ? "" : lname.substr(lname.rfind('.'));
    if (!f.match(rel, lname, ext, data.data(), data.size())) {
        *why = rel + ": not recognised by the " + f.name + " converter";
        return false;
    }
    sk8::FileConvResult r = f.convert(in);
    if (r.status != sk8::FileConvResult::Converted) {
        *why = rel + ": not converted: " + r.why;
        return false;
    }
    if (f.verify) {
        const std::string v = f.verify(in, r);
        if (!v.empty()) {
            *why = rel + ": converted, but the check failed: " + v;
            return false;
        }
    }
    *pc = std::move(r.out);
    return true;
}

} // namespace

bool pc_abin(const std::string& name, const std::vector<uint8_t>& xbox, std::vector<uint8_t>* pc, std::string* why) {
    return run(format(false), "data/anim/" + name, xbox, sk8::SiblingReader(), pc, why);
}

bool pc_vault(const std::vector<uint8_t>& vlt, const std::vector<uint8_t>& bin, const char* which, std::vector<uint8_t>* pc,
              std::string* why) {
    const bool is_vlt = std::string(which) == "vlt";
    auto sib = [&](const std::string& n, std::vector<uint8_t>* d) {
        std::string l = n;
        for (char& c : l) c = char(tolower((unsigned char)c));
        if (l.size() >= 4 && l.compare(l.size() - 4, 4, ".vlt") == 0) *d = vlt;
        else if (l.size() >= 4 && l.compare(l.size() - 4, 4, ".bin") == 0) *d = bin;
        else return false;
        return true;
    };
    return run(format(true), is_vlt ? "data/db/offboard.vlt" : "data/db/offboard.bin", is_vlt ? vlt : bin, sib, pc, why);
}

} // namespace offboard_conv
