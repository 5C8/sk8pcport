// renderengine lane: data set census and self tests (sk8re command line tool).
#include "sk8conv/convert.h"
#include "sk8conv/renderengine.h"
#include "sk8conv/io.h"
#include "sk8conv/source.h"

#include "re_pc_format_tables.h"
#include "rw4w32_abi.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <map>
#include <mutex>

namespace sk8 {

namespace {

typedef std::map<std::string, uint64_t> Hist;

void merge(Hist& into, const Hist& from) {
    for (const auto& kv : from) into[kv.first] += kv.second;
}

std::string hist_text(const char* title, const Hist& h, size_t limit = 0) {
    std::vector<std::pair<uint64_t, std::string>> rows;
    for (const auto& kv : h) rows.push_back({kv.second, kv.first});
    std::stable_sort(rows.begin(), rows.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
    std::string s = strf("%s (%zu rows)\n", title, rows.size());
    for (size_t i = 0; i < rows.size() && (!limit || i < limit); ++i)
        s += strf("  %10llu  %s\n", (unsigned long long)rows[i].first, rows[i].second.c_str());
    if (limit && rows.size() > limit) s += strf("  ... %zu more\n", rows.size() - limit);
    return s;
}

const char* pf_name(uint32_t pf) {
    const RePcPixelFormatInfo* i = RePcFindPixelFormat(pf);
    return i ? i->name : "NOT-IN-TABLE";
}

XenosTexture texture_of(SwapContext& c) {
    uint32_t f[6];
    for (int i = 0; i < 6; ++i) f[i] = c.r32(0x1C + 4 * i);
    return XenosTexture::decode(f);
}

const char* kTypeNames[5] = {"1D", "2D", "2Darray", "cube", "3D"};

struct Example {
    std::mutex m;
    std::map<std::string, std::string> first;
    void note(const std::string& key, const std::string& where) {
        std::lock_guard<std::mutex> g(m);
        if (!first.count(key)) first[key] = where;
    }
};

} // namespace

// ------------------------------------------------------------------------------------ census

TestResult re_census(const std::string& root, const ReToolOptions& opt) {
    register_all_types();
    std::unique_ptr<DataSet> ds = DataSet::scan(root);
    std::mutex m;
    Hist tex_fmt, tex_dims, tex_mips, tex_misc, tex_layout, tex_hdr, vb_hist, ib_hist, vd_hist, vf_hist, sig_hist, own_hist, pair_hist;
    Example ex;
    std::atomic<uint64_t> arenas{0}, failures{0};
    std::string fail_text;

    WalkOptions wo;
    wo.threads = opt.threads;
    wo.progress = opt.progress;
    wo.stage = "re-census";
    ds->for_each(wo, [&](const Blob& blob, unsigned) {
        if (!blob.is_arena || !blob.error.empty()) return;
        ++arenas;
        Hist l_fmt, l_dims, l_mips, l_misc, l_layout, l_hdr, l_vb, l_ib, l_vd, l_vf, l_sig, l_own, l_pair;
        try {
            Arena a = Arena::parse(blob.data.data(), blob.data.size());
            ArenaSwap sw(a, a.target->endian);
            std::vector<uint32_t> owners(a.objects.size(), 0);
            auto block_of = [&](uint32_t id, uint32_t* index) {
                uint32_t off = 0;
                if (!sw.resolve(id, index, &off) || off) return false;
                ++owners[*index];
                return true;
            };
            std::vector<VertexBufferUse> uses = re_vertex_buffer_uses(sw);
            for (const ArenaObject& ob : a.objects) {
                if (ob.type_id == kTypeTexture) {
                    SwapContext& c = sw.object(ob.index);
                    const XenosTexture t = texture_of(c);
                    const XenosFormatInfo& fi = xenos_format_info(t.gpu_format);
                    std::string key = strf("%-7s %-6s fmt %2u %-10s endian %u pf 0x%08X %-14s", kTypeNames[t.rw4_type()],
                                           t.tiled ? "tiled" : "linear", t.gpu_format, fi.name, t.endian, t.pixel_format,
                                           pf_name(t.pixel_format));
                    ++l_fmt[key];
                    ex.note(key, blob.path + strf(" #%u", ob.index));
                    ++l_dims[strf("%ux%u%s", t.width, t.height, t.dimension == kXDim3D ? strf("x%u", t.depth).c_str() : "")];
                    ++l_mips[strf("mips %2u %s", t.levels, t.packed_mips ? "packed" : "not packed")];
                    ++l_misc[strf("array size %u", t.array_size)];
                    ++l_misc[strf("MinMipLevel %u", t.min_mip)];
                    ++l_misc[strf("pitch field %s", t.pitch_texels == 0 ? "0" : t.pitch_texels == align_up(t.width, 32) ? "= width aligned 32" : "other")];
                    ++l_misc[strf("mip page %s, mips %s", t.mip_pages ? "set" : "0", t.levels > 1 ? ">1" : "1")];
                    const bool pow2 = !(t.width & (t.width - 1)) && !(t.height & (t.height - 1));
                    ++l_misc[pow2 ? "power-of-two size" : "non-power-of-two size"];
                    ++l_hdr[strf("Common 0x%08X RefCount %u Fence 0x%X ReadFence 0x%X BaseFlush 0x%X MipFlush 0x%X", c.r32(0), c.r32(4),
                                 c.r32(8), c.r32(12), c.r32(0x14), c.r32(0x18))];
                    ++l_hdr[strf("fetch d0 low (type/sign/clamp) 0x%06X", t.d[0] & 0x3FFFFF)];
                    ++l_hdr[strf("fetch d3 0x%08X", t.d[3])];
                    ++l_hdr[strf("fetch d4 & ~mips 0x%08X", t.d[4] & ~0x3FCu)];
                    ++l_hdr[strf("fetch d5 low 0x%03X", t.d[5] & 0x1FF)];
                    uint32_t bi = 0;
                    if (!block_of(t.base_id, &bi)) {
                        ++l_layout["pixel id does not resolve"];
                        continue;
                    }
                    const ArenaObject& px = a.objects[bi];
                    ++l_misc[strf("pixel block type 0x%X align %u", px.type_id, px.align)];
                    try {
                        XenosLayout lay = xenos_layout(t);
                        const char* rel = lay.extent == px.data.size() ? "layout extent == block size"
                                          : lay.extent < px.data.size() ? "layout extent < block size" : "layout extent > block size";
                        ++l_layout[rel];
                        if (lay.extent != px.data.size()) {
                            std::string k = strf("%s: %s", rel, key.c_str());
                            ++l_layout[k];
                            ex.note(k, blob.path + strf(" #%u block 0x%zX extent 0x%llX %s", ob.index, px.data.size(),
                                                        (unsigned long long)lay.extent, t.describe().c_str()));
                        }
                        if (t.packed_mips && std::min(t.width, t.height) <= 16 && t.levels > 1) {
                            std::string k = strf("packed level 0 with mips: mip page %s", t.mip_pages ? "set" : "0");
                            ++l_layout[k];
                            ex.note(k, blob.path + strf(" #%u block 0x%zX %s", ob.index, px.data.size(), t.describe().c_str()));
                        }
                    } catch (const Error& e) {
                        ++l_layout[std::string("layout error: ") + e.what()];
                    }
                } else if (ob.type_id == kTypeVertexBuffer) {
                    SwapContext& c = sw.object(ob.index);
                    const uint32_t d0 = c.r32(0x18), d1 = c.r32(0x1C), size = c.r32(0x20), type = c.r32(0x24);
                    ++l_vb[strf("Common 0x%08X RefCount %u fetch type %u endian %u m_type %u", c.r32(0), c.r32(4), d0 & 3, d1 & 3, type)];
                    ++l_vb[strf("fetch size field %s m_bufferSize", ((d1 >> 2) & 0xFFFFFF) * 4 == size ? "* 4 ==" : ((d1 >> 2) & 0xFFFFFF) == size ? "==" : "!=")];
                    uint32_t bi = 0;
                    if (!block_of(d0 >> 2, &bi)) {
                        ++l_vb["vertex id does not resolve"];
                        continue;
                    }
                    const ArenaObject& vx = a.objects[bi];
                    ++l_vb[strf("block %s m_bufferSize, align %u", vx.data.size() == size ? "==" : vx.data.size() > size ? ">" : "<", vx.align)];
                    std::vector<std::string> sigs;
                    for (const VertexBufferUse& u : uses) {
                        if (u.vb_index != ob.index) continue;
                        VertexDecl d = read_vertex_decl(sw.object(u.vd_index));
                        std::string s = d.signature(u.stream);
                        if (std::find(sigs.begin(), sigs.end(), s) == sigs.end()) sigs.push_back(s);
                        ++l_pair[strf("use through %s, stream %u", rw_type_name(a.objects[u.via_index].type_id), u.stream)];
                    }
                    ++l_pair[strf("vertex buffers with %zu distinct descriptor layout(s)", sigs.size())];
                    if (sigs.size() != 1) ex.note(strf("vb with %zu layouts", sigs.size()), blob.path + strf(" #%u", ob.index));
                    if (sigs.size() == 1) {
                        ++l_sig[sigs[0]];
                        ex.note("sig " + sigs[0], blob.path + strf(" #%u", ob.index));
                        const uint32_t stride = uint32_t(atoi(sigs[0].c_str()));
                        ++l_vb[strf("m_bufferSize %s a multiple of the stride", stride && size % stride == 0 ? "is" : "IS NOT")];
                    }
                } else if (ob.type_id == kTypeIndexBuffer) {
                    SwapContext& c = sw.object(ob.index);
                    const uint32_t common = c.r32(0), size = c.r32(0x1C), num = c.r32(0x20);
                    const unsigned width = (common & 0x80000000u) ? 4 : 2;
                    ++l_ib[strf("Common 0x%08X RefCount %u", common, c.r32(4))];
                    ++l_ib[strf("Size %s", size == num * width ? "== indices" : size == align_up(num * width, 16) ? "== indices aligned 16"
                                                                                : size == align_up(num * width, 4) ? "== indices aligned 4" : "other")];
                    uint32_t bi = 0;
                    if (!block_of(c.r32(0x18), &bi)) {
                        ++l_ib["index id does not resolve"];
                        continue;
                    }
                    const ArenaObject& ix = a.objects[bi];
                    ++l_ib[strf("block %s Size, align %u", ix.data.size() == size ? "==" : ix.data.size() > size ? ">" : "<", ix.align)];
                    uint64_t nz = 0;
                    for (size_t k = size_t(num) * width; k < ix.data.size(); ++k) nz += ix.data[k] != 0;
                    ++l_ib[nz ? "non-zero bytes after the indices" : "nothing but zeros after the indices"];
                } else if (ob.type_id == kTypeVertexDescriptor) {
                    SwapContext& c = sw.object(ob.index);
                    VertexDecl d = read_vertex_decl(c);
                    uint32_t streams = 0;
                    for (const VertexElement& e : d.elements) {
                        streams = std::max<uint32_t>(streams, e.stream + 1u);
                        const VertexFormatInfo* fi = vertex_format_info(e.format);
                        ++l_vf[strf("%-10s 0x%06X usage %2u.%u type %2u method %u class %u", fi ? fi->name : "UNKNOWN", e.format, e.usage,
                                    e.usage_index, e.type, e.method, e.element_class)];
                    }
                    ++l_vd[strf("%zu elements, %u streams, instance streams 0x%X, ptr 0x%X refCount %d", d.elements.size(), streams,
                                c.r16(0x0C), c.r32(0), int16_t(c.r16(0x0A)))];
                }
            }
            for (const ArenaObject& ob : a.objects) {
                if (!is_base_resource_type(ob.type_id)) continue;
                ++l_own[strf("%s blocks with %u owner(s)", rw_type_name(ob.type_id), owners[ob.index])];
                if (owners[ob.index] != 1) ex.note(strf("block with %u owners", owners[ob.index]), blob.path + strf(" #%u", ob.index));
            }
        } catch (const std::exception& e) {
            ++failures;
            std::lock_guard<std::mutex> g(m);
            if (fail_text.size() < 4000) fail_text += "FAIL " + blob.path + ": " + e.what() + "\n";
        }
        std::lock_guard<std::mutex> g(m);
        merge(tex_fmt, l_fmt); merge(tex_dims, l_dims); merge(tex_mips, l_mips); merge(tex_misc, l_misc);
        merge(tex_layout, l_layout); merge(tex_hdr, l_hdr); merge(vb_hist, l_vb); merge(ib_hist, l_ib);
        merge(vd_hist, l_vd); merge(vf_hist, l_vf); merge(sig_hist, l_sig); merge(own_hist, l_own); merge(pair_hist, l_pair);
    });

    TestResult r;
    r.failures = failures;
    r.report = strf("re-census: %llu arenas under %s\n\n", (unsigned long long)arenas.load(), root.c_str());
    r.report += hist_text("TEXTURE: type, tiling, GPUTEXTUREFORMAT, endian, PixelFormat, table name", tex_fmt) + "\n";
    r.report += hist_text("TEXTURE: mip levels", tex_mips) + "\n";
    r.report += hist_text("TEXTURE: other header facts", tex_misc) + "\n";
    r.report += hist_text("TEXTURE: storage layout against the pixel block", tex_layout) + "\n";
    r.report += hist_text("TEXTURE: level 0 size", tex_dims, 40) + "\n";
    r.report += hist_text("TEXTURE: header words", tex_hdr, 60) + "\n";
    r.report += hist_text("VERTEXBUFFER", vb_hist) + "\n";
    r.report += hist_text("VERTEXBUFFER: pairing with vertex descriptors", pair_hist) + "\n";
    r.report += hist_text("VERTEXBUFFER: layouts (stride:offset=FORMAT/usage.index)", sig_hist) + "\n";
    r.report += hist_text("VERTEXDESCRIPTOR", vd_hist) + "\n";
    r.report += hist_text("VERTEXDESCRIPTOR: elements", vf_hist) + "\n";
    r.report += hist_text("INDEXBUFFER", ib_hist) + "\n";
    r.report += hist_text("base resource blocks: owners (texture / vertex buffer / index buffer references)", own_hist) + "\n";
    r.report += "first example of each case:\n";
    for (const auto& kv : ex.first) r.report += "  " + kv.first + "\n      " + kv.second + "\n";
    r.report += strf("failures: %llu\n", (unsigned long long)r.failures) + fail_text;
    return r;
}

// ------------------------------------------------------------------------------------ re-test

namespace {

struct Counter {
    std::mutex m;
    Hist h;
    std::map<std::string, std::string> first;
    void add(const std::string& k, const std::string& where = std::string()) {
        std::lock_guard<std::mutex> g(m);
        ++h[k];
        if (!where.empty() && !first.count(k)) first[k] = where;
    }
};

uint32_t swapped_vb_size(const std::vector<uint8_t>& xbox_le) { return xbox_le.size() >= 0x24 ? le32(xbox_le.data() + 0x20) : 0; }

bool is_re_type(uint32_t t) {
    return t == kTypeTexture || t == kTypeVertexDescriptor || t == kTypeVertexBuffer || t == kTypeIndexBuffer;
}

} // namespace

TestResult re_test(const std::string& root, const ReToolOptions& opt) {
    register_all_types();
    std::unique_ptr<DataSet> ds = DataSet::scan(root);
    Counter fails;
    struct Tot {
        std::atomic<uint64_t> arenas{0}, with_re{0}, objects[4], swap_ok[4], blocks{0}, block_bytes{0}, blocks_roundtrip{0},
            blocks_unclaimed{0}, tex{0}, tex_meta_ok{0}, tex_paths_agree{0}, vb{0}, vb_ok{0}, vb_bytes{0}, ib{0}, ib_ok{0}, ib_bytes{0},
            vd{0}, vd_ok{0}, phys_before{0}, phys_after{0}, reparse_ok{0}, pc_refused_back{0}, main_same{0};
    } T;
    for (auto& x : T.objects) x = 0;
    std::mutex hend_m;
    float hend_max = 0;
    uint64_t hend_n = 0;
    for (auto& x : T.swap_ok) x = 0;
    auto slot = [](uint32_t t) { return t == kTypeTexture ? 0 : t == kTypeVertexDescriptor ? 1 : t == kTypeVertexBuffer ? 2 : 3; };

    WalkOptions wo;
    wo.threads = opt.threads;
    wo.progress = opt.progress;
    wo.stage = "re-test";
    ds->for_each(wo, [&](const Blob& blob, unsigned) {
        if (!blob.is_arena || !blob.error.empty()) return;
        ++T.arenas;
        try {
            Arena a = Arena::parse(blob.data.data(), blob.data.size());
            bool any = false;
            for (const ArenaObject& ob : a.objects) any = any || is_re_type(ob.type_id);
            if (!any) return;
            ++T.with_re;
            std::vector<std::vector<uint8_t>> original(a.objects.size());
            for (const ArenaObject& ob : a.objects) original[ob.index] = ob.data;
            const Endian src = a.target->endian;

            // (a) swap layer: forward, every GPU block fully claimed, back = identity
            {
                ArenaSwap fwd(a, src);
                fwd.run(false);
                for (const TypeIssue& i : fwd.issues())
                    if (is_re_type(i.type_id) || is_base_resource_type(i.type_id))
                        fails.add(strf("swap issue, %s: %s", rw_type_name(i.type_id), i.what.c_str()), blob.path);
                for (const ArenaObject& ob : a.objects) {
                    if (!is_base_resource_type(ob.type_id)) continue;
                    ++T.blocks;
                    T.block_bytes += ob.data.size();
                    uint64_t nz = 0;
                    uint32_t first = 0;
                    fwd.object(ob.index).unclaimed(nullptr, &nz, &first);
                    if (nz) {
                        ++T.blocks_unclaimed;
                        fails.add("base resource block with unclaimed non-zero bytes", blob.path + strf(" #%u at 0x%X", ob.index, first));
                    }
                }
            }
            std::vector<std::vector<uint8_t>> swapped(a.objects.size());
            std::vector<std::vector<ArenaObject::ArenaPointer>> swapped_ptrs(a.objects.size());
            for (const ArenaObject& ob : a.objects) {
                swapped[ob.index] = ob.data;
                swapped_ptrs[ob.index] = ob.arena_ptrs;     // other lanes' arena pointers, in their swapped byte order
            }
            {
                ArenaSwap back(a, src.other());
                back.run(false);
                for (const TypeIssue& i : back.issues())
                    if (is_re_type(i.type_id) || is_base_resource_type(i.type_id))
                        fails.add(strf("swap-back issue, %s: %s", rw_type_name(i.type_id), i.what.c_str()), blob.path);
                for (const ArenaObject& ob : a.objects) {
                    const bool same = ob.data == original[ob.index];
                    if (is_re_type(ob.type_id)) {
                        ++T.objects[slot(ob.type_id)];
                        if (same) ++T.swap_ok[slot(ob.type_id)];
                        else fails.add(strf("%s differs after BE -> LE -> BE", rw_type_name(ob.type_id)), blob.path + strf(" #%u", ob.index));
                    } else if (is_base_resource_type(ob.type_id)) {
                        if (same) ++T.blocks_roundtrip;
                        else fails.add("base resource block differs after BE -> LE -> BE", blob.path + strf(" #%u", ob.index));
                    }
                }
            }

            // (b) PC layout: swap again, convert, write as RW4w32, read back and check every object
            for (ArenaObject& ob : a.objects) {
                ob.data = swapped[ob.index];
                ob.arena_ptrs = swapped_ptrs[ob.index];
            }
            // expected vertex / index / texture results through code paths independent of the swap layer
            ArenaSwap rd(a, src.other());      // reader over the swapped objects
            std::vector<VertexBufferUse> uses = re_vertex_buffer_uses(rd);
            struct Expect {
                std::vector<uint8_t> data;
                uint16_t stride = 0;
                VertexDecl decl;
                uint32_t stream = 0, num = 0, size = 0;
                bool index32 = false;
                XenosTexture tex;
                uint32_t block = 0;
            };
            std::map<uint32_t, Expect> expect;
            for (const ArenaObject& ob : a.objects) {
                SwapContext& c = rd.object(ob.index);
                if (ob.type_id == kTypeVertexBuffer) {
                    Expect e;
                    uint32_t off = 0;
                    if (!rd.resolve(c.r32(0x18) >> 2, &e.block, &off)) continue;
                    e.data = original[e.block];
                    for (const VertexBufferUse& u : uses) {
                        if (u.vb_index != ob.index) continue;
                        VertexDecl d = read_vertex_decl(rd.object(u.vd_index));
                        std::string why;
                        e.data.resize(c.r32(0x20));
                        if (!swap_vertices(e.data.data(), e.data.size(), d, u.stream, &why)) fails.add("swap_vertices: " + why, blob.path);
                        e.stride = uint16_t(d.stride_of(u.stream));
                        for (const VertexElement& el : d.elements) {
                            if (el.stream != u.stream || el.format != 0x2A2190u || !e.stride) continue;   // HEND3N
                            for (size_t v = 0; v + 1 <= e.data.size() / e.stride; ++v) {
                                uint8_t* q = e.data.data() + v * e.stride + el.offset;
                                const uint32_t w = le32(q);
                                const int32_t x = int32_t(w << 21) >> 21, y = int32_t((w >> 11) << 21) >> 21, z = int32_t(w) >> 22;
                                const double f[3] = {std::max(x / 1023.0, -1.0), std::max(y / 1023.0, -1.0), std::max(z / 511.0, -1.0)};
                                uint32_t o = 0;
                                for (int k = 0; k < 3; ++k) {
                                    long qv = std::lround(f[k] * 511.0);
                                    qv = std::min(511L, std::max(-511L, qv));
                                    o |= (uint32_t(qv) & 0x3FFu) << (10 * k);
                                }
                                put_le32(q, o);
                            }
                        }
                        e.decl = d;
                        e.stream = u.stream;
                        break;
                    }
                    e.data.resize(original[e.block].size(), 0);
                    expect[ob.index] = std::move(e);
                } else if (ob.type_id == kTypeIndexBuffer) {
                    Expect e;
                    uint32_t off = 0;
                    if (!rd.resolve(c.r32(0x18), &e.block, &off)) continue;
                    e.data = original[e.block];
                    const unsigned width = (c.r32(0) & 0x80000000u) ? 4 : 2;
                    e.num = c.r32(0x20);
                    e.index32 = width == 4;
                    for (uint64_t k = 0; k < c.r32(0x20); ++k) swap_bytes(e.data.data() + k * width, width);
                    expect[ob.index] = std::move(e);
                } else if (ob.type_id == kTypeTexture) {
                    Expect e;
                    e.tex = texture_of(c);
                    uint32_t off = 0;
                    if (!rd.resolve(e.tex.base_id, &e.block, &off)) continue;
                    try {
                        // untile the big-endian block, then swap: the other order of operations
                        e.data = xenos_to_pc_data(e.tex, original[e.block].data(), original[e.block].size(), false).bytes;
                    } catch (const Error& x) {
                        fails.add(std::string("xenos_to_pc_data: ") + x.what(), blob.path + strf(" #%u", ob.index));
                    }
                    expect[ob.index] = std::move(e);
                }
            }
            for (const ArenaObject& ob : a.objects)
                if (ob.type_id == kTypePhysical) T.phys_before += ob.data.size();
            a.target = &target_w32();      // the objects are little-endian now
            ReConvertStats st;
            renderengine_to_pc(a, &st);
            {
                std::lock_guard<std::mutex> g(hend_m);
                hend_max = std::max(hend_max, st.hend3n_max_err);
                hend_n += st.hend3n_values;
            }
            if (!renderengine_is_pc(a)) fails.add("renderengine_is_pc is false after the conversion", blob.path);
            renderengine_remap_to_pc(a);
            std::vector<uint8_t> out = a.write(renderengine_pc_target());
            Arena b = Arena::parse(out.data(), out.size());
            if (b.objects.size() != original.size()) throw Error("object count changed");
            ++T.reparse_ok;
            ArenaSwap rb(b, kLittle);
            bool main_same = true;
            for (const ArenaObject& ob : b.objects) {
                if (is_base_resource_type(ob.type_id)) {
                    T.phys_after += ob.data.size();
                    if (ob.type_id != kTypeGpuDataPC || ob.resource != 1)
                        fails.add(strf("PC GPU-data block is type 0x%X class %u, not 0x10030 class 1", ob.type_id, ob.resource), blob.path);
                }
                else if (!is_re_type(ob.type_id) && ob.data.size() != original[ob.index].size()) main_same = false;
                const std::string where = blob.path + strf(" #%u", ob.index);
                const uint8_t* p = ob.data.data();
                auto it = expect.find(ob.index);
                if (ob.type_id == kTypeTexture) {
                    ++T.tex;
                    if (it == expect.end()) { fails.add("texture without an expectation", where); continue; }
                    const Expect& e = it->second;
                    const XenosTexture& t = e.tex;
                    const ArenaObject& px = b.objects[e.block];
                    bool ok = true;
                    auto chk = [&](bool cond, const char* what) {
                        if (!cond) {
                            ok = false;
                            fails.add(std::string("PC texture: ") + what, where);
                        }
                    };
                    // PC renderengine::Texture (28 bytes), read only through its own fields and the ABI rules
                    const Rw4TextureFormatMap* fm = Rw4FindTextureFormatByXbox(t.pixel_format);
                    chk(ob.data.size() == sizeof(Rw4Texture), "object is the 28-byte PC texture");
                    if (ob.data.size() == sizeof(Rw4Texture)) {
                        Rw4Texture pt;
                        pt.data.raw = le32(p);
                        pt.texture.raw = le32(p + 4);
                        pt.reserved = le32(p + 8);
                        pt.pool = le16(p + 0x0C);
                        pt.usage0 = p[0x0E];
                        pt.usage1 = p[0x0F];
                        pt.format = le32(p + 0x10);
                        pt.width = le16(p + 0x14);
                        pt.height = le16(p + 0x16);
                        pt.depth = p[0x18];
                        pt.mipLevels = p[0x19];
                        pt.type = p[0x1A];
                        pt.flags = p[0x1B];
                        chk(pt.data.raw == t.base_id, "data id");
                        chk(pt.texture.raw == 0 && pt.reserved == 0 && pt.usage0 == 0 && pt.usage1 == 0 && pt.flags == 0, "zero fields");
                        chk(pt.pool == RW4_D3DPOOL_MANAGED, "pool");
                        chk(fm && pt.format == fm->d3d, "D3DFORMAT from the format map");
                        const Rw4TextureFormatMap* back = Rw4FindTextureFormatByD3d(pt.format);
                        chk(back && RE_XPF_LINEAR(back->xbox) == RE_XPF_LINEAR(t.pixel_format), "D3DFORMAT maps back to the Xbox format (tiled bit aside)");
                        chk(pt.width == t.width && pt.height == t.height, "size");
                        chk(pt.depth == (t.dimension == kXDim3D ? t.depth : 1), "depth");
                        chk(pt.mipLevels == t.levels, "mips");
                        chk(pt.type == (t.dimension == kXDimCube ? RW4_TEXTYPE_CUBE : t.dimension == kXDim3D ? RW4_TEXTYPE_VOLUME : RW4_TEXTYPE_2D), "type");
                        chk(Rw4TextureDataSize(&pt) == px.data.size(), "data size = Rw4TextureDataSize (no header, no padding)");
                    }
                    chk(px.align == RW4_TEXTURE_DATA_ALIGNMENT && px.offset % RW4_TEXTURE_DATA_ALIGNMENT == 0, "data alignment 16");
                    chk(px.type_id == kTypeGpuDataPC && px.resource == 1, "data object type 0x10030, class 1");
                    if (ok) ++T.tex_meta_ok;
                    if (px.data == e.data) ++T.tex_paths_agree;
                    else fails.add("PC texture: swap-then-untile and untile-then-swap give different texture data", where);
                } else if (ob.type_id == kTypeVertexBuffer) {
                    ++T.vb;
                    if (it == expect.end()) { fails.add("vertex buffer without an expectation", where); continue; }
                    const Expect& e = it->second;
                    const ArenaObject& vx = b.objects[e.block];
                    bool ok = ob.data.size() == sizeof(Rw4VertexBuffer) && le32(p) == e.block && le32(p + 4) == 0 &&
                              le32(p + 8) == swapped_vb_size(swapped[ob.index]) && le32(p + 12) == 0 && e.stride &&
                              vx.data == e.data && vx.align == 4 && vx.type_id == kTypeGpuDataPC && vx.resource == 1;
                    if (ok) {
                        ++T.vb_ok;
                        T.vb_bytes += vx.data.size();
                    } else {
                        fails.add("PC vertex buffer: header or data mismatch", where);
                    }
                } else if (ob.type_id == kTypeIndexBuffer) {
                    ++T.ib;
                    if (it == expect.end()) { fails.add("index buffer without an expectation", where); continue; }
                    const Expect& e = it->second;
                    const ArenaObject& ix = b.objects[e.block];
                    bool ok = ob.data.size() == sizeof(Rw4IndexBuffer) && le32(p) == e.num && le32(p + 4) == e.block && le32(p + 8) == 0 &&
                              le32(p + 12) == (e.index32 ? RW4_INDEXBUFFER_FLAG_INDEX32 : 0u) && ix.data == e.data &&
                              ix.type_id == kTypeGpuDataPC && ix.resource == 1;
                    if (ok) {
                        ++T.ib_ok;
                        T.ib_bytes += ix.data.size();
                    } else {
                        fails.add("PC index buffer: header or data mismatch", where);
                    }
                } else if (ob.type_id == kTypeVertexDescriptor) {
                    ++T.vd;
                    // the PC object read field by field against the swapped Xbox one
                    const std::vector<uint8_t>& x = swapped[ob.index];
                    const uint32_t n = le16(x.data() + 8);
                    bool ok = ob.data.size() == RW4_VERTEXDESCRIPTOR_SIZE(n) && le32(p) == 1 && le32(p + 4) == 0 &&
                              le32(p + 8) == le32(x.data() + 4) && p[0x0C] == n && le16(p + 0x0E) == 0;
                    uint32_t streams = 0;
                    for (uint32_t k = 0; ok && k < n; ++k) {
                        const uint8_t* xe = x.data() + 0x10 + 16 * k;
                        const uint8_t* pe = p + 0x10 + 16 * k;
                        const Rw4DeclTypeMap* m = Rw4FindDeclTypeByXbox(le32(xe + 4));
                        streams = std::max<uint32_t>(streams, le16(xe) + 1u);
                        ok = m && pe[0] == le16(xe) && pe[1] == x[0x10 + 16 * n + le16(xe)] && le16(pe + 2) == le16(xe + 2) &&
                             pe[4] == m->pc && pe[5] == 0 && pe[6] == 0 && pe[7] == 0 && pe[8] == xe[8] && pe[9] == xe[9] &&
                             pe[10] == xe[10] && pe[11] == xe[11] && le32(pe + 12) == le32(xe + 12);
                    }
                    ok = ok && p[0x0D] == streams;
                    if (ok) ++T.vd_ok;
                    else fails.add("PC vertex descriptor does not match the Xbox one field by field", where);
                }
            }
            if (main_same) ++T.main_same;
            else fails.add("a main-memory object changed size", blob.path);
            // the PC layout must not be taken for Xbox data again
            ArenaSwap again(b, kLittle);
            again.run(false);
            bool refused = false;
            for (const TypeIssue& i : again.issues()) refused = refused || is_re_type(i.type_id);
            if (refused) ++T.pc_refused_back;
            else fails.add("swap layer accepted an arena in the PC layout", blob.path);
        } catch (const std::exception& e) {
            std::string m = e.what();
            fails.add("exception: " + m.substr(0, 160), blob.path);
        }
    });

    TestResult r;
    for (const auto& kv : fails.h) r.failures += kv.second;
    auto u = [](const std::atomic<uint64_t>& v) { return (unsigned long long)v.load(); };
    static const char* const names[4] = {"TEXTURE", "VERTEXDESCRIPTOR", "VERTEXBUFFER", "INDEXBUFFER"};
    r.report = strf("re-test: %llu arenas, %llu with renderengine objects\n", u(T.arenas), u(T.with_re));
    r.report += "(a) swap layer, BE -> LE -> BE identical:\n";
    for (int i = 0; i < 4; ++i) r.report += strf("    %-18s %8llu of %8llu\n", names[i], u(T.swap_ok[i]), u(T.objects[i]));
    r.report += strf("    PHYSICAL blocks    %8llu of %8llu (%llu bytes); blocks with unclaimed non-zero bytes: %llu\n", u(T.blocks_roundtrip),
                     u(T.blocks), u(T.block_bytes), u(T.blocks_unclaimed));
    r.report += "(b) PC layout (swap, renderengine_to_pc, write RW4w32, parse again):\n";
    r.report += strf("    arenas written and read back: %llu; other main-memory object sizes unchanged in %llu\n", u(T.reparse_ok), u(T.main_same));
    r.report += strf("    textures: %llu; Rw4Texture fields + header-free data size checks pass: %llu; data equal to the untile-then-swap path: %llu\n",
                     u(T.tex), u(T.tex_meta_ok), u(T.tex_paths_agree));
    r.report += strf("    vertex buffers: %llu; PC header ok and data equal to the independent per-element swap + HEND3N->DEC3N: %llu (%llu bytes)\n", u(T.vb),
                     u(T.vb_ok), u(T.vb_bytes));
    r.report += strf("    index buffers: %llu; PC header ok and data equal to a plain element swap: %llu (%llu bytes)\n", u(T.ib), u(T.ib_ok), u(T.ib_bytes));
    r.report += strf("    vertex descriptors: %llu; PC layout matches the Xbox one field by field (D3DDECLTYPE map): %llu\n", u(T.vd), u(T.vd_ok));
    r.report += strf("    GPU-data bytes: %llu on Xbox, %llu on PC\n", u(T.phys_before), u(T.phys_after));
    r.report += strf("    HEND3N -> DEC3N: %llu values re-encoded, largest component error %.6f (normalized; DEC3N step is 1/511 = %.6f)\n",
                     (unsigned long long)hend_n, double(hend_max), 1.0 / 511.0);
    r.report += strf("    PC-layout arenas the swap layer refuses to swap again: %llu\n", u(T.pc_refused_back));
    r.report += strf("failures: %llu\n", (unsigned long long)r.failures);
    for (const auto& kv : fails.h) r.report += strf("  %8llu  %s\n            first: %s\n", (unsigned long long)kv.second, kv.first.c_str(), fails.first[kv.first].c_str());
    return r;
}

// ------------------------------------------------------------------------------------ vertex stats

namespace {

float f32le(const uint8_t* p) {
    uint32_t v = le32(p);
    float f;
    memcpy(&f, &v, 4);
    return f;
}
float half_to_float(uint16_t h) {
    const uint32_t s = (h >> 15) & 1, e = (h >> 10) & 0x1F, m = h & 0x3FF;
    float v;
    if (e == 0) v = std::ldexp(float(m), -24);
    else if (e == 31) v = m ? NAN : INFINITY;
    else v = std::ldexp(float(m | 0x400), int(e) - 25);
    return s ? -v : v;
}
float snorm(int32_t v, int bits) {
    v = (v << (32 - bits)) >> (32 - bits);      // sign-extend
    float f = float(v) / float((1 << (bits - 1)) - 1);
    return f < -1.f ? -1.f : f;
}

// Decodes one element to up to four floats the way Xenos presents it (design 2.3). Returns the
// component count.
// Decodes one element by its PC D3DDECLTYPE (rw4w32_abi.h Rw4DeclType), the way D3D9 does.
int decode_element(const uint8_t* p, uint32_t type, float out[4]) {
    switch (type) {
    case RW4_DECLTYPE_FLOAT1: out[0] = f32le(p); return 1;
    case RW4_DECLTYPE_FLOAT2: out[0] = f32le(p); out[1] = f32le(p + 4); return 2;
    case RW4_DECLTYPE_FLOAT3: for (int i = 0; i < 3; ++i) out[i] = f32le(p + 4 * i); return 3;
    case RW4_DECLTYPE_FLOAT4: for (int i = 0; i < 4; ++i) out[i] = f32le(p + 4 * i); return 4;
    case RW4_DECLTYPE_FLOAT16_2: for (int i = 0; i < 2; ++i) out[i] = half_to_float(le16(p + 2 * i)); return 2;
    case RW4_DECLTYPE_FLOAT16_4: for (int i = 0; i < 4; ++i) out[i] = half_to_float(le16(p + 2 * i)); return 4;
    case RW4_DECLTYPE_SHORT2N: for (int i = 0; i < 2; ++i) out[i] = snorm(int16_t(le16(p + 2 * i)), 16); return 2;
    case RW4_DECLTYPE_SHORT4N: for (int i = 0; i < 4; ++i) out[i] = snorm(int16_t(le16(p + 2 * i)), 16); return 4;
    case RW4_DECLTYPE_SHORT2: for (int i = 0; i < 2; ++i) out[i] = float(int16_t(le16(p + 2 * i))); return 2;
    case RW4_DECLTYPE_UBYTE4: for (int i = 0; i < 4; ++i) out[i] = float(p[i]); return 4;
    case RW4_DECLTYPE_DEC3N: {                                       // 10:10:10:2, x lowest
        uint32_t v = le32(p);
        out[0] = snorm(int32_t(v & 0x3FF), 10);
        out[1] = snorm(int32_t((v >> 10) & 0x3FF), 10);
        out[2] = snorm(int32_t((v >> 20) & 0x3FF), 10);
        return 3;
    }
    default: return 0;
    }
}

const char* pc_decl_name(uint32_t t) {
    static const char* const n[18] = {"FLOAT1", "FLOAT2", "FLOAT3", "FLOAT4", "D3DCOLOR", "UBYTE4", "SHORT2", "SHORT4", "UBYTE4N",
                                      "SHORT2N", "SHORT4N", "USHORT2N", "USHORT4N", "UDEC3", "DEC3N", "FLOAT16_2", "FLOAT16_4", "UNUSED"};
    return t < 18 ? n[t] : "?";
}

// The PC VertexDescriptor object (Rw4VertexDescriptor), read back from its bytes; `format` holds
// the PC D3DDECLTYPE, strides come from the elements' vertexSize.
VertexDecl read_pc_decl(const std::vector<uint8_t>& d) {
    VertexDecl out;
    const uint32_t n = d.size() >= 16 ? d[0x0C] : 0;
    if (d.size() != RW4_VERTEXDESCRIPTOR_SIZE(n)) throw Error("PC vertex descriptor size");
    out.strides.assign(256, 0);
    for (uint32_t k = 0; k < n; ++k) {
        const uint8_t* e = d.data() + 0x10 + 16 * k;
        VertexElement el;
        el.stream = e[0];
        el.offset = le16(e + 2);
        el.format = e[4];
        el.method = e[8];
        el.usage = e[9];
        el.usage_index = e[10];
        el.type = e[11];
        el.element_class = le32(e + 12);
        out.strides[el.stream] = e[1];
        out.elements.push_back(el);
    }
    return out;
}

std::string pc_signature(const VertexDecl& d, uint32_t stream) {
    std::string s = strf("%u:", d.stride_of(stream));
    std::vector<const VertexElement*> el;
    for (const VertexElement& e : d.elements)
        if (e.stream == stream) el.push_back(&e);
    std::stable_sort(el.begin(), el.end(), [](const VertexElement* a, const VertexElement* b) { return a->offset < b->offset; });
    for (const VertexElement* e : el) s += strf("%u=%s/%u.%u ", e->offset, pc_decl_name(e->format), e->usage, e->usage_index);
    if (!s.empty() && s.back() == ' ') s.pop_back();
    return s;
}

struct Range {
    double lo = 1e300, hi = -1e300;
    void add(double v) {
        lo = std::min(lo, v);
        hi = std::max(hi, v);
    }
    void merge(const Range& o) {
        lo = std::min(lo, o.lo);
        hi = std::max(hi, o.hi);
    }
};
struct ElemStat {
    std::string name;
    uint64_t values = 0, nonfinite = 0, outliers = 0, zero = 0;
    double len_sum = 0;
    Range comp[4];
    std::string first_outlier;
};
struct SigStat {
    uint64_t buffers = 0, vertices = 0, bbox_checked = 0, bbox_outside = 0;
    std::map<std::string, ElemStat> elems;
    std::string first_bbox;
};

} // namespace

TestResult re_vertex_stats(const std::string& root, const ReToolOptions& opt) {
    register_all_types();
    std::unique_ptr<DataSet> ds = DataSet::scan(root);
    std::mutex m;
    std::map<std::string, SigStat> stats;
    std::atomic<uint64_t> failures{0}, ib_checked{0}, ib_out_of_range{0}, ib_total{0};
    std::string fail_text;

    WalkOptions wo;
    wo.threads = opt.threads;
    wo.progress = opt.progress;
    wo.stage = "re-vertex-stats";
    ds->for_each(wo, [&](const Blob& blob, unsigned) {
        if (!blob.is_arena || !blob.error.empty()) return;
        std::map<std::string, SigStat> local;
        try {
            Arena a = Arena::parse(blob.data.data(), blob.data.size());
            bool any = false;
            for (const ArenaObject& ob : a.objects) any = any || ob.type_id == kTypeVertexBuffer;
            if (!any) return;
            // mesh facts from the pegasus objects, read before anything is swapped
            struct Mesh {
                float bmin[3], bmax[3];
                uint32_t num_verts = 0, vb = 0, ib = 0;
                bool rmd = false;
            };
            std::map<uint32_t, Mesh> mesh_of_vb;
            {
                ArenaSwap rd(a, a.target->endian);
                for (const ArenaObject& ob : a.objects) {
                    if (ob.type_id != kTypeRenderMeshData || ob.data.size() < 0x34) continue;
                    Mesh me;
                    const Endian e = a.target->endian;
                    for (int i = 0; i < 3; ++i) {
                        uint32_t lo = e.r32(ob.data.data() + 4 * i), hi = e.r32(ob.data.data() + 16 + 4 * i);
                        memcpy(&me.bmin[i], &lo, 4);
                        memcpy(&me.bmax[i], &hi, 4);
                    }
                    uint32_t off = 0;
                    me.num_verts = e.r32(ob.data.data() + 0x30);
                    me.rmd = true;
                    uint32_t ibi = 0;
                    if (rd.resolve(e.r32(ob.data.data() + 0x28), &ibi, &off) && a.objects[ibi].type_id == kTypeIndexBuffer) me.ib = ibi;
                    if (rd.resolve(e.r32(ob.data.data() + 0x2C), &me.vb, &off) && a.objects[me.vb].type_id == kTypeVertexBuffer)
                        mesh_of_vb[me.vb] = me;
                }
            }
            // the converter proper (swap layer + PC pass); everything below reads only PC objects
            const Endian src = a.target->endian;
            ArenaSwap fwd(a, src);
            fwd.run(false);
            std::vector<VertexBufferUse> uses;
            {
                ArenaSwap rd0(a, src.other());
                uses = re_vertex_buffer_uses(rd0);
            }
            a.target = &target_w32();
            renderengine_to_pc(a);
            for (const VertexBufferUse& u : uses) {
                const std::vector<uint8_t>& vbo = a.objects[u.vb_index].data;      // Rw4VertexBuffer
                const uint32_t block = le32(vbo.data());
                if (block >= a.objects.size()) continue;
                const std::vector<uint8_t>& vx = a.objects[block].data;
                VertexDecl d = read_pc_decl(a.objects[u.vd_index].data);
                const uint32_t stride = d.stride_of(u.stream);
                if (!stride) continue;
                const std::string sig = pc_signature(d, u.stream);
                SigStat& S = local[sig];
                const size_t count = le32(vbo.data() + 8) / stride;
                ++S.buffers;
                S.vertices += count;
                auto mi = mesh_of_vb.find(u.vb_index);
                const Mesh* me = mi == mesh_of_vb.end() ? nullptr : &mi->second;
                // index range check: every index of the mesh's index buffer addresses a vertex
                if (me && me->ib) {
                    const std::vector<uint8_t>& ibo = a.objects[me->ib].data;      // Rw4IndexBuffer
                    const uint32_t ib_block = le32(ibo.data() + 4);
                    if (ib_block < a.objects.size() && !(le32(ibo.data() + 12) & RW4_INDEXBUFFER_FLAG_INDEX32)) {
                        const std::vector<uint8_t>& ix = a.objects[ib_block].data;
                        const uint32_t n = le32(ibo.data());
                        ++ib_checked;
                        ib_total += n;
                        uint64_t bad = 0;
                        for (uint32_t k = 0; k < n && 2 * size_t(k) + 1 < ix.size(); ++k) {
                            uint32_t v = le16(ix.data() + 2 * k);
                            if (v != 0xFFFF && v >= count) ++bad;
                        }
                        ib_out_of_range += bad;
                    }
                }
                for (const VertexElement& e : d.elements) {
                    if (e.stream != u.stream) continue;
                    const char* fname = pc_decl_name(e.format);
                    static const char* const usage_names[14] = {"POSITION", "BLENDWEIGHT", "BLENDINDICES", "NORMAL", "PSIZE", "TEXCOORD",
                                                                "TANGENT", "BINORMAL", "8", "9", "COLOR", "FOG", "12", "usage13"};
                    std::string key = strf("%s%u %s", e.usage < 14 ? usage_names[e.usage] : "?", e.usage_index, fname);
                    ElemStat& E = S.elems[key];
                    E.name = key;
                    const bool is_pos = e.usage == 0, is_dir = e.usage == 3 || e.usage == 6 || e.usage == 7;
                    const bool check_bbox = is_pos && e.format == RW4_DECLTYPE_FLOAT3 && me && me->rmd;
                    const bool blend_shape = a.objects[u.via_index].type_id == kTypeRenderBlendShapeData;
                    for (size_t v = 0; v < count; ++v) {
                        float f[4] = {0, 0, 0, 0};
                        const int n = decode_element(vx.data() + v * stride + e.offset, e.format, f);
                        ++E.values;
                        bool finite = true;
                        double len = 0;
                        for (int k = 0; k < n; ++k) {
                            if (!std::isfinite(f[k])) finite = false;
                            else E.comp[k].add(f[k]);
                            if (k < 3) len += double(f[k]) * f[k];
                        }
                        if (!finite) {
                            ++E.nonfinite;
                            continue;
                        }
                        len = std::sqrt(len);
                        bool outlier = false;
                        if (is_dir && !blend_shape) {
                            E.len_sum += len;
                            if (len < 1e-3) ++E.zero;
                            else if (std::fabs(len - 1.0) > 0.05) outlier = true;
                        } else if (is_pos && e.format == RW4_DECLTYPE_FLOAT3) {
                            if (std::fabs(f[0]) > 1e5 || std::fabs(f[1]) > 1e5 || std::fabs(f[2]) > 1e5) outlier = true;
                            if (check_bbox) {
                                ++S.bbox_checked;
                                bool in = true;
                                for (int k = 0; k < 3; ++k) {
                                    const float tol = 0.01f + 0.001f * std::max(std::fabs(me->bmin[k]), std::fabs(me->bmax[k]));
                                    if (f[k] < me->bmin[k] - tol || f[k] > me->bmax[k] + tol) in = false;
                                }
                                if (!in) {
                                    ++S.bbox_outside;
                                    if (S.first_bbox.empty())
                                        S.first_bbox = blob.path + strf(" vb #%u vertex %zu (%g %g %g) box (%g %g %g)-(%g %g %g)", u.vb_index, v,
                                                                        f[0], f[1], f[2], me->bmin[0], me->bmin[1], me->bmin[2], me->bmax[0],
                                                                        me->bmax[1], me->bmax[2]);
                                }
                            }
                        } else if (e.usage == 5 && (e.format == RW4_DECLTYPE_FLOAT16_2 || e.format == RW4_DECLTYPE_FLOAT2)) {
                            if (std::fabs(f[0]) > 256 || std::fabs(f[1]) > 256) outlier = true;
                        } else if (e.usage == 1 && e.format == RW4_DECLTYPE_UBYTE4) {
                            const float sum = f[0] + f[1] + f[2] + f[3];
                            if (std::fabs(sum - 255.f) > 2.f) outlier = true;      // skin weights sum to 255
                        }
                        if (outlier) {
                            ++E.outliers;
                            if (E.first_outlier.empty())
                                E.first_outlier = blob.path + strf(" vb #%u vertex %zu (%g %g %g %g)", u.vb_index, v, f[0], f[1], f[2], f[3]);
                        }
                    }
                }
            }
        } catch (const std::exception& e) {
            ++failures;
            std::lock_guard<std::mutex> g(m);
            if (fail_text.size() < 4000) fail_text += "FAIL " + blob.path + ": " + e.what() + "\n";
        }
        std::lock_guard<std::mutex> g(m);
        for (auto& kv : local) {
            SigStat& S = stats[kv.first];
            const SigStat& L = kv.second;
            S.buffers += L.buffers;
            S.vertices += L.vertices;
            S.bbox_checked += L.bbox_checked;
            S.bbox_outside += L.bbox_outside;
            if (S.first_bbox.empty()) S.first_bbox = L.first_bbox;
            for (const auto& ev : L.elems) {
                ElemStat& E = S.elems[ev.first];
                const ElemStat& F = ev.second;
                E.name = F.name;
                E.values += F.values;
                E.nonfinite += F.nonfinite;
                E.outliers += F.outliers;
                E.zero += F.zero;
                E.len_sum += F.len_sum;
                for (int k = 0; k < 4; ++k) E.comp[k].merge(F.comp[k]);
                if (E.first_outlier.empty()) E.first_outlier = F.first_outlier;
            }
        }
    });

    TestResult r;
    r.failures = failures;
    uint64_t verts = 0, bufs = 0, nonfinite = 0, bbox_checked = 0, bbox_out = 0, dir_values = 0, dir_out = 0, dir_zero = 0, uv_out = 0, w_out = 0;
    std::string body;
    std::vector<std::pair<uint64_t, std::string>> order;
    for (const auto& kv : stats) order.push_back({kv.second.buffers, kv.first});
    std::sort(order.begin(), order.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
    for (const auto& o : order) {
        const SigStat& S = stats[o.second];
        verts += S.vertices;
        bufs += S.buffers;
        bbox_checked += S.bbox_checked;
        bbox_out += S.bbox_outside;
        body += strf("layout %s\n  %llu buffers, %llu vertices; positions checked against the mesh bounding box: %llu, outside: %llu\n",
                     o.second.c_str(), (unsigned long long)S.buffers, (unsigned long long)S.vertices, (unsigned long long)S.bbox_checked,
                     (unsigned long long)S.bbox_outside);
        if (!S.first_bbox.empty()) body += "      first outside: " + S.first_bbox + "\n";
        for (const auto& ev : S.elems) {
            const ElemStat& E = ev.second;
            nonfinite += E.nonfinite;
            const bool dir = E.name.compare(0, 6, "NORMAL") == 0 || E.name.compare(0, 7, "TANGENT") == 0 || E.name.compare(0, 8, "BINORMAL") == 0;
            if (dir) {
                dir_values += E.values;
                dir_out += E.outliers;
                dir_zero += E.zero;
            } else if (E.name.compare(0, 8, "TEXCOORD") == 0) {
                uv_out += E.outliers;
            } else if (E.name.compare(0, 11, "BLENDWEIGHT") == 0) {
                w_out += E.outliers;
            }
            body += strf("    %-22s non-finite %llu, outliers %llu", E.name.c_str(), (unsigned long long)E.nonfinite, (unsigned long long)E.outliers);
            if (dir && E.values > E.zero) body += strf(", zero %llu, mean length %.4f", (unsigned long long)E.zero, E.len_sum / double(E.values));
            body += ", range";
            for (int k = 0; k < 4; ++k)
                if (E.comp[k].lo <= E.comp[k].hi) body += strf(" [%.4g, %.4g]", E.comp[k].lo, E.comp[k].hi);
            body += "\n";
            if (!E.first_outlier.empty()) body += "      first outlier: " + E.first_outlier + "\n";
        }
    }
    r.report = strf("re-vertex-stats: converted vertex buffers decoded per element through the PC objects (Rw4VertexDescriptor D3DDECLTYPE, Rw4VertexBuffer, Rw4IndexBuffer)\n"
                    "  %llu buffers, %llu vertices, %zu layouts\n"
                    "  non-finite values: %llu\n"
                    "  FLOAT3 positions checked against the bounding box of their tRMeshData: %llu, outside (tolerance 0.01 + 0.1%%): %llu\n"
                    "  normal / tangent / binormal values (not blend shape deltas): %llu; length off 1 by more than 0.05: %llu; zero vectors: %llu\n"
                    "  float texture coordinates beyond +-256: %llu\n"
                    "  UBYTE4 blend weights not summing to 255 +-2: %llu\n"
                    "  index buffers checked against their vertex buffer: %llu (%llu indices), indices past the vertex count: %llu\n\n",
                    (unsigned long long)bufs, (unsigned long long)verts, stats.size(), (unsigned long long)nonfinite,
                    (unsigned long long)bbox_checked, (unsigned long long)bbox_out, (unsigned long long)dir_values, (unsigned long long)dir_out,
                    (unsigned long long)dir_zero, (unsigned long long)uv_out, (unsigned long long)w_out, (unsigned long long)ib_checked.load(),
                    (unsigned long long)ib_total.load(), (unsigned long long)ib_out_of_range.load());
    r.report += body;
    r.report += strf("failures: %llu\n", (unsigned long long)r.failures) + fail_text;
    return r;
}

// ------------------------------------------------------------------------------------ sample

TestResult re_sample(const std::string& root, const ReToolOptions& opt) {
    register_all_types();
    if (opt.out_dir.empty()) throw Error("sample needs --out <dir>");
    std::unique_ptr<DataSet> ds = DataSet::scan(root);
    struct Cand {
        size_t blob;
        uint32_t object;
        std::string cls;
    };
    std::mutex m;
    std::vector<Cand> cands;
    WalkOptions wo;
    wo.threads = opt.threads;
    wo.progress = opt.progress;
    wo.stage = "re-sample scan";
    ds->for_each(wo, [&](const Blob& blob, unsigned) {
        if (!blob.is_arena || !blob.error.empty()) return;
        std::vector<Cand> local;
        try {
            Arena a = Arena::parse(blob.data.data(), blob.data.size());
            ArenaSwap sw(a, a.target->endian);
            for (const ArenaObject& ob : a.objects) {
                if (ob.type_id != kTypeTexture) continue;
                const XenosTexture t = texture_of(sw.object(ob.index));
                const char* aspect = t.width == t.height ? "square" : t.width > t.height ? "wide" : "tall";
                local.push_back({blob.info->index, ob.index,
                                 strf("%s|%s|fmt%u|mips%u|%s|%s", kTypeNames[t.rw4_type()], t.tiled ? "tiled" : "linear", t.gpu_format,
                                      t.levels, aspect, std::min(t.width, t.height) <= 16 ? "small" : "large")});
            }
        } catch (const std::exception&) {
        }
        std::lock_guard<std::mutex> g(m);
        cands.insert(cands.end(), local.begin(), local.end());
    });
    std::sort(cands.begin(), cands.end(), [](const Cand& a, const Cand& b) { return a.blob != b.blob ? a.blob < b.blob : a.object < b.object; });
    // per class: `sample` textures spread evenly over the class; plus every (N / 64)-th overall
    const unsigned per_class = opt.sample ? opt.sample : 4;
    std::map<std::string, std::vector<size_t>> by_class;
    for (size_t i = 0; i < cands.size(); ++i) by_class[cands[i].cls].push_back(i);
    std::vector<uint8_t> pick(cands.size(), 0);
    for (const auto& kv : by_class) {
        const std::vector<size_t>& v = kv.second;
        const size_t n = std::min<size_t>(per_class, v.size());
        for (size_t k = 0; k < n; ++k) pick[v[k * v.size() / n]] = 1;
    }
    for (size_t k = 0; k < 64 && !cands.empty(); ++k) pick[(k * cands.size() / 64 + cands.size() / 128) % cands.size()] = 1;

    make_dirs(opt.out_dir);
    std::string manifest = "index\tclass\tpath\tobject\tdescription\n";
    uint64_t written = 0, failed = 0;
    for (size_t i = 0; i < cands.size(); ++i) {
        if (!pick[i]) continue;
        const Cand& cd = cands[i];
        Blob blob = ds->load(ds->blobs[cd.blob], true);
        try {
            Arena a = Arena::parse(blob.data.data(), blob.data.size());
            const std::vector<uint8_t> header = a.objects[cd.object].data;
            uint32_t f[6];
            for (int k = 0; k < 6; ++k) f[k] = be32(header.data() + 0x1C + 4 * k);
            const XenosTexture t = XenosTexture::decode(f);
            const std::vector<uint8_t> xpix = a.objects[t.base_id].data;
            // the converter proper: swap layer, PC layout, written and read back
            ArenaSwap fwd(a, a.target->endian);
            fwd.run(false);
            a.target = &target_w32();
            renderengine_to_pc(a);
            renderengine_remap_to_pc(a);
            std::vector<uint8_t> out = a.write(renderengine_pc_target());
            Arena b = Arena::parse(out.data(), out.size());
            const std::string stem = path_join(opt.out_dir, strf("%04llu", (unsigned long long)written));
            write_file(stem + ".pctex", b.objects[cd.object].data);     // Rw4Texture (52 bytes, little-endian)
            write_file(stem + ".pcdata", b.objects[t.base_id].data);   // raw texture data
            write_file(stem + ".xtex", header);
            write_file(stem + ".xpix", xpix);
            manifest += strf("%04llu\t%s\t%s\t%u\t%s\n", (unsigned long long)written, cd.cls.c_str(), blob.path.c_str(), cd.object,
                             t.describe().c_str());
            ++written;
        } catch (const std::exception& e) {
            ++failed;
            manifest += strf("FAIL\t%s\t%s\t%u\t%s\n", cd.cls.c_str(), blob.path.c_str(), cd.object, e.what());
        }
    }
    write_text(path_join(opt.out_dir, "manifest.tsv"), manifest);
    TestResult r;
    r.failures = failed;
    r.report = strf("re-sample: %zu textures in %zu classes; wrote %llu samples (Rw4Texture + texture data + Xbox header + Xbox pixel block) to %s; failed %llu\n",
                    cands.size(), by_class.size(), (unsigned long long)written, opt.out_dir.c_str(), (unsigned long long)failed);
    return r;
}

} // namespace sk8
