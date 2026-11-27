// mods/offboard/convert/graph_build.cpp - OffBoard part "graph" (order 30): the merged Skate 1 state graphs and the
// camera shot Lua. C++ port of `graph_convert.py --mod` (with graph_source.py, graph_mod.py, graph_names.py and the
// build-relevant parts of graph_verify.py / graph_camera_shots.py); the algorithm and its traps are in
// mods/offboard/tools/data/README.md "Graph build (session 30)". Notes: README_graph.md.
//
// Outputs (state.files): data/state/MotionGraph_OnBoard.xml, data/state/ActionGraph_OnBoard.xml,
// data/script/camera/Default_cameragraph.xml, data/script/camera/Default_definitions.lua.
// Diagnostics (ctx.scratch/graph/): merge_log.tsv (same rows as the Python's).
#include "offboard/convert/graph_xml.h"
#include "offboard/convert/offboard_convert.h"
#include "sk8mods/convert/s3camera_shots.h"
#include "sk8mods/convert/s3vault.h"

#include "sk8conv/big.h"
#include "sk8conv/endian.h"
#include "sk8conv/io.h"
#include "sk8conv/refpack.h"

#include <algorithm>
#include <chrono>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <set>
#include <tuple>

namespace offboard_conv {
namespace {

using namespace graph;
using Attrs = std::vector<std::pair<std::string, std::string>>;

// Code-derived table tables/graph_skate1_factories.tsv, embedded at configure time by graph.cmake.
const char* const kSkate1FactoriesTsv =
#include "offboard_graph_skate1_factories.inc"
    ;
// tables/attrib_names_used.txt (the vault names graph_camera_shots.load_db starts from).
const char* const kAttribNamesTxt =
#include "offboard_graph_attrib_names.inc"
    ;

std::string fmt(const char* f, ...) __attribute__((format(printf, 1, 2)));
std::string fmt(const char* f, ...) {
    va_list ap;
    va_start(ap, f);
    char buf[4096];
    const int n = vsnprintf(buf, sizeof buf, f, ap);
    va_end(ap);
    if (n < int(sizeof buf)) return std::string(buf, size_t(n < 0 ? 0 : n));
    std::string s(size_t(n) + 1, '\0');
    va_start(ap, f);
    vsnprintf(&s[0], s.size(), f, ap);
    va_end(ap);
    s.resize(size_t(n));
    return s;
}

std::string replace_all(const std::string& s, const std::string& from, const std::string& to) {
    std::string r;
    size_t pos = 0;
    for (;;) {
        const size_t k = s.find(from, pos);
        if (k == std::string::npos) break;
        r.append(s, pos, k - pos);
        r += to;
        pos = k + from.size();
    }
    r.append(s, pos, std::string::npos);
    return r;
}

std::string ascii_lower(std::string s) {
    for (char& c : s)
        if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a');
    return s;
}
bool contains_ci(const std::string& lv, const char* word) { return lv.find(word) != std::string::npos; }   // lv lower

const std::string& opt(const std::string* p) {
    static const std::string empty;
    return p ? *p : empty;
}
bool opt_eq(const std::string* a, const std::string* b) { return (!a && !b) || (a && b && *a == *b); }

// ------------------------------------------------------------------ archives

bool graph_member(const std::string& lowname) {   // graph_source.GRAPH_PREFIXES
    return lowname.compare(0, 11, "data/state/") == 0 || lowname.compare(0, 19, "data/script/camera/") == 0;
}

// ------------------------------------------------------------------ .stategraph (graph_source.read_stategraph)

Elem* read_stategraph(Pool& pool, const std::vector<uint8_t>& b) {
    size_t p = 0;
    auto cstr = [&]() {
        const void* z = memchr(b.data() + p, 0, b.size() - p);
        if (!z) throw sk8::Error(".stategraph: unterminated string");
        const size_t e = size_t((const uint8_t*)z - b.data());
        std::string v((const char*)b.data() + p, e - p);
        p = e + 1;
        return v;
    };
    auto u32 = [&]() {
        if (p + 4 > b.size()) throw sk8::Error(".stategraph: truncated");
        const uint32_t v = uint32_t(b[p]) << 24 | uint32_t(b[p + 1]) << 16 | uint32_t(b[p + 2]) << 8 | b[p + 3];
        p += 4;
        return v;
    };
    std::function<Elem*()> node = [&]() -> Elem* {
        Elem* el = pool.make(cstr());
        const uint32_t na = u32();
        for (uint32_t i = 0; i < na; ++i) {
            std::string k = cstr(), v = cstr();
            p += 5;
            bool found = false;   // dict: first position, last value
            for (auto& kv : el->attrs)
                if (kv.first == k) kv.second = v, found = true;
            if (!found) el->attrs.emplace_back(k, v);
        }
        const uint32_t nc = u32();
        for (uint32_t i = 0; i < nc; ++i) el->append(node());
        return el;
    };
    Elem* r = node();
    if (p != b.size()) throw sk8::Error(".stategraph: trailing bytes");
    return r;
}

struct Subtree {
    const char* graph;
    const char* path;
};
const Subtree kSubtrees[] = {
    {"MotionGraph_OnBoard", "Motion.Mount"},
    {"MotionGraph_OnBoard", "Motion.Dismount"},
    {"MotionGraph_OnBoard", "Motion.OffBoard"},
    {"ActionGraph_OnBoard", "Action.OffBoard"},
    {"ActionGraph_OnBoard", "Action.OnBoardGeneral.TransToOffBoard"},
    {"ActionGraph_OnBoard", "Action.OnBoardGeneral.TransitioningToOffBoard"},
    {"ActionGraph_OnBoard", "Action.OnBoardGeneral.TeleportOffBoard"},
    {"ActionGraph_OnBoard", "Action.OnBoardGeneral.TransToOnBoard"},
    {"ActionGraph_OnBoard", "Action.OnBoardGeneral.TransitioningToOnBoard"},
    {"Default_cameragraph", "Camera.CameraLow.OffBoard"},
    {"Default_cameragraph", "Camera.CameraHigh.OffBoard"},
};

std::vector<std::string> split(const std::string& s, char c) {
    std::vector<std::string> v;
    size_t a = 0;
    for (;;) {
        const size_t b = s.find(c, a);
        v.push_back(s.substr(a, b == std::string::npos ? std::string::npos : b - a));
        if (b == std::string::npos) return v;
        a = b + 1;
    }
}

// extract_offboard_graphs.find: each part = the first descendant state (document order, any depth) of that name.
Elem* find_subtree(Elem* root, const std::string& dotted) {
    const std::vector<std::string> parts = split(dotted, '.');
    if (opt(root->get("name")) != parts[0] || !root->get("name")) throw sk8::Error("find_subtree: root of " + dotted);
    Elem* el = root;
    for (size_t i = 1; i < parts.size(); ++i) {
        Elem* nxt = nullptr;
        for (Elem* c : el->iter_list("state"))
            if (c != el && c->get("name") && *c->get("name") == parts[i]) {
                nxt = c;
                break;
            }
        if (!nxt) throw sk8::Error("find_subtree: no " + dotted);
        el = nxt;
    }
    return el;
}

std::string sg_path(const Elem* el) {
    std::vector<std::string> out;
    for (; el; el = el->parent)
        if (el->tag == "state") out.push_back(el->get("name") ? *el->get("name") : "?");
    std::string r;
    for (size_t i = out.size(); i-- > 0;) r += out[i] + (i ? "." : "");
    return r;
}

// graph_source.KEY (re.I search)
bool key_hit(const std::string& v) {
    const std::string lv = ascii_lower(v);
    static const char* const any[] = {"offboard", "dismount", "mount", "locostate", "isholdingskateboard", "hippy",
                                      "landingondeck", "toggle", "groundslope", "locomotion", "walk", "run"};
    static const char* const pre[] = {"ob_", "br_", "nb_", "jbr", "jnb"};
    for (const char* w : any)
        if (contains_ci(lv, w)) return true;
    for (const char* w : pre)
        if (lv.compare(0, strlen(w), w) == 0) return true;
    return false;
}

// str.splitlines() of latin-1 text
std::vector<std::string> splitlines(const std::string& s) {
    std::vector<std::string> out;
    size_t a = 0, i = 0;
    while (i < s.size()) {
        const unsigned char c = (unsigned char)s[i];
        if (c == '\n' || c == '\r' || c == 0x0b || c == 0x0c || c == 0x1c || c == 0x1d || c == 0x1e || c == 0x85) {
            out.push_back(s.substr(a, i - a));
            i += (c == '\r' && i + 1 < s.size() && s[i + 1] == '\n') ? 2 : 1;
            a = i;
        } else {
            ++i;
        }
    }
    if (a < s.size()) out.push_back(s.substr(a));
    return out;
}

struct Ref {
    std::string graph, path, tag, attrs;
};

// graph_source.outside_refs (the TSV text round trip included)
std::vector<Ref> outside_refs(std::map<std::string, Elem*>& sg, const std::vector<std::string>& order) {
    std::set<const Elem*> sub;
    for (const Subtree& s : kSubtrees)
        for (Elem* e : find_subtree(sg.at(s.graph), s.path)->iter_list()) sub.insert(e);
    std::string text = "graph\tstate path\ttag\tattributes";
    for (const std::string& g : order)
        for (Elem* e : sg.at(g)->iter_list()) {
            if (sub.count(e) || e->tag == "state" || e->tag == "expression") continue;
            bool hit = false;
            for (const auto& kv : e->attrs)
                if (kv.second != "true" && kv.second != "false" && key_hit(kv.second)) hit = true;
            if (e->tag == "transition" && !hit) {
                const std::string first = split(opt(e->get("target")), '.')[0];
                hit = first == "OffBoard" || first == "Mount" || first == "Dismount";
            }
            if (!hit) continue;
            std::string txt;
            for (size_t i = 0; i < e->attrs.size(); ++i) txt += (i ? " " : "") + e->attrs[i].first + "=" + e->attrs[i].second;
            text += "\n" + g + "\t" + sg_path(e) + "\t" + e->tag + "\t" + txt;
        }
    std::vector<std::string> lines = splitlines(text);
    std::vector<Ref> rows;
    for (size_t i = 1; i < lines.size(); ++i) {
        const std::vector<std::string> f = split(lines[i], '\t');
        if (f.size() < 4) continue;
        if (f.size() != 4) throw sk8::Error("outside_refs: a row with " + std::to_string(f.size()) + " fields");
        rows.push_back({f[0], f[1], f[2], f[3]});
    }
    return rows;
}

// ------------------------------------------------------------------ graph_convert

struct LogRow {
    std::string graph, action, path, elem, detail;
};
struct Log {
    std::vector<LogRow> rows;
    void operator()(const std::string& g, const std::string& a, const std::string& p, const std::string& e,
                    const std::string& d = "") {
        rows.push_back({g, a, p, e, d});
    }
};

std::string short_(const Elem* e) {
    std::string s = "<" + e->tag + " ";
    for (size_t i = 0; i < e->attrs.size(); ++i) s += (i ? " " : "") + e->attrs[i].first + "=" + e->attrs[i].second;
    return s + ">";
}
size_t count_states(Elem* e) { return e->iter_list("state").size(); }
std::string oneline(const Elem* e) { return replace_all(to_text(e), "\n", " "); }

bool re_offb_state(const std::string& s) {
    const std::string l = ascii_lower(s);
    for (const char* w : {"offboard", "hippyjump", "landingonboard", "dismount", "mount", "droppingin", "runout", "jumpout"})
        if (contains_ci(l, w)) return true;
    return false;
}
bool re_onboard_sk83(const std::string& s) {
    const std::string l = ascii_lower(s);
    for (const char* w : {"hippyjump", "hippyhurdl", "monitorunderflip"})
        if (contains_ci(l, w)) return true;
    return false;
}
bool is_sk83_onboard(const std::string& path, const std::string& tag, const std::string& attrs) {
    if (re_onboard_sk83(path) || re_onboard_sk83(attrs)) return true;
    if (tag == "condition" && path.compare(0, 15, "Motion.OnBoard.") == 0 &&
        (attrs.find("PhysicsWantsRunout") != std::string::npos || attrs.find("PhysicsWantsWipeOut") != std::string::npos))
        return true;
    return false;
}

// child_index_after
size_t child_index_after(Elem* parent, Elem* s83_parent, Elem* s83_child, const std::string& tag = "state") {
    std::vector<Elem*> sib;
    for (Elem* c : s83_parent->children)
        if (c->tag == tag) sib.push_back(c);
    std::vector<Elem*> before;
    auto it = std::find(sib.begin(), sib.end(), s83_child);
    if (it != sib.end()) before.assign(sib.begin(), it);
    long best = -1;
    for (Elem* b : before)
        for (size_t i = 0; i < parent->children.size(); ++i) {
            Elem* c = parent->children[i];
            if (c->tag != tag) continue;
            if ((tag == "state" && opt_eq(c->name(), b->name())) || (tag != "state" && c->key_eq(b))) best = long(i);
        }
    if (best >= 0) return size_t(best) + 1;
    for (size_t i = 0; i < parent->children.size(); ++i)
        if (parent->children[i]->tag == tag) return i;
    if (tag != "state")
        for (size_t i = 0; i < parent->children.size(); ++i)
            if (parent->children[i]->tag == "state") return i;
    return parent->children.size();
}

void own_elements(Elem* e, std::vector<Elem*>& out) {
    for (Elem* c : e->children) {
        if (c->tag == "state") continue;
        out.push_back(c);
        own_elements(c, out);
    }
}

// Python's \w for latin-1 text (str.isalnum() or '_')
bool word_char(unsigned char c) {
    if ((c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_') return true;
    if (c == 0xAA || c == 0xB2 || c == 0xB3 || c == 0xB5 || c == 0xB9 || c == 0xBA || c == 0xBC || c == 0xBD || c == 0xBE)
        return true;
    return c >= 0xC0 && c != 0xD7 && c != 0xF7;
}

// graph_convert.parse_attrs: re.finditer(r"(\w+)=(.*?)(?= \w+=|$)", s)
Attrs parse_attrs(const std::string& s) {
    Attrs out;
    const size_t n = s.size();
    auto word_eq_at = [&](size_t i) -> size_t {   // end of a \w+ run at i followed by '=', or 0
        size_t j = i;
        while (j < n && word_char((unsigned char)s[j])) ++j;
        return (j > i && j < n && s[j] == '=') ? j : 0;
    };
    size_t pos = 0;
    while (pos < n) {
        bool matched = false;
        for (size_t st = pos; st < n && !matched; ++st) {
            const size_t eq = word_eq_at(st);
            if (!eq) continue;
            size_t k = eq + 1;
            for (;; ++k) {
                if (k == n || (k == n - 1 && s[k] == '\n')) break;
                if (s[k] == ' ' && word_eq_at(k + 1)) break;
                if (s[k] == '\n') {
                    k = SIZE_MAX;
                    break;
                }
            }
            if (k == SIZE_MAX) continue;
            out.emplace_back(s.substr(st, eq - st), s.substr(eq + 1, k - eq - 1));
            pos = k;
            matched = true;
        }
        if (!matched) break;
    }
    return out;
}

// container_of -> (kind, key)
std::pair<std::string, const std::string*> container_of(Elem* el) {
    Elem* e = el->parent;
    while (e && e->tag == "expression") e = e->parent;
    if (!e) return {"", nullptr};
    if (e->tag == "state") return {"state", nullptr};
    if (e->tag == "transition") return {"transition", e->get("target")};
    return {e->tag, nullptr};
}

Elem* find_container(Elem* state, const std::string& kind, const std::string* key) {
    if (kind == "state") return state;
    for (Elem* c : state->children)
        if (c->tag == "transition" && opt_eq(c->get("target"), key)) return c;
    return nullptr;
}

Elem* root_expression(Elem* node) {
    for (Elem* c : node->children)
        if (c->tag == "expression") return c;
    return nullptr;
}

std::string join_dots(const std::vector<std::string>& p, size_t n) {
    std::string r;
    for (size_t i = 0; i < n && i < p.size(); ++i) r += (i ? "." : "") + p[i];
    return r;
}

void apply_entry_points(Pool& pool, const std::string& graph, Elem* s1root, Elem* s83root, std::vector<Ref> refs, Log& log,
                        std::vector<Elem*>& copied) {
    auto ord = [](const std::string& t) {
        return t == "state" ? 0 : t == "transition" ? 1 : t == "behaviour" ? 2 : t == "condition" ? 3 : 9;
    };
    auto dots = [](const std::string& s) { return long(std::count(s.begin(), s.end(), '.')); };
    std::stable_sort(refs.begin(), refs.end(), [&](const Ref& a, const Ref& b) {
        return std::make_pair(ord(a.tag), dots(a.path)) < std::make_pair(ord(b.tag), dots(b.path));
    });
    for (const Ref& r : refs) {
        const std::string &path = r.path, &tag = r.tag, &attrs = r.attrs;
        if (is_sk83_onboard(path, tag, attrs)) {
            log(graph, "skip_sk83_onboard", path, tag, attrs);
            continue;
        }
        Elem* s83st = by_path(s83root, path);
        if (!s83st) {
            log(graph, "skip_no_sk83_state", path, tag, attrs);
            continue;
        }
        const Attrs want = parse_attrs(attrs);
        std::vector<Elem*> own, cand;
        own_elements(s83st, own);
        for (Elem* e : own) {
            if (e->tag != tag) continue;
            bool ok = true;
            for (const auto& kv : want)
                if (!e->get(kv.first) || *e->get(kv.first) != kv.second) ok = false;
            if (ok) cand.push_back(e);
        }
        if (cand.empty()) {
            log(graph, "skip_sk83_element_not_found", path, tag, attrs);
            continue;
        }
        bool covered = false;
        for (Elem* c : copied)
            if (is_descendant(c, s83st)) covered = true;
        for (Elem* c : copied) {
            const std::string sp = state_path(c);
            if (path == sp || path.compare(0, sp.size() + 1, sp + ".") == 0) covered = true;
        }
        if (covered) {
            log(graph, "covered_by_copied_state", path, tag, attrs);
            continue;
        }
        Elem* s1st = by_path(s1root, path);
        if (!s1st) {
            const std::vector<std::string> parts = split(path, '.');
            Elem* anc = s1root;
            size_t k = 1;
            while (k < parts.size()) {
                Elem* nxt = by_path(s1root, join_dots(parts, k + 1));
                if (!nxt) break;
                anc = nxt, ++k;
            }
            if (k == parts.size() - 1 && re_offb_state(parts.back())) {
                Elem* src = by_path(s83root, path);
                Elem* cp = pool.clone(src);
                anc->insert(child_index_after(anc, src->parent, src), cp);
                copied.push_back(cp);
                log(graph, "copy_state", path, "state",
                    fmt("whole sk83 state (%zu states) into Skate 1 %s", count_states(cp), state_path(anc).c_str()));
            } else {
                log(graph, "skip_no_skate1_state", path, tag,
                    "Skate 1 has no " + join_dots(parts, k + 1) + " (sk83-only feature, not an on/off-board state); ref: " + attrs);
            }
            continue;
        }
        Elem* el = cand[0];
        if ((tag == "transition" || tag == "behaviour") && el->parent == s83st) {
            bool present = false;
            for (Elem* c : s1st->children)
                if (c->same(el)) present = true;
            if (present) {
                log(graph, "already_present", path, tag, attrs);
                continue;
            }
            if (tag == "transition") {
                set_parents(s1root);
                const std::string tgt = opt(el->get("target"));
                if (!find(s1st, tgt) && !re_offb_state(tgt)) {
                    log(graph, "skip_target_sk83_only", path, short_(el), "target " + tgt + " is an sk83-only state");
                    continue;
                }
                Elem* old = find_container(s1st, "transition", el->get("target"));
                if (old) {
                    const size_t i = s1st->index_of(old);
                    Elem* cp = pool.clone(el);
                    s1st->children[i] = cp;
                    cp->parent = s1st;
                    log(graph, "replace_transition", path, short_(el), "was " + oneline(old));
                    continue;
                }
            }
            Elem* cp = pool.clone(el);
            s1st->insert(child_index_after(s1st, s83st, el, tag), cp);
            log(graph, "add_" + tag, path, short_(el));
        } else if (tag == "condition" || el->parent->tag == "expression" || el->parent->tag == "transition") {
            const auto ck = container_of(el);
            Elem* s83c = find_container(s83st, ck.first, ck.second);
            Elem* s1c = find_container(s1st, ck.first, ck.second);
            const std::string keytxt = ck.second ? *ck.second : "None";
            if (!s1c) {
                log(graph, "skip_container_missing", path, tag, ck.first + " " + keytxt + " not in Skate 1; ref " + attrs);
                continue;
            }
            if (!s83c) throw sk8::Error("entry point: no Skate 3 container at " + path);
            Elem* e83 = root_expression(s83c);
            Elem* e1 = root_expression(s1c);
            if (e1 && e83 && e1->same(e83)) {
                log(graph, "already_present", path, tag, attrs);
                continue;
            }
            if (!e83) throw sk8::Error("entry point: no Skate 3 expression at " + path);
            Elem* nw = pool.clone(e83);
            const std::string oldtxt = e1 ? oneline(e1) : "(none)";
            if (e1) {
                const size_t i = s1c->index_of(e1);
                s1c->children[i] = nw;
                nw->parent = s1c;
            } else {
                s1c->insert(0, nw);
            }
            log(graph, "replace_expression", path + (ck.first == "state" ? "" : " -> " + keytxt), short_(el),
                "old: " + oldtxt + " | new: " + oneline(nw));
        } else {
            log(graph, "skip_unhandled", path, tag, attrs);
        }
    }
}

void drop_transitions(Elem* root, const std::string& target, const std::string& graph, Log& log) {
    int n = 0;
    for (Elem* el : root->iter_list("transition"))
        if (opt_eq(el->get("target"), &target)) {
            el->parent->remove(el);
            ++n;
        }
    if (n)
        log(graph, "drop_transition", target, "transition",
            fmt("%d transitions to the debug-only state %s (its condition IsInDebugAnimationsMode and the "
                "debuganimations.xml include are not shipped)", n, target.c_str()));
}

void rename_shadowing_states(const std::string& graph, Elem* s1root, Elem* s83root, Log& log) {
    set_parents(s1root);
    std::map<const Elem*, Elem*> resolved;
    for (Elem* t : s1root->iter_list("transition")) resolved[t] = find(owner_state(t), opt(t->get("target")));
    std::vector<std::pair<Elem*, std::string>> renamed;
    for (Elem* st : s1root->iter_list("state")) {
        Elem* par = st->parent;
        if (!par || par->tag != "state") continue;
        Elem* p83 = by_path(s83root, state_path(par));
        if (!p83) continue;
        const std::string* nm = st->name();
        std::set<std::string> names83;
        bool none83 = false;
        for (Elem* c : p83->states()) {
            if (c->name()) names83.insert(*c->name());
            else none83 = true;
        }
        if (!nm) {
            if (none83) continue;
            throw sk8::Error("rename_shadowing_states: unnamed state");   // Python: None + "Trans"
        }
        const std::string name = *nm, tr = name + "Trans";
        if (names83.count(name) || !names83.count(tr)) continue;
        bool in_par = false;
        for (Elem* c : par->states())
            if (c->name() && *c->name() == tr) in_par = true;
        if (in_par) continue;
        renamed.emplace_back(st, name);
        log(graph, "rename_state", state_path(st), "state", name + " -> " + name + "Trans (as sk83)");
        st->set("name", tr);
    }
    if (renamed.empty()) return;
    std::map<const Elem*, std::string> rset;
    for (const auto& r : renamed) rset[r.first] = r.second;
    int n = 0;
    for (Elem* t : s1root->iter_list("transition")) {
        auto it = resolved.find(t);
        if (it == resolved.end() || !it->second) continue;
        const Elem* e = it->second;
        while (e && !rset.count(e)) e = e->parent;
        if (!e) continue;
        std::vector<std::string> parts = split(opt(t->get("target")), '.');
        const std::string& old = rset[e];
        auto pi = std::find(parts.begin(), parts.end(), old);
        if (pi != parts.end()) {
            *pi = old + "Trans";
            t->set("target", join_dots(parts, parts.size()));
            ++n;
        }
    }
    log(graph, "retarget", "", "transition", fmt("%d transitions retargeted to the renamed states", n));
}

void close_targets(Pool& pool, const std::string& graph, Elem* s1root, Elem* s83root, Log& log, std::vector<Elem*>& copied) {
    for (int pass = 0; pass < 10; ++pass) {
        set_parents(s1root);
        bool changed = false;
        for (Elem* t : s1root->iter_list("transition")) {
            Elem* st = owner_state(t);
            const std::string tgt = opt(t->get("target"));
            if (find(st, tgt)) continue;
            Elem* st83 = by_path(s83root, state_path(st));
            if (!st83) continue;
            Elem* r83 = find(st83, tgt);
            if (!r83) continue;
            std::vector<Elem*> chain;
            for (Elem* e = r83; e && e->tag == "state"; e = e->parent) chain.push_back(e);
            for (size_t ci = chain.size(); ci-- > 0;) {
                Elem* e = chain[ci];
                if (by_path(s1root, state_path(e))) continue;
                Elem* par = e->parent ? by_path(s1root, state_path(e->parent)) : nullptr;
                if (!par || !re_offb_state(state_path(e))) break;
                Elem* cp = pool.clone(e);
                par->insert(child_index_after(par, e->parent, e), cp);
                copied.push_back(cp);
                log(graph, "copy_target_state", state_path(e), "state",
                    fmt("target of %s in %s (%zu states)", tgt.c_str(), state_path(st).c_str(), count_states(cp)));
                changed = true;
                break;
            }
        }
        if (!changed) return;
    }
}

void close_mg_intents(Pool& pool, Elem* action1, Elem* action83, Elem* motion1, Log& log) {
    std::set<std::string> produced, used;
    for (Elem* el : action1->iter_list("behaviour"))
        for (const auto& kv : el->attrs)
            if (kv.first == "MGIntent") produced.insert(lower(kv.second));
    for (Elem* el : motion1->iter_list()) {
        if (el->tag != "condition" && el->tag != "behaviour") continue;
        const std::string ln = lower(opt(el->name()));
        if ((ln == "hasintent" || ln == "attachintent") && el->get("intent") && !el->get("intent")->empty())
            used.insert(*el->get("intent"));
    }
    for (const std::string& it : used) {   // sorted
        if (produced.count(lower(it))) continue;
        for (const char* holder : {"Action", "Action.OnBoardGeneral"}) {
            Elem* h83 = by_path(action83, holder);
            Elem* src = nullptr;
            for (Elem* c : h83->children)
                if (c->tag == "behaviour" && lower(opt(c->get("MGIntent"))) == lower(it)) {
                    src = c;
                    break;
                }
            if (!src) continue;
            Elem* h1 = by_path(action1, holder);
            Elem* cp = pool.clone(src);
            h1->insert(child_index_after(h1, h83, src, "behaviour"), cp);
            produced.insert(lower(it));
            log("action", "add_intent_producer", holder, short_(cp), "motion graph reads MG intent " + it);
            break;
        }
    }
}

// ------------------------------------------------------------------ graph_mod (--mod)

struct Rule {
    const char* tag;
    const char* cls;
    const char* nw;
    std::vector<std::string> keys;
    std::vector<std::pair<std::string, std::vector<std::string>>> vals;
};
const std::vector<Rule>& rules() {
    static const std::vector<Rule> r = {
        {"behaviour", "PlayAnimation", "OB_PlayAnimation", {"noBoardAnim", "applyPosture", "blendMatchPhase", "blendMatchFrame"}, {}},
        {"condition", "PhysFilteredState", "OB_PhysFilteredState", {}, {{"state", {"offboard", "offboardair"}}}},
        {"behaviour", "CameraChooseShot", "OB_CameraChooseShot", {"transitionIn"}, {}},
        {"behaviour", "ControlAirLegExtension", "OB_ControlAirLegExtension", {"bone"}, {}},
        {"condition", "ComVelCompare", "OB_ComVelCompare", {}, {{"axis", {"x", "z", "X", "Z"}}}},
    };
    return r;
}
bool in_vals(const std::string* v, const std::vector<std::string>& vs) {
    return v && std::find(vs.begin(), vs.end(), *v) != vs.end();
}

// graph_mod.ACCEPTED
const std::map<std::pair<std::string, std::string>, std::set<std::string>>& accepted() {
    static const std::map<std::pair<std::string, std::string>, std::set<std::string>> a = {
        {{"behaviour", "playanimation"}, {"trans"}},
        {{"condition", "comvelcompare"}, {"abs", "greaterEqual"}},
        {{"condition", "hasintent"}, {"greaterEqual", "lessEqual", "abs"}},
        {{"condition", "intimewindow"}, {"StartTime", "WindowFrameLength"}},
        {{"condition", "timetoland"}, {"greater", "less"}},
        {{"condition", "hasanimattribute"}, {"attribute"}},
    };
    return a;
}

using Graphs = std::vector<std::pair<std::string, Elem*>>;   // motion, action, camera (GRAPHS order)

void mod_rewrite(Graphs& merged, Log& log) {
    std::map<std::tuple<std::string, std::string, std::string, std::string>, int> c;
    for (auto& g : merged)
        for (Elem* el : g.second->iter_list()) {
            const std::string ln = lower(opt(el->name()));
            struct RW {
                const char *tag, *cls, *key;
            };
            for (const RW& rw : {RW{"condition", "HasIntent", "greaterThanAbs"}, RW{"hook", "OverideNextAnimTransitionHook", "blendMatchPhase"}}) {
                if (el->tag != rw.tag || lower(opt(el->name())) != lower(rw.cls) || !el->get(rw.key)) continue;
                const std::string v = *el->get(rw.key);
                Attrs a;
                for (const auto& kv : el->attrs)
                    if (kv.first != rw.key) a.push_back(kv);
                if (std::string(rw.cls) == "HasIntent") {
                    a.emplace_back("greater", v);
                    a.emplace_back("abs", "true");
                } else if (lower(v) == "true") {
                    a.emplace_back("blendWithCurrentFrame", v);
                }
                el->attrs = a;
                ++c[std::make_tuple(g.first, std::string(rw.tag), std::string(rw.cls), std::string(rw.key))];
            }
            (void)ln;
        }
    for (const auto& kv : c)
        log(std::get<0>(kv.first), "mod_rewrite", "", std::get<1>(kv.first),
            fmt("%s %s: %d rows (REWRITES)", std::get<2>(kv.first).c_str(), std::get<3>(kv.first).c_str(), kv.second));
}

void mod_drop(Graphs& merged, Log& log) {
    struct Drop {
        const char *tag, *cls, *key;
        std::vector<std::string> vals;
    };
    static const std::vector<Drop> drops = {
        {"behaviour", "CreateAttribute", "attName", {"IsStumbling", "IsGroundMount", "DangerZone"}},
        {"behaviour", "AttachIntent", "intent", {"OB_BipedWorldX", "OB_BipedWorldZ"}},
    };
    std::map<std::tuple<std::string, std::string, std::string>, int> c;
    for (auto& g : merged)
        for (Elem* el : g.second->iter_list())
            for (const Drop& d : drops)
                if (el->tag == d.tag && lower(opt(el->name())) == lower(d.cls) && in_vals(el->get(d.key), d.vals)) {
                    el->parent->remove(el);
                    ++c[std::make_tuple(g.first, std::string(d.cls), *el->get(d.key))];
                }
    for (const auto& kv : c)
        log(std::get<0>(kv.first), "mod_drop", "", "behaviour",
            fmt("%s %s: %d rows (DROPS: no reader in the mod)", std::get<1>(kv.first).c_str(), std::get<2>(kv.first).c_str(),
                kv.second));
}

void max_mg_walk(Elem* st, int n, const std::string& path, int& worst, std::string& wpath) {
    for (Elem* c : st->children)
        if (c->tag == "behaviour" && (opt(c->name()) == "CreateAttribute" || opt(c->name()) == "AttachIntent")) ++n;
    const std::vector<Elem*> kids = st->states();
    if (kids.empty() && n > worst) worst = n, wpath = path;
    for (Elem* k : kids) max_mg_walk(k, n, path + "." + opt(k->name()), worst, wpath);
}

void mod_apply(Graphs& merged, Log& log) {
    mod_rewrite(merged, log);
    mod_drop(merged, log);
    int worst = 0;
    std::string wpath;
    max_mg_walk(merged[0].second, 0, opt(merged[0].second->name()), worst, wpath);
    log("motion", "mg_attributes", wpath, "state",
        fmt("largest static state path: %d CreateAttribute / AttachIntent rows (Skate 1 holds %d at run time)", worst, 10));
    std::map<std::tuple<std::string, std::string, std::string, std::string, std::string>, int> c;
    for (auto& g : merged)
        for (Elem* el : g.second->iter_list()) {
            if (el->tag != "condition" && el->tag != "behaviour") continue;
            for (const Rule& r : rules()) {
                if (el->tag != r.tag || lower(opt(el->name())) != lower(r.cls)) continue;
                std::string trig;
                for (const std::string& k : r.keys)
                    if (el->get(k)) trig += (trig.empty() ? "" : ",") + k;
                for (const auto& kv : r.vals)
                    if (in_vals(el->get(kv.first), kv.second)) trig += (trig.empty() ? "" : ",") + kv.first + "=" + *el->get(kv.first);
                if (trig.empty()) continue;
                el->set("name", r.nw);
                ++c[std::make_tuple(g.first, std::string(r.tag), std::string(r.cls), std::string(r.nw), trig)];
                break;
            }
        }
    for (const auto& kv : c)
        log(std::get<0>(kv.first), "mod_rename", "", std::get<1>(kv.first),
            fmt("%s -> %s (%s): %d rows", std::get<2>(kv.first).c_str(), std::get<3>(kv.first).c_str(),
                std::get<4>(kv.first).c_str(), kv.second));
}

// skate1_factories()[0]: {kind: {lower name}} from the embedded table (graph_tables._lines rules)
std::map<std::string, std::set<std::string>> skate1_factories() {
    std::map<std::string, std::set<std::string>> out;
    std::vector<std::string> lines;
    for (const std::string& l : split(replace_all(kSkate1FactoriesTsv, "\r\n", "\n"), '\n'))
        if (!l.empty() && l[0] != '#') lines.push_back(l);
    for (size_t i = 1; i < lines.size(); ++i) {
        const std::vector<std::string> f = split(lines[i], '\t');
        if (f.size() != 3) throw sk8::Error("graph_skate1_factories table: bad row");
        out[f[0]].insert(lower(f[1]));
    }
    return out;
}

std::vector<std::string> check_complete(Graphs& merged, Graphs& base) {
    const auto fac = skate1_factories();
    std::map<std::pair<std::string, std::string>, std::set<std::string>> used;
    for (auto& g : base)
        for (Elem* el : g.second->iter_list())
            if (el->tag == "condition" || el->tag == "behaviour" || el->tag == "hook")
                for (const auto& kv : el->attrs) used[{el->tag, lower(opt(el->name()))}].insert(kv.first);
    std::set<std::string> probs;
    for (auto& g : merged)
        for (Elem* el : g.second->iter_list()) {
            if (el->tag != "condition" && el->tag != "behaviour" && el->tag != "hook") continue;
            const std::pair<std::string, std::string> k{el->tag, lower(opt(el->name()))};
            auto fi = fac.find(el->tag);
            if (fi == fac.end() || !fi->second.count(k.second)) continue;
            for (const auto& kv : el->attrs) {
                const std::string& a = kv.first;
                if (a == "name" || a == "mask" || a == "enabled") continue;
                auto ai = accepted().find(k);
                if (!used[k].count(a) && (ai == accepted().end() || !ai->second.count(a)))
                    probs.insert(g.first + " " + opt(el->name()) + ": key " + a + " not used by any Skate 1 row and not in ACCEPTED");
            }
            for (const Rule& r : rules())
                if (k.first == r.tag && k.second == lower(r.cls))
                    for (const auto& kv : r.vals)
                        if (in_vals(el->get(kv.first), kv.second))
                            probs.insert(g.first + " " + opt(el->name()) + " " + kv.first + "=" + *el->get(kv.first) + " not renamed");
        }
    return std::vector<std::string>(probs.begin(), probs.end());
}

// ------------------------------------------------------------------ camera shots (graph_convert.main + graph_names)

bool py_space(unsigned char c) {   // Python str \s / str.isspace() for latin-1
    return c == ' ' || (c >= 0x09 && c <= 0x0d) || (c >= 0x1c && c <= 0x1f) || c == 0x85 || c == 0xa0;
}

// skate1_camera_shots: re.finditer(r'Shot\{\s*name\s*=\s*"([^"]+)"', text), lower case
std::set<std::string> skate1_camera_shots(const std::string& t) {
    std::set<std::string> out;
    size_t pos = 0;
    while ((pos = t.find("Shot{", pos)) != std::string::npos) {
        size_t p = pos + 5;
        pos += 1;
        while (p < t.size() && py_space((unsigned char)t[p])) ++p;
        if (t.compare(p, 4, "name") != 0) continue;
        p += 4;
        while (p < t.size() && py_space((unsigned char)t[p])) ++p;
        if (p >= t.size() || t[p] != '=') continue;
        ++p;
        while (p < t.size() && py_space((unsigned char)t[p])) ++p;
        if (p >= t.size() || t[p] != '"') continue;
        const size_t q = t.find('"', p + 1);
        if (q == std::string::npos || q == p + 1) continue;
        out.insert(lower(t.substr(p + 1, q - p - 1)));
        pos = q + 1;
    }
    return out;
}

bool shot_key(const std::string& k) {   // re.fullmatch(r"shot\d+", k)
    if (k.size() < 5 || k.compare(0, 4, "shot") != 0) return false;
    for (size_t i = 4; i < k.size(); ++i)
        if (k[i] < '0' || k[i] > '9') return false;
    return true;
}


std::vector<uint8_t> bytes_of(const std::string& s) { return std::vector<uint8_t>(s.begin(), s.end()); }

// ------------------------------------------------------------------ the part

bool run_graph(const Ctx& ctx, State& state, std::string* why) {
    const auto t0 = std::chrono::steady_clock::now();
    try {
        // Skate 1: the converted PC miscload.big (BIG4; its graph members are byte-identical to the Xbox ones)
        sk8::BigArchive s1big;
        s1big.open(sk8::path_join(ctx.skate1, "big/miscload.big"));
        std::vector<std::string> s1names;
        std::map<std::string, size_t> s1index;
        for (size_t i = 0; i < s1big.entries.size(); ++i) {
            s1names.push_back(s1big.entries[i].name);
            s1index[s1big.entries[i].name] = i;
        }
        const Members s1m(s1names, [&](const std::string& n) { return s1big.read(s1index.at(n)); }, graph_member);
        const sk8mods_conv::Skate3Copy& s3c = *ctx.skate3;
        const Members s3m(s3c.member_names("big/miscload.big"),
                          [&](const std::string& n) { return s3c.read_member("big/miscload.big", n); }, graph_member);
        Pool pool;
        Log log;
        struct G3 {
            const char *g, *rel, *out;
        };
        const G3 graphs[] = {
            {"motion", "state/MotionGraph_OnBoard.xml", "data/state/MotionGraph_OnBoard.xml"},
            {"action", "state/ActionGraph_OnBoard.xml", "data/state/ActionGraph_OnBoard.xml"},
            {"camera", "script/camera/Default_cameragraph.xml", "data/script/camera/Default_cameragraph.xml"},
        };
        std::map<std::string, Elem*> s1, s3, base;
        for (const G3& g : graphs) {
            LoadStats st1, st3;
            s1[g.g] = load_graph(pool, MemberSource{&s1m, std::string("data/") + g.rel}, &st1, false);
            s3[g.g] = load_graph(pool, MemberSource{&s3m, std::string("data/") + g.rel}, &st3, true);
            for (const std::string& er : st1.errors)
                log(g.g, "skate1_parse_error_fixed", g.rel, "", er + " (rwxml stops there; the expanded output is well formed)");
        }
        for (const G3& g : graphs) {
            base[g.g] = pool.clone(s1[g.g]);
            set_parents(base[g.g]);
        }

        // retail .stategraph files: subtree check + entry points
        const std::vector<std::string> sg_order = {"MotionGraph_OnBoard", "ActionGraph_OnBoard", "Default_cameragraph"};
        std::map<std::string, Elem*> sg;
        sg["MotionGraph_OnBoard"] = read_stategraph(pool, s3m.read("data/state/MotionGraph_OnBoard.stategraph"));
        sg["ActionGraph_OnBoard"] = read_stategraph(pool, s3m.read("data/state/ActionGraph_OnBoard.stategraph"));
        sg["Default_cameragraph"] = read_stategraph(pool, s3m.read("data/script/camera/Default_cameragraph.stategraph"));
        {
            const std::pair<const char*, const char*> checks[] = {
                {"motion", "Motion.OffBoard"}, {"motion", "Motion.Mount"}, {"motion", "Motion.Dismount"},
                {"action", "Action.OffBoard"}, {"camera", "Camera.CameraLow.OffBoard"}, {"camera", "Camera.CameraHigh.OffBoard"}};
            const std::map<std::string, std::string> sgname = {
                {"motion", "MotionGraph_OnBoard"}, {"action", "ActionGraph_OnBoard"}, {"camera", "Default_cameragraph"}};
            for (const auto& c : checks) {
                Elem* a = find_subtree(sg.at(sgname.at(c.first)), c.second);
                Elem* b = by_path(s3[c.first], c.second);
                if (!b || !a->same(b))
                    throw sk8::Error(std::string("retail .stategraph subtree ") + c.second + " differs from the expanded XML sources");
            }
        }
        std::map<std::string, std::vector<Ref>> refs;
        const std::map<std::string, std::string> ref_graph = {
            {"MotionGraph_OnBoard", "motion"}, {"ActionGraph_OnBoard", "action"}, {"Default_cameragraph", "camera"}};
        for (const Ref& r : outside_refs(sg, sg_order)) refs[ref_graph.at(r.graph)].push_back(r);

        // motion: Mount, Dismount, OffBoard first under Motion
        std::map<std::string, std::vector<Elem*>> copied;
        Elem* m1 = s1["motion"];
        Elem* m3 = s3["motion"];
        auto first_state_index = [](Elem* e) {
            for (size_t i = 0; i < e->children.size(); ++i)
                if (e->children[i]->tag == "state") return i;
            throw sk8::Error("graph without a state");
        };
        {
            const size_t fs = first_state_index(m1);
            const char* const nms[] = {"Mount", "Dismount", "OffBoard"};
            for (size_t k = 0; k < 3; ++k) {
                Elem* src = by_path(m3, std::string("Motion.") + nms[k]);
                if (!src) throw sk8::Error(std::string("Skate 3 has no Motion.") + nms[k]);
                Elem* cp = pool.clone(src);
                m1->insert(fs + k, cp);
                copied["motion"].push_back(cp);
                log("motion", "add_subtree", std::string("Motion.") + nms[k], "state",
                    fmt("%zu states (sk83 subtree, unchanged)", count_states(cp)));
            }
            drop_transitions(m1, "DebugAnimations", "motion", log);
        }

        // action: OnBoardGeneral wrap + OffBoard
        {
            Elem* a1 = s1["action"];
            Elem* a3 = s3["action"];
            Elem* obg3 = by_path(a3, "Action.OnBoardGeneral");
            if (!obg3) throw sk8::Error("Skate 3 has no Action.OnBoardGeneral");
            Elem* obg = pool.make("state");
            obg->attrs = obg3->attrs;
            for (Elem* c : obg3->children)
                if (c->tag != "state") obg->append(pool.clone(c));
            std::map<std::string, Elem*> s1_states;   // by name, last wins (None keys too)
            std::map<std::string, bool> has_none;
            Elem* none_state = nullptr;
            for (Elem* c : a1->children)
                if (c->tag == "state") {
                    if (c->name()) s1_states[*c->name()] = c;
                    else none_state = c;
                }
            (void)none_state;
            long pos = -1;
            for (Elem* c : obg3->children) {
                if (c->tag != "state") continue;
                const std::string* cn = c->name();
                if (cn && s1_states.count(*cn) && (*cn == "ForceBrake" || *cn == "NoInputBrake" || *cn == "OnBoard")) {
                    Elem* el = s1_states[*cn];
                    if (pos < 0) pos = long(a1->index_of(el));
                    a1->remove(el);
                    obg->append(el);
                    log("action", "wrap_state", "Action." + *cn, "state", "moved under Action.OnBoardGeneral");
                } else {
                    Elem* cp = pool.clone(c);
                    obg->append(cp);
                    copied["action"].push_back(cp);
                    log("action", "add_state", "Action.OnBoardGeneral." + opt(cn), "state",
                        fmt("sk83 state (%zu states)", count_states(cp)));
                }
            }
            if (pos < 0) throw sk8::Error("Skate 1 action graph has none of ForceBrake / NoInputBrake / OnBoard");
            a1->insert(size_t(pos), obg);
            std::string own;
            for (Elem* c : obg3->children)
                if (c->tag != "state") own += (own.empty() ? "" : "; ") + short_(c);
            log("action", "add_wrapper", "Action.OnBoardGeneral", "state", "with its sk83 own elements: " + own);
            Elem* ob3src = by_path(a3, "Action.OffBoard");
            if (!ob3src) throw sk8::Error("Skate 3 has no Action.OffBoard");
            Elem* ob3 = pool.clone(ob3src);
            a1->insert(a1->index_of(obg) + 1, ob3);
            copied["action"].push_back(ob3);
            log("action", "add_subtree", "Action.OffBoard", "state", fmt("%zu states", count_states(ob3)));
            set_parents(a1);
        }

        // camera: Camera.CameraLow.OffBoard first
        {
            Elem* c1 = s1["camera"];
            Elem* src = by_path(s3["camera"], "Camera.CameraLow.OffBoard");
            if (!src) throw sk8::Error("Skate 3 has no Camera.CameraLow.OffBoard");
            Elem* cam = pool.clone(src);
            c1->insert(first_state_index(c1), cam);
            copied["camera"].push_back(cam);
            log("camera", "add_subtree", "Camera.OffBoard", "state",
                fmt("sk83 Camera.CameraLow.OffBoard (%zu states)", count_states(cam)));
        }

        for (const char* g : {"action", "motion"}) apply_entry_points(pool, g, s1[g], s3[g], refs[g], log, copied[g]);
        for (const G3& g : graphs) {
            rename_shadowing_states(g.g, s1[g.g], s3[g.g], log);
            close_targets(pool, g.g, s1[g.g], s3[g.g], log, copied[g.g]);
            set_parents(s1[g.g]);
        }
        close_mg_intents(pool, s1["action"], s3["action"], s1["motion"], log);
        set_parents(s1["action"]);

        // --mod
        Graphs merged, basel;
        for (const G3& g : graphs) {
            merged.emplace_back(g.g, s1[g.g]);
            basel.emplace_back(g.g, base[g.g]);
        }
        mod_apply(merged, log);
        const std::vector<std::string> probs = check_complete(merged, basel);
        if (!probs.empty()) {
            std::string m = "graph_mod: rows on Skate 1 classes with unhandled keys:";
            for (const std::string& p : probs) m += "\n  " + p;
            *why = m;
            return false;
        }

        // camera shots the merged camera graph names that Skate 1 lacks
        std::set<std::string> need;
        for (const char* tag : {"behaviour", "condition"})
            for (Elem* el : s1["camera"]->iter_list(tag))
                for (const auto& kv : el->attrs)
                    if (shot_key(kv.first)) need.insert(kv.second);
        const std::vector<uint8_t>& defs = s1m.read("data/script/camera/Default_definitions.lua");
        const std::string s1defs(defs.begin(), defs.end());
        // graph_names.skate1_camera_shots reads the member with universal newlines
        const std::set<std::string> have =
            skate1_camera_shots(replace_all(replace_all(s1defs, "\r\n", "\n"), "\r", "\n"));
        std::vector<std::string> missing;
        for (const std::string& s : need)   // std::set: sorted
            if (!have.count(lower(s))) missing.push_back(s);

        // XML
        const std::vector<std::string> hdr = {
            "Skate 1 graph with the Skate 3 OffBoard subtrees merged in (lane F, tools/data/graph_convert.py).",
            "Includes expanded with Skate 1's StateParser rules; attribute values raw (the game does not decode entities)."};
        for (const G3& g : graphs) {
            const std::string txt = write_graph(s1[g.g], hdr);
            LoadStats st;
            Elem* back = load_text_graph(pool, txt, g.out, &st);
            if (!back->same(s1[g.g]) || !st.errors.empty())
                throw sk8::Error(std::string("re-read of ") + g.out + " differs / has errors");
            state.files[g.out] = bytes_of(txt);
        }

        // Lua: Skate 1's Default_definitions.lua + Group("OffBoard") (graph_camera_shots.write_shots)
        // graph_camera_shots.load_db: names = tables/attrib_names_used.txt, then the schema report's; retail db.big
        s3vault::Names names;
        for (const std::string& l : split(replace_all(kAttribNamesTxt, "\r\n", "\n"), '\n')) {
            std::string t = l;   // line.strip()
            while (!t.empty() && (t.back() == ' ' || t.back() == '\t' || t.back() == '\r')) t.pop_back();
            size_t b = 0;
            while (b < t.size() && (t[b] == ' ' || t[b] == '\t')) ++b;
            t = t.substr(b);
            if (!t.empty() && t[0] != '#') names.add(t);
        }
        {
            const std::vector<uint8_t> rep = s3c.read_member("big/db.big", "data/db/skaterschema_summaryreport.txt");
            s3camera_shots::add_report_names(std::string(rep.begin(), rep.end()), names);
        }
        const s3vault::Database db = s3vault::load_skate3_db(s3c, names);
        const s3camera_shots::Rows rows = s3camera_shots::class_rows(db, "camera_shots");
        const s3camera_shots::Result shots = s3camera_shots::write_shots(rows, missing);
        for (const s3camera_shots::Shot& r : shots.report)
            if (!r.written) ctx.log("OffBoard graph: shot " + r.name + ": " + r.status);
        state.files["data/script/camera/Default_definitions.lua"] = bytes_of(s3camera_shots::definitions_lua(s1defs, shots.group_text));

        // diagnostics
        if (!ctx.scratch.empty()) {
            std::string ml = "graph\taction\tpath\telement\tdetail\n";
            for (const LogRow& r : log.rows)
                ml += replace_all(r.graph, "\t", " ") + "\t" + replace_all(r.action, "\t", " ") + "\t" +
                      replace_all(r.path, "\t", " ") + "\t" + replace_all(r.elem, "\t", " ") + "\t" +
                      replace_all(r.detail, "\t", " ") + "\n";
            sk8mods_conv::write_out(ctx.scratch, "graph/merge_log.tsv", ml);
            sk8mods_conv::write_out(ctx.scratch, "graph/data/script/camera/offboard_shots.lua",
                                    replace_all(shots.group_text, "\n", "\r\n"));
        }
    } catch (const sk8::Error& e) {
        *why = e.what();
        return false;
    } catch (const XmlError& e) {
        *why = e.msg;
        return false;
    }
    const double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    ctx.log(fmt("OffBoard graph: %.2f s", s));
    return true;
}

} // namespace
} // namespace offboard_conv

OFFBOARD_CONVERT_PART(g_offboard_graph_part, "graph", 30, offboard_conv::run_graph);
