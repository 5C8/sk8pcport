#!/usr/bin/env python3
"""GPU check of the PC post-FX programs against the Xbox microcode (postfx_verify.py --gpu).

The PC programs as built (port/shaders/out/postfx/*.rwsh: prep_shader.py, dxc, the RWSH container) run on the GPU
through the renderengine PC core (harness: port/renderengine_pc/test/re_postfx_verify.cpp, target re_postfx_verify);
the microcode interpreter of postfx_verify.py runs the Xbox program on the same inputs:

  * textures in the formats and PC byte layouts the game binds, at their console sizes: scene / bloom / DOF targets
    A8R8G8B8 (PC bytes B, G, R, A; tfetch xyzw = R, G, B, A), the depth / stencil alias as the Xbox colour bytes the PC
    builds (final_pass.hlsl DEPTHBYTES_PS: x = depth mid byte, y = low, z = stencil, w = high), the variance target
    G16R16 (tfetch = R, G, 1, 1), the colour cube 32x32x32 A8R8G8B8 volume, the 64x64 A8R8G8B8 noise;
  * point sampling, clamp addressing (filtering is the sampler state's business, checked separately);
  * every CTAB float constant random in a range plausible for its name (PostProcessor.cpp SetParameters & co.),
    including the zero cases the game produces (posterize steps 0, effect switches 0 / 1);
  * Xenos multiply rule in the interpreter: 0 * anything = 0 (also inf / NaN), as xenia emulates it.

Both outputs are compared after the unorm target's clamp (NaN -> 0); a pixel fails above `tol`. Point sampling makes
a tap that lands exactly on a texel edge pick either texel, so up to 1 % failing pixels is accepted per program.
"""
import math
import os
import random
import struct
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import postfx_verify as pv  # noqa: E402
import xenos_shader as xs  # noqa: E402

ROOT = pv.ROOT
XBOX = pv.XBOX
XPF_ARGB8 = 0x18280186
XPF_G16R16 = 0x2D200199
POSTFX_OUT = os.path.join(ROOT, "port", "shaders", "out", "postfx")
TEX_2D, TEX_3D = 0, 2


class GpuTex:
    def __init__(self, kind, w, h, d, data, typ=TEX_2D):
        self.kind, self.w, self.h, self.d, self.data, self.typ = kind, w, h, d, data, typ

    @property
    def xbox(self):
        return XPF_G16R16 if self.kind == "g16r16" else XPF_ARGB8

    def texel(self, x, y, z=0):
        i = (z * self.h + y) * self.w + x
        if self.kind == "g16r16":
            r, g = struct.unpack_from("<HH", self.data, 4 * i)
            return [pv.r32(r / 65535.0), pv.r32(g / 65535.0), 1.0, 1.0]
        b, g, r, a = self.data[4 * i:4 * i + 4]
        return [pv.r32(r / 255.0), pv.r32(g / 255.0), pv.r32(b / 255.0), pv.r32(a / 255.0)]

    edge = [False]  # set when a point-sampled coordinate lies within float error of a texel edge

    def sample(self, u, v, w):
        def idx(c, n):
            if c != c:
                return 0
            f = min(max(c, -1e9), 1e9) * n
            i = math.floor(f)
            if 0 < f < n and min(f - i, i + 1 - f) < 1e-3:
                GpuTex.edge[0] = True
            return min(max(i, 0), n - 1)
        if self.typ == TEX_3D:
            return self.texel(idx(u, self.w), idx(v, self.h), idx(w, self.d))
        return self.texel(idx(u, self.w), idx(v, self.h))


def rand_argb(rnd, n):
    return bytes(rnd.getrandbits(8) for _ in range(4 * n))


def smooth_argb(rnd, w, h, d=1):
    """Low-frequency colour (scene-like) so neighbouring taps differ by small amounts."""
    ph = [rnd.uniform(0, 6.28) for _ in range(8)]
    fr = [rnd.uniform(0.5, 4) for _ in range(8)]
    out = bytearray(4 * w * h * d)
    xs_ = [[0.5 + 0.45 * math.sin(fr[c] * 6.28 * x / w + ph[c]) for x in range(w)] for c in range(4)]
    i = 0
    for z in range(d):
        for y in range(h):
            ys = [math.cos(fr[c + 4] * 6.28 * y / h + ph[c + 4] + 3 * z / max(d, 1)) for c in range(4)]
            for x in range(w):
                for c in range(4):
                    val = 0.5 + (xs_[c][x] - 0.5) * ys[c]
                    out[i + c] = min(255, max(0, int(val * 255 + 0.5)))
                i += 4
    return bytes(out)


def depth_bytes(rnd, w, h):
    """The PC's Xbox-layout depth copy: memory bytes B, G, R, A = stencil, low, mid, high."""
    out = bytearray(4 * w * h)
    base = rnd.uniform(0.95, 0.999)
    for y in range(h):
        cy = math.cos(y * 0.05)
        for x in range(w):
            z = base + 0.0009 * math.sin(x * 0.07) * cy
            r = rnd.random()
            if r < 0.05:
                z = rnd.uniform(0.0, 1.0)
            elif r < 0.08:
                z = 1.0
            v = min(max(int(round(z * 16777215.0)), 0), 16777215)
            st = rnd.choice((0, 0, 0, 1, 2, 128, 255, 37))
            i = 4 * (y * w + x)
            out[i:i + 4] = bytes((st, v & 255, (v >> 8) & 255, v >> 16))
    return bytes(out)


def g16r16(rnd, w, h):
    out = bytearray(4 * w * h)
    for i in range(w * h):
        m = rnd.uniform(0.3, 1.0)
        struct.pack_into("<HH", out, 4 * i, int(m * 65535), int(min(1.0, m * m + rnd.uniform(0, 0.01)) * 65535))
    return bytes(out)


# Console sizes of the inputs (PostProcessor.cpp InitBuffers_Xbox360, shadowmap_csm.cpp).
MAIN, HALF, QUARTER = (1280, 720), (640, 360), (320, 180)
_cache = {}


def cached(key, fn):
    if key not in _cache:
        _cache[key] = fn()
    return _cache[key]


def textures_for(name, s, rnd, k):
    tex = {}
    for c in s.constants:
        if c.regset != 3:
            continue
        n = c.name.lower()
        if name.startswith("variance_hblur"):
            t = cached(("vd", k), lambda: GpuTex("argb8", 512, 512, 1, depth_bytes(rnd, 512, 512)))
        elif name.startswith("variance_vblur"):
            t = cached(("vg", k), lambda: GpuTex("g16r16", 512, 512, 1, g16r16(rnd, 512, 512)))
        elif "depth" in n or "stencil" in n:
            t = cached(("d", k), lambda: GpuTex("argb8", MAIN[0], MAIN[1], 1, depth_bytes(rnd, *MAIN)))
        elif "tint" in n:
            t = cached(("t", k), lambda: GpuTex("argb8", 32, 32, 32, smooth_argb(rnd, 32, 32, 32), TEX_3D))
        elif "noise" in n:
            t = cached(("n", k), lambda: GpuTex("argb8", 64, 64, 1, rand_argb(rnd, 64 * 64)))
        elif "grunge" in n:
            t = cached(("g", k), lambda: GpuTex("argb8", 256, 256, 1, smooth_argb(rnd, 256, 256)))
        elif "bloom" in n:
            t = cached(("q", k), lambda: GpuTex("argb8", QUARTER[0], QUARTER[1], 1, smooth_argb(rnd, *QUARTER)))
        elif "dof" in n or (name.startswith("tap9") and n == "scene_texture"):
            t = cached(("h", k), lambda: GpuTex("argb8", HALF[0], HALF[1], 1, smooth_argb(rnd, *HALF)))
        else:
            t = cached(("m%d" % c.index, k), lambda: GpuTex("argb8", MAIN[0], MAIN[1], 1, smooth_argb(rnd, *MAIN)))
        tex[c.index] = t
    return tex


def const_rows(c, rnd):  # noqa: C901
    """Plausible values per CTAB name (PostProcessor.cpp SetParameters and friends)."""
    n = c.name
    U = rnd.uniform
    rows = max(1, c.count * (4 if c.cls in (2, 3) else 1))
    near, far = U(0.1, 1.0), U(300.0, 3000.0)
    if n == "g_DOFCameraInfoX":
        return [[-(far * near / (far - near))] * 4]
    if n == "g_DOFCameraInfoY":
        return [[far / (far - near)] * 4]
    if n == "g_focalConstantsNear":
        return [[1.0 / 500.0, -500.0, 0.0, 0.0]]
    if n == "g_focalConstantsFar":
        return [[-1.0 / U(20, 300), U(5, 80), 0.0, 0.0]]
    if n.startswith("g_MotionBlurMatrix_row") or n.startswith("g_Deck_Matrix_row"):
        k = int(n[-1]) - 1
        row = [U(-0.05, 0.05) for _ in range(4)]
        row[k] += 1.0
        row[3] = U(-0.5, 0.5)
        return [row]
    if n == "g_MotionBlur_Intensity":
        return [[rnd.choice((0.0, U(0, 2))), 0, 0, 0]]
    if n.startswith("g_PostQuantise"):
        # PostFX::ApplyFX: brightness and modulation are uploaded times the step count (0 = posterize off)
        steps = rnd.choice((0.0, U(2, 16), 8.0))
        const_rows.steps[c.name[-1]] = steps
        return [[steps] * 4]
    if n.startswith("g_PostModulate") or n.startswith("g_PostBrightness"):
        return [[U(-0.5, 1.5) * const_rows.steps.get(c.name[-1], 1.0)] * 4]
    if n.startswith("g_Fx") or n.startswith("g_FinalMatrix"):
        return [[U(-0.3, 1.2), U(-0.3, 1.2), U(-0.3, 1.2), U(-0.2, 0.2)]]
    if n in ("g_bDOF", "g_bBloom", "g_bTint", "g_bShowStencil", "g_EnableNISEffects"):
        return [[rnd.choice((0.0, 1.0))] * 4]
    if n == "g_adjust_hv_ratio":
        return [[rnd.choice((1.0, U(1.5, 2.2))), rnd.choice((1.0, U(1.5, 2.2))), 0, 0]]
    if n == "g_warp_vignette_power":
        return [[U(0.3, 2), U(0.3, 2), 0, 0]]
    if n == "g_hv_upscaler":
        return [[U(0.4, 1.0), U(0.4, 1.0), 0, 0]]
    if n == "g_FOV":
        return [[U(-3, -1), U(-2, -0.5), 0, 0]]
    if n in ("g_NISNear_Dist", "g_NISFar_Dist"):
        return [[U(1, 200)] * 4]
    if n in ("g_GrungeVignette_Radius_Feather", "g_Quantise_Radius_Feather"):
        return [[U(0.2, 1.5), U(0.5, 10), 0, 0]]
    if n.startswith("sampleOffsets"):
        return [[U(-0.004, 0.004), U(-0.004, 0.004), U(0, 0.3), U(0, 1)] for _ in range(rows)]
    return [[U(-0.2, 1.2) for _ in range(4)] for _ in range(rows)]


const_rows.steps = {}


def load_xbox(name):
    sym, data = xs.from_c_array(open(os.path.join(XBOX, name + ".h"), "r", encoding="latin-1").read())
    return xs.XenosShader(data)


def write_spec(path, entries):
    b = bytearray(struct.pack("<II", 0x56584650, 1))
    b += struct.pack("<I", len(entries))
    for name, (s, consts, tex, uvr, size), out in entries:
        b += struct.pack("<II4f", size, size, *uvr)
        for pth in (os.path.join(POSTFX_OUT, "quad_vs.rwsh"), os.path.join(POSTFX_OUT, name + ".rwsh")):
            e = pth.encode()
            b += struct.pack("<I", len(e)) + e
        b += struct.pack("<I", len(consts))
        for reg, row in sorted(consts.items()):
            b += struct.pack("<I4f", reg, *row)
        b += struct.pack("<I", len(tex))
        for slot, t in sorted(tex.items()):
            b += struct.pack("<10I", slot, t.xbox, t.typ, t.w, t.h, t.d, 0, 0, 0, 2)  # point filter, clamp (Xbox TEXADDRESS 2)
            b += struct.pack("<I", len(t.data)) + t.data
        e = out.encode()
        b += struct.pack("<I", len(e)) + e
    with open(path, "wb") as f:
        f.write(bytes(b))


def f32(x):
    return struct.unpack("<f", struct.pack("<f", x))[0] if math.isfinite(x) else x


def run(names, exe, workdir, ncases=3, size=24, seed=99, tol=2e-3, verbose=False, backend_args=()):
    os.makedirs(workdir, exist_ok=True)
    rnd = random.Random(seed)
    entries = []
    for name in names:
        s = load_xbox(name)
        for k in range(ncases):
            consts = {}
            for c in sorted(s.constants, key=lambda c: not c.name.startswith("g_PostQuantise")):
                if c.regset == 2:
                    for j, row in enumerate(const_rows(c, rnd)):
                        consts[c.index + j] = [f32(x) for x in row]
            tex = textures_for(name, s, rnd, k)
            u0, v0 = rnd.uniform(0, 0.75), rnd.uniform(0, 0.75)
            span = rnd.uniform(0.05, 0.25)
            uvr = (u0, v0, u0 + span, v0 + span)
            entries.append((name, (s, consts, tex, uvr, size), os.path.join(workdir, "%s_%d.f32" % (name, k))))
    spec = os.path.join(workdir, "spec.bin")
    write_spec(spec, entries)
    r = subprocess.run([exe, spec] + list(backend_args), capture_output=True, text=True)
    if r.returncode != 0:
        print(r.stdout[-2000:], r.stderr[-4000:])
        raise SystemExit("harness failed")
    os.remove(spec)  # every case's textures at console size: hundreds of MB
    results = {}
    for name, (s, consts, tex, uvr, size_), out in entries:
        gpu = struct.unpack("<%df" % (size_ * size_ * 4), open(out, "rb").read())
        fx = lambda k, u, v, w, tex=tex: tex[k].sample(u, v, w) if k in tex else [0.0] * 4  # noqa: E731
        res = results.setdefault(name, [0, 0, 0.0, None])
        bad_before = res[0]
        for y in range(size_):
            for x in range(size_):
                u = f32(uvr[0] + (x + 0.5) / size_ * (uvr[2] - uvr[0]))
                v = f32(uvr[1] + (y + 0.5) / size_ * (uvr[3] - uvr[1]))
                m = pv.Machine(s, consts, fx, fp32=True)
                GpuTex.edge[0] = False
                want = [pv.sat(c) for c in m.run((u, v))]
                if GpuTex.edge[0]:
                    continue  # a tap on a texel edge: either texel is right
                got = [pv.sat(c) for c in gpu[4 * (y * size_ + x):4 * (y * size_ + x) + 4]]
                err = max(abs(a - b) for a, b in zip(want, got))
                res[1] += 1
                if err > tol:
                    res[0] += 1
                if verbose and err > tol and res[0] - bad_before == 1:
                    print("    first failure in %s at %s" % (os.path.basename(out), (x, y)))
                if err > res[2]:
                    res[2], res[3] = err, ((x, y), want, got, uvr, os.path.basename(out))
    ok_all = True
    record = []
    for name in names:
        bad, n, worst, at = results[name]
        record.append("%s\t%d\t%d\t%.3g\n" % (name, n, bad, worst))
        ok = bad <= 0.01 * n
        ok_all &= ok
        print("%-36s %5d px  > %.0e: %6.2f%%  max %.3g  %s" % (name, n, tol, 100.0 * bad / n, worst, "OK" if ok else "MISMATCH"))
        if (verbose or not ok) and at:
            print("    worst %s of %s: xbox %s  pc %s" % (at[0], at[4], ["%.4f" % c for c in at[1]], ["%.4f" % c for c in at[2]]))
    if sorted(names) == sorted(ALL_PS):
        # the result table build_shaders.py puts into docs/shader_build_status.md
        path = os.path.join(ROOT, "port", "shaders", "postfx", "gpu_verify_%s.tsv" % ("vulkan" if "--vulkan" in backend_args else "d3d12"))
        with open(path, "w", newline="\n") as f:
            f.write("# postfx_gpu.py: program, pixels compared, pixels over %g, max abs error\n" % tol)
            f.writelines(record)
    return ok_all


ALL_PS = ["basictex_ps", "quad_ps", "showalpha_tex_ps", "tap4_ps", "tap4_minusthreshold_ps",
          "tap4_minusthreshold_alphalum_ps", "tap9_ps", "tap9_combined3_ps", "tap16_ps", "tap9dof_ps",
          "tap9motionblur_ps", "tap9dofmotionblur_ps", "dofdownsample_ps", "motionblurdownsample_ps",
          "motionblurdofdownsample_ps", "visualfx_ps", "uberpostfx_ps", "variance_hblur_0_ps", "variance_hblur_3_ps",
          "variance_hblur_ps", "variance_vblur_0_ps", "variance_vblur_3_ps", "variance_vblur_ps"]


def main(argv):
    # postfx_gpu.py <re_postfx_verify.exe> [--work DIR] [--cases N] [--size N] [--vulkan] [-v] [names...]
    exe = argv[0]
    workdir = os.path.join(ROOT, "port", "shaders", "out", "postfx_verify")
    ncases, size, verbose, names, backend = 3, 24, False, [], []
    i = 1
    while i < len(argv):
        a = argv[i]
        if a == "--work":
            workdir = argv[i + 1]
            i += 1
        elif a == "--cases":
            ncases = int(argv[i + 1])
            i += 1
        elif a == "--size":
            size = int(argv[i + 1])
            i += 1
        elif a == "-v":
            verbose = True
        elif a == "--vulkan":
            backend = ["--vulkan"]
        else:
            names.append(a)
        i += 1
    return 0 if run(names or ALL_PS, exe, workdir, ncases, size, verbose=verbose, backend_args=backend) else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
