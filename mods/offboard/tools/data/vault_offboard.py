"""Lane F: Skate 3 OffBoard vault data -> Skate 1 skater.vlt / skater.bin (Xbox, big-endian).

python tools/data/vault_offboard.py build    [--out DIR]   Skate 1 vault + OffBoard classes/fields/rows
python tools/data/vault_offboard.py verify   [--out DIR]   read back: Skate 1 values unchanged, new = the source
python tools/data/vault_offboard.py headers  [--out DIR]   C++ accessor headers (Skate 1 generated style)
python tools/data/vault_offboard.py all      [--out DIR]

Inputs (read only, session 30): retail Skate 3 db.big (_paths.RETAIL_DB, skaterschema + skatercollections) for
every value, in the mod's own class schema tables/vault_schema.tsv (+ tables/attrib_names_used.txt): vault_retail.py
"the source" (called "sk83" below: the schema is sk83_na_m's, recorded once; no sk83 file is read),
skate1\\data\\db\\skater.vlt + skater.bin (Skate 1, the 2007-10-11 build = retail disc).
Output: data/out/vault/{skater.vlt, skater.bin, manifest.tsv, values_new.tsv, rumble_foot_steps.tsv,
verify.txt} and data/out/vault/sk8generated/... (headers).

What it does (spec: vault_spec.py), all in place on Skate 1's vault through SkateToolkit's
EditableVault (insertions relocate every export / pointer; nothing is left unreferenced, because the
Skate1PC converter claims every byte of both files):
  1. names of new classes / fields / rows / strings -> appended to the .bin StrE string table
  2. new attribute types -> appended to the database record (type sizes, vlt) and its type-name block
     (bin); mNumClasses / mDefaultDataSize raised when needed
  3. ADD_FIELDS: definitions inserted (sorted by key, as Class::GetDefinition's lower_bound needs) as
     non-layout fields; one entry per field on the Skate 1 "default" row
  4. NEW_CLASSES: class record (sk83 header values, sk83 definitions with TYPE_RENAME) + rows,
     parents first, each class record before its rows in ExpN (the collection export policy looks the
     class up)
  5. NEW_ROWS of existing classes: Skate 1 layout copied from the parent row, then the layout fields
     whose sk83 value differs between the sk83 row and the sk83 default row take the sk83 row's value;
     the sk83 row's own entries for fields Skate 1 knows (or ADD_FIELDS) are added
"""

import argparse
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import _paths  # noqa: E402
REX = _paths.REX
sys.path.insert(0, os.path.join(REX, "SkateToolkit"))
sys.path.insert(0, HERE)
from skate_toolkit.formats import vault as V  # noqa: E402
from skate_toolkit.formats import vault_build as VB  # noqa: E402
import vault_spec as S  # noqa: E402
import vault_retail as R  # noqa: E402

SK1_VLT = os.path.join(_paths.SK1_DATA, "db", "skater.vlt")
SK1_BIN = os.path.join(_paths.SK1_DATA, "db", "skater.bin")
OUT = _paths.out("vault")
H = V.string_hash64
DEFAULT = H("default")


def names():
    """Names the build needs: tables/attrib_names_used.txt (+ the spec's class / field names; vault_retail.Source adds
    the schema's field and row names)."""
    n = V.Names()
    n.add_many(R.table_names())
    for c, fl in S.ADD_FIELDS.items():
        n.add(c)
        n.add_many(fl)
    n.add_many(S.NEW_CLASSES)
    return n


def load_source():
    """The values' source: retail Skate 3 db.big in the mod's schema (vault_retail.Source)."""
    return R.Source(names())


def load_sk1(vlt=SK1_VLT, bin_=SK1_BIN):
    v = V.Vault(open(vlt, "rb").read(), open(bin_, "rb").read(), "skater")
    return V.Database([v], names())


def type_table(db):
    """[(name, size)] of the database record, in order."""
    if hasattr(db, "type_table"):
        return db.type_table()
    v = next(v for v in db.vaults if v.database is not None)
    _, _, n, _ = struct.unpack_from(">IIII", v.vlt, v.database)
    p = v.ptr(v.database + 12)
    buf, o = v.buffers[p[0]], p[1]
    out = []
    for i in range(n):
        e = buf.index(b"\0", o)
        out.append((buf[o:e].decode("latin-1"), struct.unpack_from(">I", v.vlt, v.database + 16 + 4 * i)[0]))
        o = e + 1
    return out


def field_by_name(db, cid, name):
    for f in db.fields(cid):
        if f.name == name or "%016x" % f.key == name.lower():
            return f
    raise KeyError("%016x has no field %s" % (cid, name))


def tname(t):
    return S.TYPE_RENAME.get(t, t)


def ancestors_first(db, cid, rows):
    """rows + their ancestors, every parent before its children."""
    out = []

    def add(k):
        if k in out:
            return
        p = db.collection_header(cid, k)["parent"]
        if p:
            add(p)
        out.append(k)
    for k in rows:
        add(k)
    return out


# ------------------------------------------------------------------ the editor

class Builder:
    def __init__(self):
        self.a = load_source()
        self.b = load_sk1()
        self.ev = V.EditableVault(self.b.vaults[0])
        self.manifest = []          # (kind, class, row, field, type, note)
        self.added_strings = {}

    # --- buffers / pointers
    def buf(self, i):
        return self.ev.vlt if i == 0 else self.ev.bin

    def ins(self, bi, pos, data, align_pad=16):
        data = bytes(data) + bytes((-len(data)) % align_pad)
        self.ev.insert(bi, pos, data)
        return len(data)

    def bin_append(self, data, align):
        return self.ev.append(1, bytes(data), max(4, align))

    def export(self, typ, key0, key1=None):
        for e in self.ev.exports:
            if e[1] != typ:
                continue
            off = e[3]
            if V._u64(self.ev.vlt, off) == key0 and (key1 is None or V._u64(self.ev.vlt, off + 8) == key1):
                return e
        return None

    def class_export(self, cid):
        return self.export(V.CLASS, cid)

    def coll_export(self, cid, kid):
        return self.export(V.COLLECTION, kid, cid)

    def db_export(self):
        return next(e for e in self.ev.exports if e[1] == V.DATABASE)

    # --- strings (StrE)
    def existing_string(self, s):
        end, = struct.unpack_from(">I", self.ev.bin, 4)
        k = self.ev.bin.find(b"\0" + s.encode("latin-1") + b"\0", 7, end)
        return None if k < 0 else k + 1

    def add_strings(self, strings):
        end, = struct.unpack_from(">I", self.ev.bin, 4)
        blob = bytearray()
        new = []
        for s in strings:
            if s in self.added_strings or self.existing_string(s) is not None:
                continue
            new.append((s, end + len(blob)))
            blob += s.encode("latin-1") + b"\0"
            self.added_strings[s] = None
        if not blob:
            return
        # exactly at the end of StrE, padded here to a multiple of 128 so every later block keeps its
        # alignment (EditableVault.write would pad at write time, after our appends were placed)
        blob += bytes((-len(blob)) % 128)
        self.ev.insert(1, end, bytes(blob))

    def string_offset(self, s):
        o = self.existing_string(s)
        if o is None:
            raise KeyError("string %r not added" % s)
        return o

    # --- 1. names and strings
    def collect_strings(self):
        """Only the strings values point at (Text fields): Skate 1's .bin carries no class / field /
        row names, and the Skate1PC converter rejects bytes no pointer reaches."""
        out = []
        a = self.a
        for c in S.NEW_CLASSES:
            cid = H(c)
            for kid in self.rows_of(c):
                r = a.row(cid, kid)
                for e in r.entries:
                    out += [x[1] for x in e.value.strings + e.value.inner]
                if r.layout:
                    out += [x[1] for x in r.layout.strings + r.layout.inner]
        for c, rows in S.NEW_ROWS.items():
            for rn in rows:
                r = a.row(H(c), H(rn))
                for e in r.entries:
                    out += [x[1] for x in e.value.strings + e.value.inner]
        return list(dict.fromkeys(out))

    def rows_of(self, c):
        cid = H(c)
        rows = S.NEW_CLASSES[c]
        ks = self.a.class_collections(cid) if rows is None else [H(r) for r in rows]
        return ancestors_first(self.a, cid, ks)

    # --- 2. types
    def needed_types(self):
        need = {}
        ta = dict(type_table(self.a))
        for c in S.NEW_CLASSES:
            for f in self.a.fields(H(c)):
                need[tname(f.type)] = ta.get(f.type)
        for c, fl in S.ADD_FIELDS.items():
            for n in fl:
                f = field_by_name(self.a, H(c), n)
                need[tname(f.type)] = ta.get(f.type)
        have = dict(type_table(self.b))
        add = []
        for t, size in need.items():
            if t in have:
                if size is not None and have[t] != size:
                    raise ValueError("type %s: sk83 size %d, Skate 1 %d" % (t, size, have[t]))
                continue
            add.append((t, size))
        return add

    def add_types(self, add, max_layout, nclasses):
        e = self.db_export()
        off = e[3]
        ncls, dsize, ntypes, _ = struct.unpack_from(">IIII", self.ev.vlt, off)
        p = self.ev.pointer(0, off + 12)
        if add:
            # type names: consecutive strings at the record's name pointer -> insert after the last one
            o = p[1]
            for _ in range(ntypes):
                o = self.ev.bin.index(b"\0", o) + 1
            blob = b"".join(t.encode("latin-1") + b"\0" for t, _ in add)
            self.ins(1, o, blob, 128)
            # type sizes: after the record's existing sizes (vlt DatN)
            sizes = b"".join(struct.pack(">I", s) for _, s in add)
            self.ins(0, off + 16 + 4 * ntypes, sizes, 16)
            e[2] = 16 + 4 * (ntypes + len(add))
            for t, s in add:
                self.manifest.append(("type", "", "", "", t, "size %d" % s))
        struct.pack_into(">IIII", self.ev.vlt, off, max(ncls, nclasses), max(dsize, max_layout), ntypes + len(add),
                         struct.unpack_from(">I", self.ev.vlt, off + 12)[0])

    # --- values
    def put_value_block(self, value, align):
        """A Value (raw + string pointers) into the .bin; returns its offset."""
        if value.blobs:
            raise NotImplementedError("blob values")
        # 16-byte alignment for every block of 16 bytes or more (vectors are read with lvx; u64 keys)
        pos = self.bin_append(value.raw, max(align, 16 if len(value.raw) >= 16 else 4))
        for o, s in value.strings:
            self.ev.set_pointer(1, pos + o, 1, self.string_offset(s))
        for o, s, d in value.inner:
            self.ev.set_pointer(1, pos + o, 1, self.string_offset(s) + d)
        return pos

    def entry_bytes(self, key, word, tidx, nflags, eflags):
        return struct.pack(">QIHBB", key, word, tidx, nflags, eflags)

    def write_entries(self, coll_off, first_slot_index, entries, types):
        """entries: [(key, type_name, Value, inline, align, eflags)] written from entry index
        first_slot_index of the collection at coll_off (the bytes must exist)."""
        tl = V._u16(self.ev.vlt, coll_off + 38)
        start = coll_off + 48 + 8 * tl
        for i, ent in enumerate(entries):
            key, t, val, inline, align, eflags = ent[:6]
            # Node flags (attribhashmap.h): kArray 2, kByValue 0x40; sk83's extra bit 0x8 is not a
            # Skate 1 flag (S.STRIP_NODE_FLAGS)
            nflags = (ent[6] if len(ent) > 6 else 0) & ~(0x40 | S.STRIP_NODE_FLAGS)
            o = start + 16 * (first_slot_index + i)
            tidx = types.index(H(t))
            if inline:
                word = val.raw.ljust(4, b"\0")[:4]
                if val.strings:
                    word = bytes(4)
                self.ev.vlt[o:o + 16] = self.entry_bytes(key, struct.unpack(">I", word)[0], tidx, nflags | 0x40, eflags)
                for _, s in val.strings:
                    self.ev.set_pointer(0, o + 8, 1, self.string_offset(s))
            else:
                self.ev.vlt[o:o + 16] = self.entry_bytes(key, 0, tidx, nflags, eflags)
                if val.raw:
                    self.ev.set_pointer(0, o + 8, 1, self.put_value_block(val, align))

    # --- 3. fields of existing classes
    def add_definitions(self, cid, defs):
        """defs: [(key, type name, offset, size, max, flags, align)] merged into the class's sorted
        definition array; returns nothing."""
        e = self.class_export(cid)
        off = e[3]
        n = V._u32(self.ev.vlt, off + 12)
        p = self.ev.pointer(0, off + 16)
        old = [struct.unpack_from(">QQHHHBB", self.ev.bin, p[1] + 24 * i) for i in range(n)]
        keys = {d[0] for d in old}
        new = [(k, H(t), o, s, m, fl, al) for k, t, o, s, m, fl, al in defs if k not in keys]
        allx = sorted(old + new, key=lambda d: d[0])
        self.ins(1, p[1] + 24 * n, bytes(24 * len(new)), 128)
        for i, d in enumerate(allx):
            struct.pack_into(">QQHHHBB", self.ev.bin, p[1] + 24 * i, *d)
        struct.pack_into(">I", self.ev.vlt, off + 12, len(allx))

    def grow_collection(self, cid, kid, new_types, n_new_entries):
        """Room for new types and entries in an existing collection record; returns (off, first new
        entry index, types list)."""
        e = self.coll_export(cid, kid)
        off = e[3]
        used, tl = V._u16(self.ev.vlt, off + 36), V._u16(self.ev.vlt, off + 38)
        types = [V._u64(self.ev.vlt, off + 48 + 8 * k) for k in range(used)]
        add = [H(t) for t in new_types if H(t) not in types]
        if add:
            need = used + len(add)
            slots = need + need % 2
            if slots > tl:
                grow = 8 * (slots - tl)
                self.ev.insert(0, off + 48 + 8 * tl, bytes(grow))
                e[2] += grow
                tl = slots
            for k, t in enumerate(add):
                struct.pack_into(">Q", self.ev.vlt, off + 48 + 8 * (used + k), t)
            types += add
            struct.pack_into(">HH", self.ev.vlt, off + 36, len(types), tl)
        n = V._u32(self.ev.vlt, off + 32)
        pos = off + 48 + 8 * tl + 16 * n
        self.ev.insert(0, pos, bytes(16 * n_new_entries))
        e[2] += 16 * n_new_entries
        struct.pack_into(">I", self.ev.vlt, off + 24, n + n_new_entries)     # table reserve
        struct.pack_into(">I", self.ev.vlt, off + 32, n + n_new_entries)     # entries
        return off, n, types

    def add_fields(self):
        """Fields per Skate 1 root row (no parent): its value = the sk83 row of the same name, else the
        sk83 "default" row (single-row classes are "default" in both games)."""
        a, b = self.a, self.b
        for c, fl in S.ADD_FIELDS.items():
            cid = H(c)
            fields = [field_by_name(a, cid, nm) for nm in fl]
            defs = []
            for f in fields:
                flags = (f.flags & ~0x2 & ~S.STRIP_FLAGS) | 0x4          # non-layout, bound
                defs.append((f.key, tname(f.type), 0, f.size, f.max, flags, f.align))
            self.add_definitions(cid, defs)
            roots = [k for k in b.class_collections(cid) if not b.collection_header(cid, k)["parent"]]
            for kid in roots:
                src_row = kid if (cid, kid) in a.collections else DEFAULT
                if (cid, src_row) not in a.collections:
                    raise ValueError("%s/%s: no sk83 row to take values from" % (c, b.names(kid)))
                ents = []
                for f in fields:
                    t = tname(f.type)
                    src, raw = a.raw_value(cid, src_row, f)
                    if raw is None:
                        raise ValueError("%s/%s.%s has no sk83 value" % (c, a.names(src_row), f.name))
                    inline = len(raw) <= 4 and f.max <= 1 and not (f.flags & 1)
                    ents.append((f.key, t, VB.Value(raw), inline, 1 << f.align, 0, 2 if (f.flags & 1) else 0))
                    self.manifest.append(("field", c, b.names(kid), f.name, t, "= sk83 %s.%s (%s%s) %s" % (
                        a.names(src_row), f.name, src, ", sk83 layout +0x%X" % f.offset if f.flags & 2 else "", raw.hex())))
                off, first, types = self.grow_collection(cid, kid, [e[1] for e in ents], len(ents))
                self.write_entries(off, first, ents, types)

    # --- 4. new classes
    def new_class(self, c):
        a = self.a
        cid = H(c)
        v, coff = a.classes[cid]
        hdr = struct.unpack_from(">QIIIIIIHH", v.vlt, coff)
        if hdr[4]:
            raise NotImplementedError("%s: static data" % c)
        fields = a.fields(cid)
        defs = sorted(((f.key, H(tname(f.type)), f.offset, f.size, f.max, f.flags & ~S.STRIP_FLAGS, f.align) for f in fields),
                      key=lambda d: d[0])
        rows = self.rows_of(c)
        dpos = self.bin_append(b"".join(struct.pack(">QQHHHBB", *d) for d in defs), 16)
        rec = struct.pack(">QIIIIIIHH", cid, len(rows), len(defs), 0, 0, 0, hdr[6], hdr[7], hdr[8])
        pos = self.ev.append(0, rec, 8)
        self.ev.set_pointer(0, pos + 16, 1, dpos)
        self.ev.exports.append([cid, V.CLASS, 40, pos])
        self.manifest.append(("class", c, "", "", "", "%d fields, layout %d, %d rows" % (len(defs), hdr[6], len(rows))))
        fmap = {f.key: f for f in fields}
        for kid in rows:
            r = a.row(cid, kid)
            self.write_new_row(c, cid, r, fmap)
        return hdr[6]

    def write_new_row(self, c, cid, r, fmap, layout_value=None, types_extra=()):
        a = self.a
        ents = []
        for e in r.entries:
            f = fmap.get(e.key)
            t = tname(a.type_names.get(e.type_id, "")) if e.type_id in a.type_names else tname(f.type)
            ents.append((e.key, t, e.value, e.inline, e.align or (1 << f.align if f else 4), e.entry_flags, e.node_flags))
        types = []
        for t in [tname(a.type_names[x]) for x in (r.types or []) if x in a.type_names] + list(types_extra) + [x[1] for x in ents]:
            if t not in types:
                types.append(t)
        slots = len(types) + len(types) % 2
        n = len(ents)
        body = bytearray(struct.pack(">QQQIIIHHII", r.id, cid, r.parent, n, r.key_shift, n, len(types), slots, 0, 0))
        for t in types + [None] * (slots - len(types)):
            body += struct.pack(">Q", H(t) if t else 0)
        body += bytes(16 * n)
        pos = self.ev.append(0, bytes(body), 8)
        lay = layout_value if layout_value is not None else r.layout
        if lay is not None and lay.raw:
            self.ev.set_pointer(0, pos + 40, 1, self.put_value_block(lay, 16))
        self.write_entries(pos, 0, ents, [H(t) for t in types])
        nm = a.names.map.get(r.id) or self.b.names.map.get(r.id) or "%016x" % r.id
        oid = r.export_id or (V.collection_object_id(c, nm) if nm else r.id ^ cid)
        self.ev.exports.append([oid, V.COLLECTION, len(body), pos])
        self.manifest.append(("row", c, nm, "", "", "parent %s, %d entries%s" %
                              (a.names(r.parent) if r.parent else "-", n, ", layout" if lay is not None else "")))

    # --- 5. new rows of existing classes
    def new_rows_existing(self):
        a, b = self.a, self.b
        for c, rows in S.NEW_ROWS.items():
            cid = H(c)
            fb = {f.key: f for f in b.fields(cid)}
            fa = {f.key: f for f in a.fields(cid)}
            added = {field_by_name(a, cid, n).key for n in S.ADD_FIELDS.get(c, [])}
            v1, coff1 = b.classes[cid]
            lsize = V._u32(v1.vlt, coff1 + 28)
            for rn in rows:
                kid = H(rn)
                ra = a.row(cid, kid)
                parent = ra.parent
                changed = []
                if parent:
                    # child row: Skate 1 parent's layout, sk83 values that differ from the sk83 parent on top
                    if (cid, parent) not in b.collections:
                        raise ValueError("%s/%s: parent %s not in Skate 1" % (c, rn, a.names(parent)))
                    pb = VB.decompile_row(b, cid, parent)
                    lay = bytearray(pb.layout.raw) if pb.layout else None
                    types0 = list(pb.types or [])
                else:
                    # root row (anim_motion: every row is a root with its own full layout): a zero
                    # layout (= Class::AllocLayout), every layout field Skate 1 shares with sk83 from the
                    # sk83 row; Skate-1-only fields stay 0
                    lay = bytearray(lsize) if lsize else None
                    types0 = []
                if lay is not None:
                    for k, f1 in fb.items():
                        if not (f1.flags & 2):
                            continue
                        f3 = fa.get(k)
                        if f3 is None or not (f3.flags & 2) or f3.size != f1.size or tname(f3.type) != f1.type:
                            if not parent:
                                self.manifest.append(("row-zero", c, rn, f1.name, f1.type, "no sk83 layout field of this type: stays 0"))
                            continue
                        v_row = a.raw_value(cid, kid, f3)
                        v_par = a.raw_value(cid, parent, f3) if parent else None
                        if v_row and v_row[1] is not None and (not parent or (v_par and v_row[1] != v_par[1])):
                            lay[f1.offset:f1.offset + f1.size] = v_row[1][:f1.size]
                            changed.append(f1.name)
                    types0 = list(dict.fromkeys(types0 + [H(f.type) for f in fb.values() if f.flags & 2]))
                keep = []
                for e in ra.entries:
                    if (e.key in fb and not (fb[e.key].flags & 2)) or e.key in added:
                        keep.append(e)
                ra.entries = keep
                ra.parent = parent
                ra.types = []
                ra.export_id = None
                fmap = dict(fb)
                fmap.update({k: fa[k] for k in added})
                self.write_new_row(c, cid, ra, fmap, VB.Value(bytes(lay)) if lay is not None else None,
                                   [b.type_names[x] for x in types0])
                e = self.class_export(cid)
                struct.pack_into(">I", self.ev.vlt, e[3] + 8, V._u32(self.ev.vlt, e[3] + 8) + 1)
                self.manifest.append(("row-layout", c, rn, "%d fields" % len(changed), "",
                                      "layout fields from the sk83 row: " + ",".join(changed)))
                # the fields ADD_FIELDS gives this class are not layout fields: entries, sk83 row values
                if added:
                    ents = []
                    for k in added:
                        f = fa[k]
                        src, raw = a.raw_value(cid, kid, f)
                        inline = len(raw) <= 4 and f.max <= 1 and not (f.flags & 1)
                        ents.append((k, tname(f.type), VB.Value(raw), inline, 1 << f.align, 0, 2 if (f.flags & 1) else 0))
                    off, first, types = self.grow_collection(cid, kid, [x[1] for x in ents], len(ents))
                    self.write_entries(off, first, ents, types)

    # --- driver
    def build(self):
        self.add_strings(self.collect_strings())
        add = self.needed_types()
        max_layout = 0
        for c in S.NEW_CLASSES:
            v, coff = self.a.classes[H(c)]
            max_layout = max(max_layout, V._u32(v.vlt, coff + 28))
        self.add_types(add, max_layout, len(self.b.classes) + len(S.NEW_CLASSES))
        self.add_fields()
        for c in S.NEW_CLASSES:
            self.new_class(c)
        self.new_rows_existing()
        return self.ev.write()


def _is_hex(s):
    return len(s) == 16 and all(ch in "0123456789abcdef" for ch in s.lower())


# ------------------------------------------------------------------ outputs

def cmd_build(out):
    os.makedirs(out, exist_ok=True)
    bld = Builder()
    vlt, bin_ = bld.build()
    open(os.path.join(out, "skater.vlt"), "wb").write(vlt)
    open(os.path.join(out, "skater.bin"), "wb").write(bin_)
    with open(os.path.join(out, "manifest.tsv"), "w", encoding="utf-8", newline="\n") as f:
        f.write("kind\tclass\trow\tfield\ttype\tnote\n")
        for r in bld.manifest:
            f.write("\t".join(r) + "\n")
    # rows not merged (different class design in Skate 1): retail's rows as retail defines the class (TSV only)
    a = bld.a.r
    with open(os.path.join(out, "rumble_foot_steps.tsv"), "w", encoding="utf-8", newline="\n") as f:
        f.write("class\trow\tfield\ttype\tsource\traw_hex\n")
        for c, rows in S.NOT_MERGED.items():
            cid = H(c)
            for rn in rows:
                for fl in a.fields(cid):
                    r = a.raw_value(cid, H(rn), fl)
                    if r and r[1] is not None:
                        f.write("%s\t%s\t%s\t%s\t%s\t%s\n" % (c, rn, fl.name, fl.type, r[0], r[1].hex()))
    print("wrote %s (%d bytes) + skater.bin (%d bytes); %d manifest rows" %
          (os.path.join(out, "skater.vlt"), len(vlt), len(bin_), len(bld.manifest)))


def resolved(db, cid, kid, f):
    """Comparable value: raw bytes, strings resolved (pointer words are layout-dependent)."""
    if isinstance(db, R.Source):
        return db.resolved(cid, kid, f, resolved)
    r = db.raw_value(cid, kid, f)
    if r is None:
        return None
    src, raw = r
    t = f.type
    if t.endswith("Text") or "tLocationID" in t or t in ("tLuaScript",):
        return ("text", V.resolve_value(db, cid, kid, f)[1])
    loc = V._value_location(db, cid, kid, f)
    if raw is not None and loc is not None:
        # replace pointer words inside the value by their target string
        v, bi, slot = loc
        base = None
        p = v.pointers.get((bi, slot))
        if src in ("inline",):
            if p and p[0] == 3:
                return ("ptr", V._cstr_at(v.buffers[p[1]], p[2]))
            return raw
        if src == "entry" and p and p[0] == 3:
            base = (p[1], p[2])
        elif src == "layout":
            base = (bi, slot)
        if base:
            out = bytearray(raw)
            strs = []
            for i in range(0, len(raw) - 3, 4):
                q = v.pointers.get((base[0], base[1] + i))
                if q and q[0] == 3:
                    out[i:i + 4] = bytes(4)
                    strs.append((i, V._cstr_at(v.buffers[q[1]], q[2])))
            return bytes(out), tuple(strs)
    return raw


def cmd_verify(out):
    a = load_source()
    old = load_sk1()
    new = load_sk1(os.path.join(out, "skater.vlt"), os.path.join(out, "skater.bin"))
    lines = []
    # structure
    for cid in new.classes:
        v, off = new.classes[cid]
        n = V._u32(v.vlt, off + 12)
        p = v.ptr(off + 16)
        keys = [V._u64(v.buffers[p[0]], p[1] + 24 * i) for i in range(n)] if p else []
        if keys != sorted(keys):
            lines.append("FAIL definitions not sorted: %s" % new.names(cid))
    # 1. every Skate 1 value unchanged
    n_old = bad = 0
    for (cid, kid) in old.collections:
        for f in old.fields(cid):
            n_old += 1
            if resolved(old, cid, kid, f) != resolved(new, cid, kid, f):
                bad += 1
                if bad < 20:
                    lines.append("FAIL Skate 1 value changed: %s/%s.%s" % (old.names(cid), old.names(kid), f.name))
    lines.append("Skate 1 values compared: %d, changed: %d" % (n_old, bad))
    lines.append("Skate 1 classes %d -> %d, collections %d -> %d" % (len(old.classes), len(new.classes),
                                                                    len(old.collections), len(new.collections)))
    # 2. new classes: every field of every row = sk83
    n_new = bad2 = 0
    for c in S.NEW_CLASSES:
        cid = H(c)
        fa = {f.key: f for f in a.fields(cid)}
        fn = {f.key: f for f in new.fields(cid)}
        if set(fa) != set(fn):
            lines.append("FAIL %s field set differs" % c)
        for k, f in fa.items():
            g = fn[k]
            if (g.offset, g.size, g.max, g.flags, g.align) != (f.offset, f.size, f.max, f.flags & ~S.STRIP_FLAGS, f.align) or g.type != tname(f.type):
                lines.append("FAIL %s.%s definition differs" % (c, f.name))
        rows = S.NEW_CLASSES[c]
        ks = a.class_collections(cid) if rows is None else [H(r) for r in rows]
        for kid in ancestors_first(a, cid, ks):
            for k, f in fa.items():
                n_new += 1
                va, vn = resolved(a, cid, kid, f), resolved(new, cid, kid, fn[k])
                if va != vn:
                    bad2 += 1
                    if bad2 < 20:
                        lines.append("FAIL %s/%s.%s: sk83 %r new %r" % (c, a.names(kid), f.name, va, vn))
    lines.append("new-class values compared (every field of every added row, inherited included): %d, mismatches: %d" % (n_new, bad2))
    # 3. added fields of existing classes: every Skate 1 row resolves them to the sk83 default value
    n3 = bad3 = 0
    for c, fl in S.ADD_FIELDS.items():
        cid = H(c)
        for nm in fl:
            f = field_by_name(a, cid, nm)
            g = field_by_name(new, cid, nm)
            for kid in new.class_collections(cid):
                # expected: the sk83 row of the same name, else the root it inherits from in Skate 1
                root = kid
                while new.collection_header(cid, root)["parent"]:
                    root = new.collection_header(cid, root)["parent"]
                src_row = kid if (cid, kid) in a.collections else (root if (cid, root) in a.collections else DEFAULT)
                va = a.raw_value(cid, src_row, f)[1]
                n3 += 1
                r = new.raw_value(cid, kid, g)
                if r is None or r[1] != va:
                    bad3 += 1
                    lines.append("FAIL %s/%s.%s = %r, sk83 %s %r" % (c, new.names(kid), nm, r, a.names(src_row), va.hex()))
    lines.append("added-field values compared (every row of the class): %d, mismatches: %d" % (n3, bad3))
    # 4. new rows of existing classes
    for c, rows in S.NEW_ROWS.items():
        cid = H(c)
        for rn in rows:
            kid = H(rn)
            if (cid, kid) not in new.collections:
                lines.append("FAIL %s/%s missing" % (c, rn))
                continue
            nd = 0
            for f in new.fields(cid):
                fa = next((x for x in a.fields(cid) if x.key == f.key), None)
                if fa is None:
                    continue
                par = a.collection_header(cid, kid)["parent"]
                vr = a.raw_value(cid, kid, fa)
                vd = a.raw_value(cid, par, fa) if par else (None, None)
                vn = new.raw_value(cid, kid, f)
                if vr and vr[1] is not None and vr[1] != vd[1] and fa.size == f.size and fa.type == f.type:
                    nd += 1
                    if vn is None or vn[1][:f.size] != vr[1][:f.size]:
                        lines.append("FAIL %s/%s.%s row value not carried" % (c, rn, f.name))
            lines.append("%s/%s: %d row-specific sk83 values carried" % (c, rn, nd))
    ok = not any(l.startswith("FAIL") for l in lines)
    lines.append("RESULT: %s" % ("PASS" if ok else "FAIL"))
    open(os.path.join(out, "verify.txt"), "w", encoding="utf-8", newline="\n").write("\n".join(lines) + "\n")
    print("\n".join(lines[-12:]))
    return ok


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("cmd", choices=["build", "verify", "headers", "all"])
    ap.add_argument("--out", default=OUT)
    o = ap.parse_args()
    if o.cmd in ("build", "all"):
        cmd_build(o.out)
    if o.cmd in ("verify", "all"):
        if not cmd_verify(o.out):
            sys.exit(1)
    if o.cmd in ("headers", "all"):
        import vault_headers
        vault_headers.main(o.out)


if __name__ == "__main__":
    main()
