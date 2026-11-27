#include "sk8conv/typedesc.h"

#include <algorithm>
#include <map>
#include <mutex>

namespace sk8 {

unsigned field_width(FieldKind k) {
    switch (k) {
    case FieldKind::U8:
    case FieldKind::Bytes: return 1;
    case FieldKind::U16: return 2;
    case FieldKind::U32:
    case FieldKind::F32:
    case FieldKind::ObjectId:
    case FieldKind::OffsetObject:
    case FieldKind::OffsetArena:
    case FieldKind::PointerSlot: return 4;
    case FieldKind::U64:
    case FieldKind::F64: return 8;
    case FieldKind::Struct: return 0;
    }
    return 0;
}

bool field_is_pointer(FieldKind k) {
    return k == FieldKind::ObjectId || k == FieldKind::OffsetObject || k == FieldKind::OffsetArena ||
           k == FieldKind::PointerSlot;
}

// ------------------------------------------------------------------ registry

namespace {
std::map<uint32_t, TypeDesc>& registry() {
    static std::map<uint32_t, TypeDesc> r;
    return r;
}
std::once_flag g_once;
} // namespace

void register_type(const TypeDesc& t) {
    auto& r = registry();
    if (r.count(t.type_id))
        throw Error(strf("type 0x%08X (%s) registered twice", t.type_id, t.name));
    if (t.cls == TypeClass::Described && !t.root)
        throw Error(strf("type 0x%08X (%s) is Described but has no StructDesc", t.type_id, t.name));
    r[t.type_id] = t;
}

void register_all_types() {
    std::call_once(g_once, [] {
        register_types_core();
        register_types_simple();
        register_types_renderengine();
        register_types_collision();
        register_types_pegasus();
        // Other lanes: add register_types_<lane>() here (renderengine, collision, pegasus, ...).
    });
}

const TypeDesc* find_type(uint32_t type_id) {
    register_all_types();
    auto& r = registry();
    auto it = r.find(type_id);
    return it == r.end() ? nullptr : &it->second;
}

std::vector<const TypeDesc*> all_types() {
    register_all_types();
    std::vector<const TypeDesc*> v;
    for (auto& kv : registry()) v.push_back(&kv.second);
    return v;
}

const char* type_class_name(TypeClass c) {
    switch (c) {
    case TypeClass::Described: return "described";
    case TypeClass::NoData: return "no-data";
    case TypeClass::Container: return "container";
    case TypeClass::OwnerDriven: return "owner-driven";
    }
    return "?";
}

const char* type_status(uint32_t type_id) {
    const TypeDesc* t = find_type(type_id);
    return t ? type_class_name(t->cls) : "UNDESCRIBED";
}

// ------------------------------------------------------------------ SwapContext

namespace {
const uint8_t kStart = 0x80, kOpaque = 0x40;
}

SwapContext::SwapContext(uint8_t* data, size_t size, Endian from, ArenaSwap* arena, uint32_t object_index)
    : p_(data), size_(size), from_(from), arena_(arena), index_(object_index), mark_(size, 0) {}

void SwapContext::need(uint32_t off, uint64_t n, const char* what) const {
    if (off > size_ || n > size_ - off)
        throw Error(strf("%s: 0x%llX bytes at 0x%X run past the object end 0x%zX", what, (unsigned long long)n, off, size_));
}

uint8_t SwapContext::r8(uint32_t off) const {
    need(off, 1, "read");
    return p_[off];
}

uint16_t SwapContext::r16(uint32_t off) const {
    need(off, 2, "read");
    return ((mark_[off] & 0x0F) ? from_.other() : from_).r16(p_ + off);
}

uint32_t SwapContext::r32(uint32_t off) const {
    need(off, 4, "read");
    return ((mark_[off] & 0x0F) ? from_.other() : from_).r32(p_ + off);
}

void SwapContext::swap(uint32_t off, unsigned width, uint64_t count) {
    if (!count) return;
    if (width == 1) {
        claim(off, count);
        return;
    }
    need(off, count * width, "swap");
    // an identical earlier claim (two references to one array) is fine and must not swap twice
    uint8_t* m = mark_.data() + off;
    const size_t n = size_t(count * width);
    bool all_free = true, all_same = true;
    for (size_t i = 0; i < n; ++i) {
        uint8_t want = uint8_t(width | (i % width == 0 ? kStart : 0));
        if (m[i]) all_free = false;
        if (m[i] != want) all_same = false;
    }
    if (all_same) return;
    if (!all_free)
        throw Error(strf("conflicting descriptions: 0x%zX bytes at 0x%X are claimed twice with different layouts", n, off));
    for (uint64_t k = 0; k < count; ++k) swap_bytes(p_ + off + k * width, width);
    for (size_t i = 0; i < n; ++i) m[i] = uint8_t(width | (i % width == 0 ? kStart : 0));
    swapped_ += n;
}

void SwapContext::claim(uint32_t off, uint64_t n) {
    if (!n) return;
    need(off, n, "claim");
    uint8_t* m = mark_.data() + off;
    for (size_t i = 0; i < size_t(n); ++i) {
        if (m[i] && m[i] != kOpaque)
            throw Error(strf("conflicting descriptions: byte 0x%zX is both opaque and swapped", size_t(off) + i));
        m[i] = kOpaque;
    }
}

void SwapContext::arena_pointer(uint32_t off) {
    swap(off, 4, 1);
    if (arena_) arena_->arena().objects[index_].note_arena_pointer(off, from_.other().big);
}

void SwapContext::apply_field_array(FieldKind kind, const StructDesc* sub, uint32_t off, uint64_t count) {
    if (!count) return;
    if (kind == FieldKind::Struct) {
        if (!sub) throw Error("Struct field without a StructDesc");
        apply(*sub, off, count);
    } else if (kind == FieldKind::Bytes || kind == FieldKind::U8) {
        claim(off, count);
    } else {
        swap(off, field_width(kind), count);
    }
}

void SwapContext::apply(const StructDesc& d, uint32_t off, uint64_t count) {
    auto resolve = [&](const Count& c, uint32_t base, FieldKind kind, const StructDesc* sub, uint32_t at) -> uint64_t {
        if (c.to_end) {
            uint32_t w = kind == FieldKind::Struct ? (sub ? sub->size : 0) : field_width(kind);
            if (!w) throw Error(strf("%s: to_end count on an element of unknown size", d.name));
            return at <= size_ ? (size_ - at) / w : 0;
        }
        if (!c.field) return c.fixed;
        for (uint32_t i = 0; i < d.num_fields; ++i) {
            const FieldDesc& f = d.fields[i];
            if (strcmp(f.name, c.field) != 0) continue;
            switch (field_width(f.kind)) {
            case 1: return r8(base + f.offset);
            case 2: return r16(base + f.offset);
            case 4: return r32(base + f.offset);
            default: throw Error(strf("%s.%s: count field must be 8, 16 or 32 bits", d.name, f.name));
            }
        }
        throw Error(strf("%s: count field '%s' not found", d.name, c.field));
    };

    if (count > 1 && d.size == 0) throw Error(strf("%s: array of a struct without a size", d.name));
    need(off, count * d.size, d.name);
    for (uint64_t inst = 0; inst < count; ++inst) {
        const uint32_t base = off + uint32_t(inst * d.size);
        try {
            for (uint32_t i = 0; i < d.num_fields; ++i) {
                const FieldDesc& f = d.fields[i];
                const uint32_t at = base + f.offset;
                const uint64_t n = resolve(f.count, base, f.kind, f.sub, at);
                apply_field_array(f.kind, f.sub, at, n);
                if (f.kind == FieldKind::OffsetArena)
                    for (uint64_t k = 0; k < n; ++k) arena_pointer(at + uint32_t(k * 4));
            }
            // follow object- / arena-relative pointers to the arrays they own
            for (uint32_t i = 0; i < d.num_fields; ++i) {
                const FieldDesc& f = d.fields[i];
                if (f.kind != FieldKind::OffsetObject && f.kind != FieldKind::OffsetArena) continue;
                if (f.target_kind == FieldKind::Bytes && !f.target_count.field && !f.target_count.to_end &&
                    f.target_count.fixed == 0)
                    continue;     // not followed
                uint32_t ptr = r32(base + f.offset);
                if (!ptr) continue;
                if (f.kind == FieldKind::OffsetObject) {
                    uint64_t n = resolve(f.target_count, base, f.target_kind, f.target_sub, ptr);
                    apply_field_array(f.target_kind, f.target_sub, ptr, n);
                } else {
                    if (!arena_) throw Error(strf("%s.%s: arena-relative pointer outside an arena", d.name, f.name));
                    // main-memory objects only: the offset is from the arena start
                    Arena& a = arena_->arena();
                    bool found = false;
                    for (const ArenaObject& ob : a.objects) {
                        if (ob.resource != 0 || !ob.in_file || ptr < ob.offset || ptr >= ob.offset + ob.size) continue;
                        SwapContext& c = arena_->object(ob.index);
                        uint32_t rel = ptr - ob.offset;
                        uint64_t n = f.target_count.to_end
                                         ? (ob.size - rel) / std::max(1u, f.target_kind == FieldKind::Struct
                                                                              ? f.target_sub->size
                                                                              : field_width(f.target_kind))
                                         : resolve(f.target_count, base, f.target_kind, f.target_sub, rel);
                        c.apply_field_array(f.target_kind, f.target_sub, rel, n);
                        found = true;
                        break;
                    }
                    if (!found)
                        throw Error(strf("%s.%s: arena offset 0x%X is not inside any main-memory object", d.name, f.name, ptr));
                }
            }
            if (d.custom) d.custom(*this, base);
        } catch (const Error& e) {
            std::string m = e.what();
            if (m.compare(0, strlen(d.name), d.name) == 0) throw;
            throw Error(std::string(d.name) + ": " + m);
        }
    }
}

void SwapContext::unclaimed(uint64_t* zero_bytes, uint64_t* nonzero_bytes, uint32_t* first_nonzero) const {
    uint64_t z = 0, nz = 0;
    uint32_t first = 0xFFFFFFFFu;
    for (size_t i = 0; i < size_; ++i) {
        if (mark_[i]) continue;
        if (p_[i]) {
            if (!nz) first = uint32_t(i);
            ++nz;
        } else {
            ++z;
        }
    }
    if (zero_bytes) *zero_bytes = z;
    if (nonzero_bytes) *nonzero_bytes = nz;
    if (first_nonzero) *first_nonzero = first;
}

// ------------------------------------------------------------------ ArenaSwap

ArenaSwap::ArenaSwap(Arena& arena, Endian from) : arena_(arena), from_(from) {
    register_all_types();
    ctx_.resize(arena.objects.size());
}

SwapContext& ArenaSwap::object(uint32_t index) {
    if (index >= ctx_.size()) throw Error(strf("object index %u out of range", index));
    if (!ctx_[index]) {
        ArenaObject& ob = arena_.objects[index];
        ctx_[index].reset(new SwapContext(ob.data.data(), ob.data.size(), from_, this, index));
    }
    return *ctx_[index];
}

bool ArenaSwap::resolve(uint32_t object_id, uint32_t* index, uint32_t* offset) const {
    uint32_t section = object_id >> kObjectIndexBits, idx = object_id & ((1u << kObjectIndexBits) - 1);
    if (section == 0 && idx < arena_.objects.size()) {
        *index = idx;
        *offset = 0;
        return true;
    }
    if (section == 2 && idx < arena_.subrefs.size()) {
        uint32_t parent = arena_.subrefs[idx].object_id;
        if ((parent >> kObjectIndexBits) != 0 || parent >= arena_.objects.size()) return false;
        *index = parent;
        *offset = arena_.subrefs[idx].offset;
        return true;
    }
    return false;
}

void ArenaSwap::issue(uint32_t type_id, const std::string& what) {
    for (TypeIssue& i : issues_) {
        if (i.type_id == type_id && i.what == what) {
            ++i.objects;
            return;
        }
    }
    TypeIssue i;
    i.type_id = type_id;
    i.objects = 1;
    i.what = what;
    issues_.push_back(std::move(i));
}

void ArenaSwap::run(bool strict) {
    std::vector<uint8_t> described(arena_.objects.size(), 0);
    for (ArenaObject& ob : arena_.objects) {
        if (!ob.in_file) {
            issue(ob.type_id, "object lies outside the file (definition arena)");
            continue;
        }
        const TypeDesc* td = find_type(ob.type_id);
        if (!td) {
            if (strict) issue(ob.type_id, "no field description for this type");
            continue;
        }
        switch (td->cls) {
        case TypeClass::NoData:
            for (uint8_t b : ob.data) {
                if (b) {
                    issue(ob.type_id, "object of a no-data type has non-zero bytes");
                    break;
                }
            }
            break;
        case TypeClass::Container:
            issue(ob.type_id, "container type used as a dictionary object");
            break;
        case TypeClass::OwnerDriven:
            break;
        case TypeClass::Described:
            described[ob.index] = 1;
            try {
                object(ob.index).apply(*td->root, 0, 1);
            } catch (const std::exception& e) {
                // strip per-object numbers so equal problems group together
                issue(ob.type_id, e.what());
            }
            break;
        }
    }
    for (ArenaObject& ob : arena_.objects) {
        if (!ob.in_file) continue;
        const TypeDesc* td = find_type(ob.type_id);
        if (!td) continue;
        if (td->cls == TypeClass::Described) {
            uint64_t nz = 0;
            uint32_t first = 0;
            object(ob.index).unclaimed(nullptr, &nz, &first);
            if (nz) issue(ob.type_id, "description leaves non-zero bytes unclaimed");
            Stat* s = nullptr;
            for (Stat& x : stats_)
                if (x.type_id == ob.type_id) s = &x;
            if (!s) {
                stats_.push_back({ob.type_id, 0, 0});
                s = &stats_.back();
            }
            ++s->objects;
            s->bytes += ob.data.size();
        } else if (td->cls == TypeClass::OwnerDriven && strict) {
            uint64_t nz = 0;
            if (ctx_[ob.index]) {
                ctx_[ob.index]->unclaimed(nullptr, &nz, nullptr);
            } else {
                for (uint8_t b : ob.data) nz += b != 0;
            }
            if (nz) issue(ob.type_id, "owner-driven block has data that no described object claimed");
        }
    }
}

std::string ArenaSwap::issues_text() const {
    std::string s;
    for (const TypeIssue& i : issues_)
        s += strf("type 0x%08X (%s) x%u: %s; ", i.type_id, rw_type_name(i.type_id), i.objects, i.what.c_str());
    return s;
}

} // namespace sk8
