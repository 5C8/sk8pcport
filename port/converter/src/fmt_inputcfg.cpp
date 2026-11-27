// PS3 control scheme (data/config/input.cfg in miscboot.big on the PS3 disc, docs/ps3_source.md) -> the button
// numbering of the Xbox input code the PC game runs.
//
// input.cfg is text: a block binding names to the input driver's buttons ("Cross = Button14;"), then the game's
// inputs as expressions of those names (InputManager::LoadInputMap, sk8/code/input/inputman.cpp). The Xbox file
// binds the Xbox pad's names to the Xbox driver's numbering (DPadU = Button0 ... RStickD = Button23); the PS3 file
// binds the PS3 pad's names to the PS3 driver's numbering (Select = Button0, L3 = Button1, ...), plus four motion
// sensor buttons (Button24-27) and two driver-computed inputs, garg0 / garg1 ("Reserved for Skating and SixAxis",
// the left stick axes). The PC game has the Xbox driver, so the PS3 file is translated:
//   - every "Name = ButtonN;" of the PS3 block names the Xbox button at the same place on the pad
//     (Cross -> A = Button12, Circle -> B, Square -> X, Triangle -> Y, L1 -> LBumper, R1 -> RBumper, L2 -> LTrigger,
//     R2 -> RTrigger, L3 / R3 -> the stick buttons, Select -> Back, Start, the d-pad and stick directions),
//   - the sensors have no PC source: "SensorX = 0.0f;" (the Xbox file has "GP_SensorX = 0.0f;"),
//   - garg0 / garg1 become the left stick axes the Xbox file uses ("LStickR - LStickL", "LStickU - LStickD").
// Everything else (the PS3 file's own input expressions) stays as the PS3 game had it.
#include "fmt_util.h"

#include <cstring>
#include <map>

namespace sk8 {

namespace {

// PS3 pad name -> Xbox driver button (the Xbox input.cfg's block)
const std::map<std::string, int>& ps3_to_xbox() {
    static const std::map<std::string, int> m = {
        {"DPadU", 0},     {"DPadD", 1},     {"DPadL", 2},     {"DPadR", 3},     {"Start", 4},     {"Select", 5},
        {"L3", 6},        {"R3", 7},        {"L1", 8},        {"R1", 9},        {"L2", 10},       {"R2", 11},
        {"Cross", 12},    {"Circle", 13},   {"Square", 14},   {"Triangle", 15}, {"LStickR", 16},  {"LStickL", 17},
        {"LStickU", 18},  {"LStickD", 19},  {"RStickR", 20},  {"RStickL", 21},  {"RStickU", 22},  {"RStickD", 23},
    };
    return m;
}

bool is_ident(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_'; }

std::string trim(const std::string& s) {
    size_t a = 0, b = s.size();
    while (a < b && (s[a] == ' ' || s[a] == '\t')) ++a;
    while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r')) --b;
    return s.substr(a, b - a);
}

// Replaces whole-word `from` by `to` in a line, outside // comments.
std::string replace_word(const std::string& line, const std::string& from, const std::string& to) {
    const size_t comment = line.find("//");
    std::string out;
    size_t i = 0;
    while (i < line.size()) {
        if (i < comment && line.compare(i, from.size(), from) == 0 && (i == 0 || !is_ident(line[i - 1])) &&
            (i + from.size() >= line.size() || !is_ident(line[i + from.size()]))) {
            out += to;
            i += from.size();
        } else {
            out += line[i++];
        }
    }
    return out;
}

FileConvResult translate(const std::vector<uint8_t>& in, unsigned* bound, unsigned* sensors, unsigned* gargs) {
    const std::string text(in.begin(), in.end());
    std::string out;
    *bound = *sensors = *gargs = 0;
    size_t pos = 0;
    while (pos < text.size()) {
        size_t nl = text.find('\n', pos);
        std::string line = text.substr(pos, nl == std::string::npos ? std::string::npos : nl - pos);
        pos = nl == std::string::npos ? text.size() : nl + 1;
        const bool cr = !line.empty() && line.back() == '\r';
        if (cr) line.pop_back();
        // "Name = ButtonN;"
        const std::string t = trim(line);
        const size_t eq = t.find('=');
        if (eq != std::string::npos && t.compare(0, 2, "//") != 0) {
            const std::string name = trim(t.substr(0, eq)), rhs = trim(t.substr(eq + 1));
            if (rhs.compare(0, 6, "Button") == 0 && !rhs.empty() && rhs.back() == ';') {
                auto it = ps3_to_xbox().find(name);
                if (it != ps3_to_xbox().end()) {
                    line = name + " = Button" + std::to_string(it->second) + ";";
                    ++*bound;
                } else if (name.compare(0, 6, "Sensor") == 0) {
                    line = name + " = 0.0f;";
                    ++*sensors;
                } else {
                    return fmt_pending("input.cfg: PS3 button '" + name + "' has no Xbox counterpart");
                }
            }
        }
        if (line.find("garg") != std::string::npos && line.compare(0, 2, "//") != 0) {
            const std::string before = line;
            line = replace_word(line, "garg0", "(LStickR - LStickL)");
            line = replace_word(line, "garg1", "(LStickU - LStickD)");
            if (line != before) ++*gargs;
        }
        out += line;
        if (cr) out += '\r';
        if (pos <= text.size() && (nl != std::string::npos)) out += '\n';
    }
    if (*bound != ps3_to_xbox().size()) return fmt_pending(strf("input.cfg: %u of the %zu PS3 buttons bound", *bound, ps3_to_xbox().size()));
    FileConvResult r;
    r.status = FileConvResult::Converted;
    r.out.assign(out.begin(), out.end());
    r.why = strf("PS3 control scheme -> Xbox driver buttons: %u buttons, %u sensors, %u stick inputs", *bound, *sensors, *gargs);
    return r;
}

bool match(const std::string& rel, const std::string& lower_name, const std::string&, const uint8_t* head, size_t len) {
    static const char kPs3[] = "// garg0";
    (void)rel;
    return lower_name == "input.cfg" && len >= sizeof kPs3 - 1 && memcmp(head, kPs3, sizeof kPs3 - 1) == 0;
}

FileConvResult convert(const FileConvInput& in) {
    unsigned b, s, g;
    return translate(*in.data, &b, &s, &g);
}

std::string verify(const FileConvInput&, const FileConvResult& r) {
    const std::string t(r.out.begin(), r.out.end());
    std::string code;     // the text without // comments
    for (size_t pos = 0; pos < t.size();) {
        size_t nl = t.find('\n', pos);
        std::string line = t.substr(pos, nl == std::string::npos ? std::string::npos : nl - pos);
        pos = nl == std::string::npos ? t.size() : nl + 1;
        const size_t c = line.find("//");
        code += (c == std::string::npos ? line : line.substr(0, c)) + "\n";
    }
    for (const char* bad : {"Button24", "Button25", "Button26", "Button27", "garg0", "garg1"})
        if (code.find(bad) != std::string::npos) return std::string("left in the output: ") + bad;
    for (const auto& kv : ps3_to_xbox())
        if (t.find(kv.first + " = Button" + std::to_string(kv.second) + ";") == std::string::npos) return "binding of " + kv.first;
    return "";
}

} // namespace

void register_fmt_inputcfg() {
    register_file_format({"inputcfg", "PS3 input.cfg: PS3 pad buttons re-bound to the Xbox driver's numbering (PC input code)",
                          "sk8/code/input/inputman.cpp LoadInputMap; Xbox data/config/input.cfg block; inputcfg-v1", match, convert,
                          verify});
}

} // namespace sk8
