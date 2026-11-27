#!/usr/bin/env python3
"""Extract the game's title image from an Xbox 360 XEX and build sk8pc's Windows icon.

    python tools/extract_xex_icon.py <default.xex> [--out port/sk8pc/res] [--rexglue <rexglue.exe>]
    python tools/extract_xex_icon.py --image <dumped image .bin> --base 0x82000000 --xex <default.xex>

The XEX's resource directory (optional header 0x000002FF) names one resource per title: an
XDBF ("Xbox dashboard") blob, at a virtual address inside the decrypted / decompressed image.
XDBF namespace 2 holds PNG images; id 0x8000 is the title image (the dashboard tile, 64x64),
ids 1..N are the achievement pictures. The image is decrypted / decompressed with ReXGlue's
`rexglue dump-xex` (default: ../win-amd64/bin/rexglue.exe next to this repo).

Writes  sk8_title.png  (the title image as stored, byte for byte)
        sk8pc.ico      16 / 24 / 32 / 48 / 64 / 256 px (Lanczos; 64 is the source size, so 256
                       is an upscale: the XDBF has no larger title image)
"""
import argparse
import io
import os
import struct
import subprocess
import sys
import tempfile

XDBF_TITLE_IMAGE_ID = 0x8000
ICO_SIZES = (16, 24, 32, 48, 64, 256)


def xex_resources(xex):
    if xex[:4] != b'XEX2':
        raise SystemExit('not an XEX2 file')
    count = struct.unpack('>I', xex[20:24])[0]
    for i in range(count):
        key, val = struct.unpack('>II', xex[24 + 8 * i:32 + 8 * i])
        if key == 0x2FF:
            size = struct.unpack('>I', xex[val:val + 4])[0]
            out = []
            for o in range(val + 4, val + size, 16):
                name = xex[o:o + 8].rstrip(b'\0').decode('ascii', 'replace')
                addr, length = struct.unpack('>II', xex[o + 8:o + 16])
                out.append((name, addr, length))
            return out
    raise SystemExit('XEX has no resource directory (0x2FF)')


def xdbf_entries(blob):
    magic, _ver, tcount, tused, fcount, _fused = struct.unpack('>4sIIIII', blob[:24])
    if magic != b'XDBF':
        return None
    data = 24 + tcount * 18 + fcount * 8
    out = {}
    for i in range(tused):
        ns, eid, off, length = struct.unpack('>HQII', blob[24 + i * 18:42 + i * 18])
        out[(ns, eid)] = blob[data + off:data + off + length]
    return out


def dump_image(xex_path, rexglue):
    tmp = tempfile.mkdtemp(prefix='xexicon_')
    subprocess.run([rexglue, 'dump-xex', xex_path, tmp], check=True, stdout=subprocess.DEVNULL)
    for name in os.listdir(tmp):
        if name.endswith('.bin'):
            # <stem>_<base hex>_<size hex>.bin
            base = int(name[:-4].split('_')[-2], 16)
            with open(os.path.join(tmp, name), 'rb') as f:
                return f.read(), base
    raise SystemExit('rexglue dump-xex wrote no image')


def main():
    here = os.path.dirname(os.path.abspath(__file__))
    ap = argparse.ArgumentParser()
    ap.add_argument('xex', nargs='?')
    ap.add_argument('--xex', dest='xex_opt')
    ap.add_argument('--image', help='already dumped image (skips rexglue)')
    ap.add_argument('--base', default='0x82000000', help='load address of --image')
    ap.add_argument('--rexglue', default=os.path.join(here, '..', '..', 'win-amd64', 'bin', 'rexglue.exe'))
    ap.add_argument('--out', default=os.path.join(here, '..', 'port', 'sk8pc', 'res'))
    a = ap.parse_args()
    xex_path = a.xex or a.xex_opt
    if not xex_path:
        ap.error('xex path required')
    with open(xex_path, 'rb') as f:
        xex = f.read()
    if a.image:
        with open(a.image, 'rb') as f:
            image = f.read()
        base = int(a.base, 0)
    else:
        image, base = dump_image(xex_path, a.rexglue)

    png = None
    for name, addr, length in xex_resources(xex):
        entries = xdbf_entries(image[addr - base:addr - base + length])
        if entries and (2, XDBF_TITLE_IMAGE_ID) in entries:
            png = entries[(2, XDBF_TITLE_IMAGE_ID)]
            print(f'resource {name}: XDBF at 0x{addr:08X}, title image {len(png)} bytes')
            break
    if png is None or png[:8] != b'\x89PNG\r\n\x1a\n':
        raise SystemExit('no XDBF title image (namespace 2, id 0x8000) found')

    from PIL import Image  # Pillow
    os.makedirs(a.out, exist_ok=True)
    with open(os.path.join(a.out, 'sk8_title.png'), 'wb') as f:
        f.write(png)
    src = Image.open(io.BytesIO(png)).convert('RGBA')
    print(f'title image {src.size[0]}x{src.size[1]}')
    frames = [src if src.size == (s, s) else src.resize((s, s), Image.LANCZOS) for s in ICO_SIZES]
    frames[-1].save(os.path.join(a.out, 'sk8pc.ico'), format='ICO',
                    sizes=[(s, s) for s in ICO_SIZES], append_images=frames[:-1])
    print('wrote', os.path.normpath(a.out))


if __name__ == '__main__':
    sys.exit(main())
