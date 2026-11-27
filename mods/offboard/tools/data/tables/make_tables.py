"""ONE-TIME generator of the checked-in tables in this folder (NOT part of the data build; build_overlay.py and the
converters never run it). Session 30: the build reads only the player's retail Skate 3 files, Skate 1 data and these
tables; this script recorded, once, the layout metadata / names / code keys that used to be read from the sk83_na_m dev
build. It writes no game values: only class / field / row keys, names, type names and sizes, layout offsets and flags.

python make_tables.py [--sk83-db <sk83_na_m db.big>] [--out DIR]

  vault_schema.tsv          the sk83_na_m vault schema of every class the mod's vault build touches (vault_spec.py):
                            class layout sizes and header words, field definitions (key, name, type, layout offset,
                            size, max count, flags, alignment), the row keys / names / parents of the rows in scope,
                            the attribute type names and sizes. = what mods/offboard/generated/attribsys/classes/*.h
                            encode; the values come from retail db.big at build time.
  attrib_names_used.txt     the names (of SkateToolkit's attrib_names.txt name dictionary) whose StringHash64 is a class,
                            field or row key of a class the vault / camera / audio builds read, in sk83_na_m, retail
                            Skate 3 or Skate 1: the names the build needs (header identifiers, collection export ids,
                            camera shot names, aud_material field names).
  audio_accessor_keys.tsv   accessor name -> vault field key of the sk83 audio accessors the OffBoard footstep code
                            reads (from the sk83 accessor code: lis/ori key pairs, and the decomp's
                            sk83_audio_attribs.h): game-code hashes, no values.
"""

import argparse
import os
import re
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
DATA = os.path.dirname(HERE)
sys.path.insert(0, DATA)
import _paths  # noqa: E402
sys.path.insert(0, os.path.join(_paths.REX, "SkateToolkit"))
from skate_toolkit.formats import vault as V  # noqa: E402
import vault_spec as S  # noqa: E402

H = V.string_hash64
NAMES_TXT = os.path.join(_paths.REX, r"SkateToolkit\skate_toolkit\data\attrib_names.txt")
SK83_DB = os.path.join(_paths.SK83_GAME, "big", "db.big")
IMAGE = os.path.join(_paths.REX, r"sk83_na_zd\xexdump_sk83m\sk83_na_m_82000000_01400000.bin")
ATTRIBS_H = os.path.join(_paths.DECOMP, r"src\game\source\audio\sk83_audio_attribs.h")
# classes the camera / audio builds read straight from retail db.big (their names only)
NAME_CLASSES = ["camera_shots", "camera_droppredictor", "aud_material", "aud_general", "aud_clothing", "aud_splicer",
                "aud_cluster", "aud_randomeqtuning", "rumble"]


def scope_classes():
    return list(dict.fromkeys(list(S.NEW_CLASSES) + list(S.ADD_FIELDS) + list(S.NEW_ROWS)))


def ancestors_first(db, cid, rows):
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


def type_table(db):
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


def schema(a, path):
    L = ["# vault_schema.tsv -- generated ONCE by tables/make_tables.py from sk83_na_m's db.big (skaterschema.vlt /",
         "# skatercollections.vlt, Dec 2009): LAYOUT METADATA ONLY (keys, names, type names, sizes, offsets, flags, row",
         "# keys / parents). No attribute values: vault_offboard.py takes every value from retail db.big.",
         "# class  name key layout_bytes hdr_u16_a hdr_u16_b             (class record: u32 +0x1C, u16 +0x20, u16 +0x22)",
         "# field  class key name type offset size max flags align         (Attrib::Definition, in the vault's order)",
         "# row    class key name parent_key                               (rows in scope, parents first; - = root)",
         "# type   name size                                               (attribute types the fields above use)"]
    types = set()
    for c in scope_classes():
        cid = H(c)
        v, off = a.classes[cid]
        hdr = struct.unpack_from(">QIIIIIIHH", v.vlt, off)
        assert hdr[4] == 0, c          # no static data in scope
        L.append("class\t%s\t%016x\t%d\t%d\t%d" % (c, cid, hdr[6], hdr[7], hdr[8]))
        for f in a.fields(cid):
            L.append("field\t%s\t%016x\t%s\t%s\t%d\t%d\t%d\t%d\t%d" % (c, f.key, f.name, f.type, f.offset, f.size, f.max,
                                                                   f.flags, f.align))
            types.add(f.type)
        rows = S.NEW_CLASSES.get(c)
        ks = a.class_collections(cid) if rows is None else [H(r) for r in rows]
        for kid in ancestors_first(a, cid, ks):
            p = a.collection_header(cid, kid)["parent"]
            L.append("row\t%s\t%016x\t%s\t%s" % (c, kid, a.names(kid), "%016x" % p if p else "-"))
    for t, s in type_table(a):
        if t in types:
            L.append("type\t%s\t%d" % (t, s))
    open(path, "w", encoding="utf-8", newline="\n").write("\n".join(L) + "\n")


def names_used(dbs, path):
    want = set()
    for db in dbs:
        for c in scope_classes() + NAME_CLASSES:
            cid = H(c)
            want.add(cid)
            if cid not in db.classes:
                continue
            want.update(f.key for f in db.fields(cid))
            want.update(db.class_collections(cid))
    words = open(NAMES_TXT, encoding="latin-1").read().split()
    out = sorted({w for w in words if H(w) in want})
    L = ["# attrib_names_used.txt -- generated ONCE by tables/make_tables.py: the entries of SkateToolkit's name",
         "# dictionary (skate_toolkit/data/attrib_names.txt, cracked StringHash64 names) whose hash is a class, field or",
         "# row key of a class the OffBoard vault / camera / audio builds read (sk83_na_m, retail Skate 3, Skate 1).",
         "# Names only (identifiers): no game values. One name per line; '#' lines are comments."]
    open(path, "w", encoding="utf-8", newline="\n").write("\n".join(L + out) + "\n")
    return len(out)


def accessor_keys(path):
    img = open(IMAGE, "rb").read()
    src = open(ATTRIBS_H, encoding="utf-8").read()
    keys = {}
    for n, k in re.findall(r"ACCESSOR\([^,]+, (\w+), 0x([0-9A-Fa-f]{16})ull\)", src):
        keys[n] = (int(k, 16), "sk83_audio_attribs.h")
    for n, a in re.findall(r"&(\w+)\(\) const;\s*//\s*(0x[0-9A-Fa-f]+)", src):
        w = struct.unpack_from(">8I", img, int(a, 16) - 0x82000000)
        lis = [x for x in w if x >> 26 == 15]
        ori = [x for x in w if x >> 26 == 24]
        keys[n] = (((lis[1] & 0xFFFF) << 48) | ((ori[1] & 0xFFFF) << 32) | ((lis[0] & 0xFFFF) << 16) | (ori[0] & 0xFFFF),
                   "sk83 accessor code at %s" % a)
    L = ["# audio_accessor_keys.tsv -- generated ONCE by tables/make_tables.py: the vault field keys (StringHash64) the",
         "# sk83 audio accessors of the OffBoard footstep code read, from the accessor code (lis/ori key immediates at",
         "# the listed sk83_na_m address) or the decomp's sk83_audio_attribs.h. Game-code hashes only: no values.",
         "# accessor\tkey\tsource"]
    for n in sorted(keys):
        L.append("%s\t%016x\t%s" % (n, keys[n][0], keys[n][1]))
    open(path, "w", encoding="utf-8", newline="\n").write("\n".join(L) + "\n")
    return len(keys)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--sk83-db", default=SK83_DB)
    ap.add_argument("--out", default=HERE)
    o = ap.parse_args()
    nm = V.Names()
    nm.add_many(open(NAMES_TXT, encoding="latin-1").read().split())
    for c, fl in S.ADD_FIELDS.items():
        nm.add(c)
        nm.add_many(fl)
    nm.add_many(S.NEW_CLASSES)
    a = V.load_skate3(o.sk83_db, nm)
    schema(a, os.path.join(o.out, "vault_schema.tsv"))
    r = V.load_skate3(_paths.RETAIL_DB, nm)
    s1 = V.Database([V.Vault(open(os.path.join(_paths.SK1_DATA, "db", "skater.vlt"), "rb").read(),
                             open(os.path.join(_paths.SK1_DATA, "db", "skater.bin"), "rb").read(), "skater")], nm)
    print("names", names_used([a, r, s1], os.path.join(o.out, "attrib_names_used.txt")))
    print("accessor keys", accessor_keys(os.path.join(o.out, "audio_accessor_keys.tsv")))


if __name__ == "__main__":
    main()
