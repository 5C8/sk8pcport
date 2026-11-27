// mods/offboard/convert/graph_xml.cpp - see graph_xml.h (port of tools/data/graph_xml.py).
#include "offboard/convert/graph_xml.h"

#include <cstring>

namespace offboard_conv {
namespace graph {

namespace {

const int kMaxAttributes = 64;
const int kMaxElements = 64;
const size_t kMaxParamLen = 25;
const long kMaxExtraReplaceSize = 1024;
const long kReadPadding = 256;

bool name_char(char c) {
    static const char* const s = "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_.,%[]:\\-'&+;";
    return c != 0 && strchr(s, c) != nullptr;
}
bool ws(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r'; }
bool starts(const std::string& d, size_t i, const char* p) { return d.compare(i, strlen(p), p) == 0; }

struct Stop {
    std::string msg;
};

std::string posix_normpath(const std::string& path) {
    if (path.empty()) return ".";
    int initial = path[0] == '/' ? 1 : 0;
    if (initial && path.size() > 1 && path[1] == '/' && !(path.size() > 2 && path[2] == '/')) initial = 2;
    std::vector<std::string> comps, out;
    size_t a = 0;
    while (a <= path.size()) {
        size_t b = path.find('/', a);
        if (b == std::string::npos) b = path.size();
        comps.push_back(path.substr(a, b - a));
        a = b + 1;
    }
    for (const std::string& c : comps) {
        if (c.empty() || c == ".") continue;
        if (c != ".." || (!initial && out.empty()) || (!out.empty() && out.back() == ".."))
            out.push_back(c);
        else if (!out.empty())
            out.pop_back();
    }
    std::string r(size_t(initial), '/');
    for (size_t i = 0; i < out.size(); ++i) r += (i ? "/" : "") + out[i];
    return r.empty() ? "." : r;
}

std::string posix_dirname(const std::string& p) {
    const size_t i = p.rfind('/');
    std::string head = i == std::string::npos ? "" : p.substr(0, i + 1);
    if (!head.empty() && head.find_first_not_of('/') != std::string::npos)
        while (!head.empty() && head.back() == '/') head.pop_back();
    return head;
}

std::string posix_join(const std::string& a, const std::string& b) {
    if (!b.empty() && b[0] == '/') return b;
    if (a.empty() || a.back() == '/') return a + b;
    return a + "/" + b;
}

std::string replace_all(std::string s, const std::string& from, const std::string& to) {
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

// _parse_text: Stop carries the message; the caller keeps what `root` holds.
void parse_into(Pool& pool, const std::string& d, const std::string& src, Elem* root) {
    size_t i = 0;
    const size_t n = d.size();
    if (starts(d, 0, "<?xml")) {
        const size_t j = d.find("?>");
        if (j == std::string::npos) throw Stop{src + ": unclosed declaration"};
        i = j + 2;
    }
    std::vector<Elem*> stack{root};
    auto skip_ws_comments = [&](size_t i) {
        for (;;) {
            while (i < n && ws(d[i])) ++i;
            if (starts(d, i, "<!--")) {
                const size_t j = d.find("-->", i + 4);
                if (j == std::string::npos) throw Stop{src + ": unclosed comment"};
                i = j + 3;
                continue;
            }
            return i;
        }
    };
    for (;;) {
        i = skip_ws_comments(i);
        if (i >= n) break;
        if (d[i] != '<') {
            size_t j = i;
            while (j < n && d[j] != '<' && d[j] != '>') ++j;
            if (j < n && d[j] == '>') throw Stop{src + ": stray '>' at " + std::to_string(j)};
            i = j;
            continue;
        }
        if (starts(d, i, "<![CDATA[")) {
            const size_t j = d.find("]]>", i);
            if (j == std::string::npos) throw Stop{src + ": unclosed CDATA"};
            i = j + 3;
            continue;
        }
        if (starts(d, i, "<?")) throw Stop{src + ": processing instruction at " + std::to_string(i) + " (rwxml only skips one at the start)"};
        const bool close = starts(d, i, "</");
        const size_t j = i + (close ? 2 : 1);
        size_t k = j;
        while (k < n && name_char(d[k])) ++k;
        const std::string tag = d.substr(j, k - j);
        if (tag.empty()) throw Stop{src + ": bad tag at " + std::to_string(i)};
        if (close) {
            while (k < n && ws(d[k])) ++k;
            if (k >= n || d[k] != '>') throw Stop{src + ": bad closing tag at " + std::to_string(i)};
            Elem* top = stack.back();
            stack.pop_back();
            if (top->tag != tag) throw Stop{src + ": </" + tag + "> closes <" + top->tag + ">"};
            if (stack.empty()) throw Stop{src + ": unbalanced"};   // (Python: IndexError on the next pop)
            i = k + 1;
            continue;
        }
        std::vector<std::pair<std::string, std::string>> attrs;
        size_t p = k;
        for (;;) {
            while (p < n && ws(d[p])) ++p;
            if (p < n && (d[p] == '/' || d[p] == '>')) break;
            const size_t a = p;
            while (p < n && name_char(d[p])) ++p;
            const std::string an = d.substr(a, p - a);
            while (p < n && ws(d[p])) ++p;
            if (an.empty() || p >= n || d[p] != '=') throw Stop{src + ": bad attribute in <" + tag + "> at " + std::to_string(a)};
            ++p;
            while (p < n && ws(d[p])) ++p;
            if (p >= n || (d[p] != '"' && d[p] != '\'')) throw Stop{src + ": unquoted attribute " + an};
            const char q = d[p];
            const size_t e = d.find(q, p + 1);
            if (e == std::string::npos) throw Stop{src + ": unclosed attribute value " + an};
            attrs.emplace_back(an, d.substr(p + 1, e - p - 1));
            p = e + 1;
        }
        if (int(attrs.size()) > kMaxAttributes) throw Stop{src + ": <" + tag + "> has " + std::to_string(attrs.size()) + " attributes (rwxml max 64)"};
        const bool selfclose = d[p] == '/';
        if (selfclose) {
            ++p;
            if (p >= n || d[p] != '>') throw Stop{src + ": bad self-closing tag"};
        }
        Elem* el = pool.make(tag);
        el->attrs = std::move(attrs);
        stack.back()->append(el);
        if (!selfclose) {
            stack.push_back(el);
            if (int(stack.size()) - 1 > kMaxElements) throw Stop{src + ": more than 64 open elements"};
        }
        i = p + 1;
    }
    if (stack.size() != 1) throw Stop{src + ": unclosed <" + stack.back()->tag + ">"};
}

std::vector<Elem*> tops_of(Elem* root) {
    std::vector<Elem*> tops = root->children;
    if (tops.size() == 1 && tops[0]->tag == "stategraph") tops = tops[0]->children;
    for (Elem* t : tops) t->parent = nullptr;
    return tops;
}

std::string substitute(const std::string& text, const std::vector<std::pair<std::string, std::string>>& attrs,
                       const std::string& src) {
    std::map<std::string, std::string> params;
    for (const auto& kv : attrs) params[kv.first] = kv.second;   // dict(): last wins
    std::string out;
    size_t pos = 0;
    for (;;) {
        const size_t a = text.find('$', pos);
        if (a == std::string::npos) {
            out.append(text, pos, std::string::npos);
            break;
        }
        out.append(text, pos, a - pos);
        const size_t b = text.find('$', a + 1);
        if (b == std::string::npos) throw XmlError{src + ": Replace parameters should be surrounded by $"};
        const std::string name = text.substr(a + 1, b - a - 1);
        if (name.size() >= kMaxParamLen) throw XmlError{src + ": parameter too long: " + name};
        auto it = params.find(name);
        if (it == params.end()) throw XmlError{src + ": include has no attribute " + name};
        out += it->second;
        pos = b + 1;
    }
    if (long(out.size()) - long(text.size()) > kMaxExtraReplaceSize + kReadPadding)
        throw XmlError{src + ": replaced text grows too much"};
    return out;
}

const std::string& name_or_unknown(const Elem* e) {
    static const std::string unk = "__unknown__";
    const std::string* n = e->name();
    return n && !n->empty() ? *n : unk;
}

std::string quote(const std::string& v) {
    if (v.find('"') == std::string::npos) return "\"" + v + "\"";
    if (v.find('\'') == std::string::npos) return "'" + v + "'";
    throw XmlError{"attribute value holds both quote kinds: " + v};
}

} // namespace

Members::Members(const std::vector<std::string>& stored_names, Reader reader, bool (*keep)(const std::string&))
    : reader_(std::move(reader)) {
    for (const std::string& n : stored_names) {
        std::string low;
        for (char c : n) low += c == '\\' ? '/' : c;
        low = lower(low);
        if (!keep || keep(low)) names_[low] = n;
    }
}

const std::vector<uint8_t>& Members::read(const std::string& name) const {
    const std::string low = lower(name);
    auto c = cache_.find(low);
    if (c != cache_.end()) return c->second;
    auto it = names_.find(low);
    if (it == names_.end()) throw XmlError{"archive has no member " + name};
    return cache_[low] = reader_(it->second);
}

const std::string* Elem::get(const std::string& k) const {
    const std::string* v = nullptr;
    for (const auto& a : attrs)
        if (a.first == k) v = &a.second;
    return v;
}

void Elem::set(const std::string& k, const std::string& v) {
    for (auto& a : attrs)
        if (a.first == k) {
            a.second = v;
            return;
        }
    attrs.emplace_back(k, v);
}

void Elem::append(Elem* e) {
    e->parent = this;
    children.push_back(e);
}

void Elem::insert(size_t i, Elem* e) {
    e->parent = this;
    if (i > children.size()) i = children.size();   // list.insert clamps
    children.insert(children.begin() + long(i), e);
}

void Elem::remove(Elem* e) {
    for (size_t i = 0; i < children.size(); ++i)
        if (children[i] == e) {
            children.erase(children.begin() + long(i));
            e->parent = nullptr;
            return;
        }
    throw XmlError{"remove: not a child"};
}

size_t Elem::index_of(const Elem* e) const {
    for (size_t i = 0; i < children.size(); ++i)
        if (children[i] == e) return i;
    return SIZE_MAX;
}

std::vector<Elem*> Elem::states() const {
    std::vector<Elem*> v;
    for (Elem* c : children)
        if (c->tag == "state") v.push_back(c);
    return v;
}

void Elem::iter(std::vector<Elem*>& out, const char* t) {
    if (!t || tag == t) out.push_back(this);
    for (Elem* c : children) c->iter(out, t);
}

bool Elem::same(const Elem* o) const {
    if (!key_eq(o) || children.size() != o->children.size()) return false;
    for (size_t i = 0; i < children.size(); ++i)
        if (!children[i]->same(o->children[i])) return false;
    return true;
}

Elem* Pool::clone(const Elem* e) {
    Elem* c = make(e->tag);
    c->attrs = e->attrs;
    c->children.reserve(e->children.size());
    for (const Elem* k : e->children) c->append(clone(k));
    return c;
}

std::string lower(std::string s) {
    for (char& ch : s) {
        const unsigned char c = (unsigned char)ch;
        if ((c >= 'A' && c <= 'Z') || (c >= 0xC0 && c <= 0xDE && c != 0xD7)) ch = char(c + 0x20);
    }
    return s;
}

std::vector<Elem*> parse_text(Pool& pool, const std::string& text, const std::string& src, std::vector<std::string>* errors) {
    Elem* root = pool.make("#doc");
    try {
        parse_into(pool, text, src, root);
    } catch (const Stop& st) {
        if (!errors) throw XmlError{st.msg};
        errors->push_back(st.msg);
    }
    return tops_of(root);
}

namespace {

struct Loader {
    Pool& pool;
    const MemberSource& src;
    LoadStats* stats;
    bool missing_ok;
    std::string root_dir;

    // MemberSource.label: ntpath.normpath(posixpath.relpath(key, root_dir))
    std::string label(const std::string& key) const {
        std::string r = key;
        if (!root_dir.empty() && key.compare(0, root_dir.size() + 1, root_dir + "/") == 0) r = key.substr(root_dir.size() + 1);
        return replace_all(r, "/", "\\");
    }

    std::string read(const std::string& key) {
        const std::vector<uint8_t>& b = src.members->read(key);
        return std::string(b.begin(), b.end());
    }

    std::vector<Elem*> parse_file(const std::string& key, const std::vector<std::pair<std::string, std::string>>* params,
                                  int depth) {
        if (depth > 32) throw XmlError{"include recursion at " + key};
        std::string text = "<stategraph>\n" + read(key) + "</stategraph>\n";
        if (params && params->size() > 1) text = substitute(text, *params, key);
        std::vector<std::string> errs;
        std::vector<Elem*> tops = parse_text(pool, text, label(key), &errs);
        for (const std::string& e : errs) stats->errors.push_back(e);
        std::vector<Elem*> out;
        for (Elem* t : tops) expand(t, depth, out);
        return out;
    }

    void expand(Elem* e, int depth, std::vector<Elem*>& out) {
        if (e->tag == "include") {
            const std::string* fn = e->get("filename");
            if (!fn) throw XmlError{"include without filename"};
            const std::string f = replace_all(*fn, "\\", "/");
            const std::string key = posix_normpath(posix_join(root_dir, f));
            if (!src.members->has(lower(key))) {
                if (!missing_ok) throw XmlError{"missing include " + f};
                stats->missing.push_back(*fn);
                return;
            }
            const std::vector<std::pair<std::string, std::string>> params = e->attrs;
            std::vector<Elem*> r = parse_file(key, &params, depth + 1);
            out.insert(out.end(), r.begin(), r.end());
            return;
        }
        std::vector<Elem*> kids;
        for (Elem* c : e->children) expand(c, depth, kids);
        e->children.clear();
        for (Elem* k : kids) e->append(k);
        out.push_back(e);
    }
};

Elem* first_state(const std::vector<Elem*>& tops, const std::string& what) {
    for (Elem* t : tops)
        if (t->tag == "state") return t;
    throw XmlError{what + ": no state"};
}

} // namespace

Elem* load_graph(Pool& pool, const MemberSource& src, LoadStats* stats, bool missing_ok) {
    LoadStats dummy;
    Loader L{pool, src, stats ? stats : &dummy, missing_ok, ""};
    const std::string root = replace_all(src.root_member, "\\", "/");
    L.root_dir = posix_dirname(root);
    return first_state(L.parse_file(root, nullptr, 0), root);
}

Elem* load_text_graph(Pool& pool, const std::string& text, const std::string& label, LoadStats* stats) {
    std::vector<std::string> errs;
    std::vector<Elem*> tops = parse_text(pool, "<stategraph>\n" + text + "</stategraph>\n", label, &errs);
    for (const std::string& e : errs) stats->errors.push_back(e);
    for (Elem* t : tops) {
        std::vector<Elem*> all = t->iter_list("include");
        if (!all.empty()) throw XmlError{label + ": unexpected <include> in a written graph"};
    }
    return first_state(tops, label);
}

std::string to_text(const Elem* e, int indent) {
    const std::string pad(size_t(indent) * 4, ' ');
    std::string a;
    for (const auto& kv : e->attrs) a += " " + kv.first + "=" + quote(kv.second);
    if (e->children.empty()) return pad + "<" + e->tag + a + "/>\n";
    std::string s = pad + "<" + e->tag + a + ">\n";
    for (const Elem* c : e->children) s += to_text(c, indent + 1);
    s += pad + "</" + e->tag + ">\n";
    return s;
}

std::string write_graph(const Elem* e, const std::vector<std::string>& header) {
    std::string txt;
    for (const std::string& h : header) txt += "<!-- " + replace_all(h, "--", "- -") + " -->\n";
    txt += to_text(e);
    return replace_all(txt, "\n", "\r\n");
}

std::string state_path(const Elem* e) {
    std::vector<std::string> out;
    for (; e; e = e->parent)
        if (e->tag == "state") out.push_back(name_or_unknown(e));   // Python: e.name or "__unknown__"
    std::string r;
    for (size_t i = out.size(); i-- > 0;) {
        r += out[i];
        if (i) r += ".";
    }
    return r;
}

Elem* owner_state(const Elem* e) {
    Elem* p = e->parent;
    while (p && p->tag != "state") p = p->parent;
    return p;
}

Elem* find(Elem* state, const std::string& s, bool parent) {
    const size_t dot = s.rfind('.');
    if (dot != std::string::npos) {
        Elem* h = find(state, s.substr(0, dot), true);
        return h ? find(h, s.substr(dot + 1), false) : nullptr;
    }
    for (Elem* c : state->children)
        if (c->tag == "state" && name_or_unknown(c) == s) return c;
    if (!parent) return nullptr;
    if (name_or_unknown(state) == s) return state;
    Elem* p = owner_state(state);
    return p ? find(p, s, true) : nullptr;
}

Elem* by_path(Elem* root, const std::string& path) {
    std::vector<std::string> parts;
    size_t a = 0;
    for (;;) {
        const size_t b = path.find('.', a);
        parts.push_back(path.substr(a, b == std::string::npos ? std::string::npos : b - a));
        if (b == std::string::npos) break;
        a = b + 1;
    }
    const std::string* rn = root->name();
    if ((rn ? *rn : std::string()) != parts[0]) return nullptr;
    Elem* cur = root;
    for (size_t i = 1; i < parts.size(); ++i) {
        Elem* nxt = nullptr;
        for (Elem* c : cur->children) {
            const std::string* cn = c->name();
            if (c->tag == "state" && cn && *cn == parts[i]) {
                nxt = c;
                break;
            }
        }
        if (!nxt) return nullptr;
        cur = nxt;
    }
    return cur;
}

bool is_descendant(const Elem* anc, const Elem* e) {
    for (; e; e = e->parent)
        if (e == anc) return true;
    return false;
}

void set_parents(Elem* e, Elem* p) {
    e->parent = p;
    for (Elem* c : e->children) set_parents(c, e);
}

} // namespace graph
} // namespace offboard_conv
