// mods/offboard/convert/graph_xml.h - state-graph XML as Skate 1 reads it: C++ port of
// mods/offboard/tools/data/graph_xml.py (rwxml + StateParser rules, State::Find, the writer). The Python module is the
// reference; every function here mirrors the function of the same name there (order, first / last match rules).
//
// Text is latin-1: a std::string holds the file's bytes, one char per byte, no decoding of any kind.
#pragma once
#include <cstdint>
#include <deque>
#include <functional>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace offboard_conv {
namespace graph {

struct XmlError {
    std::string msg;
};

// Elem(tag, attrs (ordered (name, value) list, duplicates kept), children). Elements live in a Pool and are never freed
// individually; `children` and `parent` are plain links (Python's object identity).
struct Elem {
    std::string tag;
    std::vector<std::pair<std::string, std::string>> attrs;
    std::vector<Elem*> children;
    Elem* parent = nullptr;

    // XMLAttributeMap semantics: the last duplicate wins. nullptr = absent (Python None).
    const std::string* get(const std::string& k) const;
    // Python Elem.set: replaces the FIRST entry of the key in place, appends when the key is new.
    void set(const std::string& k, const std::string& v);
    const std::string* name() const { return get("name"); }
    void append(Elem* e);
    void insert(size_t i, Elem* e);
    void remove(Elem* e);                 // first occurrence (identity)
    size_t index_of(const Elem* e) const; // identity; npos-like SIZE_MAX when absent
    std::vector<Elem*> states() const;
    // pre-order (document order) walk, the element itself first; tag "" = every element
    void iter(std::vector<Elem*>& out, const char* tag = nullptr);
    std::vector<Elem*> iter_list(const char* tag = nullptr) {
        std::vector<Elem*> v;
        iter(v, tag);
        return v;
    }
    bool same(const Elem* o) const;       // tag, attributes in order, children (recursive)
    bool key_eq(const Elem* o) const { return tag == o->tag && attrs == o->attrs; }
};

class Pool {
public:
    Elem* make(const std::string& tag) {
        store_.emplace_back();
        store_.back().tag = tag;
        return &store_.back();
    }
    Elem* clone(const Elem* e);           // deep copy, parent = nullptr
private:
    std::deque<Elem> store_;
};

// latin-1 str.lower() (A-Z and U+00C0..U+00DE except U+00D7).
std::string lower(std::string s);

// parse_text: the top-level elements of one text (the <stategraph> wrapper removed). On a parse error the elements
// built so far are kept and the message goes to *errors (errors == nullptr: throws XmlError).
std::vector<Elem*> parse_text(Pool& pool, const std::string& text, const std::string& src, std::vector<std::string>* errors);

// The archive members a graph build reads: lower-case member path ("data/state/x.xml") -> stored name, the bytes
// read on first use (graph_source.members: callables).
class Members {
public:
    using Reader = std::function<std::vector<uint8_t>(const std::string& stored_name)>;
    Members(const std::vector<std::string>& stored_names, Reader reader, bool (*keep)(const std::string& lower_name));
    bool has(const std::string& lower_name) const { return names_.count(lower_name) != 0; }
    const std::vector<uint8_t>& read(const std::string& name) const;   // any case; throws XmlError when missing
private:
    std::map<std::string, std::string> names_;   // a repeated lower name keeps the last stored one (dict)
    Reader reader_;
    mutable std::map<std::string, std::vector<uint8_t>> cache_;
};

// The include source of load_graph (graph_xml.MemberSource).
struct MemberSource {
    const Members* members = nullptr;
    std::string root_member;             // "data/state/MotionGraph_OnBoard.xml"
};

struct LoadStats {
    std::vector<std::string> errors;
    std::vector<std::string> missing;
};

// load_graph: parses the root member and expands every <include> as StateParser does; returns the first top-level state.
Elem* load_graph(Pool& pool, const MemberSource& src, LoadStats* stats, bool missing_ok);
// A written graph file read back (no includes allowed): its first top-level state.
Elem* load_text_graph(Pool& pool, const std::string& text, const std::string& label, LoadStats* stats);

// to_text / write_graph: the file bytes (header comment lines, 4-space indent, CRLF).
std::string to_text(const Elem* e, int indent = 0);
std::string write_graph(const Elem* e, const std::vector<std::string>& header);

std::string state_path(const Elem* e);
Elem* owner_state(const Elem* e);
Elem* find(Elem* state, const std::string& s, bool parent = true);
Elem* by_path(Elem* root, const std::string& path);
bool is_descendant(const Elem* anc, const Elem* e);
void set_parents(Elem* e, Elem* p = nullptr);   // graph_convert._parent

} // namespace graph
} // namespace offboard_conv
