#!/usr/bin/env python3
"""Convert a Skate (Skate 1) Xbox 360 skater save into a save the PC port loads.

The Xbox 360 game writes its saves in big-endian memory order and the PC build writes the same
layout little-endian (docs/DECISIONS.md: "Save data is little-endian on PC"), so the payload is
rewritten field by field.  The format (docs/saves_xbox_import.md has the details):

  file      RealmcCore::FileHeader (7 x u32: 'MC02', file size, user header size, user body
            size, CRC of the user header, CRC of the body, CRC of these first 24 bytes), then
            the user header, then the body (realmemcard_core: Crc32 / AppendCrc32)
  header    MemcardProfileHeader (36 bytes): vptr slot, mBinaryDataSize, mVersion, mDataVersion,
            mProfileName[10], pad[2], mHeroPath, mAntiHeroPath
  body      4 MB: DigitalSig (16 bytes, zero for profiles and never checked), then the chunk tree
            MEMCARD_ROOT -> one nested chunk per IMemcardSavable (the save version chunk first,
            then UNLOCKABLES, CAC, SKATER_PROFILE, STATISTICS), then zero fill
  chunk     u32 id, i32 size, bool nested + 3 pad bytes, data padded to 4 bytes
  data      int / float / bool chunks (4 bytes), u64 chunks (CAC part ids), strings and JPEGs
            (bytes, kept), and CACBackend::CACRecordData (a raw struct whose recipeData is a packed
            CharacterSchema byte stream in memory order)

Usage:
  python xbox_save_to_pc.py <input> [--out <saves dir>] [--name <skater name>] [--force]

<input> is any of
  - a Xenia content folder (or any folder under it) holding <XUID>\\45410813\\00000001\\ALIAS_*\\ALIAS_*
    and optionally Headers\\00000001\\ALIAS_*.header
  - the payload file itself (ALIAS_<name>, starts with "MC02"), with an optional .header next to it
  - an STFS package (magic "CON "/"LIVE"/"PIRS") exported from a console, Horizon or Velocity

Python 3 standard library only.
"""

import argparse
import datetime
import hashlib
import os
import shutil
import struct
import sys

TITLE_ID = 0x45410813               # Skate (NTSC/PAL)
MC02 = 0x4D433032
USER_HEADER_SIZE = 36
BODY_SIZE = 4 * 1024 * 1024
FILE_SIZE = 28 + USER_HEADER_SIZE + BODY_SIZE
PROFILE_VERSION = 2
SIG_BYTES = 16
CHUNK_HEADER = 12
PREFIX = "ALIAS_"


# ---- hashes and checksums ------------------------------------------------------------------------

def string_hash(text):
    """MemcardChunk::StringHash / LocalizerManager::StringHash: djb2 seeded with 0xFFFFFFFF."""
    h = 0xFFFFFFFF
    for c in text.encode("latin-1"):
        h = (h * 33 + c) & 0xFFFFFFFF
    return h


def _crc_table():
    table = []
    for i in range(256):
        c = i << 24
        for _ in range(8):
            c = ((c << 1) ^ 0x04C11DB7) & 0xFFFFFFFF if c & 0x80000000 else (c << 1) & 0xFFFFFFFF
        table.append(c)
    return table


_CRCTAB = _crc_table()


def crc32_mc(data):
    """realmemcard_core Crc32: the first four bytes (big-endian, inverted) seed the register."""
    if len(data) < 4:
        return 0
    r = ~int.from_bytes(data[:4], "big") & 0xFFFFFFFF
    tab = _CRCTAB
    for b in data[4:]:
        r = (((r << 8) & 0xFFFFFFFF) | b) ^ tab[r >> 24]
    return ~r & 0xFFFFFFFF


# ---- chunk ids the converter has to know ---------------------------------------------------------

SAVABLE_PROFILE = string_hash("SKATER_PROFILE")
SAVABLE_CAC = string_hash("CAC")
SAVABLE_STATS = string_hash("STATISTICS")
SAVABLE_UNLOCKS = string_hash("UNLOCKABLES")
ROOT_ID = string_hash("MEMCARD_ROOT")
SAVABLE_NAMES = {SAVABLE_PROFILE: "SKATER_PROFILE", SAVABLE_CAC: "CAC", SAVABLE_STATS: "STATISTICS",
                 SAVABLE_UNLOCKS: "UNLOCKABLES"}

# ProfileBackEnd: byte strings and the magazine cover JPEGs (copied as they are).
PROFILE_BYTES = {string_hash("ProfileBackEnd::" + n) for n in (
    "ProfileName", "ProfileNickName", "mInstalledSponsor", "mAdidasPromCodeGonz", "mAdidasPromCodePro",
    "mStartingLocation", "mSponsor", "PLIndexName", "FileName", "FileUserName", "CoverageMagBUFFER")}
PROFILE_NAME_ID = string_hash("ProfileBackEnd::ProfileName")
CAC_U64 = {string_hash("CACBackend::PartModel"), string_hash("CACBackend::PartTexture")}
CAC_RECORD = string_hash("CACBackend::CACRecordData")
CAC_THUMB = string_hash("CACBackend::Thumbnail")

CAC_RECORD_SIZE = 8272       # recipeData[8192], u32, bool+pad, float[11], float[2], 4 enums, int


class FormatError(Exception):
    pass


# ---- conversion ----------------------------------------------------------------------------------

class Converter:
    """Rewrites a save from one byte order to the other ('>' Xbox 360, '<' PC)."""

    def __init__(self, src, dst):
        self.src, self.dst = src, dst
        self.stats = {"chunks": 0, "nested": 0, "int4": 0, "u64": 0, "bytes": 0, "records": 0}
        self.profile_name_chunk = None      # offset of the ProfileName data in the body (for --name)

    def u32(self, b, o):
        return struct.unpack_from(self.src + "I", b, o)[0]

    def swap(self, src, out, o, fmt):
        out[o:o + struct.calcsize(fmt)] = struct.pack(self.dst + fmt, *struct.unpack_from(self.src + fmt, src, o))

    # MemcardProfileHeader
    def header(self, h):
        if len(h) != USER_HEADER_SIZE:
            raise FormatError("user header is %d bytes, expected %d" % (len(h), USER_HEADER_SIZE))
        out = bytearray(h)                 # vptr slot (never read) and name bytes stay
        self.swap(h, out, 4, "iiI")
        self.swap(h, out, 28, "ff")
        return out

    # The body: signature, chunk tree, zero fill.
    def body(self, b):
        out = bytearray(b)
        root = SIG_BYTES
        rid, rsize = struct.unpack_from(self.src + "Ii", b, root)
        if rid != ROOT_ID or not b[root + 8]:
            raise FormatError("no MEMCARD_ROOT chunk after the signature (id 0x%08X)" % rid)
        end = root + CHUNK_HEADER + rsize
        if end > len(b):
            raise FormatError("MEMCARD_ROOT runs past the body")
        self.chunks(b, out, root, end, depth=0, savable=None)
        return out, end

    def chunks(self, b, out, off, end, depth, savable):
        while off < end:
            if off + CHUNK_HEADER > end:
                raise FormatError("truncated chunk header at body+0x%X" % off)
            cid, size = struct.unpack_from(self.src + "Ii", b, off)
            nested = b[off + 8]
            if size < 0 or off + CHUNK_HEADER + size > end:
                raise FormatError("chunk 0x%08X at body+0x%X: size %d runs past its parent" % (cid, off, size))
            self.swap(b, out, off, "Ii")      # bytes 8..11 (bool + zero pad) stay
            self.stats["chunks"] += 1
            data = off + CHUNK_HEADER
            if nested:
                self.stats["nested"] += 1
                # depth 0: the root chunk; depth 1: one chunk per savable (the first one twice:
                # the save version chunk, then its data)
                sav = cid if depth == 1 else savable
                if depth == 1 and cid not in SAVABLE_NAMES:
                    raise FormatError("unknown savable chunk 0x%08X" % cid)
                self.chunks(b, out, data, data + size, depth + 1, sav)
            else:
                self.data(b, out, data, cid, size, savable)
            off = data + ((size + 3) & ~3)
        if off != end:
            raise FormatError("chunks overrun their parent at body+0x%X" % off)

    def data(self, b, out, o, cid, size, savable):
        if savable == SAVABLE_PROFILE and cid in PROFILE_BYTES:
            self.stats["bytes"] += 1
            if cid == PROFILE_NAME_ID:
                self.profile_name_chunk = (o, size)
            return
        if savable == SAVABLE_CAC:
            if cid == CAC_THUMB:
                self.stats["bytes"] += 1
                return
            if cid == CAC_RECORD:
                if size != CAC_RECORD_SIZE:
                    raise FormatError("CACRecordData is %d bytes, expected %d" % (size, CAC_RECORD_SIZE))
                self.cac_record(b, out, o)
                self.stats["records"] += 1
                return
            if cid in CAC_U64:
                if size != 8:
                    raise FormatError("CAC part id chunk of %d bytes" % size)
                self.swap(b, out, o, "Q")
                self.stats["u64"] += 1
                return
        if size != 4:
            raise FormatError("unknown %d-byte data chunk 0x%08X in savable %s" %
                              (size, cid, SAVABLE_NAMES.get(savable, "?")))
        self.swap(b, out, o, "I")
        self.stats["int4"] += 1

    # CACRecordData: recipe stream, then the fixed fields (pad bytes and the unused tail of
    # recipeData are kept as they are).
    def cac_record(self, b, out, o):
        recipe_size = self.u32(b, o + 8192)
        if recipe_size > 8192:
            raise FormatError("CAC recipe size %d" % recipe_size)
        if recipe_size:
            self.recipe(b, out, o, recipe_size)
        self.swap(b, out, o + 8192, "I")
        self.swap(b, out, o + 8200, "11f2f4ii")

    def recipe(self, b, out, base, size):
        """CharacterSchema::Pack (version 4) from be/recipes/characterschema.cpp."""
        pos = [base]
        end = base + size

        def need(n):
            if pos[0] + n > end:
                raise FormatError("CAC recipe stream ends early (at +%d)" % (pos[0] - base))

        def u32():
            need(4)
            v = self.u32(b, pos[0])
            self.swap(b, out, pos[0], "I")
            pos[0] += 4
            return v

        def u64():
            need(8)
            self.swap(b, out, pos[0], "Q")
            pos[0] += 8

        def u8():
            need(1)
            pos[0] += 1

        def string():
            n = u32()
            if n > 255:
                raise FormatError("CAC recipe string of %d bytes" % n)
            need(n)
            pos[0] += n

        version = u32()
        if version != 4:
            raise FormatError("CAC recipe version %d (expected 4)" % version)
        string()                    # schema name
        u32(); u32(); u32()         # category, memory category, clone type
        for _ in range(u32()):      # components
            string()
            for _ in range(u32()):  # models
                u64()
                for _ in range(u32()):      # lods
                    u8(); u64(); u64()
                    for _ in range(u32()):  # material instances
                        for _ in range(u32()):      # variants
                            u64()
                            for _ in range(u32()):  # shader params
                                string(); u64()
        packed = u32()
        if packed != pos[0] - 4 - base or pos[0] != end:
            raise FormatError("CAC recipe stream does not end where its size says")


# ---- the save file -------------------------------------------------------------------------------

def file_header(order, header, body):
    h = struct.pack(order + "6I", MC02, 28 + len(header) + len(body), len(header), len(body),
                    crc32_mc(header), crc32_mc(body))
    return h + struct.pack(order + "I", crc32_mc(h))


def detect_order(data):
    if data[:4] == b"MC02":
        return ">"
    if data[:4] == b"20CM":
        return "<"
    raise FormatError("not a Skate save payload (no MC02 header)")


def check_file(data, order, label):
    """Parses a save file and checks its sizes and CRCs; returns (header, body, warnings)."""
    if len(data) < 28:
        raise FormatError("%s: too short" % label)
    magic, fsize, hsize, bsize, hcrc, bcrc, fcrc = struct.unpack_from(order + "7I", data, 0)
    warnings = []
    if magic != MC02:
        raise FormatError("%s: bad magic" % label)
    if fsize != len(data) or 28 + hsize + bsize != len(data):
        raise FormatError("%s: sizes in the file header (%d, %d, %d) do not match the file (%d)" %
                          (label, fsize, hsize, bsize, len(data)))
    if (hsize, bsize) != (USER_HEADER_SIZE, BODY_SIZE):
        raise FormatError("%s: not a skater (ALIAS_) save: header %d / body %d bytes" % (label, hsize, bsize))
    header = data[28:28 + hsize]
    body = data[28 + hsize:]
    if crc32_mc(data[:24]) != fcrc:
        warnings.append("file header CRC does not match")
    if crc32_mc(header) != hcrc:
        warnings.append("user header CRC does not match")
    if crc32_mc(body) != bcrc:
        warnings.append("body CRC does not match")
    version, = struct.unpack_from(order + "i", header, 8)
    if version != PROFILE_VERSION:
        raise FormatError("%s: profile header version %d (the game loads %d)" % (label, version, PROFILE_VERSION))
    return header, body, warnings


def convert(data, dst_order, new_name=None):
    """Converts a save payload to dst_order; returns (bytes, info dict)."""
    src_order = detect_order(data)
    header, body, warnings = check_file(data, src_order, "input")
    conv = Converter(src_order, dst_order)
    out_header = conv.header(header)
    out_body, tree_end = conv.body(body)
    if any(body[tree_end:]):
        warnings.append("non-zero bytes after the chunk tree (kept)")
    if any(body[:SIG_BYTES]):
        warnings.append("non-zero digital signature (kept; the game does not check it)")
    old_name = header[16:26].split(b"\0")[0].decode("latin-1")
    if new_name is not None:
        enc = new_name.encode("latin-1")
        out_header[16:26] = enc + b"\0" * (10 - len(enc))
        if conv.profile_name_chunk:
            o, size = conv.profile_name_chunk
            out_body[o:o + size] = enc + b"\0" * (size - len(enc))
    result = file_header(dst_order, out_header, out_body) + bytes(out_header) + bytes(out_body)
    info = {"name": old_name, "warnings": warnings, "stats": conv.stats, "src": src_order}
    return result, info


# ---- input layouts -------------------------------------------------------------------------------

def read_xcontent_header(path):
    """Xenia's <file>.header (XCONTENT_DATA + title id): (display name, file name)."""
    try:
        h = open(path, "rb").read()
    except OSError:
        return None
    if len(h) < 0x132:
        return None
    display = h[8:0x108].decode("utf-16-be", "replace").split("\0")[0]
    fname = h[0x108:0x132].split(b"\0")[0].decode("latin-1", "replace")
    return display, fname


def is_payload(path):
    try:
        with open(path, "rb") as f:
            return f.read(4) in (b"MC02", b"20CM") and os.path.getsize(path) >= 28
    except OSError:
        return False


def find_in_folder(root):
    """Skater saves under a folder (Xenia content layout or anything with ALIAS_* payloads)."""
    found = []
    for dp, dn, fn in os.walk(root):
        dn.sort()
        for f in sorted(fn):
            p = os.path.join(dp, f)
            if f.upper().startswith(PREFIX) and not f.lower().endswith(".header") and is_payload(p):
                found.append(p)
    return found


def header_for_payload(payload):
    """The Xenia .header of a payload: <..>\\<title>\\00000001\\<name>\\<name> ->
    <..>\\<title>\\Headers\\00000001\\<name>.header, or <payload>.header next to it."""
    name = os.path.basename(payload)
    cands = [payload + ".header", os.path.join(os.path.dirname(payload), name + ".header")]
    d1 = os.path.dirname(payload)                  # ...\00000001\ALIAS_SY
    d2 = os.path.dirname(d1)                       # ...\00000001
    d3 = os.path.dirname(d2)                       # ...\45410813
    cands.append(os.path.join(d3, "Headers", os.path.basename(d2), name + ".header"))
    for c in cands:
        if os.path.isfile(c):
            return c
    return None


class Stfs:
    """Read-only STFS (CON/LIVE/PIRS) package reader; block addresses are checked against the
    package's SHA-1 hash tables."""

    def __init__(self, data):
        self.d = data
        if data[:4] not in (b"CON ", b"LIVE", b"PIRS"):
            raise FormatError("not an STFS package")
        self.header_size = struct.unpack_from(">I", data, 0x340)[0]
        vd = 0x379                         # STFS volume descriptor
        if data[vd] != 0x24:
            raise FormatError("not an STFS volume (descriptor size %d)" % data[vd])
        sep = data[vd + 2]
        self.ft_blocks = struct.unpack_from("<H", data, vd + 3)[0]
        self.ft_start = int.from_bytes(data[vd + 5:vd + 8], "little")
        self.total_blocks = struct.unpack_from(">I", data, vd + 28)[0]
        self.base = (self.header_size + 0xFFF) & ~0xFFF
        self.display = data[0x411:0x411 + 0x80].decode("utf-16-be", "replace").split("\0")[0]
        self.title_id = struct.unpack_from(">I", data, 0x360)[0]
        # Hash tables: one copy per table (read-only packages, block separation bit 0 set) or two.
        # The file table's first block has to pass its hash check under the layout chosen.
        for shift in ((0, 1) if sep & 1 else (1, 0)):
            self.shift = shift
            try:
                self.block(self.ft_start)
                break
            except FormatError:
                continue
        else:
            raise FormatError("STFS file table fails its hash check (unsupported package layout)")

    def block_number(self, b):
        s = self.shift
        n = b + (((b + 0xAA) // 0xAA) << s)
        if b >= 0xAA:
            n += ((b + 0x70E4) // 0x70E4) << s
            if b >= 0x70E4:
                n += ((b + 0x4AF768) // 0x4AF768) << s
        return n

    def block_offset(self, b):
        return self.base + (self.block_number(b) << 12)

    def hash_entry(self, b):
        """(sha1, next block) of a data block from its level-0 hash table."""
        group = b // 0xAA
        first = group * 0xAA
        # the level-0 table sits right before the group's first data block (after any upper-level
        # tables that precede it)
        tbl = self.base + ((self.block_number(first) - (1 << self.shift)) << 12)
        # writable packages keep two copies of each table; the active one is chosen by the upper
        # level; try both
        entries = []
        for copy in range(1 << self.shift):
            e = tbl + copy * 0x1000 + (b % 0xAA) * 0x18
            entries.append((self.d[e:e + 20], int.from_bytes(self.d[e + 21:e + 24], "big")))
        return entries

    def block(self, b, verify=True):
        o = self.block_offset(b)
        data = self.d[o:o + 0x1000]
        nxt = None
        if verify:
            sha = hashlib.sha1(data).digest()
            for h, n in self.hash_entry(b):
                if h == sha:
                    nxt = n
                    break
            else:
                raise FormatError("STFS block %d fails its hash check (unsupported layout?)" % b)
        return data, nxt

    def files(self):
        out = []
        b = self.ft_start
        for _ in range(self.ft_blocks):
            data, nxt = self.block(b)
            for i in range(0x40):
                e = data[i * 0x40:(i + 1) * 0x40]
                flags = e[0x28]
                if not e[0]:
                    continue
                name = e[:flags & 0x3F].decode("latin-1", "replace")
                blocks = int.from_bytes(e[0x29:0x2C], "little")
                start = int.from_bytes(e[0x2F:0x32], "little")
                size = struct.unpack_from(">I", e, 0x34)[0]
                out.append({"name": name, "dir": bool(flags & 0x80), "contig": bool(flags & 0x40),
                            "blocks": blocks, "start": start, "size": size,
                            "parent": struct.unpack_from(">h", e, 0x32)[0]})
            b = nxt
        return out

    def extract(self, f):
        chunks = []
        b = f["start"]
        left = f["size"]
        for _ in range(f["blocks"]):
            data, nxt = self.block(b)
            chunks.append(data[:min(left, 0x1000)])
            left -= 0x1000
            b = nxt if not f["contig"] else b + 1
            if left <= 0:
                break
        return b"".join(chunks)


def load_input(path):
    """Returns a list of (payload bytes, file name, display name or None, source description)."""
    if os.path.isdir(path):
        payloads = find_in_folder(path)
        if not payloads:
            raise FormatError("no ALIAS_* save payload under %s" % path)
        out = []
        for p in payloads:
            meta = read_xcontent_header(header_for_payload(p) or "")
            out.append((open(p, "rb").read(), os.path.basename(p), meta[0] if meta else None, p))
        return out
    with open(path, "rb") as f:
        magic = f.read(4)
    if magic in (b"MC02", b"20CM"):
        meta = read_xcontent_header(header_for_payload(path) or "")
        base = os.path.basename(path)
        if base.lower().endswith(".sav"):
            base = base[:-4]
        return [(open(path, "rb").read(), base, meta[0] if meta else None, path)]
    if magic in (b"CON ", b"LIVE", b"PIRS"):
        pkg = Stfs(open(path, "rb").read())
        if pkg.title_id != TITLE_ID:
            print("warning: package title id %08X is not Skate's (%08X)" % (pkg.title_id, TITLE_ID))
        out = []
        for f in pkg.files():
            if not f["dir"] and f["name"].upper().startswith(PREFIX):
                out.append((pkg.extract(f), f["name"], pkg.display or None, "%s:%s" % (path, f["name"])))
        if not out:
            raise FormatError("the package holds no ALIAS_* file")
        return out
    raise FormatError("%s: not a save payload, content folder or STFS package" % path)


# ---- output --------------------------------------------------------------------------------------

def default_saves_dir():
    """The PC port's saves folder (port/platform/saves_paths.cpp)."""
    if os.name == "nt":
        docs = None
        try:
            import ctypes
            from ctypes import wintypes

            class GUID(ctypes.Structure):
                _fields_ = [("a", wintypes.DWORD), ("b", wintypes.WORD), ("c", wintypes.WORD),
                            ("d", ctypes.c_ubyte * 8)]
            fid = GUID(0xFDD39AD0, 0x238F, 0x46AF, (ctypes.c_ubyte * 8)(0xAD, 0xB4, 0x6C, 0x85, 0x48, 0x03, 0x69, 0xC7))
            p = ctypes.c_wchar_p()
            if ctypes.windll.shell32.SHGetKnownFolderPath(ctypes.byref(fid), 0, None, ctypes.byref(p)) == 0:
                docs = p.value
                ctypes.windll.ole32.CoTaskMemFree(p)
        except Exception:
            docs = None
        if not docs:
            docs = os.path.join(os.path.expanduser("~"), "Documents")
        return os.path.join(docs, "My Games", "Skate", "Saves")
    xdg = os.environ.get("XDG_DATA_HOME")
    if xdg:
        return os.path.join(xdg, "Skate", "Saves")
    return os.path.join(os.path.expanduser("~"), ".local", "share", "Skate", "Saves")


LOCAL_XUID = 0xE000000000000001    # port/platform/xonline.cpp kLocalPlayerXuid
CONTENT_FLAGS = 0x00000010         # what the game's XContentCreate leaves in a skater .info


def info_text(file_name, display):
    display = "".join(" " if ord(c) < 0x20 else c for c in display)
    now = datetime.datetime.now(datetime.timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ")
    return ("; Skate save: what the game calls %s.sav and who made it. Keep it next to that file.\r\n"
            "[Save]\r\nDisplayName=%s\r\nFileName=%s\r\nType=SavedGame\r\nFlags=0x%08X\r\n"
            "Creator=%016X\r\nCreated=%s\r\n" % (file_name, display, file_name, CONTENT_FLAGS, LOCAL_XUID, now))


def valid_name(name):
    return 1 <= len(name) <= 9 and all(c.isalnum() and ord(c) < 128 or c in " _-" for c in name) \
        and name[0] not in " ." and name[-1] not in " ."


def main(argv=None):
    ap = argparse.ArgumentParser(description="Convert a Skate Xbox 360 skater save (ALIAS_<name>) into a PC port save.")
    ap.add_argument("input", help="Xenia content folder, save payload file (ALIAS_*), or STFS (CON) package")
    ap.add_argument("--out", help="saves folder to write into (default: the PC port's saves folder)")
    ap.add_argument("--name", help="give the skater a new name (1-9 letters/digits); default: keep it")
    ap.add_argument("--force", action="store_true", help="replace an existing save of that name (backed up first)")
    ap.add_argument("--to-xbox", action="store_true", help=argparse.SUPPRESS)   # reverse direction (tests)
    args = ap.parse_args(argv)

    if args.name is not None and not valid_name(args.name):
        print("error: --name must be 1-9 letters, digits, spaces, '_' or '-'")
        return 2
    try:
        saves = load_input(args.input)
    except (OSError, FormatError) as e:
        print("error: %s" % e)
        return 1
    if args.name is not None and len(saves) != 1:
        print("error: --name needs an input with exactly one skater save (found %d)" % len(saves))
        return 2

    out_dir = args.out or default_saves_dir()
    os.makedirs(out_dir, exist_ok=True)
    rc = 0
    for payload, fname, display, source in saves:
        try:
            if args.to_xbox:
                data, info = convert(payload, ">", args.name)
            else:
                if detect_order(payload) != ">":
                    raise FormatError("already a PC (little-endian) save")
                data, info = convert(payload, "<", args.name)
        except FormatError as e:
            print("error: %s: %s" % (source, e))
            rc = 1
            continue
        name = args.name if args.name is not None else info["name"]
        if args.name is not None or not fname.upper().startswith(PREFIX):
            fname = PREFIX + name
        if args.name is not None or not display:
            display = "%s - skater" % name
        sav = os.path.join(out_dir, fname if args.to_xbox else fname + ".sav")
        inf = os.path.join(out_dir, fname + ".info")
        print("%s\n  skater %r, display name %r" % (source, info["name"], display))
        for w in info["warnings"]:
            print("  warning: %s" % w)
        s = info["stats"]
        print("  %d chunks (%d nested): %d 4-byte values, %d 64-bit part ids, %d byte strings/JPEGs, %d CAC record(s)" %
              (s["chunks"], s["nested"], s["int4"], s["u64"], s["bytes"], s["records"]))
        existing = [p for p in (sav, inf) if os.path.exists(p)]
        if existing and not args.force:
            print("  error: %s already exists (use --force to replace it; it is backed up first)" % existing[0])
            rc = 1
            continue
        if existing:
            stamp = datetime.datetime.now().strftime("%Y%m%d-%H%M%S")
            bdir = os.path.join(out_dir, "xbox_import_backup", stamp)
            os.makedirs(bdir, exist_ok=True)
            for p in existing:
                shutil.copy2(p, os.path.join(bdir, os.path.basename(p)))
            print("  backed up the existing save to %s" % bdir)
        outputs = [(sav, data)]
        if not args.to_xbox:
            outputs.append((inf, info_text(fname, display).encode("utf-8")))
        for path, blob in outputs:
            tmp = path + ".tmp"
            with open(tmp, "wb") as f:
                f.write(blob)
            os.replace(tmp, path)
        print("  wrote %s" % sav)
        if not args.to_xbox:
            print("  wrote %s" % inf)
    return rc


if __name__ == "__main__":
    sys.exit(main())
