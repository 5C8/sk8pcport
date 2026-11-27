"""Lane F audio: the sounds Skate 3's SFXObj_OffBoard plays, as Skate 1 (Xbox 360, big-endian) data.

python tools/data/audio_offboard.py [inventory|build|test|all]     (default: all)

What SFXObj_OffBoard (src/game/source/audio, lane E) plays and where it comes from in sk83:
  * Csis class "playercharacter_footstep" (one instance per foot) -> AEMS module bank
    fstep_skateshoe1_sm.abk (1 module, needs ONLY that class, system CRC 23624 = sk83's
    SK8_AEMS_Foley.csi; Skate 1's SK8_AEMS_Foley.csi is another version, CRC 19604, without it).
  * Splices (Splicer::Splice(type, index)) from SPLC v3 splicer banks: cloth / jump / hippy cloth in
    sk8_foley.bnk ("sk82_cloth_foley", type 7), board rattle + walk collisions + grass steps + the
    wood foot pushes + water splash in Skate_Collisions.bnk (type 0), metal steps in Skate_Metal.bnk
    (type 1). Indices come from the vault (aud_general "footstep", aud_clothing "default",
    aud_splicer "water", aud_material walk collisions); keys of the unnamed fields are read from the
    sk83 accessor code (lis/ori key pairs) whose addresses lane E's sk83_audio_attribs.h lists.

Skate 1 can play the samples unchanged (every sample on both sides is SndPlayer1 SNR v0, codec 3 =
EA-XMA, mono), its AEMS bank format is the same (ABKC 1 / AIMEX 1.2.2, platform 5) and its Csis
accepts the sk83 interface file (interface version 0; only the Csis tool version byte differs).
Its splicer is older: a headerless bank of 20-byte SPLICE_Data + 24-byte SPLICE_SampleRef (integer
units), every sample ref of a splice plays at once, no sample clusters, no splice clusters. So:

  build  writes data/out/audio/:
    offboard.big                  BIGF like Skate 1's pedestrian.big, members:
      fstep_skateshoe1_sm.abk     sk83 bank as shipped (byte-identical)
      SK83_AEMS_OffBoard.csi      minimal Csis interface file: system CRC 23624, one class
                                  playercharacter_footstep (CRC 19758), no functions / globals
      sk83_offboard.bnk           Skate 1-format splice bank: every splice the OffBoard code can
                                  ask for, each sk83 splice cluster / sample cluster expanded into
                                  variants (see expand()); samples copied byte-for-byte
    (the three members also loose next to it) and the tables:
    splice_map.tsv                role -> sk83 accessor / vault key -> sk83 bank + index -> Skate 1
                                  bank sk83_offboard.bnk variants [first, count)
    sk83_offboard_splices.h       the same as a C++ table for the port's FindSplice remap
    bank_inventory.tsv            both games' footstep / cloth / rattle / foley banks: format,
                                  version, modules, Csis classes they need, sample codecs
    csis_classes.tsv              Csis interfaces of both SK8_AEMS_Foley.csi files
  test   reads everything back (own parsers), and runs Skate1PC's converter (read only, the
         build-endian sk8convert.exe, which registers every audio format) fmt-convert on the
         three members and on offboard.big's members; outputs go to the scratch folder.

Inputs (read only, session 30): retail Skate 3 data/audio/audiofiles.big + db.big (the player's copy;
_paths.RETAIL_GAME / RETAIL_DB), Skate 1 skate1\\data\\audio\\*.big (pedestrian.big = the archive
layout; the inventory step reads all), and two checked-in code-derived tables: tables/audio_accessor_keys.tsv (the
vault keys the sk83 accessor code reads) and tables/attrib_names_used.txt (field / row names). ("sk83" in names
below = Skate 3; the data is retail's.) Up to session 29 the keys came from the sk83_na_m image + the decomp header.
"""

import collections
import json
import os
import re
import struct
import subprocess
import sys
import tempfile

REX = os.environ.get("OFFBOARD_REX", "..")
sys.path.insert(0, os.path.join(REX, "SkateToolkit"))
from skate_toolkit.formats import big, vault  # noqa: E402

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import _paths  # noqa: E402
OUT = _paths.out("audio")
# Source of the Skate 3 audio data: the retail Skate 3 game data (audio/audiofiles.big) and retail db.big for the
# splice indices, which are only valid with the retail banks (retail audit DATA_DIFF item 16: port both or neither;
# vault_offboard.py puts the same retail values into the mod's vault). Session 30: always retail (the sk83_na_m
# option, _paths.SRC == "sk83", is gone here).
SK83 = _paths.RETAIL_GAME
DB_BIG = _paths.RETAIL_DB
SK81 = _paths.SK1_DATA
TABLES = os.path.join(os.path.dirname(os.path.abspath(__file__)), "tables")
ACCESSOR_KEYS = os.path.join(TABLES, "audio_accessor_keys.tsv")
# the patched converter build_overlay.py builds (read-only use)
CONVERTER = os.environ.get("OFFBOARD_SK8CONVERT_ENDIAN", r"out\offboard_conv\build\sk8convert.exe")
SCRATCH = os.environ.get("LANEF_AUDIO_SCRATCH", os.path.join(tempfile.gettempdir(), "lanef_audio"))

SK83_FOLEY_SYSTEM_CRC = 23624          # sk83 SK8_AEMS_Foley.csi SystemDesc crc
FOOTSTEP_CLASS = ("playercharacter_footstep", 19758)
NEW_SPLICE_TYPE = 27                   # Skate 1 SPLICE_TYPE slot for the new bank (MAX_NUM_SPLICE_TYPE 27 -> 28)
SK83_BANKS = {0: "Skate_Collisions.bnk", 1: "Skate_Metal.bnk", 7: "sk8_foley.bnk"}
BANK_BY_IDENT = {"Skate_Collisions": 0, "Skate_Metal": 1, "sk82_cloth_foley": 7}


# ------------------------------------------------------------------ readers

def snr(d, o):
    """SndPlayer1 SNR header: (version, codec, channels, sample rate, samples)."""
    w0, w1 = struct.unpack_from(">II", d, o)
    return (w0 >> 28, (w0 >> 24) & 0xF, ((w0 >> 18) & 0x3F) + 1, w0 & 0x3FFFF, w1 & 0x1FFFFFFF)


def abk(d):
    """AEMS module bank: header fields, Csis interface references, sample SNR headers."""
    if d[:4] != b"ABKC":
        raise ValueError("no ABKC")
    h = dict(ver=d[4], aimex="%d.%d.%d" % (d[5], d[6], d[7]), platform=d[8], target=d[9],
             modules=struct.unpack_from(">H", d, 10)[0])
    sb, = struct.unpack_from(">i", d, 32)
    iface, = struct.unpack_from(">i", d, 56)
    n, = struct.unpack_from(">i", d, iface)
    refs = []
    for i in range(n):
        _, io, t = struct.unpack_from(">iiB", d, iface + 4 + 12 * i)
        sc, ic = struct.unpack_from(">hh", d, io)
        refs.append(({0: "global", 1: "class", 2: "function"}[t], sc & 0xFFFF, ic & 0xFFFF,
                     d[io + 4:d.index(b"\0", io + 4)].decode()))
    samples = []
    if sb:
        ns, = struct.unpack_from(">i", d, sb + 8)
        for o in struct.unpack_from(">%di" % ns, d, sb + 12):
            if o != -1:
                samples.append(snr(d, sb + o))
    h["refs"], h["samples"] = refs, samples
    return h


def csi(d):
    """Csis interface file: header + interface names / CRCs."""
    if d[:4] != b"MOIR":
        raise ValueError("no MOIR")
    nf, nc, ng = struct.unpack_from(">3H", d, 10)
    out = dict(ver=d[4], tool="%d.%d.%d" % (d[5], d[6], d[7]), platform=d[8],
               crc=struct.unpack_from(">h", d, 16)[0] & 0xFFFF, function=[], **{"class": []}, global_=[])

    def nm(o):
        return d[o:d.index(b"\0", o)].decode()
    p = 40
    for i in range(nf + nc):
        no, c = struct.unpack_from(">Ih", d, p + 4)
        out["function" if i < nf else "class"].append((nm(no), c & 0xFFFF))
        p += 12
    for i in range(ng):
        no, c = struct.unpack_from(">Ih", d, p + 8)
        out["global_"].append((nm(no), c & 0xFFFF))
        p += 16
    return out


REF_FIELDS = [("sample_index", ">H", 0), ("splice_type", "b", 2), ("voice_type", "B", 3), ("volume", ">f", 4),
              ("pitch", ">f", 8), ("time_stretch", ">f", 12), ("az", ">f", 16), ("offset", ">f", 20),
              ("seek_point", ">f", 24), ("duration", ">f", 28), ("fade_in", ">f", 32), ("fade_out", ">f", 36),
              ("fade_curve_types", "B", 40), ("rnd_vol", ">f", 44), ("rnd_pitch", ">f", 48),
              ("rnd_offset", ">f", 52), ("pitch_weighting", ">f", 56), ("priority", "B", 60),
              ("roll_off_type", "B", 61), ("probability_of_playing", ">f", 64), ("lfe_only", "B", 68)]


def splc3(d):
    """sk83 / Skate 2 splicer bank, SPLC version 3 (layout: Skate 2 Rust port formats/splc.rs, from
    SpliceManager::LoadSpliceBank 0x82a7cd08): splices (36 B) with sample clusters (12 B + 72 B
    refs), splice clusters (72 B), loops (24 B), sample TOC {data, seek table, hash}, samples."""
    if d[:4] != b"SPLC" or struct.unpack_from(">i", d, 4)[0] != 3:
        raise ValueError("not SPLC v3")
    meta, ns, nc, nl, nsamp = struct.unpack_from(">5i", d, 8)
    ident = d[28:60].split(b"\0")[0].decode()
    cur = 60 + 36 * ns + 72 * nc + 24 * nl
    splices = []
    for i in range(ns):
        at = 60 + 36 * i
        nh, idx = struct.unpack_from(">IH", d, at)
        vol, pit, rp, rv, dur = struct.unpack_from(">5f", d, at + 8)
        clusters = []
        for _ in range(d[at + 7]):
            _, nref, rt = struct.unpack_from(">IBB", d, cur + 4)
            refs = [{n: struct.unpack_from(f, d, cur + 12 + 72 * k + off)[0] for n, f, off in REF_FIELDS}
                    for k in range(nref)]
            cur += 12 + 72 * nref
            clusters.append({"rand_type": rt, "refs": refs})
        splices.append(dict(name_hash=nh, index=idx, volume=vol, pitch=pit, rnd_pitch=rp, rnd_vol=rv,
                            duration=dur, voice_type=d[at + 0x1C], clusters=clusters))
    sclusters = []
    for i in range(nc):
        at = 60 + 36 * ns + 72 * i
        cnt = min(d[at + 0x44], 32)
        sclusters.append(dict(members=list(struct.unpack_from(">%dH" % cnt, d, at + 4)), rand_type=d[at + 0x45]))
    toc = 60 + meta
    toc += (-toc) % 4
    tocs = [struct.unpack_from(">iiI", d, toc + 12 * i) for i in range(nsamp)]
    base = toc + 12 * nsamp
    base += (-base) % 4
    return dict(ident=ident, splices=splices, clusters=sclusters, loops=nl, toc=tocs, base=base, data=d)


def splc3_sample(bank, i):
    """Bytes of sample i: from its data offset up to the next sample data / seek table start."""
    d, base = bank["data"], bank["base"]
    starts = sorted({t[0] for t in bank["toc"]} | {t[1] for t in bank["toc"] if t[1] > 0} | {len(d) - base})
    s = bank["toc"][i][0]
    e = next(x for x in starts if x > s)
    return d[base + s:base + e]


def sk1_splice_bank(d):
    """Skate 1 splicer bank (SpliceManager::SPLICE_Loader / LoadSpliceData)."""
    size, n = struct.unpack_from(">ii", d, 0)
    splices, refs = [], []
    for i in range(n):
        nh, idx, t, nr, vol, pit, rp, rv, ptr = struct.unpack_from(">IHbBHHhHI", d, 8 + 20 * i)
        splices.append(dict(name_hash=nh, index=idx, type=t, nrefs=nr, volume=vol, pitch=pit, rnd_pitch=rp,
                            rnd_vol=rv, ptr=ptr))
    r0 = 8 + 20 * n
    nref = sum(s["nrefs"] for s in splices)
    if 20 * n + 24 * nref != size:
        raise ValueError("sizeData %d != %d splices + %d refs" % (size, n, nref))
    for k in range(nref):
        v = struct.unpack_from(">HbBHHHbBHHHHhBB", d, r0 + 24 * k)
        refs.append(dict(zip(("sample_index", "type", "tool", "volume", "pitch", "offset", "az", "tool2",
                              "duration", "fade_in", "fade_out", "rnd_vol", "rnd_pitch", "priority", "rolloff"), v)))
    sb = 8 + size
    ns, = struct.unpack_from(">I", d, sb)
    toc = struct.unpack_from(">%di" % ns, d, sb + 4)
    data = sb + 4 + 4 * ns
    samples = [snr(d, data + o) for o in toc]
    return dict(splices=splices, refs=refs, toc=toc, samples=samples, data_offset=data)


# ------------------------------------------------------------------ sources

def sk83_audio():
    a = big.open_big(os.path.join(SK83, "audio", "audiofiles.big"))
    return {os.path.basename(n): a.read(n) for n in a.names()}


def sk81_audio():
    out = {}
    for arc in sorted(os.listdir(os.path.join(SK81, "audio"))):
        if arc.endswith(".big"):
            a = big.open_big(os.path.join(SK81, "audio", arc))
            for n in a.names():
                out[os.path.basename(n)] = (arc, n, a)
    return out


def accessor_keys():
    """{accessor name: vault key} of the sk83 audio accessors the OffBoard code reads: tables/audio_accessor_keys.tsv
    (recorded once from the sk83 accessor code, lis/ori key immediates, and lane E's sk83_audio_attribs.h)."""
    keys = {}
    for line in open(ACCESSOR_KEYS, encoding="utf-8"):
        if line.startswith("#") or not line.strip():
            continue
        f = line.rstrip("\n").split("\t")
        keys[f[0]] = int(f[1], 16)
    return keys


def vault_rows(cls, row):
    return vault_rows_db(cls, row)


_DB = []


def audio_db():
    if not _DB:
        import vault_retail
        names = vault.Names()
        names.add_many(vault_retail.table_names())
        _DB.append(vault.load_skate3(DB_BIG, names))
    return _DB[0]


def vault_rows_db(cls, row):
    """vault_rows read from db.big itself (retail): {field key hex: (type name, value hex)} for the inline values of
    one row; the splice fields' type names are their bank idents, as in lane E's sk83 TSVs."""
    db = audio_db()
    cid, kid = vault.string_hash64(cls), vault.string_hash64(row)
    out = {}
    for f in db.fields(cid):
        r = db.raw_value(cid, kid, f)
        if r is None or r[1] is None or r[0] != "inline":
            continue
        out["%016x" % f.key] = (f.type, r[1].hex())
    return out


def aud_material():
    return vault.dump_class(audio_db(), "aud_material")["collections"]


# ------------------------------------------------------------------ what the OffBoard code asks for

def splice_requests():
    """[(role, accessor, key, bank type, sk83 index)] for every splice SFXObj_OffBoard /
    FootStepUtils / GetWalkCollision can create."""
    keys = accessor_keys()
    gen = vault_rows("aud_general", "footstep")
    clo = vault_rows("aud_clothing", "default")
    spl = vault_rows("aud_splicer", "water")
    req = []

    def add(role, name, rows):
        k = keys[name]
        t, v = rows["%016x" % k]
        req.append((role, name, "%016X" % k, BANK_BY_IDENT[t], int(v, 16)))
    for n in sorted(keys):
        if n.startswith(("Cloth_Step", "Rattle_Step", "Push_", "PushWood_", "Step_")):
            role = ("foot cloth" if n.startswith("Cloth") else "board rattle (carrying)" if n.startswith("Rattle")
                    else "foot push splice" if n.startswith("Push") else "step collision splice (grass/metal)")
            add(role, n, gen)
        elif n.startswith(("Jump_", "Hippy_")):
            add("jump / hippy cloth", n, clo)
        elif n in ("Water_Splash_Splice", "Water_Splash_Long_Splice"):
            add("water splash (sk83 only)", n, spl)
    # walk collisions: aud_material rows with Add_In_Walk; bank 0 (Soft_L1 / Soft_L3 / Medium_L3) or
    # bank 1 (Metal_*) -- the per-material bank is a run-time table (lane E: gAudioMaterialInfo), so
    # both candidate sets are carried; HOM (bank 2) materials are not walkable surfaces.
    for row, vals in sorted(aud_material().items()):
        aiw = vals.get("Add_In_Walk")
        aiw = aiw["value"] if isinstance(aiw, dict) else aiw
        if not aiw:
            continue
        for fld, t in (("Soft_L1", 0), ("Soft_L3", 0), ("Medium_L3", 0),
                       ("Metal_Soft_L1", 1), ("Metal_Soft_L3", 1), ("Metal_Medium_L3", 1)):
            v = vals.get(fld)
            v = v["value"] if isinstance(v, dict) else v
            if v is None:
                continue
            idx = int(v, 16) if isinstance(v, str) else int.from_bytes(v, "big") if isinstance(v, (bytes, bytearray)) else int(v)
            req.append(("walk collision (aud_material %s)" % row, fld, "aud_material/" + row, t, idx))
    return req


# ------------------------------------------------------------------ v3 -> Skate 1 splices

def _u16(x):
    return max(0, min(0xFFFF, int(round(x))))


def _s16(x):
    return max(-0x8000, min(0x7FFF, int(round(x))))


def expand(bank, index):
    """Concrete Skate 1 splices for sk83 splice id `index`: a splice-cluster id gives one entry per
    member splice; each splice gives max(refs per sample cluster) variants, variant v taking ref
    v % n of every sample cluster (every ref is heard; Skate 1 plays every ref of a splice at once).
    Returns [(splice dict, [refs])], plus the notes about what Skate 1 cannot express."""
    n = len(bank["splices"])
    members = [index] if index < n else bank["clusters"][index - n]["members"] if index - n < len(bank["clusters"]) else [n - 1]
    out = []
    for m in members:
        s = bank["splices"][m]
        nv = max([len(c["refs"]) for c in s["clusters"]] or [1])
        for v in range(nv):
            out.append((s, [c["refs"][v % len(c["refs"])] for c in s["clusters"] if c["refs"]]))
    return members, out


def sk1_splice(s, nrefs):
    # SPLICE_Data: volume (x >> 15 gain), pitch 4.12, RND_Pitch 4.12, RND_Vol (32767 = none)
    return struct.pack(">IHbBHHhHI", s["name_hash"], 0, NEW_SPLICE_TYPE, nrefs, _u16(s["volume"] * 32768.0),
                       _u16(s["pitch"] * 4096.0), _s16(s["rnd_pitch"] * 4096.0), _u16(s["rnd_vol"] * 32767.0), 0)


def sk1_ref(r, sample):
    # SPLICE_SampleRef: seconds -> ms (Offset, Duration, FadeIn, FadeOut), Az 99 = 180 degrees
    az = -127 if r["az"] == -127.0 else max(-99, min(99, int(round(r["az"] * 99.0 / 180.0))))
    return struct.pack(">HbBHHHbBHHHHhBB", sample, NEW_SPLICE_TYPE, 0, _u16(r["volume"] * 32768.0),
                       _u16(r["pitch"] * 4096.0), _u16(r["offset"] * 1000.0), az, 0,
                       _u16(r["duration"] * 1000.0), _u16(r["fade_in"] * 1000.0), _u16(r["fade_out"] * 1000.0),
                       _u16(r["rnd_vol"] * 32767.0), _s16(r["rnd_pitch"] * 4096.0), r["priority"], r["roll_off_type"])


LOST = (("time_stretch", 1.0), ("seek_point", 0.0), ("rnd_offset", 0.0), ("pitch_weighting", None),
        ("probability_of_playing", 1.0), ("lfe_only", 0), ("fade_curve_types", None))


def build_splice_bank(sk83, requests):
    banks = {t: splc3(sk83[f]) for t, f in SK83_BANKS.items()}
    order = sorted({(t, i) for _, _, _, t, i in requests})
    splices, refs, samples, sample_ix = [], [], [], {}
    table = {}
    lost = collections.Counter()
    for t, i in order:
        b = banks[t]
        members, variants = expand(b, i)
        first = len(splices)
        for s, rs in variants:
            enc = []
            for r in rs:
                key = (t, r["sample_index"])
                if key not in sample_ix:
                    sample_ix[key] = len(samples)
                    samples.append(splc3_sample(b, r["sample_index"]))
                enc.append(sk1_ref(r, sample_ix[key]))
                for f, dflt in LOST:
                    if dflt is not None and r[f] != dflt:
                        lost[f] += 1
                if (r["duration"] * 1000.0) > 0xFFFF:
                    lost["duration > 65.5 s"] += 1
            splices.append(sk1_splice(s, len(enc)))
            refs.append(b"".join(enc))
        table[(t, i)] = (first, len(splices) - first, members)
    body = bytearray()
    for k, s in enumerate(splices):
        s = bytearray(s)
        struct.pack_into(">H", s, 4, k)              # SpliceIndex = position (FindSplice indexes the array)
        body += s
    body += b"".join(refs)
    toc, data = [], bytearray()
    for smp in samples:
        toc.append(len(data))
        data += smp
        data += bytes((-len(data)) % 4)
    out = struct.pack(">ii", len(body), len(splices)) + bytes(body) + struct.pack(">I", len(samples)) + \
        struct.pack(">%di" % len(toc), *toc) + bytes(data)
    return bytes(out), table, lost, banks


def minimal_csi(sk83_csi):
    """SK83_AEMS_OffBoard.csi: sk83's SK8_AEMS_Foley header (system CRC 23624, Xenon) with only the
    playercharacter_footstep class. Csis::System::Subscribe checks MOIR, ver 0, platform 5,
    resolved 0, then fixes the name offsets up: nothing else is read from the header."""
    src = csi(sk83_csi)
    assert src["crc"] == SK83_FOLEY_SYSTEM_CRC and FOOTSTEP_CLASS in src["class"]
    hdr = bytearray(sk83_csi[:40])
    struct.pack_into(">3H", hdr, 10, 0, 1, 0)
    name = FOOTSTEP_CLASS[0].encode() + b"\0"
    desc = struct.pack(">IIhh", 0, 52, FOOTSTEP_CLASS[1], 0)     # clients, name offset, crc, key
    out = bytes(hdr) + desc + name
    return out + bytes((-len(out)) % 4)


# ------------------------------------------------------------------ commands

def tsv(path, header, rows):
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write("\t".join(header) + "\n")
        for r in rows:
            f.write("\t".join(str(x) for x in r) + "\n")


def inventory(sk83, sk81):
    rows = []
    want = re.compile(r"fstep|foot|foley|cloth|rattle|squeak|bodyslide|splice_|collision|metal|hom_set|push", re.I)

    def add(game, cont, name, d):
        try:
            if d[:4] == b"ABKC":
                h = abk(d)
                cls = sorted({"%s(%d/%d)" % (r[3], r[1], r[2]) for r in h["refs"] if r[0] == "class"})
                other = len([r for r in h["refs"] if r[0] != "class"])
                fmt = "AEMS ABKC v%d aimex %s platform %d" % (h["ver"], h["aimex"], h["platform"])
                smp = h["samples"]
                extra = "%d modules; classes %s; +%d globals/functions" % (h["modules"], " ".join(cls), other)
            elif d[:4] == b"SPLC":
                b = splc3(d)
                smp = [snr(d, b["base"] + t[0]) for t in b["toc"]]
                fmt = "splicer SPLC v3 '%s'" % b["ident"]
                extra = "%d splices, %d splice clusters" % (len(b["splices"]), len(b["clusters"]))
            elif d[:4] == b"MOIR":
                c = csi(d)
                rows.append((game, cont, name, len(d), "Csis MOIR ver %d tool %s platform %d crc %d" % (c["ver"], c["tool"], c["platform"], c["crc"]),
                             "%d functions, %d classes, %d globals" % (len(c["function"]), len(c["class"]), len(c["global_"])), ""))
                return
            elif name.lower().endswith(".bnk"):
                b = sk1_splice_bank(d)
                smp = b["samples"]
                fmt = "splicer (Skate 1 headerless)"
                extra = "%d splices" % len(b["splices"])
            else:
                return
        except Exception as e:  # noqa: BLE001
            rows.append((game, cont, name, len(d), "unparsed", str(e), ""))
            return
        c = collections.Counter("v%d codec%d %dch %dHz" % s[:4] for s in smp)
        rows.append((game, cont, name, len(d), fmt, extra, "; ".join("%s x%d" % kv for kv in sorted(c.items()))))
    for n, d in sorted(sk83.items()):
        if want.search(n) or n.endswith(".csi"):
            add("sk83", "audio/audiofiles.big", n, d)
    for n, (arc, full, a) in sorted(sk81.items()):
        if want.search(n) or n.endswith(".csi"):
            add("sk81", "audio/" + arc, n, a.read(full))
    tsv(os.path.join(OUT, "bank_inventory.tsv"), ("game", "container", "member", "size", "format", "content", "samples (SNR)"), rows)
    crow = []
    for game, d in (("sk83", sk83["SK8_AEMS_Foley.csi"]), ("sk81", sk81["SK8_AEMS_Foley.csi"][2].read(sk81["SK8_AEMS_Foley.csi"][1]))):
        c = csi(d)
        for kind in ("function", "class", "global_"):
            for nm, crc in c[kind]:
                crow.append((game, c["crc"], kind.rstrip("_"), nm, crc))
    tsv(os.path.join(OUT, "csis_classes.tsv"), ("game", "system_crc", "kind", "name", "crc"), crow)
    return rows


def build(sk83, sk81):
    os.makedirs(OUT, exist_ok=True)
    req = splice_requests()
    bnk, table, lost, banks = build_splice_bank(sk83, req)
    csi_bytes = minimal_csi(sk83["SK8_AEMS_Foley.csi"])
    members = {"fstep_skateshoe1_sm.abk": sk83["fstep_skateshoe1_sm.abk"],
               "SK83_AEMS_OffBoard.csi": csi_bytes, "sk83_offboard.bnk": bnk}
    for n, d in members.items():
        open(os.path.join(OUT, n), "wb").write(d)
    # archive like Skate 1's pedestrian.big (same archive type, member paths as stored there)
    ref = big.open_big(os.path.join(SK81, "audio", "pedestrian.big"))
    files = [(n, members[n]) for n in sorted(members)]
    big.write_big(os.path.join(OUT, "offboard.big"), files, arc_type=ref.type, sep=ref.sep, compress=False,
                  write_bh=False, keep_order=True)
    names = {0: "Skate_Collisions", 1: "Skate_Metal", 7: "sk82_cloth_foley"}
    rows = []
    for role, acc, key, t, i in req:
        first, cnt, mem = table[(t, i)]
        b = banks[t]
        n = len(b["splices"])
        kind = "splice" if i < n else "splice cluster -> %s" % ",".join("0x%X" % m for m in mem)
        samples = sorted({r["sample_index"] for m in mem for c in b["splices"][m]["clusters"] for r in c["refs"]})
        rows.append((role, acc, key, "%d %s (%s)" % (t, names[t], SK83_BANKS[t]), "0x%X" % i, kind,
                     " ".join(map(str, samples)), "sk83_offboard.bnk type %d" % NEW_SPLICE_TYPE, first, cnt))
    tsv(os.path.join(OUT, "splice_map.tsv"),
        ("role", "sk83 accessor / field", "vault key / row", "sk83 bank (Splice type)", "sk83 index", "kind",
         "sk83 sample indices", "Skate 1 target", "sk1 first splice", "sk1 variant count"), rows)
    with open(os.path.join(OUT, "sk83_offboard_splices.h"), "w", encoding="utf-8", newline="\n") as f:
        f.write("// Generated by tools/data/audio_offboard.py: sk83 (splice type, index) -> variants in\n"
                "// sk83_offboard.bnk (Skate 1 SPLICE_TYPE %d). Pick one of [first, first + count) at random\n"
                "// (sk83 picks a splice of a splice cluster and one ref per sample cluster at random).\n"
                "struct tSk83SpliceRemap { unsigned char sk83Type; unsigned short sk83Index; unsigned short first; unsigned short count; };\n"
                "static const tSk83SpliceRemap kSk83SpliceRemap[] = {\n" % NEW_SPLICE_TYPE)
        for (t, i), (first, cnt, _) in sorted(table.items()):
            f.write("    { %d, 0x%X, %d, %d },\n" % (t, i, first, cnt))
        f.write("};\n")
    json.dump({"lost_fields": lost, "splices": len(table), "sk1_splices": struct.unpack_from(">i", bnk, 4)[0],
               "bytes": len(bnk)}, open(os.path.join(OUT, "build_summary.json"), "w"), indent=1)
    print("splice requests %d -> %d distinct sk83 ids -> %d Skate 1 splices, bank %d bytes; dropped v3 fields: %s"
          % (len(req), len(table), struct.unpack_from(">i", bnk, 4)[0], len(bnk), dict(lost)))


def test(sk83):
    ok = True
    bnk = open(os.path.join(OUT, "sk83_offboard.bnk"), "rb").read()
    b = sk1_splice_bank(bnk)
    bad = [s for s in b["samples"] if s[:2] != (0, 3)]
    print("sk83_offboard.bnk: %d splices, %d refs, %d samples, codecs %s"
          % (len(b["splices"]), len(b["refs"]), len(b["samples"]), dict(collections.Counter(s[:4] for s in b["samples"]))))
    if bad or any(r["sample_index"] >= len(b["samples"]) for r in b["refs"]):
        ok = False
        print("  FAIL: sample refs / codecs")
    # every copied sample identical to its sk83 source
    banks = {t: splc3(sk83[f]) for t, f in SK83_BANKS.items()}
    srcs = set()
    for t, bk in banks.items():
        for i in range(len(bk["toc"])):
            srcs.add(splc3_sample(bk, i))
    d0 = b["data_offset"]
    ends = list(b["toc"][1:]) + [len(bnk) - d0]
    same = sum(1 for o, e in zip(b["toc"], ends) if bnk[d0 + o:d0 + e].rstrip(b"\0") in {s.rstrip(b"\0") for s in srcs})
    print("  samples byte-identical to an sk83 sample: %d / %d" % (same, len(b["toc"])))
    ok &= same == len(b["toc"])
    c = csi(open(os.path.join(OUT, "SK83_AEMS_OffBoard.csi"), "rb").read())
    print("SK83_AEMS_OffBoard.csi: crc %d classes %s" % (c["crc"], c["class"]))
    ok &= c["crc"] == SK83_FOLEY_SYSTEM_CRC and c["class"] == [FOOTSTEP_CLASS]
    h = abk(open(os.path.join(OUT, "fstep_skateshoe1_sm.abk"), "rb").read())
    need = [(r[1], r[2], r[3]) for r in h["refs"]]
    print("fstep_skateshoe1_sm.abk: needs %s -> resolved by the csi: %s" % (need, all((s, cr) == (c["crc"], FOOTSTEP_CLASS[1]) and n == FOOTSTEP_CLASS[0] for s, cr, n in need)))
    os.makedirs(SCRATCH, exist_ok=True)
    if os.path.exists(CONVERTER):
        for n in ("fstep_skateshoe1_sm.abk", "SK83_AEMS_OffBoard.csi", "sk83_offboard.bnk"):
            r = subprocess.run([CONVERTER, "fmt-convert", os.path.join(OUT, n), os.path.join(SCRATCH, n)],
                               capture_output=True, text=True)
            print("  sk8convert fmt-convert %s: %s" % (n, (r.stdout + r.stderr).strip().splitlines()[-1]))
            ok &= r.returncode == 0
        # the archive: unpack with the converter's own reader, then convert each member
        a = big.open_big(os.path.join(OUT, "offboard.big"))
        print("  offboard.big members:", a.names())
        r = subprocess.run([CONVERTER, "big-list", os.path.join(OUT, "offboard.big")], capture_output=True, text=True)
        print("  sk8convert big-list offboard.big: rc %d\n    %s" % (r.returncode, (r.stdout + r.stderr).strip().replace("\n", "\n    ")))
        ok &= r.returncode == 0
        # the first-run import path: a data tree holding audio/offboard.big through `convert` (the
        # container driver: every member converted + verified, archive rewritten little-endian);
        # its output is the PC file the port ships (data/out/audio/pc/offboard.big)
        import shutil
        tree, tout = os.path.join(SCRATCH, "tree"), os.path.join(SCRATCH, "tree_pc")
        for p in (tree, tout):
            shutil.rmtree(p, ignore_errors=True)
        os.makedirs(os.path.join(tree, "audio"))
        shutil.copy(os.path.join(OUT, "offboard.big"), os.path.join(tree, "audio"))
        r = subprocess.run([CONVERTER, "convert", tree, tout, "--quiet"], capture_output=True, text=True)
        lines = [x for x in (r.stdout + r.stderr).splitlines() if "failures" in x or "containers written" in x or x.strip().startswith("1 ")]
        print("  sk8convert convert <tree with audio/offboard.big>: rc %d\n    %s" % (r.returncode, "\n    ".join(x.strip() for x in lines)))
        ok &= r.returncode == 0 and any("failures: 0" in x for x in lines)
        pc = os.path.join(tout, "audio", "offboard.big")
        if os.path.exists(pc):
            os.makedirs(os.path.join(OUT, "pc"), exist_ok=True)
            shutil.copy(pc, os.path.join(OUT, "pc", "offboard.big"))
        r = subprocess.run([CONVERTER, "fmt-test", tree], capture_output=True, text=True)
        print("  sk8convert fmt-test <tree>: rc %d (aems / csi / splice members converted + verified)" % r.returncode)
        ok &= r.returncode == 0
    print("TEST", "OK" if ok else "FAILED")
    return ok


def main():
    cmd = sys.argv[1] if len(sys.argv) > 1 else "all"
    os.makedirs(OUT, exist_ok=True)
    sk83 = sk83_audio()
    if cmd in ("inventory", "all"):
        inventory(sk83, sk81_audio())
    if cmd in ("build", "all"):
        build(sk83, None)
    if cmd in ("test", "all"):
        sys.exit(0 if test(sk83) else 1)


if __name__ == "__main__":
    main()
