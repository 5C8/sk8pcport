// Shader objects: data/render/shaders/{debug,final}/<name>.{vsh,psh}.o in render.big.
//
// The Xbox members are Xenos microcode + D3DX constant tables; the PC renderer reads RWSH
// containers (port/renderengine_pc/include/re_pc_shader_blob.h) under the same asset names,
// built by port/shaders/tools/build_shaders.py into port/shaders/out/data/render/shaders/...
// This format replaces each member with the PC container of the same name from the configured
// tree (FileConvConfig::pc_shader_root, `--pc-shaders <dir>`) or, without one, from the containers built into
// sk8convert (FileConvConfig::pc_shader_lookup, cli/embedded_shaders.cpp); with neither the members stay pending.
// Checks: RWSH magic / version / total size / table offsets in range, the stage matches the name
// (.vsh -> vertex, .psh -> pixel), DXIL and SPIR-V present, and the container's xboxMicrocodeHash
// (first 8 bytes of the SHA-1 of the debug/ Xbox object whose CTAB pinned the registers,
// build_shaders.py:358) equals the hash of the shipped debug object, so a container is never
// paired with a different shader than the one it was built against. The retail disc's debug
// objects differ from the 2007-10-11 ones only in their .updb link (fmt_shader_retail.inc pairs
// them); its final objects are identical. The PS3 disc's Cg programs carry the same names and are paired by name.
#include "fmt_util.h"

#include "sk8conv/io.h"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <filesystem>

namespace sk8 {

namespace {

// ---- SHA-1 (FIPS 180-1), only for the microcode hash check
uint64_t sha1_prefix64(const std::vector<uint8_t>& m) {
    uint32_t h[5] = {0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476, 0xC3D2E1F0};
    std::vector<uint8_t> d(m);
    const uint64_t bits = uint64_t(m.size()) * 8;
    d.push_back(0x80);
    while (d.size() % 64 != 56) d.push_back(0);
    for (int i = 7; i >= 0; --i) d.push_back(uint8_t(bits >> (8 * i)));
    auto rol = [](uint32_t x, int n) { return (x << n) | (x >> (32 - n)); };
    for (size_t o = 0; o < d.size(); o += 64) {
        uint32_t w[80];
        for (int i = 0; i < 16; ++i) w[i] = be32(&d[o + 4 * i]);
        for (int i = 16; i < 80; ++i) w[i] = rol(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
        uint32_t a = h[0], b = h[1], c = h[2], e = h[3], f = h[4];
        for (int i = 0; i < 80; ++i) {
            uint32_t k, fn;
            if (i < 20) fn = (b & c) | (~b & e), k = 0x5A827999;
            else if (i < 40) fn = b ^ c ^ e, k = 0x6ED9EBA1;
            else if (i < 60) fn = (b & c) | (b & e) | (c & e), k = 0x8F1BBCDC;
            else fn = b ^ c ^ e, k = 0xCA62C1D6;
            const uint32_t t = rol(a, 5) + fn + f + k + w[i];
            f = e;
            e = c;
            c = rol(b, 30);
            b = a;
            a = t;
        }
        h[0] += a, h[1] += b, h[2] += c, h[3] += e, h[4] += f;
    }
    return (uint64_t(h[0]) << 32) | h[1];
}

const uint32_t kRwshMagic = 0x48535752u;   // "RWSH"

struct RetailDebugObject {
    const char* name;      // lower-case member name in shaders/debug/
    uint64_t retail, dev;  // SHA-1[:8] of the retail object / of the 2007-10-11 object (what containers pin)
};
const RetailDebugObject kRetailDebugObjects[] = {
#include "fmt_shader_retail.inc"
};

// The hash a container pins for a shipped debug object: the object's own, or for the retail disc's object of a
// shader (differs only in its .updb link) the hash of its 2007-10-11 twin.
uint64_t paired_hash(const std::string& name, uint64_t shipped) {
    for (const RetailDebugObject& r : kRetailDebugObjects)
        if (shipped == r.retail && name == r.name) return r.dev;
    return shipped;
}

std::string norm(const std::string& s) {
    std::string r = lower(s);
    for (char& c : r)
        if (c == '\\') c = '/';
    return r;
}

// "data/render/shaders/<variant>/<name>.o" -> variant, name; false if the path is not one
bool shader_path(const std::string& rel, std::string* variant, std::string* name) {
    const std::string r = norm(rel);
    const std::string key = "render/shaders/";
    const size_t k = r.find(key);
    if (k == std::string::npos) return false;
    const std::string rest = r.substr(k + key.size());
    const size_t sl = rest.find('/');
    if (sl == std::string::npos) return false;
    *variant = rest.substr(0, sl);
    *name = rest.substr(sl + 1);
    if (*variant != "debug" && *variant != "final") return false;
    if (name->find('/') != std::string::npos) return false;
    return name->size() > 6 && (name->compare(name->size() - 6, 6, ".vsh.o") == 0 || name->compare(name->size() - 6, 6, ".psh.o") == 0);
}

// RWSH container check; "" when valid.
std::string rwsh_check(const std::vector<uint8_t>& d, bool vertex, uint64_t* xbox_hash) {
    Bytes b(d.data(), d.size(), kLittle);
    if (d.size() < 0x78 || b.u32(0) != kRwshMagic) return "not an RWSH container";
    if (b.u16(4) != 1) return strf("RWSH version %u", b.u16(4));
    if (d[6] != (vertex ? 0 : 1)) return strf("stage %u does not match the name", d[6]);
    const uint32_t flags = b.u32(8);
    if (b.u32(0x0C) != d.size()) return strf("totalSize %u != %zu", b.u32(0x0C), d.size());
    auto in = [&](uint32_t off, uint64_t len) { return off <= d.size() && len <= d.size() - off; };
    const uint32_t nc = b.u32(0x10), co = b.u32(0x14), ni = b.u32(0x18), io = b.u32(0x1C), so = b.u32(0x20), ss = b.u32(0x24);
    const uint32_t xo = b.u32(0x28), xs = b.u32(0x2C), vo = b.u32(0x30), vs = b.u32(0x34);
    if (!in(co, uint64_t(nc) * 8) || !in(io, uint64_t(ni) * 4) || !in(so, ss)) return "table out of range";
    if (!(flags & 1) || !xs || !in(xo, xs) || memcmp(d.data() + xo, "DXBC", 4)) return "no DXIL container";
    if (!(flags & 2) || !vs || !in(vo, vs) || b.u32(vo) != 0x07230203u) return "no SPIR-V module";
    if (!vertex && ni) return "pixel shader with an input table";
    for (uint32_t i = 0; i < nc; ++i) {
        const uint32_t no = b.u32(co + 8 * i);
        if (no >= ss || !memchr(d.data() + so + no, 0, ss - no)) return strf("constant %u: name out of range", i);
        if (d[co + 8 * i + 4] > 3) return strf("constant %u: register set %u", i, d[co + 8 * i + 4]);
    }
    *xbox_hash = b.u64(0x70);
    return "";
}

// CgBinaryProgram header: u32 profile (7003 CG_PROFILE_SCE_VP_RSX, 7004 SCE_FP_RSX), u32 binary format revision,
// u32 total size, ... (PS3 SDK Cg/cgBinary.h). 0 when the object is not a PS3 Cg program.
const uint32_t kCgVertexRsx = 0x1B5B, kCgFragmentRsx = 0x1B5C;
uint32_t ps3_cg_profile(const std::vector<uint8_t>& d) {
    if (d.size() < 12) return 0;
    const uint32_t p = be32(d.data());
    return (p == kCgVertexRsx || p == kCgFragmentRsx) && be32(d.data() + 8) == d.size() ? p : 0;
}

bool shader_match(const std::string& rel, const std::string&, const std::string& ext, const uint8_t*, size_t) {
    std::string v, n;
    return ext == ".o" && shader_path(rel, &v, &n);
}

FileConvResult shader_convert(const FileConvInput& in) {
    std::string variant, name;
    if (!shader_path(in.rel, &variant, &name)) return fmt_pending("not a shader path");
    const FileConvConfig& cfg = file_conv_config();
    if (cfg.pc_shader_root.empty() && !cfg.pc_shader_lookup) return fmt_pending("no PC shader tree (--pc-shaders <port/shaders/out>)");
    const std::string rel = "data/render/shaders/" + variant + "/" + name;
    const std::string pc = cfg.pc_shader_root.empty() ? "built-in " + rel : path_join(cfg.pc_shader_root, rel);
    std::vector<uint8_t> out;
    if (!read_pc_shader(rel, &out)) return fmt_pending("PC shader missing: " + pc);
    const bool vertex = name.compare(name.size() - 6, 6, ".vsh.o") == 0;
    uint64_t hash = 0;
    std::string e = rwsh_check(out, vertex, &hash);
    if (!e.empty()) return fmt_pending(pc + ": " + e);
    // PS3 disc (docs/ps3_source.md): render.big holds Cg programs (CgBinaryProgram, profile SCE_VP_RSX / SCE_FP_RSX)
    // under exactly the Xbox objects' names, for the same .fxml effects; the PC container of that name is the one.
    if (ps3_cg_profile(*in.data)) {
        if ((ps3_cg_profile(*in.data) == kCgVertexRsx) != vertex) return fmt_pending("PS3 Cg program of the other stage than its name says");
        return fmt_converted(std::move(out), "PS3 Cg program: replaced by the PC RWSH container of the same name");
    }
    // the Xbox object the container was built against: the debug variant
    std::vector<uint8_t> dbg;
    if (variant == "debug") dbg = *in.data;
    else {
        std::string sib = in.rel;
        const std::string r = norm(sib);
        const size_t k = r.rfind("/final/");
        sib.replace(k, 7, sib.find('\\') != std::string::npos ? "\\debug\\" : "/debug/");
        if (!in.sibling || !in.sibling(sib, &dbg)) return fmt_pending("debug Xbox object for the hash check not found: " + sib);
    }
    if (hash == 0) return fmt_pending("container has no Xbox microcode hash (no CTAB): cannot pair it with the shipped object");
    const uint64_t shipped = paired_hash(name, sha1_prefix64(dbg));
    if (shipped != hash)
        return fmt_pending(strf("container was built against another Xbox object (hash %016llX, shipped %016llX): rebuild the shaders",
                                (unsigned long long)hash, (unsigned long long)sha1_prefix64(dbg)));
    return fmt_converted(std::move(out), "replaced by the PC RWSH container");
}

std::string shader_verify(const FileConvInput& in, const FileConvResult& r) {
    std::string variant, name;
    shader_path(in.rel, &variant, &name);
    uint64_t hash = 0;
    std::string e = rwsh_check(r.out, name.compare(name.size() - 6, 6, ".vsh.o") == 0, &hash);
    if (!e.empty()) return e;
    if (ps3_cg_profile(*in.data)) return "";
    if (variant == "debug" && paired_hash(name, sha1_prefix64(*in.data)) != hash) return "microcode hash";
    return "";
}

} // namespace

bool read_pc_shader(const std::string& rel, std::vector<uint8_t>* out) {
    const FileConvConfig& cfg = file_conv_config();
    if (!cfg.pc_shader_root.empty()) {
        std::string pc = path_join(cfg.pc_shader_root, rel);
        if (!file_exists(pc)) {
            // Case-sensitive file systems (Linux): the shader tree's names keep their authoring case
            // (LionREC.psh.o, normalMapRecRender.vsh.o); render.big's are lower case.
            std::error_code ec;
            const std::filesystem::path p(pc);
            bool found = false;
            for (const auto& e : std::filesystem::directory_iterator(p.parent_path(), ec)) {
                const std::string a = e.path().filename().string(), b = p.filename().string();
                if (a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(), [](char x, char y) {
                        return std::tolower((unsigned char)x) == std::tolower((unsigned char)y);
                    })) {
                    pc = e.path().string();
                    found = true;
                    break;
                }
            }
            if (!found) return false;
        }
        *out = read_file(pc);
        return true;
    }
    if (!cfg.pc_shader_lookup) return false;
    std::string key = rel;
    for (char& c : key) {
        if (c == '\\') c = '/';
        if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a');
    }
    return cfg.pc_shader_lookup(key, out);
}

void register_fmt_shader() {
    register_file_format({"shader", "Xenos shader object: replaced by the PC RWSH container of the same name",
                          "port/renderengine_pc/include/re_pc_shader_blob.h; port/shaders/tools/build_shaders.py; shader-v1", shader_match,
                          shader_convert, shader_verify});
}

} // namespace sk8
