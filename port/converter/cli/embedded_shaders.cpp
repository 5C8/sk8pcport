// sk8convert's built-in PC shader containers (docs/first_run_import.md "Shaders").
//
// The game's install folder holds only the executables and data\ (docs/DECISIONS.md 2026-11-21), so the RWSH
// containers that replace the Xbox shader objects in render.big travel inside sk8convert.exe: the top-level
// CMakeLists.txt turns port/shaders/out/data/render/shaders/{debug,final}/*.o (build_shaders.py) into Windows
// RCDATA resources, ID 1 = an index of "<id>\t<data/render/shaders/...>" lines, IDs 100.. = the files. A build
// without them (no port/shaders/out, or not Windows yet) defines no SK8CONV_EMBEDDED_SHADERS and then needs
// --pc-shaders <dir>.
#include "sk8conv/fileconv.h"

#include <cstdint>
#include <cstdlib>
#include <string>
#include <unordered_map>
#include <vector>

#if defined(_WIN32) && defined(SK8CONV_EMBEDDED_SHADERS)
#include <windows.h>

namespace {

struct Blob {
    const uint8_t* p = nullptr;
    size_t n = 0;
};

bool resource(unsigned id, Blob* b) {
    HRSRC r = FindResourceW(nullptr, MAKEINTRESOURCEW(id), MAKEINTRESOURCEW(10));   // RT_RCDATA
    if (!r) return false;
    HGLOBAL g = LoadResource(nullptr, r);
    if (!g) return false;
    b->p = static_cast<const uint8_t*>(LockResource(g));
    b->n = SizeofResource(nullptr, r);
    return b->p != nullptr;
}

std::unordered_map<std::string, Blob>& table() {
    static std::unordered_map<std::string, Blob> t;
    return t;
}

} // namespace

bool install_embedded_pc_shaders() {
    Blob index;
    if (!resource(1, &index)) return false;
    const std::string text(reinterpret_cast<const char*>(index.p), index.n);
    size_t at = 0;
    while (at < text.size()) {
        size_t nl = text.find('\n', at);
        if (nl == std::string::npos) nl = text.size();
        std::string line = text.substr(at, nl - at);
        at = nl + 1;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        const size_t tab = line.find('\t');
        if (tab == std::string::npos) continue;
        Blob b;
        if (!resource(unsigned(strtoul(line.c_str(), nullptr, 10)), &b)) continue;
        std::string key = line.substr(tab + 1);
        for (char& c : key) {
            if (c == '\\') c = '/';
            if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a');
        }
        table()[key] = b;
    }
    if (table().empty()) return false;
    sk8::file_conv_config().pc_shader_lookup = [](const std::string& rel, std::vector<uint8_t>* out) {
        const auto it = table().find(rel);
        if (it == table().end()) return false;
        out->assign(it->second.p, it->second.p + it->second.n);
        return true;
    };
    return true;
}

#elif defined(SK8CONV_EMBEDDED_SHADERS) && defined(SK8_EMBEDDED_SHADER_TABLE)
// Linux / POSIX: the same files as data of the executable (top-level CMakeLists.txt: generated/sk8_shaders_incbin.S
// + sk8_shaders_table.cpp).

struct Sk8EmbeddedShader {
    const char* path;
    const unsigned char* begin;
    const unsigned char* end;
};
extern "C" const Sk8EmbeddedShader sk8_embedded_shaders[];
extern "C" const size_t sk8_embedded_shader_count;

bool install_embedded_pc_shaders() {
    if (sk8_embedded_shader_count == 0) return false;
    sk8::file_conv_config().pc_shader_lookup = [](const std::string& rel, std::vector<uint8_t>* out) {
        static const std::unordered_map<std::string, size_t> index = [] {
            std::unordered_map<std::string, size_t> m;
            for (size_t i = 0; i < sk8_embedded_shader_count; ++i) {
                std::string key = sk8_embedded_shaders[i].path;
                for (char& c : key) {
                    if (c == '\\') c = '/';
                    if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a');
                }
                m[key] = i;
            }
            return m;
        }();
        const auto it = index.find(rel);
        if (it == index.end()) return false;
        const Sk8EmbeddedShader& e = sk8_embedded_shaders[it->second];
        out->assign(e.begin, e.end);
        return true;
    };
    return true;
}

#else

bool install_embedded_pc_shaders() { return false; }

#endif
