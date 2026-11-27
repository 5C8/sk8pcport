"""Skate 3 OffBoard animations -> a Skate 1 animation database (SkaterOffBoardDB.abin), lane F.

python tools/data/anim_convert.py [--out DIR] [--float-rot] [--rot-tol DEG] [--pos-tol MM] [--s1-bone-lengths]
                                  [--no-loop-fallback]
                                  [--limit N]

Inputs (read only):
  sk83   <sk83_na_m game>/data/big/miscload.big: data/anim/OffBoard.abin (617 VBR clips, 181 PhaseBlend,
         23 SelectionSpace) + data/anim/OnBoard.abin (the 7 hippy-jump / drop-in clips the merged graph
         also names), decoded with the reference codec (SkateToolkit bin/abin_dump.exe).
  sk81   skate1/data/big/anim.big: data/anim/animationDB.abin (its hierarchy record, its
         RIG_TPOSE, the clip names it already has) + SkaterLeftHand.abin / SkaterRightHand.abin (45 hand
         poses); sk83 SkaterLeftHand.abin / SkaterRightHand.abin (62 hand poses).
Output (DIR, default data/out/anim):
  SkaterOffBoardDB.abin   Skate 1 Xbox-format database: DBINFO, the Skate 1 hierarchy, every clip in
                          Skate 1's codec (codec word 3, AnimationPartSk81), PhaseBlend (type 7, as is),
                          SelectionSpace (type 11, as is: Skate 1 needs the node, see docs/lane_f.md)
  clip_names.txt          every record name in the database (one per line, upper case)
  errors.tsv              per clip: codec error (Skate 1 decode vs the intended local values) and the
                          result vs sk83 (local rotation / translation, model-space joint positions)
  SkaterOffBoardLeftHand.abin / SkaterOffBoardRightHand.abin
                          sk83's hand poses past Skate 1's 45 (clip OB_POSES, hand_poses()); the mod registers them
                          after Skate 1's, so blend pose hand keys keep their sk83 pose ids (hook H54)
  hand_pose_keys.tsv      blend-pose hand keys past Skate 1's poses (pose, keys left, keys right)
  report.md               summary numbers

Rules (each from the game sources; docs/lane_f.md has the evidence):
  * Both games add a clip onto the bind pose "rig_TPose" (Skate 1 SkaterAnim::AddBindPose ->
    AnimCmdSys AddSQT: q = pose.q * clip.q, t = pose.t + pose.q * clip.t). The two rigs have the same 36
    bones / parents but different RIG_TPOSE values, so the sk83 values are re-based:
    local = pose83 (+) clip83, clip81 = pose81^-1 (+) local. Rotations are exact sk83 local rotations.
  * Translations: every bone keeps sk83's local translation (exact sk83 motion and proportions: feet
    on the ground, hands on the board as authored). --s1-bone-lengths instead leaves out of the mask
    every bone whose sk83 translation never leaves its rest offset, so it takes Skate 1's bone length
    (smaller file; joints then move up to ~6 cm from sk83's, see report.md).
  * Rotations: QuatCompress u32 (Skate 1's own packing; 0.04-0.28 degrees, up to 1.8 degrees for
    rotations near 180) per part, unless that moves a joint more than --pos-tol mm in model space from
    where f32 rotations put it: then parts switch to f32 (bit 31), worst joint's part (or the nearest
    ancestor part) first, or its own rotation error exceeds --rot-tol degrees.
  * Packed and f32 rotations never share one batch of Skate 1's vector frame fetch (four rotations, gathered across
    the parts in order, decoded with the storage of the part completing the batch): the storage may only change at a
    multiple of 4 rotations; the cheapest packed parts are promoted to f32 to get there (align_rotation_storage).
  * Skate 1 part: masks[6], bitfield (bit 0 channel, 1-6 bones-1, 7-24 frame size, 25-29 part index,
    bit 30 s16 translation (1/8191 m; the output's first bone keeps 3 x f32), bit 31 f32 rotation
    (else the u32 QuatCompress word)), SQT offset; channel coefficients (f32 per bone) after the header.
  * sk83 clip flag 0x40000000 (the 40 walk/run/sprint cycles) = phase-driven clip (sk83 Clip::Init
    0x82943868 stores it at +49; Clip::AddTime 0x82FE9A70 then takes the time from the phase, not dt).
    Skate 1 has no such clip: the bit is kept and the looping flag 0x10000000 is added as a fallback
    (sk83's AddTime tests the phase flag first, so a port of it is unaffected).
"""

import argparse
import collections
import math
import os
import struct
import sys

import numpy as np

REX = os.environ.get("OFFBOARD_REX", "..")
sys.path.insert(0, os.path.join(REX, "SkateToolkit"))
from skate_toolkit.formats import abin as A, big  # noqa: E402

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import _paths  # noqa: E402
ROOT = _paths.DECOMP
SK83 = _paths.SRC_GAME          # retail Skate 3 (default) or sk83_na_m: env OFFBOARD_SRC
SK81 = r"skate1\data"

HT_DBINFO, HT_CLIP, HT_POSE, HT_HIER, HT_PHYS = 1, 2, 3, 4, 5
HT_BLENDSPACE, HT_PHASEBLEND, HT_SWITCH, HT_SELECTION = 6, 7, 8, 11
SK81_FORMAT = 3                 # mFormat of every Skate 1 animationDB record but the hierarchy (1)
TSCALE = 8191.0                 # Scalar_ExtractPackedN: s16 * (1 / 8191)
LOOP, CHANNEL, PHASE = 0x10000000, 0x20000000, 0x40000000
# OnBoard.abin records the merged graph names (data/out/graph/anim_names_needed.tsv, onboard_only)
ONBOARD_EXTRA = ["B_HIPPYJUMP_ANTIC", "B_HIPPYJUMP_CYC", "B_HIPPYJUMP_INTO", "T_HIPPYJUMP_ANTIC_CYC",
                 "T_HIPPYJUMP_OUT_N_0_CYC", "DROPIN_RIDE_CYC", "DROPIN_RIDE_FAKIE_CYC"]


# ------------------------------------------------------------------ quaternions (x, y, z, w)

def qmul(a, b):
    x1, y1, z1, w1 = np.moveaxis(a, -1, 0)
    x2, y2, z2, w2 = np.moveaxis(b, -1, 0)
    return np.stack([w1 * x2 + x1 * w2 + y1 * z2 - z1 * y2, w1 * y2 - x1 * z2 + y1 * w2 + z1 * x2,
                     w1 * z2 + x1 * y2 - y1 * x2 + z1 * w2, w1 * w2 - x1 * x2 - y1 * y2 - z1 * z2], -1)


def qconj(q):
    return q * np.array([-1.0, -1.0, -1.0, 1.0])


def qrot(q, v):
    u = q[..., :3]
    t = 2.0 * np.cross(u, v)
    return v + q[..., 3:4] * t + np.cross(u, t)


def qangle(a, b):
    """Rotation angle (degrees) between unit quaternions (q and -q are one rotation)."""
    d = np.abs(np.sum(a * b, -1)) / np.maximum(np.linalg.norm(a, axis=-1) * np.linalg.norm(b, axis=-1), 1e-12)
    return np.degrees(2.0 * np.arccos(np.clip(d, 0.0, 1.0)))


def compose(pose, clip):
    """AnimCmdSys AddSQT(clip, pose): s = s_p s_c, t = t_p + q_p t_c, q = q_p q_c."""
    out = np.empty(np.broadcast_shapes(pose.shape, clip.shape))
    out[..., 0:3] = pose[..., 0:3] * clip[..., 0:3]
    out[..., 3:7] = qmul(np.broadcast_to(pose[..., 3:7], clip[..., 3:7].shape), clip[..., 3:7])
    out[..., 7:10] = pose[..., 7:10] + qrot(np.broadcast_to(pose[..., 3:7], clip[..., 3:7].shape), clip[..., 7:10])
    return out


def decompose(pose, local):
    """Inverse of compose: the clip that gives `local` on `pose`."""
    pq = np.broadcast_to(pose[..., 3:7], local[..., 3:7].shape)
    out = np.empty(local.shape)
    out[..., 0:3] = local[..., 0:3] / pose[..., 0:3]
    out[..., 3:7] = qmul(qconj(pq), local[..., 3:7])
    out[..., 7:10] = qrot(qconj(pq), local[..., 7:10] - pose[..., 7:10])
    return out


def model_space(parents, local):
    """(F, n, 10) local -> (F, n, 3) joint positions; parentless bones (other than 0) hang under 0."""
    n = local.shape[1]
    pos = np.zeros(local.shape[:2] + (3,))
    rot = np.zeros(local.shape[:2] + (4,))
    for i in range(n):
        p = parents[i]
        if p < 0 and i != 0:
            p = 0
        if p < 0:
            pos[:, i] = local[:, i, 7:10]
            rot[:, i] = local[:, i, 3:7] / np.linalg.norm(local[:, i, 3:7], axis=-1, keepdims=True)
        else:
            pos[:, i] = pos[:, p] + qrot(rot[:, p], local[:, i, 7:10] * 1.0)
            r_ = qmul(rot[:, p], local[:, i, 3:7])
            rot[:, i] = r_ / np.linalg.norm(r_, axis=-1, keepdims=True)
    return pos


# ------------------------------------------------------------------ Skate 1 QuatCompress

_F = np.float32
_KA = _F(6.2831855 / 2047.0)
_KB = _F(3.1415927 / 1023.0)


def quat_decompress(words):
    """QuatDecompress (shared/quatcompress.h; as the Skate1PC converter's verifier), vectorized."""
    w = np.asarray(words, np.uint32)
    yaw, pitch, ln = (w >> 21) & 0x7FF, (w >> 11) & 0x3FF, w & 0x7FF
    length = ln.astype(_F) * _F(1.0 / 2047.0)
    a = yaw.astype(_F) * _KA - _F(3.1415927)
    b = pitch.astype(_F) * _KB - _F(1.5707964)
    cp = np.cos(b).astype(_F)
    return np.stack([np.cos(a) * length * cp, np.sin(a) * length * cp, np.sin(b) * length,
                     np.sqrt(np.maximum(_F(0), _F(1) - length * length))], -1).astype(np.float64)


def quat_compress(q):
    """Best u32 word per quaternion: the analytic fields, then the 27 neighbours (each field +-1)
    decoded and the closest rotation kept."""
    q = np.array(q, np.float64).reshape(-1, 4)
    q = q / np.linalg.norm(q, axis=-1, keepdims=True)
    q[q[:, 3] < 0] *= -1
    s = np.minimum(1.0, np.linalg.norm(q[:, :3], axis=-1))
    th = np.where(s > 0, np.arctan2(q[:, 1], q[:, 0]), 0.0)
    ph = np.where(s > 0, np.arcsin(np.clip(q[:, 2] / np.maximum(s, 1e-30), -1, 1)), 0.0)
    fa = (th + math.pi) * 2047.0 / (2 * math.pi)
    fb = (ph + math.pi / 2) * 1023.0 / math.pi
    fc = s * 2047.0
    best = np.zeros(len(q), np.uint32)
    bestd = np.full(len(q), -1.0)
    for da in (-1, 0, 1):
        for db in (-1, 0, 1):
            for dc in (-1, 0, 1):
                a = (np.round(fa).astype(np.int64) + da) % 2048 & 0x7FF
                b = np.clip(np.round(fb).astype(np.int64) + db, 0, 1023)
                c = np.clip(np.round(fc).astype(np.int64) + dc, 0, 2047)
                w = ((a << 21) | (b << 11) | c).astype(np.uint32)
                d = np.abs(np.sum(quat_decompress(w) * q, -1))
                m = d > bestd
                best[m], bestd[m] = w[m], d[m]
    return best


# ------------------------------------------------------------------ Skate 1 part writer / reader

def part_bytes(values, part_index, masks, s16, float_rot, coefs, traj_first):
    """AnimationPart (Skate 1) for values (F, nb, 10) with the given masks[6]."""
    nf, nb = values.shape[:2]
    bit = lambda k, i: (masks[k * 2 + (i >> 5)] >> (i & 31)) & 1
    cols = []
    for i in range(nb):
        v = values[:, i]
        if bit(0, i):
            cols.append(v[:, 0:3].astype(">f4").view(np.uint8).reshape(nf, 12))
        if bit(1, i):
            if float_rot:
                # VBR-decoded quaternions are off unit length by up to ~1e-2 (DCT): stored normalized,
                # as NLerp (Skate 1's frame fetch) would return them
                q = v[:, 3:7] / np.linalg.norm(v[:, 3:7], axis=-1, keepdims=True)
                q = q * np.where(q[:, 3:4] < 0, -1.0, 1.0)
                cols.append(q.astype(">f4").view(np.uint8).reshape(nf, 16))
            else:
                cols.append(quat_compress(v[:, 3:7]).astype(">u4").view(np.uint8).reshape(nf, 4))
        if bit(2, i):
            if s16 and not (traj_first and i == 0):
                t = np.clip(np.round(v[:, 7:10] * TSCALE), -32768, 32767)
                cols.append(t.astype(">i2").view(np.uint8).reshape(nf, 6))
            else:
                cols.append(v[:, 7:10].astype(">f4").view(np.uint8).reshape(nf, 12))
    frames = np.concatenate(cols, 1) if cols else np.zeros((nf, 0), np.uint8)
    fs = frames.shape[1]
    assert fs < (1 << 18)
    head = 32 + (4 * nb if coefs is not None else 0)
    sqt = (head + 15) & ~15
    bf = (1 if coefs is not None else 0) | ((nb - 1) << 1) | (fs << 7) | (part_index << 25)
    bf |= (0x40000000 if s16 else 0) | (0x80000000 if float_rot else 0)
    out = bytearray(struct.pack(">6I", *masks) + struct.pack(">II", bf, sqt))
    if coefs is not None:
        out += struct.pack(">%df" % nb, *coefs)
    out += bytes(sqt - len(out))
    out += frames.tobytes()
    out += bytes((-len(out)) % 16)
    return bytes(out)



def align_rotation_storage(plan):
    """Skate 1's vector frame fetch (Vector_ExtractPackedN, anim/animcmd/extractpacked.cpp) gathers a clip's
    rotations four at a time across its parts and decodes each batch with the storage (QuatCompress u32 or f32)
    of the part that completes it; Skate 1's own data never mixes the two. A batch that straddles a packed and an
    f32 part decodes the first part's rotations wrongly (NaN SKATEBOARD_TRUCKS in BR_DISMOUNT_*_INTO_RUN_FWD).
    So the storage may only change where the rotations counted so far are a multiple of 4. Parts that must be f32
    stay f32; the cheapest set of packed parts is promoted to f32 to align every change (dynamic programming over
    (count mod 4, last storage); cost = bytes per frame). Returns the number of parts promoted."""
    items = [e for e in plan if (bin(e[3][2]).count("1") + bin(e[3][3]).count("1")) > 0]
    INF = float("inf")
    # state: (mod4, last storage or None) -> (cost, choices)
    states = {(0, None): (0, [])}
    for e in items:
        nq = bin(e[3][2]).count("1") + bin(e[3][3]).count("1")
        options = (True,) if e[6] else (False, True)
        nxt = {}
        for (mod, last), (cost, ch) in states.items():
            for f in options:
                if last is not None and f != last and mod != 0:
                    continue
                key = ((mod + nq) % 4, f)
                c = cost + nq * (16 if f else 4)
                if c < nxt.get(key, (INF,))[0]:
                    nxt[key] = (c, ch + [f])
        states = nxt
    best = min(states.values(), key=lambda v: v[0]) if states else (0, [])
    promoted = 0
    for e, f in zip(items, best[1]):
        if f and not e[6]:
            e[6] = True
            promoted += 1
    return promoted

def read_part(d, p, nf, first_output_bone):
    """Decode a Skate 1 AnimationPart as Scalar_ExtractPackedN does (no frame blending):
    (nf, nb, 10) values, unmasked channels identity; + channel coefficients or None."""
    masks = struct.unpack_from(">6I", d, p)
    bf, so = struct.unpack_from(">II", d, p + 24)
    nb = ((bf >> 1) & 0x3F) + 1
    fs = (bf >> 7) & 0x3FFFF
    comp_t, comp_q = bool(bf & 0x40000000), not (bf & 0x80000000)
    coefs = np.array(struct.unpack_from(">%df" % nb, d, p + 32)) if bf & 1 else None
    raw = np.frombuffer(d, np.uint8, nf * fs, p + so).reshape(nf, fs)
    out = np.zeros((nf, nb, 10))
    out[..., 0:3] = 1.0
    out[..., 6] = 1.0
    c = 0
    bit = lambda k, i: (masks[k * 2 + (i >> 5)] >> (i & 31)) & 1
    for i in range(nb):
        if bit(0, i):
            out[:, i, 0:3] = raw[:, c:c + 12].copy().view(">f4").astype(np.float64)
            c += 12
        if bit(1, i):
            if comp_q:
                out[:, i, 3:7] = quat_decompress(raw[:, c:c + 4].copy().view(">u4")[:, 0])
                c += 4
            else:
                out[:, i, 3:7] = raw[:, c:c + 16].copy().view(">f4").astype(np.float64)
                c += 16
        if bit(2, i):
            if comp_t and not (first_output_bone and i == 0):
                out[:, i, 7:10] = raw[:, c:c + 6].copy().view(">i2").astype(np.float32) * _F(1.0 / 8191.0)
                c += 6
            else:
                out[:, i, 7:10] = raw[:, c:c + 12].copy().view(">f4").astype(np.float64)
                c += 12
    assert c == fs, (c, fs)
    return out, coefs


def read_clip81(db_bytes, rec_off, hier_parts):
    """(nf, nbones, 10) of a Skate 1 clip record at rec_off (the record header)."""
    o = rec_off + 0x30
    fps, nf, _ = struct.unpack_from(">3f", db_bytes, o + 32)
    bf = struct.unpack_from(">I", db_bytes, o + 52)[0]
    nparts = (bf >> 8) & 0x1F
    nb_total = sum(c for _, _, c in hier_parts)
    out = np.zeros((int(nf), nb_total, 10))
    out[..., 0:3] = 1.0
    out[..., 6] = 1.0
    for k in range(nparts):
        e = struct.unpack_from(">I", db_bytes, o + 56 + 4 * k)[0]
        p = o + (e & 0xFFFFFF)
        pbf = struct.unpack_from(">I", db_bytes, p + 24)[0]
        pi = (pbf >> 25) & 0x1F
        _, first, cnt = hier_parts[pi]
        vals, _ = read_part(db_bytes, p, int(nf), first == 0)
        out[:, first:first + cnt] = vals[:, :cnt]
    return out


# ------------------------------------------------------------------ sk83 clip pieces

def vbr_channel_coefs(d, part):
    """Channel coefficients of an sk83 VBR part (header bit 0: f32 per bone after the 16-byte part
    header; the compression header then starts at 0x20 instead of 0x10)."""
    h = struct.unpack_from(">I", d, part.offset)[0]
    if not h & 1:
        return None
    return struct.unpack_from(">%df" % part.bones, d, part.offset + 16)


def blend_pose_parts(d, clip):
    """[(part name words (6), mirror words (6), [(time s16, frame u16)])] of an sk83 clip."""
    o = clip.rec.data_offset
    n = (clip.bitfield >> 13) & 0x1F
    out = []
    for of in struct.unpack_from(">%dI" % n, d, o + clip.blend_parts):
        b = o + of
        nk = struct.unpack_from(">I", d, b + 48)[0]
        keys = [struct.unpack_from(">hH", d, b + 52 + 4 * k) for k in range(nk)]
        out.append((d[b:b + 24], d[b + 24:b + 48], keys))
    return out


def attributes_blob(d, clip):
    """The clip's attribute records as stored (each a 16-byte multiple) + their count."""
    o = clip.rec.data_offset
    n = clip.bitfield & 0xFF
    a = o + clip.attributes
    blob = bytearray()
    for _ in range(n):
        sz = struct.unpack_from(">I", d, a)[0]
        assert sz % 16 == 0 and d[a + 32] in (0, 1, 3), (clip.name, sz, d[a + 32])
        blob += d[a:a + sz]
        a += sz
    return bytes(blob), n


# ------------------------------------------------------------------ hand pose databases

HAND_CLIP = "OB_POSES"          # the clip of SkaterOffBoard<Side>Hand.abin
HAND_SIDES = ("Left", "Right")


def _qmul4(a, b):
    """qmul on plain floats (x, y, z, w), in the C++ port's operation order."""
    x1, y1, z1, w1 = a
    x2, y2, z2, w2 = b
    return [w1 * x2 + x1 * w2 + y1 * z2 - z1 * y2, w1 * y2 - x1 * z2 + y1 * w2 + z1 * x2,
            w1 * z2 + x1 * y2 - y1 * x2 + z1 * w2, w1 * w2 - x1 * x2 - y1 * y2 - z1 * z2]


def _dot4(a, b):
    return ((a[0] * b[0] + a[1] * b[1]) + a[2] * b[2]) + a[3] * b[3]


def _qrot3(q, v):
    """qrot on plain floats, in the C++ port's operation order."""
    t = [2.0 * (q[1] * v[2] - q[2] * v[1]), 2.0 * (q[2] * v[0] - q[0] * v[2]), 2.0 * (q[0] * v[1] - q[1] * v[0])]
    c = [q[1] * t[2] - q[2] * t[1], q[2] * t[0] - q[0] * t[2], q[0] * t[1] - q[1] * t[0]]
    return [v[0] + q[3] * t[0] + c[0], v[1] + q[3] * t[1] + c[1], v[2] + q[3] * t[2] + c[2]]


def _unit3(v):
    n = math.sqrt((v[0] * v[0] + v[1] * v[1]) + v[2] * v[2])
    return [v[0] / n, v[1] / n, v[2] / n]


def _unit4(q):
    n = math.sqrt(_dot4(q, q))
    return [q[0] / n, q[1] / n, q[2] / n, q[3] / n]


def _arc(u, v):
    """The shortest rotation taking unit vector u to unit vector v."""
    d = (u[0] * v[0] + u[1] * v[1]) + u[2] * v[2]
    return _unit4([u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0], 1.0 + d])


def hand_poses(sk83_hand, sk81_hand, mirror):
    """The hand poses Skate 3's hand pose clip has past Skate 1's (sk83 frames n1.. of 62; Skate 1 has n1 = 45), as
    Skate 1 hand clip values: (frames, bones, 10), rotations only (the presentation sends only the hand rotations; the
    finger lengths are always Skate 1's rig).

    The hand rig's 17 bones are five finger chains (roots 0 thumb, 3, 6, 9, 13) under the body's wrist (ARMS_03 /
    ARMS_07, which the off-board body clips give Skate 3's rotation). Two steps (docs/mod_offboard_log.md session 34):
    1. Skate 1's conventions: on the 45 poses both games have (the same poses by index), Skate 1's clip values are
       Skate 3's raw values, mirrored for the right hand (quaternion x, y negated: Skate 1 stores the right hand
       mirrored, Skate 3 the left hand's values), times a constant per-bone correction R = the normalized sum over the
       shared poses of conj(m(q83)) q81 (sign-aligned to the first): within 3-4 mm of Skate 1's own poses.
    2. Skate 3's geometry: Skate 1's poses put the fingers ~25 mm from where Skate 3's put them in the wrist frame
       (different rigs), and Skate 3's board is held where Skate 3's fingers are: step 1 alone left the carry grip's
       fingers ~30 mm on the deck's top side (user: "fingers come through the board"). So each bone with a child is
       then turned by the shortest rotation that points it (Skate 1's bone length, from where Skate 1's rig puts the
       joint) at Skate 3's child joint (Skate 3's rig + pose, in the same wrist frame), root to tip.
    Plain-float arithmetic in a fixed order (the C++ port computes the same bits)."""
    a = A.Database(sk83_hand)
    b = A.Database(sk81_hand)
    if a.num_bones != b.num_bones or a.parents != b.parents or [p[0] for p in a.parts] != [p[0] for p in b.parts]:
        raise SystemExit("hand rigs differ")
    x, _ = a.clip_frames(0)
    y, _ = b.clip_frames(0)
    n1, n3, nb = len(y), len(x), x.shape[1]
    if n3 <= n1:
        raise SystemExit("Skate 3's hand pose clip has no poses past Skate 1's")
    hp = b.parents
    p1 = b.pose([p.name for p in b.poses].index("RIG_TPOSE"))
    p3 = a.pose([p.name for p in a.poses].index("RIG_TPOSE"))
    q1 = [_unit4([float(v) for v in p1[k, 3:7]]) for k in range(nb)]
    t1 = [[float(v) for v in p1[k, 7:10]] for k in range(nb)]
    q3 = [_unit4([float(v) for v in p3[k, 3:7]]) for k in range(nb)]
    t3 = [[float(v) for v in p3[k, 7:10]] for k in range(nb)]
    child = {}
    for k in range(nb):
        if hp[k] >= 0 and hp[k] not in child:
            child[hp[k]] = k
    m = (lambda q: [-q[0], -q[1], q[2], q[3]]) if mirror else (lambda q: list(q))
    corr = []
    for k in range(nb):
        acc = [0.0, 0.0, 0.0, 0.0]
        ref = None
        for f in range(n1):
            q3f = m([float(v) for v in x[f, k, 3:7]])
            d = _qmul4([-q3f[0], -q3f[1], -q3f[2], q3f[3]], [float(v) for v in y[f, k, 3:7]])
            if ref is None:
                ref = d
            if _dot4(d, ref) < 0.0:
                d = [-d[0], -d[1], -d[2], -d[3]]
            acc = [acc[0] + d[0], acc[1] + d[1], acc[2] + d[2], acc[3] + d[3]]
        corr.append(_unit4(acc))
    out = np.zeros((n3 - n1, nb, 10))
    out[..., 0:3] = 1.0
    ident = [0.0, 0.0, 0.0, 1.0]
    zero = [0.0, 0.0, 0.0]
    for f in range(n1, n3):
        # Skate 3's joints in the wrist frame
        w3, j3 = [None] * nb, [None] * nb
        for k in range(nb):
            c = [float(v) for v in x[f, k, 3:10]]
            lq = _qmul4(q3[k], c[0:4])
            lt = _qrot3(q3[k], c[4:7])
            lt = [t3[k][0] + lt[0], t3[k][1] + lt[1], t3[k][2] + lt[2]]
            pw, pj = (ident, zero) if hp[k] < 0 else (w3[hp[k]], j3[hp[k]])
            w3[k] = _qmul4(pw, lq)
            r = _qrot3(pw, lt)
            j3[k] = [pj[0] + r[0], pj[1] + r[1], pj[2] + r[2]]
        # Skate 1's bones (Skate 1's rig), step 1 then aimed at Skate 3's joints
        w1, j1 = [None] * nb, [None] * nb
        for k in range(nb):
            pw, pj = (ident, zero) if hp[k] < 0 else (w1[hp[k]], j1[hp[k]])
            r = _qrot3(pw, t1[k])
            j1[k] = [pj[0] + r[0], pj[1] + r[1], pj[2] + r[2]]
            w = _qmul4(pw, _qmul4(q1[k], _qmul4(m([float(v) for v in x[f, k, 3:7]]), corr[k])))
            c = child.get(k)
            if c is not None:
                have = _unit3(_qrot3(w, t1[c]))
                want = _unit3([j3[c][0] - j1[k][0], j3[c][1] - j1[k][1], j3[c][2] - j1[k][2]])
                w = _qmul4(_arc(have, want), w)
            w1[k] = w
            pc = [-pw[0], -pw[1], -pw[2], pw[3]]
            qc1 = [-q1[k][0], -q1[k][1], -q1[k][2], q1[k][3]]
            out[f - n1, k, 3:7] = _qmul4(qc1, _qmul4(pc, w))
    return out, n1, n3


def hand_database(side, sk83_hand, sk81_hand):
    """SkaterOffBoard<Side>Hand.abin (Xbox): DBINFO OB_<SIDE>HAND, Skate 1's hand hierarchy record (GUID 0), the clip
    OB_POSES (one Skate 1 part, f32 rotations of every bone), the end. The mod registers its frames after Skate 1's
    hand poses, so pose id n1 + i is frame i (hook H54)."""
    vals, n1, n3 = hand_poses(sk83_hand, sk81_hand, side == "Right")
    b = A.Database(sk81_hand)
    nf, nb = vals.shape[:2]
    masks = [0, 0, (1 << nb) - 1, 0, 0, 0]
    part = part_bytes(vals, 0, masks, False, True, None, True)
    body = bytearray(bytes(56 + 4))
    body += bytes((-len(body)) % 16)
    part_off = len(body)
    body += part
    body += bytes((-len(body)) % 16)
    clip = b.clips[0]
    o = clip.rec.data_offset
    d = b.data
    t = list(struct.unpack_from(">3f", d, o + 32))
    t[1] = float(nf)
    struct.pack_into(">8f", body, 0, *struct.unpack_from(">8f", d, o))
    struct.pack_into(">3f", body, 32, *t)
    struct.pack_into(">3I", body, 44, 0, 0, (clip.bitfield & ~0x3FFFF00) | (1 << 8))
    struct.pack_into(">I", body, 56, part_off)
    hier = next(r for r in b.records if r.type == HT_HIER)
    hier_rec = bytearray(d[hier.offset:hier.offset + hier.size])
    struct.pack_into(">I", hier_rec, 12, 0)
    db_body = bytes(hier_rec) + rec_bytes(HT_CLIP, SK81_FORMAT, HAND_CLIP, body)
    info = struct.pack(">IIII", 0x30 + len(db_body), HT_DBINFO, 0, 0) +         struct.pack(">6I", *A.name_words("OB_%sHAND" % side.upper())) + bytes(8)
    return info + db_body + bytes(16), n1, n3


# ------------------------------------------------------------------ main

def rec_bytes(typ, fmt, name, body):
    body = bytes(body) + bytes((-len(body)) % 16)
    h = struct.pack(">IIII", 0x30 + len(body), typ, fmt, 0) + struct.pack(">6I", *A.name_words(name)) + bytes(8)
    return h + body


def node_children(d, r):
    o = r.data_offset
    if r.type == HT_PHASEBLEND:
        nc = struct.unpack_from(">I", d, o + 8)[0]
        return [A.decode_name(d, o + 36 + 24 * i) for i in range(nc)]
    if r.type == HT_SELECTION:
        n, eoff = struct.unpack_from(">I", d, o + 8)[0], struct.unpack_from(">I", d, o + 12)[0]
        out, p = [], o + eoff
        for _ in range(n):
            out.append(A.decode_name(d, p + 4))
            p += struct.unpack_from(">I", d, p)[0]
        return out
    if r.type == HT_SWITCH:
        co, nc = struct.unpack_from(">I", d, o + 20)[0], struct.unpack_from(">I", d, o + 28)[0]
        return [A.decode_name(d, o + co + 24 * i) for i in range(nc)]
    return []


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--out", default=_paths.out("anim"))
    ap.add_argument("--float-rot", action="store_true", help="f32 rotations (bit 31) instead of QuatCompress")
    ap.add_argument("--rot-tol", type=float, default=0.5,
                    help="QuatCompress rotation error (deg) above which a part stores f32 rotations")
    ap.add_argument("--pos-tol", type=float, default=5.0,
                    help="model-space joint error (mm) QuatCompress may add before a part stores f32 rotations")
    ap.add_argument("--s1-bone-lengths", action="store_true",
                    help="bones with constant rest translations take Skate 1's bone length")
    ap.add_argument("--no-loop-fallback", action="store_true", help="do not add 0x10000000 to phase clips")
    ap.add_argument("--limit", type=int, default=0, help="first N clips only (test)")
    args = ap.parse_args()
    os.makedirs(args.out, exist_ok=True)

    misc = big.open_big(os.path.join(SK83, "big", "miscload.big"))
    s1big = big.open_big(os.path.join(SK81, "big", "anim.big"))
    raw = {"OffBoard": misc.read("data/anim/OffBoard.abin"), "OnBoard": misc.read("data/anim/OnBoard.abin")}
    s1raw = s1big.read("data/anim/animationDB.abin")
    s1 = A.Database(s1raw)
    s1_names = {r.name for r in s1.records}
    hier = next(r for r in s1.records if r.type == HT_HIER)
    pose81 = s1.pose([p.name for p in s1.poses].index("RIG_TPOSE"))
    parents = s1.parents

    dbs = {k: A.Database(v) for k, v in raw.items()}
    for k, db in dbs.items():
        assert db.num_bones == s1.num_bones and db.parents == s1.parents and \
            [p[0] for p in db.parts] == [p[0] for p in s1.parts], k
    pose83 = {k: db.pose([p.name for p in db.poses].index("RIG_TPOSE")) for k, db in dbs.items()}
    for p_ in list(pose83.values()) + [pose81]:          # VBR poses are off unit length too (fetch: NLerp)
        p_[:, 3:7] /= np.linalg.norm(p_[:, 3:7], axis=-1, keepdims=True)

    # what goes in: every OffBoard clip / node, + the OnBoard extras and their children
    want = []          # (db key, record)
    seen = set()

    def add(k, name):
        r = dbs[k].record(name)
        if r is None or name in seen:
            return r is not None
        seen.add(name)
        want.append((k, r))
        for c in node_children(dbs[k].data, r):
            if not add(k, c):
                raise SystemExit("%s: child %s of %s missing" % (k, c, name))
        return True
    for r in dbs["OffBoard"].records:
        if r.type in (HT_CLIP, HT_PHASEBLEND, HT_SELECTION, HT_BLENDSPACE, HT_SWITCH):
            add("OffBoard", r.name)
    for n in ONBOARD_EXTRA:
        if not add("OnBoard", n):
            raise SystemExit("OnBoard.abin has no " + n)
    kinds = collections.Counter(r.type for _, r in want)
    unsupported = [(k, r.name, r.type) for k, r in want if r.type in (HT_BLENDSPACE, HT_SWITCH)]
    if unsupported:
        raise SystemExit("node types not handled: %s" % unsupported[:5])

    # reference-codec decode of the sk83 clips
    ref = {}
    for k in dbs:
        clips_wanted = {r.name for kk, r in want if kk == k and r.type == HT_CLIP}
        listing = [c[0] for c in A.decode_with_tool(raw[k], clip="-1")["clip_list"]]
        if len(clips_wanted) * 4 > len(listing):
            dd = A.decode_with_tool(raw[k], clip="all")["clips"]
        else:
            dd = [A.decode_with_tool(raw[k], clip=str(listing.index(n)))["clips"][0] for n in sorted(clips_wanted)]
        for c in dd:
            if c["name"] in clips_wanted:
                ref[c["name"]] = c["frames"].astype(np.float64)
        print("%s: %d clips decoded by abin_dump" % (k, len(clips_wanted)))

    # hand pose databases: Skate 3's hand poses past Skate 1's, which the mod registers after Skate 1's (H54), so
    # blend pose keys keep Skate 3's pose ids
    hand_dbs = {}
    for side in HAND_SIDES:
        hand_dbs[side] = hand_database(side, misc.read("data/anim/Skater%sHand.abin" % side),
                                       s1big.read("data/anim/Skater%sHand.abin" % side))
    s1_hand_frames, s3_hand_frames = hand_dbs["Left"][1], hand_dbs["Left"][2]
    if hand_dbs["Right"][1:] != hand_dbs["Left"][1:]:
        raise SystemExit("the hands' pose counts differ")
    s1_face_frames = A.Database(s1big.read("data/anim/SkaterFaceSim.abin")).clips[0].num_frames

    recs = []
    rows = []
    stats = collections.Counter()
    hand_keys = collections.Counter()
    clip_list = [(k, r) for k, r in want if r.type == HT_CLIP]
    if args.limit:
        clip_list = clip_list[:args.limit]
    for n_done, (k, r) in enumerate(clip_list):
        db = dbs[k]
        d = db.data
        clip = db.clips[db.clip_index(r.name)]
        f83 = ref[r.name]
        nf = f83.shape[0]
        assert nf == clip.num_frames
        # the frame fetch normalizes rotations (NLerp, even at blend 0); VBR-decoded ones are off
        # unit length by up to ~1e-2, which would otherwise scale child offsets in model space
        f83 = f83.copy()
        f83[..., 3:7] /= np.linalg.norm(f83[..., 3:7], axis=-1, keepdims=True)
        local = compose(pose83[k], f83)                        # sk83 evaluated local transforms
        target = decompose(pose81, local)                      # Skate 1 clip values giving them
        # translation rule
        moved = np.abs(local[:, :, 7:10] - pose83[k][:, 7:10]).max(axis=(0, 2))
        rest = (moved < 1e-4) & bool(args.s1_bone_lengths)
        rest[0] = False
        target[:, rest, 7:10] = 0.0
        # the intended result in Skate 1 (rest bones: Skate 1's bone length)
        intended = local.copy()
        intended[:, rest, 7:10] = pose81[rest, 7:10]
        # masks
        parts = []
        bitfield = clip.bitfield
        if bitfield & PHASE and not args.no_loop_fallback:
            bitfield |= LOOP
        channel = bool(bitfield & CHANNEL)
        sk83_parts = {pt.part_index: pt for pt in clip.parts}
        plan = []          # [pi, first, cnt, masks, s16, coefs, float_rot]
        for pi, (pname, first, cnt) in enumerate(s1.parts):
            v = target[:, first:first + cnt]
            m = [0] * 6
            for i in range(cnt):
                if np.abs(v[:, i, 0:3] - 1.0).max() > 1e-5:
                    m[i >> 5] |= 1 << (i & 31)
                if qangle(v[:, i, 3:7], np.array([0, 0, 0, 1.0])).max() > 1e-4:
                    m[2 + (i >> 5)] |= 1 << (i & 31)
                if not rest[first + i] and np.abs(v[:, i, 7:10]).max() > 0.0:
                    m[4 + (i >> 5)] |= 1 << (i & 31)
            coefs = None
            if channel:
                pt = sk83_parts.get(pi)
                coefs = vbr_channel_coefs(d, pt) if pt is not None else None
                if coefs is None:
                    coefs = [0.0] * cnt
            if not any(m) and not channel:
                continue
            s16_bones = v[:, 1:] if first == 0 else v          # the output's bone 0 is always f32
            tmax = float(np.abs(s16_bones[..., 7:10]).max()) if s16_bones.shape[1] else 0.0
            s16 = tmax < 32767.0 / TSCALE
            if not s16:
                stats["parts_float_trans"] += 1
            plan.append([pi, first, cnt, m, s16, coefs, bool(args.float_rot)])
        # rotation storage per part: QuatCompress unless a joint then moves more than --pos-tol from
        # where f32 rotations put it (greedy: the part of the worst joint or its nearest ancestor
        # part still compressed switches to f32, until every joint is within the tolerance)
        if not args.float_rot:
            qc = target.copy()
            qc[..., 3:7] = quat_decompress(quat_compress(target[..., 3:7].reshape(-1, 4))).reshape(target.shape[:2] + (4,))
            exact = model_space(parents, compose(pose81, target))
            part_of = {}
            for e in plan:
                for i in range(e[2]):
                    part_of[e[1] + i] = e
            # a part whose own worst rotation error exceeds --rot-tol (end bones: no joint shows it)
            for e in plan:
                rb = [e[1] + i for i in range(e[2]) if (e[3][2 + (i >> 5)] >> (i & 31)) & 1]
                if rb and qangle(qc[:, rb, 3:7], target[:, rb, 3:7]).max() > args.rot_tol:
                    e[6] = True
                    stats["parts_float_rot"] += 1
            while True:
                sim = target.copy()
                for e in plan:
                    if not e[6]:
                        sim[:, e[1]:e[1] + e[2], 3:7] = qc[:, e[1]:e[1] + e[2], 3:7]
                err = np.linalg.norm(model_space(parents, compose(pose81, sim)) - exact, axis=-1).max(axis=0)
                b = int(np.argmax(err))
                if err[b] * 1000.0 <= args.pos_tol:
                    break
                j, e = b, None
                while j >= 0:
                    c = part_of.get(j)
                    if c is not None and not c[6]:
                        e = c
                        break
                    j = -1 if j == 0 else (parents[j] if parents[j] >= 0 else 0)
                if e is None:
                    break
                e[6] = True
                stats["parts_float_rot"] += 1
        if not args.float_rot:
            stats["parts_float_rot_batch_align"] += align_rotation_storage(plan)
        for pi, first, cnt, m, s16, coefs, float_rot in plan:
            stats["parts"] += 1
            parts.append((pi, part_bytes(target[:, first:first + cnt], pi, m, s16, float_rot, coefs, first == 0)))
        # clip record body
        nparts = len(parts)
        hdr_len = 56 + 4 * nparts
        body = bytearray(bytes(hdr_len))
        body += bytes((-len(body)) % 16)
        offs = []
        for pi, pb in parts:
            offs.append(len(body))
            body += pb
        # blend pose parts (4-byte aligned table, then the parts)
        bpp = blend_pose_parts(d, clip)
        bpp_off = len(body)
        body += bytes(4 * len(bpp))
        pofs = []
        for pn, mn, keys in bpp:
            name = A.decode_name(pn, 0)
            fixed = []
            for t, fr in keys:
                if name in ("LEFTHAND", "RIGHTHAND") and fr >= s1_hand_frames:
                    if fr >= s3_hand_frames:
                        raise SystemExit("%s: hand key %d past Skate 3's %d hand poses" % (r.name, fr, s3_hand_frames))
                    hand_keys[(name, fr)] += 1
                if name == "FACE" and fr >= s1_face_frames:
                    raise SystemExit("%s: face key %d past Skate 1's %d face poses" % (r.name, fr, s1_face_frames))
                fixed.append((t, fr))
            pofs.append(len(body))
            body += pn + mn + struct.pack(">I", len(fixed)) + b"".join(struct.pack(">hH", t, f) for t, f in fixed)
        for i, po in enumerate(pofs):
            struct.pack_into(">I", body, bpp_off + 4 * i, po)
        body += bytes((-len(body)) % 16)
        attr_off = len(body)
        attrs, nattr = attributes_blob(d, clip)
        body += attrs
        bitfield = (bitfield & ~0x3FFFF00) | (nparts << 8) | (len(bpp) << 13)
        assert (bitfield & 0xFF) == nattr
        # header: sk83 trajectory deltas and timing, verbatim
        o = clip.rec.data_offset
        struct.pack_into(">8f", body, 0, *struct.unpack_from(">8f", d, o))
        struct.pack_into(">3f", body, 32, *struct.unpack_from(">3f", d, o + 32))
        struct.pack_into(">3I", body, 44, attr_off if nattr else 0, bpp_off if bpp else 0, bitfield)
        for i, of in enumerate(offs):
            struct.pack_into(">I", body, 56 + 4 * i, of)
        recs.append((r.name, rec_bytes(HT_CLIP, SK81_FORMAT, r.name, body)))

        # ---- measure: decode the written record as Skate 1 does
        rb = recs[-1][1]
        dec = read_clip81(rb, 0, s1.parts)
        got = compose(pose81, dec)
        codec_r = qangle(dec[..., 3:7], target[..., 3:7])
        codec_t = np.linalg.norm(dec[..., 7:10] - target[..., 7:10], axis=-1)
        res_r = qangle(got[..., 3:7], local[..., 3:7])
        res_t = np.linalg.norm(got[..., 7:10] - intended[..., 7:10], axis=-1)
        rig_t = np.linalg.norm(got[..., 7:10] - local[..., 7:10], axis=-1)
        pos83 = model_space(parents, local)
        pos81 = model_space(parents, got)
        mpos = np.linalg.norm(pos81 - pos83, axis=-1)[:, 1:]
        sc = np.abs(got[..., 0:3] - local[..., 0:3]).max()
        rows.append([k, r.name, nf, clip.fps, nparts, len(rb), int(rest.sum()),
                     "%.4f" % codec_r.max(), "%.4f" % codec_r.mean(), "%.3f" % (codec_t.max() * 1000), "%.3f" % (codec_t.mean() * 1000),
                     "%.4f" % res_r.max(), "%.4f" % res_r.mean(), "%.3f" % (res_t.max() * 1000), "%.3f" % (res_t.mean() * 1000),
                     "%.2f" % (rig_t.max() * 1000), "%.2f" % (mpos.max() * 1000), "%.2f" % (mpos.mean() * 1000), "%.1e" % sc,
                     hex(clip.bitfield), hex(bitfield)])
        stats["frames"] += nf
        if n_done % 100 == 0:
            print("  %d/%d %s" % (n_done, len(clip_list), r.name))

    # nodes as stored (PhaseBlend / SelectionSpace layouts are identical in both games' readers)
    nodes = []
    for k, r in want:
        if r.type in (HT_PHASEBLEND, HT_SELECTION):
            d = dbs[k].data
            nodes.append((r.name, rec_bytes(r.type, SK81_FORMAT, r.name, d[r.data_offset:r.offset + r.size])))

    # database: DBINFO, the Skate 1 hierarchy (bytes as Skate 1 stores them), clips, nodes, end
    hier_rec = bytearray(s1raw[hier.offset:hier.offset + hier.size])
    struct.pack_into(">I", hier_rec, 12, 0)
    body = bytearray(hier_rec)
    for _, rb in recs + nodes:
        body += rb
    info = struct.pack(">IIII", 0x30 + len(body), HT_DBINFO, 0, 0) + struct.pack(">6I", *A.name_words("OFFBOARD")) + bytes(8)
    out = info + bytes(body) + bytes(16)
    path = os.path.join(args.out, "SkaterOffBoardDB.abin")
    open(path, "wb").write(out)
    for side in HAND_SIDES:
        open(os.path.join(args.out, "SkaterOffBoard%sHand.abin" % side), "wb").write(hand_dbs[side][0])

    # checks: the toolkit reads it; names; limits
    chk = A.Database(out)
    names = [r.name for r in chk.records if r.type != HT_HIER]
    dup = [n for n, c in collections.Counter(names).items() if c > 1]
    collide = sorted(set(names) & s1_names)
    nclips = sum(1 for r in chk.records if r.type == HT_CLIP)
    open(os.path.join(args.out, "clip_names.txt"), "w", newline="\n").write("\n".join(sorted(names)) + "\n")

    hdr = ["db", "clip", "frames", "fps", "parts", "bytes", "rest_bones",
           "codec_rot_max_deg", "codec_rot_mean_deg", "codec_trans_max_mm", "codec_trans_mean_mm",
           "result_rot_max_deg", "result_rot_mean_deg", "result_trans_max_mm", "result_trans_mean_mm",
           "rig_trans_max_mm", "model_pos_max_mm", "model_pos_mean_mm", "scale_err", "sk83_bitfield", "sk81_bitfield"]
    with open(os.path.join(args.out, "errors.tsv"), "w", newline="\n") as f:
        f.write("\t".join(hdr) + "\n")
        for r_ in rows:
            f.write("\t".join(str(x) for x in r_) + "\n")
    with open(os.path.join(args.out, "hand_pose_keys.tsv"), "w", newline="\n") as f:
        f.write("pose\tkeys_left\tkeys_right\n")
        for fr in range(s1_hand_frames, s3_hand_frames):
            l, rr = hand_keys[("LEFTHAND", fr)], hand_keys[("RIGHTHAND", fr)]
            if l or rr:
                f.write("%d\t%d\t%d\n" % (fr, l, rr))

    col = lambda i: np.array([float(r_[i]) for r_ in rows])
    worst = lambda i: max(rows, key=lambda r_: float(r_[i]))[1]
    summ = collections.OrderedDict([
        ("output", path), ("bytes", len(out)), ("clips", nclips), ("frames", stats["frames"]),
        ("PhaseBlend", sum(1 for _, r in want if r.type == HT_PHASEBLEND)),
        ("SelectionSpace", sum(1 for _, r in want if r.type == HT_SELECTION)),
        ("from OnBoard.abin", sum(1 for k, _ in want if k == "OnBoard")),
        ("rotation storage", "f32" if args.float_rot else "QuatCompress u32"),
        ("translations", "rest bones -> Skate 1 length, animated -> sk83" if args.s1_bone_lengths else "sk83 local (every bone)"),
        ("parts written", stats["parts"]),
        ("parts with f32 rotations (--rot-tol / --pos-tol)", stats["parts_float_rot"]),
        ("parts promoted to f32 so packed / f32 rotations never share a vector-fetch batch", stats["parts_float_rot_batch_align"]),
        ("parts with f32 translations (range > 4 m)", stats["parts_float_trans"]),
        ("codec rot max / mean of clip means (deg)", "%.4f / %.4f (%s)" % (col(7).max(), col(8).mean(), worst(7))),
        ("codec trans max / mean (mm)", "%.3f / %.3f (%s)" % (col(9).max(), col(10).mean(), worst(9))),
        ("result vs sk83 local rot max / mean (deg)", "%.4f / %.4f" % (col(11).max(), col(12).mean())),
        ("result vs intended trans max / mean (mm)", "%.3f / %.3f" % (col(13).max(), col(14).mean())),
        ("rig (bone length) trans difference max (mm)", "%.2f (%s)" % (col(15).max(), worst(15))),
        ("model-space joint position vs sk83 max / mean (mm)", "%.2f / %.2f (%s)" % (col(16).max(), col(17).mean(), worst(16))),
        ("duplicate names", dup), ("names also in Skate 1 animationDB", collide),
        ("clips <= MAX_ANIMS_PER_DB 2048", nclips <= 2048),
        ("hand keys past Skate 1's %d poses (SkaterOffBoard*Hand.abin)" % s1_hand_frames,
         dict((("%s %d" % kk), v) for kk, v in sorted(hand_keys.items()))),
    ])
    with open(os.path.join(args.out, "report.md"), "w", newline="\n") as f:
        f.write("# SkaterOffBoardDB.abin conversion report\n\n| item | value |\n|---|---|\n")
        for kk, v in summ.items():
            f.write("| %s | %s |\n" % (kk, v))
    for kk, v in summ.items():
        print("%s: %s" % (kk, v))
    if dup or collide:
        raise SystemExit("name collisions")


if __name__ == "__main__":
    main()
