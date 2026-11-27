"""The OffBoard vault's source (session 30): retail Skate 3 values in the mod's own (sk83_na_m) class schema.

vault_offboard.py / vault_separate.py build the mod's vault from a Source: a read-only view that behaves like a
SkateToolkit vault Database of the classes in scope (vault_spec.py), where
  * the SCHEMA (class layout sizes and header words, field definitions, the rows in scope with their parents, the
    attribute type table) is tables/vault_schema.tsv: layout metadata recorded once from sk83_na_m, exactly what
    mods/offboard/generated/attribsys/classes/*.h encode, so the mod's C++ code does not change;
  * every VALUE comes from retail Skate 3's db.big (the player's copy; db.big.toolkit_original here).

Rules (the C++ port reproduces exactly these):
  1. A schema field has a retail value when retail's class defines the same key with the same type name, size,
     max count and layout / array flags (flags & 0x3). For the vault_spec.ADD_FIELDS classes (whose fields become
     keyed entries of the offboard_ext_<class> classes) only type, size, max count and the array flag must match:
     their layout offsets may differ (retail physics_airstates / physics_jump / physics_feet moved them).
  2. Every row in scope must exist in retail with the schema's parent (checked; the build stops otherwise).
  3. A row (Source.row) = retail's row record: retail's own entries of schema fields (retail-only fields' entries
     are dropped), retail's entry / node flags, type list (the types the schema knows), key shift (a hash table
     size hint: attribsys re-inserts every entry at load, Collection::Collection), export id; the layout = retail's
     layout bytes moved field by field to the schema offsets (identical for every class in scope), the padding
     between fields as retail has it when the layouts coincide, zero otherwise.
  4. raw_value resolves like the game (own entry, then parents, then the row's layout), on retail's rows.
  5. vault_spec.REFSPEC_ARRAY_FILTER: array fields whose elements reference a row of another class through an
     Attrib::RefSpec keep only the elements whose row is in the mod's row set (no dangling references).
Fields of the schema retail does not define get no value (Source.missing lists them); the build reports them.
"""

import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import _paths  # noqa: E402
sys.path.insert(0, os.path.join(_paths.REX, "SkateToolkit"))
from skate_toolkit.formats import vault as V  # noqa: E402
from skate_toolkit.formats import vault_build as VB  # noqa: E402
import vault_spec as S  # noqa: E402

H = V.string_hash64
TABLES = os.path.join(HERE, "tables")
SCHEMA_TSV = os.path.join(TABLES, "vault_schema.tsv")
NAMES_TXT = os.path.join(TABLES, "attrib_names_used.txt")


def table_names():
    """The names the build needs (tables/attrib_names_used.txt)."""
    out = []
    for line in open(NAMES_TXT, encoding="utf-8"):
        line = line.strip()
        if line and not line.startswith("#"):
            out.append(line)
    return out


class _ClassRecord:
    """Stands in for the vault holding a class record: .vlt = the 40-byte Attrib::ClassLoadData at offset 0."""

    def __init__(self, cid, nrows, nfields, layout, h7, h8):
        self.vlt = struct.pack(">QIIIIIIHH", cid, nrows, nfields, 0, 0, 0, layout, h7, h8)


class Schema:
    def __init__(self, path=SCHEMA_TSV):
        self.classes = {}       # cid -> (name, layout, h7, h8)
        self.fields = {}        # cid -> [Field]
        self.rows = {}          # cid -> [(kid, name, parent)]
        self.types = []         # [(name, size)]
        for line in open(path, encoding="utf-8"):
            if line.startswith("#") or not line.strip():
                continue
            p = line.rstrip("\n").split("\t")
            if p[0] == "class":
                cid = int(p[2], 16)
                assert cid == H(p[1]), p
                self.classes[cid] = (p[1], int(p[3]), int(p[4]), int(p[5]))
                self.fields[cid] = []
                self.rows[cid] = []
            elif p[0] == "field":
                f = V.Field()
                f.key, f.name, f.type = int(p[2], 16), p[3], p[4]
                f.type_id = H(f.type)
                f.offset, f.size, f.max, f.flags, f.align = (int(x) for x in p[5:10])
                self.fields[H(p[1])].append(f)
            elif p[0] == "row":
                self.rows[H(p[1])].append((int(p[2], 16), p[3], 0 if p[4] == "-" else int(p[4], 16)))
            elif p[0] == "type":
                self.types.append((p[1], int(p[2])))
            else:
                raise ValueError(line)


class Source:
    """Database-like view: schema from tables/vault_schema.tsv, values from retail db.big (rules in the module doc)."""

    def __init__(self, names, retail_db=None):
        self.retail_db = retail_db or _paths.RETAIL_DB
        self.r = V.load_skate3(self.retail_db, names)
        self.names = names
        sc = self.schema = Schema()
        for cid, fl in sc.fields.items():
            names.add(sc.classes[cid][0])
            names.add_many(f.name for f in fl if f.name != "%016x" % f.key)
        for cid, rl in sc.rows.items():
            names.add_many(n for k, n, _ in rl if n != "%016x" % k)
        self.type_names = {H(t): t for t, _ in sc.types}
        self.classes = {}
        self.collections = {}
        self._parent = {}
        for cid, (nm, lay, h7, h8) in sc.classes.items():
            self.classes[cid] = (_ClassRecord(cid, len(sc.rows[cid]), len(sc.fields[cid]), lay, h7, h8), 0)
            for kid, rn, par in sc.rows[cid]:
                self.collections[(cid, kid)] = None
                self._parent[(cid, kid)] = par
        self.ext = {H(c) for c in S.ADD_FIELDS if c not in S.NEW_CLASSES}
        self._rf = {}
        self.missing = []       # (class, field): schema fields retail does not define (compatibly)
        for cid in sc.classes:
            rfields = {g.key: g for g in self.r.fields(cid)} if cid in self.r.classes else {}
            for f in sc.fields[cid]:
                g = rfields.get(f.key)
                ok = g is not None and g.type == f.type and g.size == f.size and g.max == f.max and \
                    (g.flags & 0x1) == (f.flags & 0x1) and (cid in self.ext or (g.flags & 0x3) == (f.flags & 0x3))
                if ok:
                    self._rf[(cid, f.key)] = g
                else:
                    self.missing.append((sc.classes[cid][0], f.name))
        bad = []
        for (cid, kid), par in self._parent.items():
            if (cid, kid) not in self.r.collections:
                bad.append("%s/%s: no retail row" % (sc.classes[cid][0], names(kid)))
            elif self.r.collection_header(cid, kid)["parent"] != par:
                bad.append("%s/%s: retail parent %s, schema %s" % (sc.classes[cid][0], names(kid),
                                                                  names(self.r.collection_header(cid, kid)["parent"]),
                                                                  names(par)))
        if bad:
            raise SystemExit("retail db.big does not match the mod's row set:\n  " + "\n  ".join(bad))
        self._filter = {}
        for (c, fn), (rc, off) in S.REFSPEC_ARRAY_FILTER.items():
            cid = H(c)
            f = next(x for x in sc.fields[cid] if x.name == fn)
            self._filter[(cid, f.key)] = ({k for k, _, _ in sc.rows[H(rc)]}, off)
        self.filtered = []      # (class, row, field, retail count, kept count)

    # --- schema
    def fields(self, cid):
        return list(self.schema.fields[cid])

    def class_collections(self, cid):
        return [k for k, _, _ in self.schema.rows[cid]]

    def collection_header(self, cid, kid):
        return {"id": kid, "cls": cid, "parent": self._parent[(cid, kid)]}

    def key_shift(self, cid, kid):
        h = self.r.collection_header(cid, kid)
        return struct.unpack_from(">I", h["v"].vlt, h["off"] + 28)[0]

    def type_table(self):
        return list(self.schema.types)

    def retail_field(self, cid, f):
        return self._rf.get((cid, f.key))

    # --- values
    def _filter_array(self, cid, kid, key, raw):
        flt = self._filter.get((cid, key))
        if flt is None or raw is None:
            return raw
        rows, off = flt
        alloc, count, esize, enc = struct.unpack_from(">HHHH", raw, 0)
        assert not (enc & 0x8000) and alloc == count, "array header"
        els = [raw[8 + i * esize:8 + (i + 1) * esize] for i in range(count)]
        keep = [e for e in els if struct.unpack_from(">Q", e, off)[0] in rows]
        if len(keep) != count:
            self.filtered.append((self.schema.classes[cid][0], self.names(kid), self.names(key), count, len(keep)))
        return struct.pack(">HHHH", len(keep), len(keep), esize, enc) + b"".join(keep)

    def _owner(self, cid, kid, key):
        cur = kid
        while cur:
            h = self.r.collection_header(cid, cur)
            if key in h["entries"]:
                return cur
            cur = h["parent"]
        return None

    def raw_value(self, cid, kid, f):
        g = self._rf.get((cid, f.key))
        if g is None:
            return None
        r = self.r.raw_value(cid, kid, g)
        if r is None or (cid, f.key) not in self._filter or r[0] != "entry":
            return r
        return r[0], self._filter_array(cid, self._owner(cid, kid, f.key), f.key, r[1])

    def resolved(self, cid, kid, f, resolved_fn):
        """vault_offboard.resolved() of the retail value (strings resolved)."""
        g = self._rf.get((cid, f.key))
        if g is None:
            return None
        if (cid, f.key) in self._filter:
            return self.raw_value(cid, kid, f)[1], ()     # no pointers in these arrays (asserted in row())
        return resolved_fn(self.r, cid, kid, g)

    def row(self, cid, kid):
        """The row record (VB.Collection) the build writes: rule 3."""
        rr = VB.decompile_row(self.r, cid, kid)
        keep = []
        for e in rr.entries:
            g = self._rf.get((cid, e.key))
            if g is None:
                continue
            if (cid, e.key) in self._filter:
                raw = self._filter_array(cid, kid, e.key, e.value.raw)
                assert not e.value.strings and not e.value.inner
                e.value = VB.Value(raw)
            keep.append(e)
        rr.entries = keep
        rr.types = [t for t in (rr.types or []) if t in self.type_names]
        lay = self.schema.classes[cid][1]
        if lay and rr.layout is not None:
            lf = [f for f in self.schema.fields[cid] if f.flags & 0x2]
            same = len(rr.layout.raw) == lay and all(
                self._rf.get((cid, f.key)) is not None and self._rf[(cid, f.key)].offset == f.offset for f in lf)
            if not same:
                raw = bytearray(lay)
                strings, inner = [], []
                for f in lf:
                    g = self._rf.get((cid, f.key))
                    if g is None or not (g.flags & 0x2):
                        continue
                    raw[f.offset:f.offset + f.size] = rr.layout.raw[g.offset:g.offset + g.size]
                    d = f.offset - g.offset
                    strings += [(o + d, s) for o, s in rr.layout.strings if g.offset <= o < g.offset + g.size]
                    inner += [(o + d, s, x) for o, s, x in rr.layout.inner if g.offset <= o < g.offset + g.size]
                rr.layout = VB.Value(bytes(raw), strings, inner)
        elif lay:
            rr.layout = None
        return rr

    def report(self):
        L = ["schema fields without a retail value (no entry written, accessor returns the default): %d" % len(self.missing)]
        L += ["  %s.%s" % x for x in self.missing]
        L.append("arrays filtered (REFSPEC_ARRAY_FILTER): %d" % len(set(self.filtered)))
        L += ["  %s/%s.%s: retail %d elements -> %d" % x for x in sorted(set(self.filtered))]
        return L
