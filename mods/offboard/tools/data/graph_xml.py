"""State-graph XML as Skate 1 reads it (lane F).

Python port of the parse rules of Skate 1's loader, so the merged graphs are checked the way the game
will read them:
  rwxml        packages/rwxml/1.01.00/source/rwparser.cpp: optional <?xml ...?> at the very start,
               <!-- --> comments and white space skipped, CDATA ignored, element / attribute names
               from gAlphaNumeric ("0-9a-zA-Z_.,%[]:\\-'&+;"), values in "" or '' up to the next
               quote, NO entity decoding of attribute values (XMLAttributeMap.h copies the raw
               bytes), at most 64 attributes per element and 64 open elements per parsed file
               (MAX_ATTRIBUTES / MAX_ELEMENTS, the <stategraph> wrapper counts as one).
  StateParser  sk8/code/state/StateParser.cpp: each file is wrapped in <stategraph>..</stategraph>;
               <include filename=".." P1=".." ...> parses filename relative to the ROOT graph's
               directory (mRootPath is inherited, not the including file's) below the parent state;
               only when the include has more attributes than filename, every "$name$" of the
               included file's text is replaced by the include attribute "name" (name < 25 chars,
               asserted to exist; the replaced text may grow by at most 1024 bytes).
               state / transition / expression / condition / behaviour / hook / param build graph
               objects; anything else prints "Unknown" and is ignored.
  State::Find  sk8/code/state/StateState.cpp:133 (non-const, used by Transition::Process and the
               interruptable target): split at the LAST '.', resolve the head with parent search,
               then the tail among the head's children only; a single name is looked up in the
               children, then the state's own name, then recursively in the parent.

Element model: Elem(tag, attrs (ordered list of (name, value)), children).
"""

import ntpath
import os
import posixpath
import re

NAME_CHARS = set("0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_.,%[]:\\-'&+;")
MAX_ATTRIBUTES = 64
MAX_ELEMENTS = 64
MAX_PARAM_LEN = 25
MAX_EXTRA_REPLACE_SIZE = 1024
READ_PADDING = 256


class XmlError(Exception):
    pass


class Elem:
    __slots__ = ("tag", "attrs", "children", "parent", "src")

    def __init__(self, tag, attrs=None, children=None, src=None):
        self.tag = tag
        self.attrs = list(attrs or [])
        self.children = list(children or [])
        self.parent = None
        self.src = src
        for c in self.children:
            c.parent = self

    # attribute map: XMLAttributeMap is an eastl::map<string,string> (last duplicate wins)
    def get(self, k, default=None):
        v = default
        for n, val in self.attrs:
            if n == k:
                v = val
        return v

    def set(self, k, v):
        for i, (n, _) in enumerate(self.attrs):
            if n == k:
                self.attrs[i] = (k, v)
                return
        self.attrs.append((k, v))

    @property
    def name(self):
        return self.get("name")

    def append(self, e):
        e.parent = self
        self.children.append(e)

    def insert(self, i, e):
        e.parent = self
        self.children.insert(i, e)

    def remove(self, e):
        self.children.remove(e)
        e.parent = None

    def states(self):
        return [c for c in self.children if c.tag == "state"]

    def iter(self, tag=None):
        if tag is None or self.tag == tag:
            yield self
        for c in self.children:
            yield from c.iter(tag)

    def clone(self):
        e = Elem(self.tag, list(self.attrs), [c.clone() for c in self.children], self.src)
        return e

    def key(self):
        return (self.tag, tuple(self.attrs))

    def same(self, other):
        """Structural equality (tag, attributes in order, children)."""
        return self.key() == other.key() and len(self.children) == len(other.children) and \
            all(a.same(b) for a, b in zip(self.children, other.children))

    def __repr__(self):
        return "<%s %s>" % (self.tag, " ".join('%s="%s"' % a for a in self.attrs))


# ------------------------------------------------------------------ rwxml port

_ws = " \t\n\r"


def parse_text(text, src="?", errors=None):
    """rwxml + the StateParser callbacks' element stack: returns the top-level elements of one parsed
    text (the <stategraph> wrapper is removed). Where rwxml's Parse() would return false the parse
    stops and what was built so far is kept, as in the game (the error goes to `errors`; without an
    `errors` list it raises XmlError). EndDocument (and so the root graph's Process(), which resolves
    transitions) only runs when the outermost element closes."""
    try:
        return _parse_text(text, src)
    except _Stop as st:
        if errors is None:
            raise XmlError(st.msg)
        errors.append(st.msg)
        tops = st.root.children
        if len(tops) == 1 and tops[0].tag == "stategraph":
            tops = tops[0].children
        for t in tops:
            t.parent = None
        return tops


class _Stop(Exception):
    def __init__(self, msg, root):
        self.msg, self.root = msg, root


def _parse_text(text, src):
    d = text
    i = 0
    n = len(d)
    root = Elem("#doc")
    if d.startswith("<?xml"):
        j = d.find("?>")
        if j < 0:
            raise _Stop("%s: unclosed declaration" % src, root)
        i = j + 2
    stack = [root]

    def skip_ws_comments(i):
        while True:
            while i < n and d[i] in _ws:
                i += 1
            if d.startswith("<!--", i):
                j = d.find("-->", i + 4)
                if j < 0:
                    raise _Stop("%s: unclosed comment" % src, root)
                i = j + 3
                continue
            return i

    while True:
        i = skip_ws_comments(i)
        if i >= n:
            break
        if d[i] != "<":
            j = i
            while j < n and d[j] not in "<>":
                j += 1
            if j < n and d[j] == ">":
                raise _Stop("%s: stray '>' at %d" % (src, j), root)
            i = j
            continue
        if d.startswith("<![CDATA[", i):
            j = d.find("]]>", i)
            if j < 0:
                raise _Stop("%s: unclosed CDATA" % src, root)
            i = j + 3
            continue
        if d.startswith("<?", i):
            raise _Stop("%s: processing instruction at %d (rwxml only skips one at the start)" % (src, i), root)
        close = d.startswith("</", i)
        j = i + (2 if close else 1)
        k = j
        while k < n and d[k] in NAME_CHARS:
            k += 1
        tag = d[j:k]
        if not tag:
            raise _Stop("%s: bad tag at %d" % (src, i), root)
        if close:
            while k < n and d[k] in _ws:
                k += 1
            if k >= n or d[k] != ">":
                raise _Stop("%s: bad closing tag at %d" % (src, i), root)
            top = stack.pop()
            if top.tag != tag:
                raise _Stop("%s: </%s> closes <%s>" % (src, tag, top.tag), root)
            i = k + 1
            continue
        attrs = []
        p = k
        while True:
            while p < n and d[p] in _ws:
                p += 1
            if p < n and d[p] in "/>":
                break
            a = p
            while p < n and d[p] in NAME_CHARS:
                p += 1
            an = d[a:p]
            while p < n and d[p] in _ws:
                p += 1
            if not an or p >= n or d[p] != "=":
                raise _Stop("%s: bad attribute in <%s> at %d" % (src, tag, a), root)
            p += 1
            while p < n and d[p] in _ws:
                p += 1
            q = d[p] if p < n else ""
            if q not in "\"'":
                raise _Stop("%s: unquoted attribute %s" % (src, an), root)
            e = d.find(q, p + 1)
            if e < 0:
                raise _Stop("%s: unclosed attribute value %s" % (src, an), root)
            attrs.append((an, d[p + 1:e]))
            p = e + 1
        if len(attrs) > MAX_ATTRIBUTES:
            raise _Stop("%s: <%s> has %d attributes (rwxml max %d)" % (src, tag, len(attrs), MAX_ATTRIBUTES), root)
        selfclose = d[p] == "/"
        if selfclose:
            p += 1
            if p >= n or d[p] != ">":
                raise _Stop("%s: bad self-closing tag" % src, root)
        el = Elem(tag, attrs, src=src)
        stack[-1].append(el)
        if not selfclose:
            stack.append(el)
            if len(stack) - 1 > MAX_ELEMENTS:
                raise _Stop("%s: more than %d open elements" % (src, MAX_ELEMENTS), root)
        i = p + 1
    if len(stack) != 1:
        raise _Stop("%s: unclosed <%s>" % (src, stack[-1].tag), root)
    tops = root.children
    if len(tops) == 1 and tops[0].tag == "stategraph":
        tops = tops[0].children
    for t in tops:
        t.parent = None
    return tops


def max_depth(e):
    return 1 + max((max_depth(c) for c in e.children), default=0)


def substitute(text, params, src="?"):
    """StateParser::Parse "$name$" replacement (only called when the include has parameters)."""
    out = []
    pos = 0
    while True:
        a = text.find("$", pos)
        if a < 0:
            out.append(text[pos:])
            break
        out.append(text[pos:a])
        b = text.find("$", a + 1)
        if b < 0:
            raise XmlError("%s: Replace parameters should be surrounded by $" % src)
        name = text[a + 1:b]
        if len(name) >= MAX_PARAM_LEN:
            raise XmlError("%s: parameter %r too long" % (src, name))
        if name not in params:
            raise XmlError("%s: include has no attribute %r" % (src, name))
        out.append(params[name])
        pos = b + 1
    res = "".join(out)
    if len(res) - len(text) > MAX_EXTRA_REPLACE_SIZE + READ_PADDING:
        raise XmlError("%s: replaced text grows by %d bytes (max %d)" % (src, len(res) - len(text), MAX_EXTRA_REPLACE_SIZE))
    return res


def read_text(path):
    with open(path, "rb") as f:
        return f.read().decode("latin-1")


class FileSource:
    """Graph files on disk (the root graph's directory = the include root)."""

    def __init__(self, path, root_dir=None):
        self.path = path
        self.root_dir = root_dir or os.path.dirname(path)

    def root(self):
        return self.path

    def resolve(self, fn):
        p = os.path.join(self.root_dir, fn.replace("\\", "/"))
        if not os.path.exists(p):
            # FileLoader paths are case-insensitive on the console
            p = _ci_path(self.root_dir, fn.replace("\\", "/"))
        return p

    def label(self, key):
        return os.path.relpath(key, self.root_dir)

    def read(self, key):
        return read_text(key)


class MemberSource:
    """Graph files as members of a .big archive (session 30: the build reads miscload.big, no extracted copies).
    members: {lower-case member path ("data/state/x.xml"): bytes or a callable returning bytes};
    root_member: the root graph's member path. Includes resolve below the root member's directory,
    case-insensitively; labels (error messages, merge_log.tsv) are what the extracted-file build printed on
    Windows: the root file's name, an include's filename attribute with '/' -> '\\' (ntpath.normpath)."""

    def __init__(self, members, root_member):
        self.members = members
        self.root_member = root_member.replace("\\", "/")
        self.root_dir = posixpath.dirname(self.root_member)

    def root(self):
        return self.root_member

    def resolve(self, fn):
        key = posixpath.normpath(posixpath.join(self.root_dir, fn.replace("\\", "/")))
        if key.lower() not in self.members:
            raise XmlError("missing include %s" % fn.replace("\\", "/"))
        return key

    def label(self, key):
        return ntpath.normpath(posixpath.relpath(key, self.root_dir))

    def read(self, key):
        d = self.members[key.lower()]
        return (d() if callable(d) else d).decode("latin-1")


def load_graph(path, root_dir=None, stats=None, missing_ok=False, source=None):
    """Parses a graph file and expands every <include> the way StateParser does (the included file's
    top-level elements replace the include element). Returns the root state Elem. `source`: where the
    files come from (default FileSource(path, root_dir); the build passes a MemberSource)."""
    src = source or FileSource(path, root_dir)
    stats = stats if stats is not None else {}

    def parse_file(p, params, depth):
        if depth > 32:
            raise XmlError("include recursion at %s" % p)
        text = "<stategraph>\n" + src.read(p) + "</stategraph>\n"
        if params is not None and len(params) > 1:
            text = substitute(text, {k: v for k, v in params}, p)
        errs = []
        tops = parse_text(text, src.label(p), errs)
        for er in errs:
            stats.setdefault("errors", []).append(er)
            if depth == 0:
                stats["root_unclosed"] = True
        stats.setdefault("files", []).append(src.label(p))
        stats["max_file_depth"] = max(stats.get("max_file_depth", 0), max((max_depth(t) for t in tops), default=0) + 1)
        out = []
        for t in tops:
            out.extend(expand(t, depth))
        return out

    def expand(e, depth):
        if e.tag == "include":
            fn = e.get("filename")
            if fn is None:
                raise XmlError("include without filename")
            try:
                p = src.resolve(fn)
            except XmlError:
                if not missing_ok:
                    raise
                stats.setdefault("missing", []).append(fn)
                return []
            return parse_file(p, e.attrs, depth + 1)
        kids = []
        for c in e.children:
            kids.extend(expand(c, depth))
        e.children = []
        for k in kids:
            e.append(k)
        return [e]

    tops = parse_file(src.root(), None, 0)
    states = [t for t in tops if t.tag == "state"]
    if not states:
        raise XmlError("%s: no state" % src.root())
    return states[0]


def _ci_path(root, rel):
    cur = root
    for part in rel.split("/"):
        hit = [x for x in os.listdir(cur) if x.lower() == part.lower()]
        if not hit:
            raise XmlError("missing include %s" % rel)
        cur = os.path.join(cur, hit[0])
    return cur


def load_plain(path):
    """A file with no includes (e.g. lane E's extracted subtrees): its first top-level element."""
    t = read_text(path)
    if t.startswith("<?xml"):
        t = t[t.index("?>") + 2:]
    tops = parse_text("<stategraph>\n" + t + "</stategraph>\n", os.path.basename(path))
    return [x for x in tops if x.tag == "state"][0]


# ------------------------------------------------------------------ writing

def _q(v):
    if '"' not in v:
        return '"%s"' % v
    if "'" not in v:
        return "'%s'" % v
    raise XmlError("attribute value holds both quote kinds: %r" % v)


def to_text(e, indent=0, step="    "):
    """Raw values (the game does not decode entities), self-closing empty elements."""
    pad = step * indent
    a = "".join(" %s=%s" % (k, _q(v)) for k, v in e.attrs)
    if not e.children:
        return "%s<%s%s/>\n" % (pad, e.tag, a)
    s = ["%s<%s%s>\n" % (pad, e.tag, a)]
    for c in e.children:
        s.append(to_text(c, indent + 1, step))
    s.append("%s</%s>\n" % (pad, e.tag))
    return "".join(s)


def write_graph(e, path, header=None):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    txt = ""
    if header:
        txt += "".join("<!-- %s -->\n" % h.replace("--", "- -") for h in header)
    txt += to_text(e)
    with open(path, "wb") as f:
        f.write(txt.replace("\n", "\r\n").encode("latin-1"))


# ------------------------------------------------------------------ paths / Find

def state_path(e):
    out = []
    while e is not None:
        if e.tag == "state":
            out.append(e.name or "__unknown__")
        e = e.parent
    return ".".join(reversed(out))


def owner_state(e):
    e = e.parent
    while e is not None and e.tag != "state":
        e = e.parent
    return e


def find(state, s, parent=True):
    """StateGraph::State::Find (non-const)."""
    if "." in s:
        head, tail = s.rsplit(".", 1)
        h = find(state, head, True)
        return find(h, tail, False) if h is not None else None
    for c in state.children:
        if c.tag == "state" and (c.name or "__unknown__") == s:
            return c
    if not parent:
        return None
    if (state.name or "__unknown__") == s:
        return state
    p = owner_state(state)
    return find(p, s, True) if p is not None else None


def by_path(root, path):
    parts = path.split(".")
    if (root.name or "") != parts[0]:
        return None
    cur = root
    for p in parts[1:]:
        nxt = None
        for c in cur.children:
            if c.tag == "state" and c.name == p:
                nxt = c
                break
        if nxt is None:
            return None
        cur = nxt
    return cur


def is_descendant(anc, e):
    while e is not None:
        if e is anc:
            return True
        e = e.parent
    return False
