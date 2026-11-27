#include "sk8conv/arena.h"

#include <algorithm>
#include <numeric>

namespace sk8 {

namespace {

const uint8_t kMagicPrefix[4] = {0x89, 'R', 'W', '4'};
const uint8_t kMagicSuffix[5] = {0x00, 0x0D, 0x0A, 0x1A, 0x0A};

// PC platform tag "w32": the tag of EA's own PC RW4 files per docs/survey_spore_reference.md 2.2
// (recollection of the Spore format, not verified against a file there). One place to change.
// Class count: kW32 keeps the five xbox2 classes; kW32r4 is the 4-class layout of the Spore PC
// build (Arena struct 0x98), reachable only through Arena::remap_resources.
const ArenaTarget kXb2 = {{'x', 'b', '2', 0}, kBig, 0x20, 4, 5, "xb2"};
const ArenaTarget kW32 = {{'w', '3', '2', 0}, kLittle, 0x20, 4, 5, "w32"};
const ArenaTarget kW32r4 = {{'w', '3', '2', 0}, kLittle, 0x20, 4, 4, "w32-4"};
// PS3 (docs/ps3_source.md): big-endian, 32-bit, 6 base resource classes (GPU data in class 5, type 0x10034).
// Input only: ps3_to_xb2 (renderengine.h) turns a parsed PS3 arena into the Xbox model first.
const ArenaTarget kPs3 = {{'p', 's', '3', 0}, kBig, 0x20, 4, 6, "ps3"};
const ResourceRemap kXb2To4 = {{0, 1, 1, 2, 3, 0, 0, 0}};

uint32_t header_size(const ArenaTarget& t) { return 0x44 + t.num_resources * 20 + 4; }

// Smallest power of two alignment (2..65536) that turns `end` into `size`; 0 if none does.
uint32_t pad_alignment(uint32_t end, uint32_t size) {
    for (uint32_t k = 2; k <= (1u << 16); k <<= 1)
        if (align_up(end, k) == size) return k;
    return 0;
}

bool any_nonzero(const uint8_t* p, size_t n) {
    for (size_t i = 0; i < n; ++i)
        if (p[i]) return true;
    return false;
}

} // namespace

const ArenaTarget& target_xb2() { return kXb2; }
const ArenaTarget& target_w32() { return kW32; }
const ArenaTarget& target_w32_4() { return kW32r4; }
const ArenaTarget& target_ps3() { return kPs3; }
const ResourceRemap& remap_xb2_to_4() { return kXb2To4; }

bool is_arena(const uint8_t* p, size_t n) {
    return n >= 28 && memcmp(p, kMagicPrefix, 4) == 0 && memcmp(p + 7, kMagicSuffix, 5) == 0;
}

const ArenaTarget* target_of(const uint8_t* p, size_t n) {
    if (!is_arena(p, n)) return nullptr;
    for (const ArenaTarget* t : {&kXb2, &kW32, &kW32r4, &kPs3}) {
        if (memcmp(p + 4, t->tag, 3) != 0 || p[12] != (t->endian.big ? 1 : 0) || p[13] != t->pointer_bits ||
            p[14] != t->pointer_align)
            continue;
        // the section manifest directly follows the Arena struct, whose size gives the class count
        if (n >= 0x38 && t->endian.r32(p + 0x34) == header_size(*t)) return t;
    }
    return nullptr;
}

unsigned Arena::resource_of(uint32_t type_id) const {
    if (is_base_resource_type(type_id)) {
        unsigned r = type_id - kTypeBaseResourceStart + 1;
        return r < target->num_resources ? r : 0;
    }
    return 0;
}

Arena Arena::parse(const uint8_t* data, size_t n) {
    if (!is_arena(data, n)) throw Error("not an RW4 arena");
    const ArenaTarget* t = target_of(data, n);
    if (!t)
        throw Error(strf("unsupported RW4 arena flavour: tag '%c%c%c' bigEndian=%u pointerBits=%u pointerAlign=%u",
                         data[4], data[5], data[6], data[12], data[13], data[14]));
    Arena a;
    a.target = t;
    a.file_size = uint32_t(n);
    const unsigned N = t->num_resources;
    const uint32_t hsize = header_size(*t);
    Bytes b(data, n, t->endian);
    b.need(0, hsize);
    memcpy(a.major.data(), data + 0x10, 4);
    memcpy(a.minor.data(), data + 0x14, 4);
    a.build_no = b.u32(0x18);
    a.id = b.u32(0x1C);
    a.num_entries = b.u32(0x20);
    a.num_used = b.u32(0x24);
    a.alignment = b.u32(0x28);
    a.virt = b.u32(0x2C);
    a.dict_offset = b.u32(0x30);
    a.sections_offset = b.u32(0x34);
    a.base = b.u32(0x38);
    a.unfix_context = b.u32(0x3C);
    a.fix_context = b.u32(0x40);
    size_t o = 0x44;
    for (unsigned i = 0; i < N; ++i, o += 8) {
        a.res_size[i] = b.u32(o);
        a.res_align[i] = b.u32(o + 4);
    }
    for (unsigned i = 0; i < N; ++i, o += 8) {
        a.res_used_size[i] = b.u32(o);
        a.res_used_align[i] = b.u32(o + 4);
    }
    for (unsigned i = 0; i < N; ++i, o += 4) a.res_ptr[i] = b.u32(o);
    a.arena_group = b.u32(o);

    // resources are concatenated in the file
    uint64_t res_start[kMaxResources] = {};
    uint64_t pos = 0;
    for (unsigned i = 0; i < N; ++i) {
        res_start[i] = pos;
        pos += a.res_size[i];
    }
    if (pos > n)
        throw Error(strf("arena resources need 0x%llX bytes, file has 0x%zX", (unsigned long long)pos, n));
    a.file_tail.assign(data + pos, data + n);
    Bytes r0(data, a.res_size[0], t->endian);

    // ---- sections
    const uint32_t m = a.sections_offset;
    if (r0.u32(m) != kTypeSectionManifest) throw Error("section manifest missing");
    uint32_t count = r0.u32(m + 4), dict_rel = r0.u32(m + 8);
    bool seen[5] = {};
    uint32_t atoms_end = 0;
    for (uint32_t i = 0; i < count; ++i) {
        uint32_t so = m + r0.u32(m + dict_rel + i * 4);
        uint32_t type = r0.u32(so);
        switch (type) {
        case kTypeSectionTypes: {
            uint32_t num = r0.u32(so + 4), drel = r0.u32(so + 8);
            a.types.resize(num);
            for (uint32_t k = 0; k < num; ++k) a.types[k] = r0.u32(so + drel + k * 4);
            seen[1] = true;
            break;
        }
        case kTypeSectionExternalArenas: {
            uint32_t num = r0.u32(so + 4), drel = r0.u32(so + 8);
            if (drel != 0x18) throw Error("ExternalArenas section: unexpected dictionary offset");
            for (int k = 0; k < 3; ++k) a.ext_reserved[k] = r0.u32(so + 12 + k * 4);
            a.ext_arenas.resize(num);
            for (uint32_t k = 0; k < num; ++k) a.ext_arenas[k] = r0.u32(so + drel + k * 4);
            seen[2] = true;
            break;
        }
        case kTypeSectionSubreferences: {
            a.subref_num_entries = r0.u32(so + 4);
            a.subref_after_refix[0] = r0.u32(so + 8);
            a.subref_after_refix[1] = r0.u32(so + 12);
            a.subref_dict_offset = r0.u32(so + 16);
            a.subref_records_offset = r0.u32(so + 20);
            uint32_t used = r0.u32(so + 24);
            a.subrefs.resize(used);
            a.subref_dict.resize(used);
            for (uint32_t k = 0; k < used; ++k) {
                a.subrefs[k].object_id = r0.u32(a.subref_records_offset + k * 8);
                a.subrefs[k].offset = r0.u32(a.subref_records_offset + k * 8 + 4);
                for (int w = 0; w < 6; ++w)
                    a.subref_dict[k][w] = r0.u32(a.subref_dict_offset + k * kDictEntrySize + w * 4);
            }
            seen[3] = true;
            break;
        }
        case kTypeSectionAtoms:
            a.atoms_num_entries = r0.u32(so + 4);
            a.atom_table = r0.u32(so + 8);
            atoms_end = so + 12;
            seen[4] = true;
            break;
        default:
            throw Error(strf("unknown arena section type 0x%08X", type));
        }
    }
    if (count != 4 || !seen[1] || !seen[2] || !seen[3] || !seen[4])
        throw Error("arena does not have the four standard sections");

    // ---- dictionary
    a.objects.resize(a.num_used);
    for (uint32_t i = 0; i < a.num_used; ++i) {
        uint32_t e = a.dict_offset + i * kDictEntrySize;
        ArenaObject& ob = a.objects[i];
        ob.index = i;
        ob.offset = r0.u32(e);
        ob.reloc = r0.u32(e + 4);
        ob.size = r0.u32(e + 8);
        ob.align = r0.u32(e + 12);
        ob.type_index = r0.u32(e + 16);
        ob.type_id = r0.u32(e + 20);
        ob.resource = ob.order_class = a.resource_of(ob.type_id);
        if (uint64_t(ob.offset) + ob.size <= a.res_size[ob.resource]) {
            const uint8_t* p = data + res_start[ob.resource] + ob.offset;
            ob.data.assign(p, p + ob.size);
        } else {
            ob.in_file = false;       // allocated by the loader past the end of the resource
            a.definition_arena = true;
        }
    }

    // ---- layout details: tails, explicit gaps, end padding
    for (unsigned r = 0; r < N; ++r) {
        std::vector<uint32_t> idx;
        for (const ArenaObject& ob : a.objects)
            if (ob.resource == r && ob.in_file) idx.push_back(ob.index);
        std::stable_sort(idx.begin(), idx.end(),
                         [&](uint32_t x, uint32_t y) { return a.objects[x].offset < a.objects[y].offset; });
        const uint8_t* res = data + res_start[r];
        for (size_t k = 0; k + 1 < idx.size(); ++k) {
            ArenaObject& x = a.objects[idx[k]];
            const ArenaObject& y = a.objects[idx[k + 1]];
            uint32_t xe = x.offset + x.size;
            if (y.offset < xe)
                throw Error(strf("objects #%u and #%u overlap in resource %u", x.index, y.index, r));
            if (any_nonzero(res + xe, y.offset - xe)) x.tail.assign(res + xe, res + y.offset);
        }
        uint32_t prev_end = r == 0 ? atoms_end : 0;
        for (uint32_t i : idx) {
            ArenaObject& ob = a.objects[i];
            if (ob.offset < prev_end)
                throw Error(strf("object #%u overlaps the arena header or sections", ob.index));
            if (ob.offset != align_up(prev_end, ob.align)) ob.gap = int64_t(ob.offset) - prev_end;
            prev_end = ob.offset + ob.size + uint32_t(ob.tail.size());
        }
        uint32_t end = prev_end;
        if (r == 0) {
            // objects, dictionary, subreference records, subreference dictionary
            uint32_t dict_end = a.dict_offset + a.num_used * kDictEntrySize;
            if (a.dict_offset != align_up(end, 4) || a.subref_records_offset != dict_end ||
                a.subref_dict_offset != dict_end + uint32_t(a.subrefs.size()) * 8)
                throw Error("arena dictionary / subreference tables are not in the standard order");
            end = a.subref_dict_offset + uint32_t(a.subrefs.size()) * kDictEntrySize;
        }
        if (end > a.res_size[r]) throw Error(strf("resource %u is smaller than its contents", r));
        uint32_t pad = a.res_size[r] - end;
        if (pad) {
            if (r == 0 && any_nonzero(res + end, pad)) {
                a.res0_tail.assign(res + end, res + end + pad);
            } else if (any_nonzero(res + end, pad)) {
                throw Error(strf("resource %u has data after its last object", r));
            } else {
                a.res_end_align[r] = pad_alignment(end, a.res_size[r]);
                if (!a.res_end_align[r]) a.res_end_pad[r] = pad;
            }
        }
    }
    return a;
}

void ArenaObject::note_arena_pointer(uint32_t at, bool big) {
    for (ArenaPointer& p : arena_ptrs) {
        if (p.at == at) {
            p.big = big;
            return;
        }
    }
    ArenaPointer p;
    p.at = at;
    p.big = big;
    arena_ptrs.push_back(p);
}

uint32_t Arena::add_object(uint32_t type_id, std::vector<uint8_t> data, uint32_t align) {
    ArenaObject ob;
    ob.index = uint32_t(objects.size());
    ob.type_id = type_id;
    auto it = std::find(types.begin(), types.end(), type_id);
    if (it == types.end()) {
        types.push_back(type_id);
        it = types.end() - 1;
    }
    ob.type_index = uint32_t(it - types.begin());
    ob.align = align;
    ob.resource = ob.order_class = resource_of(type_id);
    ob.size = uint32_t(data.size());
    ob.data = std::move(data);
    ob.offset = 0xFFFFFFFFu;     // sorts after every existing object
    objects.push_back(std::move(ob));
    return objects.back().index;
}

std::vector<uint8_t> Arena::write(const ArenaTarget& t) {
    if (t.pointer_bits != target->pointer_bits)
        throw Error("Arena::write: pointer size changes are not implemented (RW4w64)");
    if (t.num_resources != target->num_resources)
        throw Error("Arena::write: the target has a different base resource class count; call remap_resources first");
    if (definition_arena) throw Error("Arena::write: definition arenas (objects past the end of a resource) are not modelled");
    const unsigned N = t.num_resources;
    const uint32_t hsize = header_size(t);
    const uint32_t count = uint32_t(objects.size());

    Writer w0(t.endian);
    w0.zeros(hsize);
    // section manifest + sections, always in the standard packed order
    const uint32_t types_rel = 28;
    const uint32_t ext_rel = types_rel + 12 + 4 * uint32_t(types.size());
    const uint32_t sub_rel = ext_rel + 0x18 + 4 * uint32_t(ext_arenas.size());
    const uint32_t atom_rel = sub_rel + 28;
    w0.u32(kTypeSectionManifest); w0.u32(4); w0.u32(12);
    w0.u32(types_rel); w0.u32(ext_rel); w0.u32(sub_rel); w0.u32(atom_rel);
    w0.u32(kTypeSectionTypes); w0.u32(uint32_t(types.size())); w0.u32(12);
    for (uint32_t id_ : types) w0.u32(id_);
    w0.u32(kTypeSectionExternalArenas); w0.u32(uint32_t(ext_arenas.size())); w0.u32(0x18);
    for (uint32_t r : ext_reserved) w0.u32(r);
    for (uint32_t x : ext_arenas) w0.u32(x);
    const size_t sub_at = w0.size();
    w0.zeros(28);
    w0.u32(kTypeSectionAtoms); w0.u32(atoms_num_entries); w0.u32(atom_table);

    // lay the objects out, per resource, in their original order
    std::vector<Writer> res;
    for (unsigned r = 0; r < N; ++r) res.emplace_back(t.endian);
    res[0].buf = std::move(w0.buf);
    std::vector<uint32_t> order(count);
    std::iota(order.begin(), order.end(), 0u);
    std::stable_sort(order.begin(), order.end(), [&](uint32_t x, uint32_t y) {
        const ArenaObject &a = objects[x], &b = objects[y];
        return a.order_class != b.order_class ? a.order_class < b.order_class : a.offset < b.offset;
    });
    std::vector<uint32_t> old_size(count, 0);     // sizes the current offsets belong to
    for (const ArenaObject& ob : objects) old_size[ob.index] = ob.size;
    for (uint32_t i : order) {
        ArenaObject& ob = objects[i];
        ob.size = uint32_t(ob.data.size());
        auto ti = std::find(types.begin(), types.end(), ob.type_id);
        if (ti == types.end()) throw Error(strf("object #%u: type 0x%08X is not in the Types section", i, ob.type_id));
        if (ob.type_index >= types.size() || types[ob.type_index] != ob.type_id) ob.type_index = uint32_t(ti - types.begin());
        ob.resource = resource_of(ob.type_id);
    }
    // new positions first: arena-relative pointers inside objects are re-targeted before any
    // object is emitted
    std::vector<uint32_t> new_off(count, 0);
    {
        uint32_t cur[kMaxResources] = {};
        cur[0] = uint32_t(res[0].size());
        for (uint32_t i : order) {
            const ArenaObject& ob = objects[i];
            uint32_t at = cur[ob.resource];
            uint32_t posn = align_up(at, ob.align);
            if (ob.gap >= 0) {
                // an original gap that did not follow the alignment rule is kept; if the object was
                // aligned before and earlier size changes broke that, it is aligned again
                posn = at + uint32_t(ob.gap);
                if (ob.align > 1 && ob.offset % ob.align == 0) posn = align_up(posn, ob.align);
            }
            new_off[i] = posn;
            cur[ob.resource] = posn + uint32_t(ob.data.size() + ob.tail.size());
        }
    }
    for (ArenaObject& ob : objects) {
        if (ob.arena_ptrs.empty()) continue;
        if (ob.resource != 0) throw Error(strf("object #%u: arena-relative pointers outside main memory", ob.index));
        for (const ArenaObject::ArenaPointer& ap : ob.arena_ptrs) {
            if (uint64_t(ap.at) + 4 > ob.data.size())
                throw Error(strf("object #%u: arena pointer slot 0x%X is outside the object", ob.index, ap.at));
            const Endian pe(ap.big);
            const uint32_t v = pe.r32(&ob.data[ap.at]);
            if (!v) continue;
            // the object the old offset pointed into (its own block first: the usual case); a
            // pointer to the end of a block (an empty array) stays attached to that block
            const ArenaObject* hit = nullptr;
            auto inside = [&](const ArenaObject& x, bool end_ok) {
                return x.resource == 0 && x.in_file && v >= x.offset &&
                       (v < x.offset + old_size[x.index] || (end_ok && v == x.offset + old_size[x.index]));
            };
            if (inside(ob, true)) hit = &ob;
            for (int pass = 0; pass < 2 && !hit; ++pass)
                for (const ArenaObject& x : objects)
                    if (inside(x, pass == 1)) {
                        hit = &x;
                        break;
                    }
            if (!hit)
                throw Error(strf("object #%u: arena pointer 0x%X (slot 0x%X) is not inside any main-memory object",
                                 ob.index, v, ap.at));
            pe.w32(&ob.data[ap.at], new_off[hit->index] + (v - hit->offset));
        }
    }
    for (uint32_t i : order) {
        ArenaObject& ob = objects[i];
        Writer& buf = res[ob.resource];
        buf.zeros(new_off[i] - uint32_t(buf.size()));
        ob.offset = new_off[i];
        buf.bytes(ob.data);
        buf.bytes(ob.tail);
    }

    Writer& r0 = res[0];
    r0.pad_to(4);
    const uint32_t dict_off = uint32_t(r0.size());
    for (const ArenaObject& ob : objects) {
        r0.u32(ob.offset); r0.u32(ob.reloc); r0.u32(ob.size); r0.u32(ob.align);
        r0.u32(ob.type_index); r0.u32(ob.type_id);
    }
    const uint32_t rec_off = uint32_t(r0.size());
    for (const SubrefRecord& s : subrefs) {
        r0.u32(s.object_id);
        r0.u32(s.offset);
    }
    const uint32_t sdict_off = uint32_t(r0.size());
    if (subref_dict.size() != subrefs.size()) subref_dict.assign(subrefs.size(), std::array<uint32_t, 6>{});
    for (const auto& e : subref_dict)
        for (uint32_t v : e) r0.u32(v);
    {
        uint32_t nsub = uint32_t(subrefs.size());
        if (subref_num_entries < nsub) subref_num_entries = nsub;
        uint8_t* p = &r0.buf[sub_at];
        const uint32_t words[7] = {kTypeSectionSubreferences, subref_num_entries, subref_after_refix[0],
                                   subref_after_refix[1], sdict_off, rec_off, nsub};
        for (int k = 0; k < 7; ++k) t.endian.w32(p + k * 4, words[k]);
    }
    if (!res0_tail.empty()) r0.bytes(res0_tail);
    for (unsigned r = 0; r < N; ++r) {
        if (r == 0 && !res0_tail.empty()) continue;
        if (res_end_align[r]) res[r].pad_to(res_end_align[r]);
        else res[r].zeros(res_end_pad[r]);
    }

    // header
    if (num_entries < count || num_used != count) num_entries = count;
    num_used = count;
    for (unsigned r = 0; r < N; ++r) {
        uint32_t len = uint32_t(res[r].size());
        // a "used" size that tracked the resource size keeps tracking it
        if (r && res_used_size[r] == res_size[r]) res_used_size[r] = len;
        res_size[r] = len;
    }
    dict_offset = dict_off;
    sections_offset = hsize;
    subref_dict_offset = sdict_off;
    subref_records_offset = rec_off;

    uint8_t* h = r0.buf.data();
    memcpy(h, kMagicPrefix, 4);
    memcpy(h + 4, t.tag, 3);
    memcpy(h + 7, kMagicSuffix, 5);
    h[12] = t.endian.big ? 1 : 0;
    h[13] = t.pointer_bits;
    h[14] = t.pointer_align;
    h[15] = 0;
    memcpy(h + 0x10, major.data(), 4);
    memcpy(h + 0x14, minor.data(), 4);
    const Endian e = t.endian;
    e.w32(h + 0x18, build_no);
    e.w32(h + 0x1C, id);
    e.w32(h + 0x20, num_entries);
    e.w32(h + 0x24, num_used);
    e.w32(h + 0x28, alignment);
    e.w32(h + 0x2C, virt);
    e.w32(h + 0x30, dict_offset);
    e.w32(h + 0x34, sections_offset);
    e.w32(h + 0x38, base);
    e.w32(h + 0x3C, unfix_context);
    e.w32(h + 0x40, fix_context);
    size_t o = 0x44;
    for (unsigned i = 0; i < N; ++i, o += 8) {
        e.w32(h + o, res_size[i]);
        e.w32(h + o + 4, res_align[i]);
    }
    for (unsigned i = 0; i < N; ++i, o += 8) {
        e.w32(h + o, res_used_size[i]);
        e.w32(h + o + 4, res_used_align[i]);
    }
    for (unsigned i = 0; i < N; ++i, o += 4) e.w32(h + o, res_ptr[i]);
    e.w32(h + o, arena_group);

    std::vector<uint8_t> out;
    size_t total = file_tail.size();
    for (unsigned r = 0; r < N; ++r) total += res[r].size();
    out.reserve(total);
    for (unsigned r = 0; r < N; ++r) out.insert(out.end(), res[r].buf.begin(), res[r].buf.end());
    out.insert(out.end(), file_tail.begin(), file_tail.end());
    target = &t;
    file_size = uint32_t(out.size());
    for (ArenaObject& ob : objects) ob.order_class = ob.resource;
    return out;
}

void remap_xb2_to_pc(Arena& a) {
    if (a.target->num_resources == target_pc().num_resources) return;
    if (a.target->num_resources != 5) throw Error(strf("remap_xb2_to_pc: %u base resource classes, expected 5", a.target->num_resources));
    for (unsigned r : {1u, 3u, 4u}) {
        if (a.res_size[r] || a.res_used_size[r])
            throw Error(strf("arena uses Xbox base resource class %u (size 0x%X, used 0x%X): no PC class for it", r, a.res_size[r],
                             a.res_used_size[r]));
        for (const ArenaObject& ob : a.objects)
            if (ob.resource == r) throw Error(strf("object #%u lives in Xbox base resource class %u: no PC class for it", ob.index, r));
    }
    a.remap_resources(target_pc(), remap_xb2_to_4());
}

void Arena::remap_resources(const ArenaTarget& t, const ResourceRemap& map) {
    const unsigned NS = target->num_resources, ND = t.num_resources;
    if (map.to[0] != 0) throw Error("remap_resources: main memory must stay class 0");
    uint32_t size[kMaxResources] = {}, align[kMaxResources] = {}, used_align[kMaxResources] = {};
    uint32_t end_align[kMaxResources] = {};
    for (unsigned d = 0; d < ND; ++d) align[d] = used_align[d] = 1;
    for (unsigned s = 0; s < NS; ++s) {
        unsigned d = map.to[s];
        if (d >= ND || (s && !d)) throw Error("remap_resources: bad class map");
        size[d] += res_size[s];      // provisional; write() recomputes the sizes of what is in the file
        align[d] = std::max(align[d], res_align[s]);
        used_align[d] = std::max(used_align[d], res_used_align[s]);
        end_align[d] = std::max(end_align[d], res_end_align[s]);
    }
    for (unsigned d = 0; d < kMaxResources; ++d) {
        res_size[d] = res_used_size[d] = d < ND ? size[d] : 0;
        res_align[d] = d < ND ? align[d] : 0;
        res_used_align[d] = d < ND ? used_align[d] : 0;
        res_end_align[d] = d < ND ? end_align[d] : 0;
        res_end_pad[d] = 0;
        res_ptr[d] = 0;
    }
    target = &t;
    for (ArenaObject& ob : objects) {
        if (!is_base_resource_type(ob.type_id)) continue;
        unsigned d = map.to[ob.resource];
        ob.type_id = kTypeBaseResourceStart + d - 1;
        ob.resource = d;                      // order_class keeps the source class: stable layout
    }
    // Types section: rename the base resource type ids, dropping duplicates
    std::vector<uint32_t> nt;
    for (uint32_t id_ : types) {
        if (is_base_resource_type(id_)) {
            unsigned s = id_ - kTypeBaseResourceStart + 1;
            if (s >= NS) throw Error("remap_resources: Types section names a class the source target lacks");
            id_ = kTypeBaseResourceStart + map.to[s] - 1;
        }
        if (std::find(nt.begin(), nt.end(), id_) == nt.end()) nt.push_back(id_);
    }
    types = std::move(nt);
    for (ArenaObject& ob : objects)
        ob.type_index = uint32_t(std::find(types.begin(), types.end(), ob.type_id) - types.begin());
}

} // namespace sk8
