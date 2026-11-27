"""Independent check of the converter's texture output (renderengine lane).

  python tests/re_compare.py <sample dir from `sk8re sample`> [--sheet <png>] [--toolkit <SkateToolkit dir>]

Every sample NNNN has: .pctex = the converted PC renderengine::Texture (Rw4Texture, 28 bytes),
.pcdata = its raw texture data object (no header), .xtex / .xpix = the Xbox texture header and
pixel block it was made from. Checks:
  1. metadata: the Rw4Texture fields agree with the Xbox header, and the data size equals the
     ABI rule (tightly packed levels, per cube face all mips) computed here from the fields alone;
  2. bytes: SkateToolkit's Xbox 360 untiler (skate_toolkit/formats/texture.py, written for the
     modding tool, not shared with the converter) gives the same level bytes;
  3. pixels: a decoder written here (BC1/BC2/BC3, L8, A8R8G8B8, A8L8) reads the raw data using
     only the Rw4Texture metadata; level 0 must agree with the toolkit's own decode;
  4. mips: every level of every face looks like the box-downsampled level 0.
A contact sheet of 64 decoded textures is written for a visual check. No Pillow DDS reader is
involved (there is no DDS any more); Pillow only writes the PNG.
"""
import argparse
import os
import struct
import sys

import numpy as np
from PIL import Image

# PC D3DFORMAT -> (block dim, bytes per block, name)
D3D = {0x31545844: (4, 8, "DXT1"), 0x33545844: (4, 16, "DXT3"), 0x35545844: (4, 16, "DXT5"),
       21: (1, 4, "A8R8G8B8"), 22: (1, 4, "X8R8G8B8"), 50: (1, 1, "L8"), 51: (1, 2, "A8L8"), 28: (1, 1, "A8")}
TYPE_2D, TYPE_CUBE, TYPE_VOLUME = 0, 1, 2


def read_pctex(b):
    assert len(b) == 28, "Rw4Texture is 28 bytes"
    data, tex, res, pool, u0, u1, fmt, w, h, d, mips, typ, flags = struct.unpack("<IIIHBBIHHBBBB", b)
    return dict(data=data, texture=tex, reserved=res, pool=pool, usage=(u0, u1), format=fmt, w=w, h=h, depth=d,
                mips=mips, type=typ, flags=flags)


def level_size(fmt, w, h, d, mip):
    bd, bpb, _ = D3D[fmt]
    w, h, d = max(1, w >> mip), max(1, h >> mip), max(1, d >> mip)
    return ((w + bd - 1) // bd) * ((h + bd - 1) // bd) * bpb * d


def split_levels(t, data):
    """[[level bytes] per face] following the ABI order, from the metadata alone."""
    faces = 6 if t["type"] == TYPE_CUBE else 1
    depth = t["depth"] if t["type"] == TYPE_VOLUME else 1
    out, pos = [], 0
    for _ in range(faces):
        lv = []
        for m in range(t["mips"]):
            n = level_size(t["format"], t["w"], t["h"], depth, m)
            lv.append(data[pos:pos + n])
            pos += n
        out.append(lv)
    return out, pos


# ---- own decoders (written for this test)

def _rgb565(c):
    r = (c >> 11) & 31
    g = (c >> 5) & 63
    b = c & 31
    return np.stack([(r << 3) | (r >> 2), (g << 2) | (g >> 4), (b << 3) | (b >> 2)], -1).astype(np.int32)


def _color_blocks(blk, force4):
    c0 = blk[:, 0].astype(np.int32) | (blk[:, 1].astype(np.int32) << 8)
    c1 = blk[:, 2].astype(np.int32) | (blk[:, 3].astype(np.int32) << 8)
    p0, p1 = _rgb565(c0), _rgb565(c1)
    four = force4 | (c0 > c1)
    pal = np.empty((len(blk), 4, 4), np.int32)
    pal[:, 0, :3], pal[:, 1, :3] = p0, p1
    pal[:, 2, :3] = np.where(four[:, None], (2 * p0 + p1 + 1) // 3, (p0 + p1) // 2)
    pal[:, 3, :3] = np.where(four[:, None], (p0 + 2 * p1 + 1) // 3, 0)
    pal[:, :, 3] = 255
    pal[:, 3, 3] = np.where(four, 255, 0)
    bits = blk[:, 4:8].astype(np.uint32)
    word = bits[:, 0] | (bits[:, 1] << 8) | (bits[:, 2] << 16) | (bits[:, 3] << 24)
    idx = np.stack([(word >> (2 * i)) & 3 for i in range(16)], 1)
    return np.take_along_axis(pal, idx[:, :, None].astype(np.int64), 1)        # (n, 16, 4)


def _alpha_dxt5(blk):
    a0, a1 = blk[:, 0].astype(np.int32), blk[:, 1].astype(np.int32)
    pal = np.zeros((len(blk), 8), np.int32)
    pal[:, 0], pal[:, 1] = a0, a1
    big = a0 > a1
    for k in range(1, 7):
        pal[:, 1 + k] = np.where(big, ((7 - k) * a0 + k * a1 + 3) // 7, 0)
    for k in range(1, 5):
        pal[:, 1 + k] = np.where(big, pal[:, 1 + k], ((5 - k) * a0 + k * a1 + 2) // 5)
    pal[:, 6] = np.where(big, pal[:, 6], 0)
    pal[:, 7] = np.where(big, pal[:, 7], 255)
    word = np.zeros(len(blk), np.uint64)
    for k in range(6):
        word |= blk[:, 2 + k].astype(np.uint64) << np.uint64(8 * k)
    idx = np.stack([(word >> np.uint64(3 * i)) & np.uint64(7) for i in range(16)], 1).astype(np.int64)
    return np.take_along_axis(pal, idx, 1)


def decode(fmt, raw, w, h):
    bd, bpb, name = D3D[fmt]
    a = np.frombuffer(raw, np.uint8)
    if bd == 1:
        if name == "L8":
            l = a[:w * h].reshape(h, w)
            return np.stack([l, l, l, np.full_like(l, 255)], -1)
        if name == "A8L8":
            p = a[:w * h * 2].reshape(h, w, 2)
            return np.stack([p[..., 0], p[..., 0], p[..., 0], p[..., 1]], -1)
        if name == "A8":
            l = a[:w * h].reshape(h, w)
            z = np.zeros_like(l)
            return np.stack([z, z, z, l], -1)
        p = a[:w * h * 4].reshape(h, w, 4)[..., [2, 1, 0, 3]].copy()          # B,G,R,A bytes
        if name == "X8R8G8B8":
            p[..., 3] = 255
        return p
    bw, bh = max(1, (w + 3) // 4), max(1, (h + 3) // 4)
    blk = a[:bw * bh * bpb].reshape(-1, bpb)
    if name == "DXT1":
        px = _color_blocks(blk, np.zeros(len(blk), bool))
    else:
        px = _color_blocks(blk[:, 8:], np.ones(len(blk), bool))
        if name == "DXT5":
            px[:, :, 3] = _alpha_dxt5(blk[:, :8])
        else:
            ab = blk[:, :8].astype(np.int32)
            px[:, :, 3] = np.stack([((ab[:, i // 2] >> (4 * (i % 2))) & 15) * 17 for i in range(16)], 1)
    img = px.reshape(bh, bw, 4, 4, 4).transpose(0, 2, 1, 3, 4).reshape(bh * 4, bw * 4, 4)
    return img[:h, :w].astype(np.uint8)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("dir")
    ap.add_argument("--sheet")
    ap.add_argument("--toolkit", default=os.path.join(os.path.dirname(__file__), "..", "..", "..", "..", "SkateToolkit"))
    args = ap.parse_args()
    sys.path.insert(0, os.path.abspath(args.toolkit))
    from skate_toolkit.formats import texture as tk  # noqa: E402

    rows = [l.rstrip("\n").split("\t") for l in open(os.path.join(args.dir, "manifest.tsv"), encoding="utf-8")][1:]
    st = dict(n=0, meta_ok=0, bytes_cmp=0, bytes_eq=0, pix_cmp=0, pix_ok=0, mip_cmp=0, mip_ok=0, mip_worst=0.0, fails=[])
    per_fmt = {}
    thumbs = []
    for row in rows:
        if row[0] == "FAIL":
            st["fails"].append("converter failed: " + "\t".join(row))
            continue
        idx, cls, path, obj, desc = row
        stem = os.path.join(args.dir, idx)
        t = read_pctex(open(stem + ".pctex", "rb").read())
        data = open(stem + ".pcdata", "rb").read()
        xtex = open(stem + ".xtex", "rb").read()
        xpix = open(stem + ".xpix", "rb").read()
        st["n"] += 1
        x = tk.Texture()
        x.platform = "x360"
        tk._x360_info(x, tk._x360_fetch(xtex))
        key = "%s %s" % (D3D.get(t["format"], (0, 0, hex(t["format"])))[2], {0: "2D", 1: "cube", 2: "volume"}.get(t["type"], "?"))
        pf = per_fmt.setdefault(key, [0, 0, 0, 0])
        pf[0] += 1

        # 1. metadata
        levels, size = split_levels(t, data) if t["format"] in D3D else (None, -1)
        want_type = TYPE_CUBE if x.dimension == 3 else TYPE_VOLUME if x.dimension == 2 else TYPE_2D
        ok = (t["texture"] == 0 and t["reserved"] == 0 and t["pool"] == 1 and t["usage"] == (0, 0) and t["flags"] == 0 and
              t["data"] == x.base_index and t["w"] == x.width and t["h"] == x.height and t["mips"] == x.levels and
              t["type"] == want_type and t["depth"] == (x.depth if want_type == TYPE_VOLUME else 1) and size == len(data))
        if ok:
            st["meta_ok"] += 1
        else:
            st["fails"].append("%s metadata / size mismatch: %s, data %d bytes, rule %d (%s)" % (idx, t, len(data), size, desc))
            continue

        # 2. bytes against the toolkit untiler (it has no volume support)
        tk_levels = None
        if x.fmt is not None and x.depth == 1:
            st["bytes_cmp"] += 1
            tk_levels = tk._x360_levels(x, xpix)
            ref = b"".join(b"".join(f) for f in tk_levels)
            if ref == data:
                st["bytes_eq"] += 1
                pf[1] += 1
            else:
                where = "?"
                for fi, (a, b) in enumerate(zip(tk_levels, levels)):
                    for li, (la, lb) in enumerate(zip(a, b)):
                        if la != lb:
                            where = "face %d level %d" % (fi, li)
                            break
                    if where != "?":
                        break
                st["fails"].append("%s bytes differ from SkateToolkit at %s (%s)" % (idx, where, desc))

        # 3. own decode of level 0 vs the toolkit's decode of its own level 0
        if t["type"] == TYPE_VOLUME:
            img = decode(t["format"], levels[0][0][:level_size(t["format"], t["w"], t["h"], 1, 0)], t["w"], t["h"])
        else:
            img = decode(t["format"], levels[0][0], t["w"], t["h"])
        if tk_levels is not None:
            st["pix_cmp"] += 1
            ref = tk.decode_rgba(x.fmt, tk_levels[0][0], x.width, x.height).astype(np.int32)
            d = np.abs(img.astype(np.int32) - ref)
            mx = int(d.max())
            pf[3] = max(pf[3], mx)
            if mx <= 8:
                st["pix_ok"] += 1
                pf[2] += 1
            else:
                st["fails"].append("%s own decode differs from the toolkit decode by up to %d (%s)" % (idx, mx, desc))

        # 4. mips look like the downsampled level 0
        if t["type"] != TYPE_VOLUME and t["mips"] > 1:
            worst = 0.0
            for f in levels:
                l0 = decode(t["format"], f[0], t["w"], t["h"]).astype(np.float64)[..., :3]
                for m in range(1, t["mips"]):
                    w, h = max(1, t["w"] >> m), max(1, t["h"] >> m)
                    if w < 4 or h < 4:
                        continue
                    px = decode(t["format"], f[m], w, h).astype(np.float64)[..., :3]
                    ref = l0.reshape(h, t["h"] // h, w, t["w"] // w, 3).mean((1, 3))
                    worst = max(worst, float(np.abs(ref - px).mean()))
            st["mip_cmp"] += 1
            st["mip_worst"] = max(st["mip_worst"], worst)
            if worst <= 24:
                st["mip_ok"] += 1
            else:
                st["fails"].append("%s a mip level does not look like the downsampled level 0 (mean abs %.1f; %s)" % (idx, worst, desc))
        thumbs.append((idx, cls, img))

    print("re_compare: %d samples (raw texture data read with the Rw4Texture metadata only)" % st["n"])
    print("  Rw4Texture fields agree with the Xbox header, data size = ABI rule: %d / %d" % (st["meta_ok"], st["n"]))
    print("  data == SkateToolkit untile, byte for byte: %d / %d compared" % (st["bytes_eq"], st["bytes_cmp"]))
    print("  level 0, own decoder == SkateToolkit decode (max channel diff <= 8): %d / %d compared" % (st["pix_ok"], st["pix_cmp"]))
    print("  mip chains close to the box-downsampled level 0 (mean abs <= 24): %d / %d, worst %.1f" % (st["mip_ok"], st["mip_cmp"], st["mip_worst"]))
    print("  per format: samples, bytes equal, pixels ok, max channel difference")
    for k, v in sorted(per_fmt.items()):
        print("    %-16s %4d %4d %4d %4d" % (k, v[0], v[1], v[2], v[3]))
    print("failures: %d" % len(st["fails"]))
    for f in st["fails"][:40]:
        print("  " + f)

    if args.sheet:
        seen, pick = set(), []
        for th in thumbs:
            if th[1] not in seen:
                seen.add(th[1])
                pick.append(th)
        rest = [th for th in thumbs if th not in pick]
        step = max(1, len(rest) // max(1, 64 - len(pick)))
        pick = (pick + rest[::step])[:64]
        cell = 128
        sheet = Image.new("RGB", (8 * cell, ((len(pick) + 7) // 8) * cell), (40, 40, 40))
        for i, (idx, cls, img) in enumerate(pick):
            im = Image.fromarray(img, "RGBA")
            k = (cell - 4) / max(im.size)
            im = im.resize((max(1, round(im.size[0] * k)), max(1, round(im.size[1] * k))), Image.NEAREST if k > 1 else Image.LANCZOS)
            bg = Image.new("RGB", im.size, (96, 96, 96))
            alpha = np.asarray(im)[..., 3]
            if alpha.min() < 255 and alpha.max() > 0:
                bg.paste(im, mask=im.split()[3])
            else:
                bg.paste(im.convert("RGB"))
            sheet.paste(bg, ((i % 8) * cell + 2, (i // 8) * cell + 2))
        sheet.save(args.sheet)
        print("contact sheet: %s (%d textures)" % (args.sheet, len(pick)))
    return 1 if st["fails"] else 0


if __name__ == "__main__":
    sys.exit(main())
