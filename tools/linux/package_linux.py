#!/usr/bin/env python3
"""Pack a Linux test build into a zip.

Usage: package_linux.py <build dir> <out.zip>

The zip holds sk8, sk8convert and libsk8xma.so at the top level (RUNPATH is $ORIGIN), plus
README_linux.txt and licenses/ (the third-party licence texts). No game data goes in. Before packing, the script checks every ELF:
  * no libstdc++/libgcc_s dependency (SK8_LINUX_STATIC_CXX=ON),
  * RUNPATH is $ORIGIN,
  * no GLIBC symbol version newer than --max-glibc (default 2.35 = Ubuntu 22.04).
"""
import argparse, os, re, stat, subprocess, sys, zipfile

FILES = ["sk8", "sk8convert", "libsk8xma.so"]

README = """Skate - native PC port (sk8pcport), Linux x86 (32-bit)

No game files are included: you need your own copy of Skate for Xbox 360 or PlayStation 3.
Source code and build instructions: https://github.com/5C8/sk8pcport
The decompiled Skate source the port is built on comes from zombiedestroyer29
(https://github.com/zombiedestroyer29). Not affiliated with or endorsed by Electronic Arts.

Needs a 32-bit (i386) userland: glibc 2.35 or newer, libvulkan1, a Vulkan driver, and
(for sound) PulseAudio or PipeWire with its 32-bit client library. On Debian/Ubuntu:
  sudo dpkg --add-architecture i386 && sudo apt update
  sudo apt install libc6:i386 libvulkan1:i386 mesa-vulkan-drivers:i386 libpulse0:i386 \\
                   libx11-6:i386 libxext6:i386 libwayland-client0:i386 libxkbcommon0:i386

Game data lives in ./data next to sk8 (keep this folder writable). When it is missing,
./sk8 opens a window that asks for your own Xbox 360 or PS3 copy of Skate and converts it.
Or convert by hand:  ./sk8convert convert <disc folder> data   (or start with --data <dir>)
Saves go to $XDG_DATA_HOME/Skate (default ~/.local/share/Skate), settings to
$XDG_CONFIG_HOME/Skate, caches to $XDG_CACHE_HOME/Skate.
"""

# Added when the build has mods compiled in (mods/mods.cmake writes generated/sk8mods_config.h).
README_MODS = """
Mods in this build: {mods}. Mods that use Skate 3 data need your Skate 3 for Xbox 360 (disc image or
game folder): the first-run window offers that step after the import; later: ./sk8 --skate3-data,
or ./sk8convert --skate3 <your Skate 3 .iso or folder>.
"""


HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.normpath(os.path.join(HERE, "..", ".."))


def dep_dir(build, name):
    d = os.path.join(build, "_deps", name)
    subs = [e for e in os.listdir(d) if os.path.isdir(os.path.join(d, e))] if os.path.isdir(d) else []
    return os.path.join(d, subs[0]) if len(subs) == 1 else d


def licenses(build):
    """(name in the zip, source file) of the licence texts of the third-party code in the binaries."""
    out = [
        ("SDL3-LICENSE.txt", os.path.join(dep_dir(build, "sdl3"), "LICENSE.txt")),
        ("volk-LICENSE.md", os.path.join(dep_dir(build, "volk"), "LICENSE.md")),
        ("VulkanMemoryAllocator-LICENSE.txt", os.path.join(dep_dir(build, "vulkan-memory-allocator"), "LICENSE.txt")),
        ("FFmpeg-COPYING.LGPLv2.1.txt", os.path.join(REPO, "port", "audio", "THIRD_PARTY", "COPYING.LGPLv2.1")),
        ("sk8xma-FFmpeg-NOTICE.md", os.path.join(REPO, "port", "audio", "THIRD_PARTY", "README.md")),
        ("rexglue-skate3-LICENSE.txt", os.path.join(REPO, "port", "rhi", "THIRD_PARTY", "rexglue-skate3-LICENSE.txt")),
        ("rexglue-xenia-input-LICENSE.txt", os.path.join(REPO, "port", "platform", "THIRD_PARTY", "LICENSE.rexglue-xenia.txt")),
        ("THIRD_PARTY.md", os.path.join(REPO, "THIRD_PARTY.md")),
    ]
    return [(n, p) for n, p in out if os.path.isfile(p)]


def build_mods(build):
    try:
        with open(os.path.join(build, "generated", "sk8mods_config.h")) as f:
            return re.findall(r"^#define SK8_MOD_([A-Z0-9_]+) 1$", f.read(), re.M)
    except OSError:
        return []


def elf_checks(path, max_glibc, readelf):
    out = subprocess.run([readelf, "-dW", "--version-info", path], capture_output=True, text=True, check=True).stdout
    problems = []
    needed = re.findall(r"\(NEEDED\)\s+Shared library: \[([^\]]+)\]", out)
    for lib in needed:
        if lib.startswith(("libstdc++", "libgcc_s")):
            problems.append(f"needs {lib}")
    runpath = re.findall(r"\((?:RUNPATH|RPATH)\)\s+Library (?:runpath|rpath): \[([^\]]+)\]", out)
    glibc_only = all(re.match(r"(libc|libm|libdl|libpthread|librt|ld-linux)\b", lib) for lib in needed)
    if runpath != ["$ORIGIN"] and not (glibc_only and not runpath):
        problems.append(f"runpath {runpath}")
    limit = tuple(int(x) for x in max_glibc.split("."))
    newest = (0,)
    for v in set(re.findall(r"GLIBC_([0-9.]+)", out)):
        t = tuple(int(x) for x in v.split("."))
        newest = max(newest, t)
        if t > limit:
            problems.append(f"uses GLIBC_{v}")
    return needed, ".".join(map(str, newest)), problems


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("build")
    ap.add_argument("out")
    ap.add_argument("--max-glibc", default="2.35")
    ap.add_argument("--readelf", default=os.environ.get("READELF", "llvm-readelf"))
    ap.add_argument("--strip", default=os.environ.get("OBJCOPY", ""),
                    help="llvm-objcopy: pack copies without debug info (--strip-debug; the symbol table stays)")
    a = ap.parse_args()

    bad = False
    for f in FILES:
        p = os.path.join(a.build, f)
        needed, newest, problems = elf_checks(p, a.max_glibc, a.readelf)
        print(f"{f}: GLIBC <= {newest}; needs {' '.join(needed)}")
        for pr in problems:
            print(f"  PROBLEM: {pr}")
            bad = True
    if bad:
        sys.exit(1)

    with zipfile.ZipFile(a.out, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for f in FILES:
            p = os.path.join(a.build, f)
            info = zipfile.ZipInfo.from_file(p, f)
            info.external_attr = (stat.S_IFREG | 0o755) << 16
            info.compress_type = zipfile.ZIP_DEFLATED
            if a.strip:
                tmp = a.out + "." + f + ".stripped"
                subprocess.run([a.strip, "--strip-debug", p, tmp], check=True)
                p = tmp
            with open(p, "rb") as src:
                z.writestr(info, src.read(), compresslevel=9)
            if a.strip:
                os.remove(p)
        info = zipfile.ZipInfo("README_linux.txt")
        info.external_attr = (stat.S_IFREG | 0o644) << 16
        mods = build_mods(a.build)
        text = README + (README_MODS.format(mods=", ".join(m.lower() for m in mods)) if mods else "")
        z.writestr(info, text, compress_type=zipfile.ZIP_DEFLATED)
        for name, src in licenses(a.build):
            info = zipfile.ZipInfo("licenses/" + name)
            info.external_attr = (stat.S_IFREG | 0o644) << 16
            with open(src, "rb") as f:
                z.writestr(info, f.read().replace(b"\r\n", b"\n"), compress_type=zipfile.ZIP_DEFLATED)
    print(f"wrote {a.out} ({os.path.getsize(a.out)} bytes)")


if __name__ == "__main__":
    main()
