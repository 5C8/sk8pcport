"""OffBoard mod vault: data/db/offboard.vlt + offboard.bin, loaded after Skate 1's untouched skater.vlt
(MOD_DESIGN 1.8 "Vault (separate file)"; vault_offboard.py --separate calls this).

python vault_separate.py [build|verify|headers|all] [--out DIR] [--headers DIR]

offboard.vlt holds:
  * the 17 NEW_CLASSES of vault_spec.py (sk83 schema, layout offsets, rows: as vault_offboard.py's merged build)
  * 9 "ext" classes offboard_ext_<class> for the ADD_FIELDS of 9 existing Skate 1 classes: one row per Skate 1
    row of <class> (same collection keys, same parents), the fields as keyed (non-layout) entries on the root
    rows (the sk83 row of the same name, else sk83 "default"), children inherit; plus the NEW_ROWS of those
    classes (anim_motion locomotion / hippy_flip) as ext rows with their sk83 values
  * no Attrib::DatabaseLoadData (its export policy would replace the game's database). The type names and
    sizes (Skate 1's whole type table + the 18 sk83 types) are in a record of type
    "OffBoard::TypeTableLoadData" (same layout as DatabaseLoadData) that the game ignores (no policy;
    the key sorts above every policy key) and the patched sk8convert reads
    (tools/converter_patches/sk8convert_fmt_vault_typetable.patch).

Big-endian (Xbox layout); `sk8convert fmt-convert` (patched) makes the PC pair.
verify: Skate 1 skater.vlt + offboard.vlt read together give, for every new-class field of every row and for
every added field of every row, exactly the value of vault_offboard.py's merged vault (itself verified against
sk83 and against Skate 1's unchanged values).
"""

import argparse
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import vault_offboard as O  # noqa: E402

S, V, VB, H = O.S, O.V, O.VB, O.H
NAME = "offboard"
EXT = "offboard_ext_"
TYPES_EXPORT = "OffBoard::TypeTableLoadData"
TYPES_TYPE = H(TYPES_EXPORT)
POLICY_KEYS = (V.DATABASE, V.CLASS, V.COLLECTION)
assert TYPES_TYPE > max(POLICY_KEYS), "type-table export key must sort above every attribsys export policy key"
OUT = O.OUT


def ext_name(c):
    return EXT + c


def empty_vault(name):
    """A Skate 1 style vault with no records: Vers (Skate 1's schema version), DepN (name.vlt, name.bin),
    StrN, DatN, ExpN, PtrN (terminator); .bin = StrE header (16 bytes, strings start at 16)."""
    sk1 = open(O.SK1_VLT, "rb").read()
    vers = sk1[:16]
    assert vers[:4] == b"Vers"
    names = [name + ".vlt", name + ".bin"]
    dep = bytearray(b"DepN" + bytes(4))
    dep += struct.pack(">Q", 2) + b"".join(struct.pack(">Q", V.string_hash64(n)) for n in names)
    dep += struct.pack(">II", 0, len(names[0]) + 1)
    dep += b"".join(n.encode("latin-1") + b"\0" for n in names)
    dep += bytes(-len(dep) % 16)
    struct.pack_into(">I", dep, 4, len(dep))
    strn = b"StrN" + struct.pack(">I", 16) + bytes(8)
    dat = b"DatN" + struct.pack(">I", 16) + bytes(8)
    exp = b"ExpN" + struct.pack(">I", 16) + struct.pack(">Q", 0)
    ptr = b"PtrN" + struct.pack(">I", 24) + struct.pack(">IHHQ", 0, 0, 0, 0)
    vlt = vers + bytes(dep) + strn + dat + exp + ptr
    bin_ = b"StrE" + struct.pack(">I", 16) + bytes(8)
    return V.Vault(vlt, bin_, name)


class SepBuilder(O.Builder):
    def __init__(self):
        self.a = O.load_source()
        self.b = O.load_sk1()
        ev = V.EditableVault(empty_vault(NAME))
        # the empty DatN carried 8 pad bytes: records start right after the chunk header
        del ev.vlt[ev.dat_off:]
        self.ev = ev
        self.manifest = []
        self.added_strings = {}

    def collect_strings(self):
        """Only the strings the new classes' values point at (the ext rows hold no text; the converter
        rejects unreferenced bytes, so NEW_ROWS' strings must not be added)."""
        out = []
        for c in S.NEW_CLASSES:
            cid = H(c)
            for kid in self.rows_of(c):
                r = self.a.row(cid, kid)
                for e in r.entries:
                    out += [x[1] for x in e.value.strings + e.value.inner]
                if r.layout:
                    out += [x[1] for x in r.layout.strings + r.layout.inner]
        return list(dict.fromkeys(out))

    # --- type table record (DatabaseLoadData layout, own export type)
    def type_table(self, add, nclasses, max_layout):
        types = O.type_table(self.b) + list(add)
        blob = b"".join(t.encode("latin-1") + b"\0" for t, _ in types)
        npos = self.bin_append(blob, 4)
        rec = struct.pack(">IIII", nclasses, max_layout, len(types), 0) + b"".join(struct.pack(">I", s) for _, s in types)
        pos = self.ev.append(0, rec, 8)
        self.ev.set_pointer(0, pos + 12, 1, npos)
        self.ev.exports.append([H(NAME + "/types"), TYPES_TYPE, len(rec), pos])
        for t, s in add:
            self.manifest.append(("type", "", "", "", t, "size %d (not in Skate 1's type table)" % s))
        return types

    # --- ext classes
    def ext_class(self, c, fl):
        a, b = self.a, self.b
        cid = H(c)
        ext = ext_name(c)
        xid = H(ext)
        fields = [O.field_by_name(a, cid, nm) for nm in fl]
        defs = sorted(((f.key, H(O.tname(f.type)), 0, f.size, f.max, (f.flags & ~0x2 & ~S.STRIP_FLAGS) | 0x4, f.align)
                       for f in fields), key=lambda d: d[0])
        # rows: every Skate 1 row of the class (parents first) + NEW_ROWS
        s1rows = O.ancestors_first(b, cid, sorted(b.class_collections(cid)))
        new_rows = [H(r) for r in S.NEW_ROWS.get(c, [])]
        rows = s1rows + [k for k in new_rows if k not in s1rows]
        dpos = self.bin_append(b"".join(struct.pack(">QQHHHBB", *d) for d in defs), 16)
        rec = struct.pack(">QIIIIIIHH", xid, len(rows), len(defs), 0, 0, 0, 0, 0, 0)
        pos = self.ev.append(0, rec, 8)
        self.ev.set_pointer(0, pos + 16, 1, dpos)
        self.ev.exports.append([xid, V.CLASS, 40, pos])
        self.manifest.append(("ext-class", ext, "", "", "", "%d keyed fields of Skate 1 %s, %d rows (%d Skate 1 + %d new)" % (
            len(defs), c, len(rows), len(s1rows), len(rows) - len(s1rows))))
        for kid in rows:
            if kid in s1rows:
                h = b.collection_header(cid, kid)
                parent = h["parent"]
                ks = struct.unpack_from(">I", h["v"].vlt, h["off"] + 28)[0]
                nm = b.names(kid)
            else:
                parent = 0
                ks = a.key_shift(cid, kid)
                nm = a.names(kid)
            ents = []
            if not parent:
                src_row = kid if (cid, kid) in a.collections else O.DEFAULT
                if (cid, src_row) not in a.collections:
                    raise ValueError("%s/%s: no sk83 row to take values from" % (c, nm))
                for f in fields:
                    t = O.tname(f.type)
                    src, raw = a.raw_value(cid, src_row, f)
                    if raw is None:
                        raise ValueError("%s/%s.%s has no sk83 value" % (c, a.names(src_row), f.name))
                    inline = len(raw) <= 4 and f.max <= 1 and not (f.flags & 1)
                    ents.append((f.key, t, VB.Value(raw), inline, 1 << f.align, 0, 2 if (f.flags & 1) else 0))
                    self.manifest.append(("ext-field", ext, nm, f.name, t, "= sk83 %s.%s (%s) %s" % (
                        a.names(src_row), f.name, src, raw.hex())))
            types = list(dict.fromkeys(e[1] for e in ents))
            slots = len(types) + len(types) % 2
            n = len(ents)
            body = bytearray(struct.pack(">QQQIIIHHII", kid, xid, parent, n, ks if n else 0, n, len(types), slots, 0, 0))
            for t in types + [None] * (slots - len(types)):
                body += struct.pack(">Q", H(t) if t else 0)
            body += bytes(16 * n)
            cpos = self.ev.append(0, bytes(body), 8)
            self.write_entries(cpos, 0, ents, [H(t) for t in types])
            self.ev.exports.append([V.collection_object_id(ext, nm), V.COLLECTION, len(body), cpos])
        return len(rows)

    def build(self):
        self.add_strings(self.collect_strings())
        add = self.needed_types()
        max_layout = 0
        for c in S.NEW_CLASSES:
            v, coff = self.a.classes[H(c)]
            max_layout = max(max_layout, V._u32(v.vlt, coff + 28))
        self.max_layout = max_layout
        self.types = self.type_table(add, len(S.NEW_CLASSES) + len(S.ADD_FIELDS), max_layout)
        for c in S.NEW_CLASSES:
            self.new_class(c)
        for c, fl in S.ADD_FIELDS.items():
            self.ext_class(c, fl)
        return self.ev.write()


def load_pair(out):
    """Skate 1's vault + the offboard vault as one SkateToolkit Database (types from the type-table record)."""
    s1 = V.Vault(open(O.SK1_VLT, "rb").read(), open(O.SK1_BIN, "rb").read(), "skater")
    ob = V.Vault(open(os.path.join(out, NAME + ".vlt"), "rb").read(), open(os.path.join(out, NAME + ".bin"), "rb").read(), NAME)
    nm = O.names()
    nm.add_many(ext_name(c) for c in S.ADD_FIELDS)
    db = V.Database([s1, ob], nm)
    for _, typ, _, off in ob.exports:
        if typ == TYPES_TYPE:
            ob.database = off
            db._read_types(ob)
            ob.database = None
    return db, s1, ob


def cmd_build(out):
    os.makedirs(out, exist_ok=True)
    bld = SepBuilder()
    vlt, bin_ = bld.build()
    open(os.path.join(out, NAME + ".vlt"), "wb").write(vlt)
    open(os.path.join(out, NAME + ".bin"), "wb").write(bin_)
    # what of the schema retail does not fill / what vault_retail's rules changed (session 30)
    open(os.path.join(out, "source_report.txt"), "w", encoding="utf-8", newline="\n").write(
        "\n".join(["values: %s; schema: tables/vault_schema.tsv" % bld.a.retail_db] + bld.a.report()) + "\n")
    with open(os.path.join(out, "manifest_separate.tsv"), "w", encoding="utf-8", newline="\n") as f:
        f.write("kind\tclass\trow\tfield\ttype\tnote\n")
        for r in bld.manifest:
            f.write("\t".join(r) + "\n")
    with open(os.path.join(out, "classes_separate.tsv"), "w", encoding="utf-8", newline="\n") as f:
        f.write("class\tclass_key\tkind\tskate1_class\tfields\tlayout_bytes\trows\n")
        db, _, ob = load_pair(out)
        for cid, off in ob.classes.items():
            nm = db.names(cid)
            n = V._u32(ob.vlt, off + 12)
            kind = "ext" if nm.startswith(EXT) else "new"
            f.write("%s\t0x%016X\t%s\t%s\t%d\t%d\t%d\n" % (nm, cid, kind, nm[len(EXT):] if kind == "ext" else "", n,
                                                       V._u32(ob.vlt, off + 28), len(db.class_collections(cid))))
    print("wrote %s (%d bytes) + %s.bin (%d bytes); max layout %d" % (os.path.join(out, NAME + ".vlt"), len(vlt), NAME,
                                                                    len(bin_), bld.max_layout))


def cmd_verify(out, merged_dir):
    """Against vault_offboard.py's merged vault (merged_dir/skater.vlt + .bin)."""
    sep, s1, ob = load_pair(out)
    mer = O.load_sk1(os.path.join(merged_dir, "skater.vlt"), os.path.join(merged_dir, "skater.bin"))
    lines = []
    # no database record, the type record is the only non class / collection export
    kinds = {}
    for _, typ, _, _ in ob.exports:
        kinds[typ] = kinds.get(typ, 0) + 1
    if V.DATABASE in kinds or kinds.get(TYPES_TYPE) != 1 or set(kinds) - {TYPES_TYPE, V.CLASS, V.COLLECTION}:
        lines.append("FAIL exports: %s" % kinds)
    lines.append("exports: %d classes, %d collections, %d type record" % (kinds.get(V.CLASS, 0), kinds.get(V.COLLECTION, 0),
                                                                         kinds.get(TYPES_TYPE, 0)))
    # every type key a definition or entry uses is in the type table
    for cid in ob.classes:
        for f in sep.fields(cid):
            if f.type_id not in sep.type_names:
                lines.append("FAIL %s.%s type %016x not in the type table" % (sep.names(cid), f.name, f.type_id))
    # no class of the offboard vault exists in Skate 1's
    for cid in ob.classes:
        if cid in s1.classes:
            lines.append("FAIL class %s also in skater.vlt" % sep.names(cid))
    # 1. new classes = merged
    n1 = bad1 = 0
    for c in S.NEW_CLASSES:
        cid = H(c)
        fm = {f.key: f for f in mer.fields(cid)}
        fs = {f.key: f for f in sep.fields(cid)}
        if set(fm) != set(fs):
            lines.append("FAIL %s field set differs" % c)
            continue
        for k in fm:
            a_, b_ = fm[k], fs[k]
            if (a_.offset, a_.size, a_.max, a_.flags, a_.align, a_.type) != (b_.offset, b_.size, b_.max, b_.flags, b_.align, b_.type):
                lines.append("FAIL %s.%s definition differs" % (c, a_.name))
        rows_m = sorted(mer.class_collections(cid))
        rows_s = sorted(sep.class_collections(cid))
        if rows_m != rows_s:
            lines.append("FAIL %s rows differ (%d vs %d)" % (c, len(rows_m), len(rows_s)))
        for kid in rows_s:
            if mer.collection_header(cid, kid)["parent"] != sep.collection_header(cid, kid)["parent"]:
                lines.append("FAIL %s/%s parent differs" % (c, sep.names(kid)))
            for k in fm:
                n1 += 1
                if O.resolved(mer, cid, kid, fm[k]) != O.resolved(sep, cid, kid, fs[k]):
                    bad1 += 1
                    if bad1 < 20:
                        lines.append("FAIL %s/%s.%s differs from the merged vault" % (c, sep.names(kid), fm[k].name))
    lines.append("new classes: %d values compared with the merged vault, %d differ" % (n1, bad1))
    # 2. ext classes = the merged vault's added fields, every row (inherited values included)
    n2 = bad2 = 0
    for c, fl in S.ADD_FIELDS.items():
        cid, xid = H(c), H(ext_name(c))
        rows_m = set(mer.class_collections(cid))
        rows_s = set(sep.class_collections(xid))
        if rows_m != rows_s:
            lines.append("FAIL %s rows differ from merged %s: %d vs %d" % (ext_name(c), c, len(rows_s), len(rows_m)))
        for nm in fl:
            fm = O.field_by_name(mer, cid, nm)
            fs = O.field_by_name(sep, xid, nm)
            if (fm.size, fm.max, fm.type, fm.flags, fm.align) != (fs.size, fs.max, fs.type, fs.flags, fs.align):
                lines.append("FAIL %s.%s definition differs" % (ext_name(c), nm))
            for kid in rows_m & rows_s:
                n2 += 1
                if O.resolved(mer, cid, kid, fm) != O.resolved(sep, xid, kid, fs):
                    bad2 += 1
                    if bad2 < 20:
                        lines.append("FAIL %s/%s.%s differs" % (ext_name(c), sep.names(kid), nm))
    lines.append("ext classes: %d values compared with the merged vault's added fields, %d differ" % (n2, bad2))
    # 3. Skate 1's own vault is the input file, unchanged by construction; say so with a hash
    import hashlib
    for p in (O.SK1_VLT, O.SK1_BIN):
        lines.append("Skate 1 %s sha1 %s (not written by this tool)" % (os.path.basename(p), hashlib.sha1(open(p, "rb").read()).hexdigest()))
    ok = not any(l.startswith("FAIL") for l in lines)
    lines.append("RESULT: %s" % ("PASS" if ok else "FAIL"))
    open(os.path.join(out, "verify_separate.txt"), "w", encoding="utf-8", newline="\n").write("\n".join(lines) + "\n")
    print("\n".join(lines[-8:]))
    return ok


# ------------------------------------------------------------------ headers

def cmd_headers(out, hdir):
    import vault_headers as VH
    db, _, ob = load_pair(out)
    cls = os.path.join(hdir, "attribsys", "classes")
    os.makedirs(cls, exist_ok=True)
    written = []

    def fix(text, c, fname, note):
        g_old = "GENERATED_ATTRIBSYS_CLASSES_%s_H" % c.upper()
        g_new = "OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_%s_H" % os.path.splitext(fname)[0].upper()
        text = text.replace(g_old, g_new)
        text = text.replace('#include "generated/attribsys/classes/offboard_vault_types.h"',
                            '#include "generated/attribsys/classes/offboard_vault_types.h"   // mods/offboard/generated/attribsys/classes (include root mods/offboard)')
        old = [l for l in text.split("\n") if l.startswith("/// Skate 3 OffBoard port") or l.startswith("/// comes from sk83")
               or l.startswith("/// data/db/skater.vlt by") or l.startswith("/// offsets, sizes, key shift)")]
        lines = text.split("\n")
        i = lines.index(old[0])
        lines[i:i + len(old)] = note
        return "\n".join(lines)
    for c, rows in S.NEW_CLASSES.items():
        rn = "rows: all of sk83's" if rows is None else "rows: %s (+ their ancestors)" % ", ".join(rows)
        fname = ("physics_feetik_sk83.h" if c == "physics_feetik" else c + ".h")
        note = ["/// Skate 3 OffBoard mod (mods/offboard/tools/data/vault_separate.py): the class comes from sk83_na_m's",
                "/// vault (db.big skaterschema.vlt, Dec 2009), with the sk83 definitions unchanged (layout offsets, sizes,",
                "/// key shift), and lives in the mod's data/db/offboard.vlt (loaded after skater.vlt); %s." % rn]
        if c == "physics_feetik":
            note.append("/// File named physics_feetik_sk83.h: Skate 1 has its own physics_feetik.h (class physics_feetiK, capital K,")
            note.append("/// another class key); the include guard is prefixed OFFBOARD_ so both can be included.")
        open(os.path.join(cls, fname), "w", encoding="utf-8", newline="\n").write(fix(VH.class_header(db, c, rn), c, fname, note))
        written.append(fname)
    for c, fl in S.ADD_FIELDS.items():
        ext = ext_name(c)
        fname = ext + ".h"
        note = ["/// Skate 3 OffBoard mod (mods/offboard/tools/data/vault_separate.py): the sk83 fields Skate 1's \"%s\"" % c,
                "/// class lacks, as the mod class \"%s\" in data/db/offboard.vlt (skater.vlt stays Skate 1's). Same" % ext,
                "/// collection keys and parents as Skate 1's %s rows: construct it with the key you would give" % c,
                "/// Attrib::Gen::%s. Values sit on the root rows (sk83 row of the same name, else sk83 default)." % c]
        if S.NEW_ROWS.get(c):
            note.append("/// Extra rows (Skate 1's %s has none of these): %s." % (c, ", ".join(S.NEW_ROWS[c])))
        open(os.path.join(cls, fname), "w", encoding="utf-8", newline="\n").write(fix(VH.class_header(db, ext, "keyed fields"), ext, fname, note))
        written.append(fname)
    types_h = VH.TYPES_H.replace("GENERATED_ATTRIBSYS_CLASSES_OFFBOARD_VAULT_TYPES_H", "OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_OFFBOARD_VAULT_TYPES_H")
    types_h = types_h.replace("(also written into Skate 1's vault type table by vault_offboard.py)",
                              "(also listed in offboard.vlt's OffBoard::TypeTableLoadData record)")
    open(os.path.join(cls, "offboard_vault_types.h"), "w", encoding="utf-8", newline="\n").write(types_h)
    written.append("offboard_vault_types.h")
    print("wrote %d headers under %s" % (len(written), cls))
    return written


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("cmd", choices=["build", "verify", "headers", "all"])
    ap.add_argument("--out", default=OUT)
    ap.add_argument("--merged", default=os.path.join(OUT, "merged"), help="vault_offboard.py's merged output (verify)")
    ap.add_argument("--headers", default=os.path.join(O._paths.S1PC, "mods", "offboard", "generated"))
    o = ap.parse_args()
    if o.cmd in ("build", "all"):
        cmd_build(o.out)
    if o.cmd in ("verify", "all"):
        if not cmd_verify(o.out, o.merged):
            sys.exit(1)
    if o.cmd in ("headers", "all"):
        cmd_headers(o.out, o.headers)


if __name__ == "__main__":
    main()
