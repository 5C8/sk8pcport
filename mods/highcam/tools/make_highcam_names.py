"""Writes tools/highcam_names.txt ONCE: the vault names High Cam's data build looks up (no game values).

The names are the entries of the OffBoard mod's name table (mods/offboard/tools/data/tables/attrib_names_used.txt:
cracked StringHash64 identifiers from SkateToolkit's dictionary) whose hash is the key of the class, a field or a row
of the two vault classes High Cam reads from retail Skate 3's db.big: camera_shots and camera_droppredictor. The
copy lets the High Cam data step (mods/highcam/convert, `sk8convert --skate3`) and build_highcam_data.py run without
the OffBoard mod. Rerun only when the shot list or the classes read change.

usage: python make_highcam_names.py
"""

import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
CONV = os.path.join(HERE, "..", "..", "offboard", "tools", "data")
OUT = os.path.join(HERE, "highcam_names.txt")
CLASSES = ("camera_shots", "camera_droppredictor")


def main():
    sys.path.insert(0, CONV)
    import graph_camera_shots as C  # noqa: E402
    import vault_retail  # noqa: E402
    vault = C.vault
    db = C.load_db()
    keys = set()
    for cname in CLASSES:
        cid = vault.string_hash64(cname)
        keys.add(cid)
        keys.update(f.key for f in db.fields(cid))
        for kid in db.class_collections(cid):
            keys.add(kid)
            parent = db.collection_header(cid, kid)["parent"]
            if parent:
                keys.add(parent)
    names = [n for n in vault_retail.table_names() if vault.string_hash64(n) in keys]
    head = ["# highcam_names.txt -- generated ONCE by tools/make_highcam_names.py: the names of the OffBoard mod's name",
            "# table (cracked StringHash64 identifiers) that are the class, field or row keys of retail Skate 3's",
            "# camera_shots and camera_droppredictor vault classes. Names only (identifiers): no game values.",
            "# One name per line; '#' lines are comments."]
    open(OUT, "w", encoding="utf-8", newline="\n").write("\n".join(head + names) + "\n")
    print("%d names -> %s" % (len(names), OUT))


if __name__ == "__main__":
    main()
