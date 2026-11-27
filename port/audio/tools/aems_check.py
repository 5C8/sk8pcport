"""Structure walk of the AEMS module part of every shipped module bank (.abk, 'ABKC'), big-endian, in the layout
rwaudiocore reads it (aemsdef.h; saemsamb.cpp SNDAEMS_addmodulebank, saems.cpp SNDAEMSI_resolvemodulebank,
InterpretModule, SNDAEMSI_CreateModuleInstance and the SNDAEMSI_update* component functions). Marks every byte the
walk reaches, reports what is left, and lists the multi-byte fields the converter (port/converter/src/
fmt_aud_aems.cpp) makes little-endian. The Snd10 sample bank ('S10A' table + SNR samples, [sfxbankoffset,
+ sfxbanksizepadded)) is not part of the module part: the converter reverses its header words and offset table
(aems_expected.py), the samples are byte streams.

Bank image:
  ModuleBank header (92): id[4], ver, 3 x AIMEX version, platform, targetType (u8), u16 nummodules, 12 s32 (crc,
    id, sizes, offsets), 5 run-time words, CListDNode (2 words), tweak header pointer.
  Modules at moduleoffset (60 each + one s32 data offset per player and class controller): id, ClassHandle (2
    words), ClassConstructorClient (4 words), s16 cur / max instances, u16 numGlobals / numFunctions, u8
    numPlayers, classDestructorPresent, classDataPresent, numClassControllers, pcode, pdata, datasize,
    destroydataoffset (s32), CListDStack.
  Bytecode at pcode: per component u8 type, u8 route count, 2 pad bytes, route count x (s32 source, s32
    destination), s32 size of the component's state; type 0xFF (+ 3 bytes) ends the module.
  Module data at pdata (datasize): MODULEINSTANCE (24, run-time), then the component states in bytecode order,
    each the size its instruction gives; the state layouts (narrow fields, variable parts) are in COMPONENTS.
  Static data: the TABLE (u8 sizeofentry, pad, u16 numentries, s32 min, max, f32 resolution, entries of
    sizeofentry bytes) and SAMPLEGROUP (s32 count, Snd10SampleEntry x count: s16 sampleNum, u8 priority, u8
    azimuth[5], s32 streamFileOffset) records the components' pointers reach through the static data fixups.
  After the sample bank: function fixups (s32 count + u32 offsets), static data fixups (s32 count + u32 offsets),
    interface references (s32 count + 12 each: s32 handleOffset, s32 IDOffset, u8 type, 3 pad) and the IDs they
    name (s16 systemCrc, s16 interfaceCrc, NUL-terminated name).

usage: python -I aems_check.py <data root (holds data\\audio) | dir of .abk files>
"""
import sys, os, struct, collections

A4 = lambda x: (x + 3) & ~3
HDR_SIZE = 92
MODULE_SIZE = 60
INSTANCE_HDR = 24

TYPE_NAMES = ['ClassDestructor', 'ClassData', 'GlobalVariable', 'Create', 'Destroy', 'CallFunction', 'Counter',
              'Random', 'RandomShuffle', 'RandomWeighted', 'RangeTrig', 'DelayTrig', 'StateGen', 'Merge', 'Envelope',
              'Table', 'DelayLine', 'Mux', 'Demux', 'Min', 'Max', 'Scale', 'Add', 'Subtract', 'Multiply', 'Divide',
              'Modulo', 'Player', 'Oscillator', 'Ramp', 'AddMax', 'SubtractMin', 'MultiplyMax', 'Min2', 'Max2',
              'Scale2', 'Add2', 'Function', 'ControlClass', 'SetGlobalVariable']


class WalkError(Exception):
    pass


def layout(t, b, c, size):
    """The narrow fields of a component state at c: (offset in the state, width) for every field that is not a
    32-bit word (width 1 = byte, 2 = 16-bit), the expected state size, and the pointer fields the static data
    fixups may reach ({offset in state: record kind}). Every other byte of the state is part of a 32-bit word."""
    u8 = lambda o: b[c + o]
    u16 = lambda o: struct.unpack_from('>H', b, c + o)[0]
    s16 = lambda o: struct.unpack_from('>h', b, c + o)[0]
    narrow = []
    ptrs = {}

    def by(o, n=1):
        narrow.extend((o + i, 1) for i in range(n))

    def hw(o):
        narrow.append((o, 2))

    if t == 0:      # ClassDestructorState: ClassDestructorClient (16), triggered
        exp = 20
    elif t == 1:    # ClassDataState: FunctionClient (16), u8 numOutputs, pad[3], value[numOutputs]
        by(16, 4); exp = 20 + 4 * u8(16)
    elif t == 2:    # GlobalVariableState: GlobalVariableHandle (8), FunctionClient (16), globalValue
        exp = 28
    elif t == 3:    # CREATESTATE
        exp = 4
    elif t == 4:    # DESTROYSTATE: pModule, pModuleInstance, pClass, triggered
        exp = 16
    elif t == 5:    # CallFunctionState: FunctionHandle (8), u8 clamp, u8 num, pad[2]; [clamp descs]; triggered, params
        by(8, 4); n = u8(9); exp = 12 + (8 * n if u8(8) else 0) + 4 + 4 * n
    elif t == 6:    # COUNTERSTATE: min, max, value, s8 direction, pad[3], triggered, override
        by(12, 4); exp = 24
    elif t == 7:    # RANDOMSTATE
        exp = 16
    elif t == 8:    # RANDOMSHUFFLESTATE: u16 inputoffset, u8 entry size, s8 avoidrepeat, min, u16 index, u16 range,
        #             outputcurrent, numberset (range entries), then the inputs at inputoffset
        hw(0); by(2, 2); hw(8); hw(10)
        es, rng, io = u8(2), u16(10), u16(0)
        if es not in (1, 2):
            raise WalkError('shuffle entry size %d' % es)
        if io != A4(16 + es * rng):
            raise WalkError('shuffle inputoffset %d, range %d x %d' % (io, rng, es))
        # the number set fills [16, inputoffset): range entries, sometimes one more (the tool wrote 0..range;
        # the code deals indices below range only), else zero pad up to the word
        if es == 1:
            by(16, io - 16)
        else:
            for i in range((io - 16) // 2):
                hw(16 + 2 * i)
        exp = io + 4
    elif t == 9:    # RANDOMWEIGHTEDSTATE: ptable, min, range, outputcurrent, triggered
        ptrs[0] = 'table'; exp = 20
    elif t == 10:   # RANGETRIGSTATE: 4 s32, s8 hastripped, s8 output, pad[2], input
        by(16, 4); exp = 24
    elif t == 11:   # DELAYTRIGSTATE: f32 curtime, s8 output, pad[3], triggered, delaytime
        by(4, 4); exp = 16
    elif t == 12:   # STATEGENSTATE: u16 inputoffset, u8 numinputs, pad, outputcurrent, outputvalue[n], inputs
        hw(0); by(2, 2); n = u8(2)
        if u16(0) != 8 + 4 * n:
            raise WalkError('stategen inputoffset %d for %d inputs' % (u16(0), n))
        exp = 8 + 8 * n
    elif t in (13, 17, 19, 20, 22):     # MERGE / MUX / MIN / MAX / ADD: u8 numinputs, pad[3], inputs
        by(0, 4); n = u8(0); exp = 4 + 4 * n + (4 if t == 17 else 0)    # the mux has its control first
    elif t == 14:   # ENVELOPESTATE: u16 inputoffset, s8 prevcontrol, u8 cursegment, 3 f32, u8 numsegments, pad,
        #             s16 releasesegment, f32 initialvalue, segments (2 f32), control input
        hw(0); by(2, 2); by(16, 2); hw(18); n = u8(16)
        if u16(0) != 24 + 8 * n:
            raise WalkError('envelope inputoffset %d for %d segments' % (u16(0), n))
        exp = 24 + 8 * n + 4
    elif t == 15:   # TABLESTATE: ptable, previnputvalue, outputvalue, inputvalue
        ptrs[0] = 'table'; exp = 16
    elif t == 16:   # DELAYLINESTATE: 4 u16 (inputoffset, maxslots, inputslot, outputslot), prevdelaytime,
        #             delayline[maxslots], inputs (inputvalue, delaytime)
        for o in (0, 2, 4, 6):
            hw(o)
        if u16(0) != 12 + 4 * u16(2):
            raise WalkError('delayline inputoffset %d for %d slots' % (u16(0), u16(2)))
        exp = 12 + 4 * u16(2) + 8
    elif t == 18:   # DEMUXSTATE: u8 numoutputs, pad, s16 prevcontrol, control, value, outputs
        by(0, 2); hw(2); exp = 12 + 4 * u8(0)
    elif t == 21:   # SCALESTATE: u8 numinputs, pad[3], f32 scalereciprocal, inputs
        by(0, 4); exp = 8 + 4 * u8(0)
    elif t in (23, 24, 25, 26, 33, 34, 36):    # two inputs
        exp = 8
    elif t == 27:   # PLAYERSTATE: pModuleBank, psamplegroup, pSamplePlayer, s8 prevplaycontrol[2], u8 numinputs,
        #             u8 updateoutputs, s8 sampletype, u8 numuseroutputs, pad[2], sampleselect, playcontrol;
        #             numinputs PLAYERINPUTSTATE (u8 type, pad[3], prevvalue, value), [PLAYEROUTPUTS], [USER]
        by(12, 8); ptrs[4] = 'samplegroup'; n = u8(14)
        for i in range(n):
            by(28 + 12 * i, 4)
        exp = 28 + 12 * n + (8 if u8(15) else 0) + (32 if u8(17) else 0)
    elif t == 28:   # OSCILLATORSTATE: u8 waveform, pad[3], f32 percentofcycle, period, amplitude
        by(0, 4); exp = 16
    elif t == 29:   # RAMPSTATE
        exp = 28
    elif t == 30:   # ADDMAXSTATE: u8 numinputs, pad[3], maxvalue, inputs
        by(0, 4); exp = 8 + 4 * u8(0)
    elif t in (31, 32, 35):     # SUBTRACTMIN / MULTIPLYMAX / SCALE2: one setting, two inputs
        exp = 12
    elif t == 37:   # FunctionState: FunctionHandle (8), FunctionClient (16), u8 numParameters, u8 triggered, pad[2],
        #             value[numParameters]
        by(24, 4); exp = 28 + 4 * u8(24)
    elif t == 38:   # ControlClassState: ClassHandle (8), pClass, u8 clamp, u8 num, pad[2]; [clamp descs];
        #             constructor / destructor triggers, params
        by(12, 4); n = u8(13); exp = 16 + (8 * n if u8(12) else 0) + 8 + 4 * n
    elif t == 39:   # SetGlobalVariableState: GlobalVariableHandle (8), min, max, prev, value
        exp = 24
    else:
        raise WalkError('component type %d' % t)
    if exp != size:
        raise WalkError('%s state %d bytes, the bytecode says %d' % (TYPE_NAMES[t], exp, size))
    return narrow, ptrs


def walk(b):
    """Walks a module bank image. Returns (swaps, seen, info): swaps = [(offset, width)] of every multi-byte field of
    the module part, seen = bytearray (1 per byte the walk reached), info = counters."""
    if b[:4] != b'ABKC':
        raise WalkError('no ABKC')
    seen = bytearray(len(b))
    swaps = []
    info = collections.Counter()

    def mark(o, n, w=0):
        if o < 0 or o + n > len(b):
            raise WalkError('field at %d+%d outside the file' % (o, n))
        for i in range(o, o + n):
            if seen[i]:
                raise WalkError('byte %d reached twice' % i)
            seen[i] = 1
        if w:
            for k in range(o, o + n, w):
                swaps.append((k, w))

    s32 = lambda o: struct.unpack_from('>i', b, o)[0]
    u32 = lambda o: struct.unpack_from('>I', b, o)[0]

    # ModuleBank
    nummodules = struct.unpack_from('>H', b, 10)[0]
    (debugcrc, uniqueid, totalsize, residentsize, moduleoffset, sfxbankoffset, sfxbanksizepadded, midibankoffset,
     midibanksizepadded, funcfixupoffset, staticdatafixupoffset, interfaceOffset) = struct.unpack_from('>12i', b, 12)
    mark(0, 10); mark(10, 2, 2); mark(12, HDR_SIZE - 12, 4)
    if totalsize != len(b):
        raise WalkError('totalsize %d, file %d' % (totalsize, len(b)))
    if midibankoffset or midibanksizepadded:
        raise WalkError('midi bank')
    if b[60:HDR_SIZE] != b'\0' * 4 + b'\xff' * 8 + b'\0' * 20:
        raise WalkError('run-time header fields not as shipped')
    if moduleoffset != HDR_SIZE:
        raise WalkError('moduleoffset %d' % moduleoffset)
    info['platform %d target %d' % (b[8], b[9])] += 1

    # sample bank: not module data (left as is), only checked to be where the header says
    if sfxbankoffset:
        if b[sfxbankoffset:sfxbankoffset + 4] != b'S10A' or sfxbankoffset != residentsize:
            raise WalkError('sample bank at %d' % sfxbankoffset)
        for i in range(sfxbankoffset, sfxbankoffset + sfxbanksizepadded):
            seen[i] = 2
        if funcfixupoffset != sfxbankoffset + sfxbanksizepadded:
            raise WalkError('tables not right after the sample bank')

    # modules
    o = moduleoffset
    modules = []
    for i in range(nummodules):
        (mid, ch0, ch1, cc0, cc1, cc2, cc3, cur, mx, ng, nf, npl, cdp, cdap, ncc, pcode, pdata, datasize,
         destroyoff, mis) = struct.unpack_from('>iII4IhhHHBBBBIIiiI', b, o)
        if ch0 or ch1 or cc0 or cc1 or cc2 or cc3 or cur or mis:
            raise WalkError('module %d run-time fields not zero' % i)
        mark(o, 28, 4); mark(o + 28, 8, 2); mark(o + 36, 4); mark(o + 40, 20, 4)
        n = npl + ncc
        offs = struct.unpack_from('>%di' % n, b, o + MODULE_SIZE)
        mark(o + MODULE_SIZE, 4 * n, 4)
        modules.append(dict(ng=ng, nf=nf, npl=npl, cdp=cdp, cdap=cdap, ncc=ncc, pcode=pcode, pdata=pdata,
                            datasize=datasize, destroyoff=destroyoff, offs=offs))
        o += MODULE_SIZE + 4 * n
    info['modules'] += nummodules

    # bytecode + module data
    comp_at = {}     # bank offset of a component state -> (type, size)
    pointer_fields = {}   # bank offset of a pointer field -> record kind
    for mi, m in enumerate(modules):
        p = m['pcode']
        c = m['pdata']
        if any(b[c:c + INSTANCE_HDR]):
            raise WalkError('module %d instance header not zero' % mi)
        mark(c, INSTANCE_HDR, 4)
        c += INSTANCE_HDR
        types = []
        while b[p] != 0xFF:
            t, nr = b[p], b[p + 1]
            mark(p, 4)
            if b[p + 2] or b[p + 3]:
                raise WalkError('instruction pad not zero')
            mark(p + 4, 8 * nr, 4)
            for r in range(nr):
                src, dst = struct.unpack_from('>ii', b, p + 4 + 8 * r)
                if (src != -1 and src & 3) or dst & 3:
                    raise WalkError('route not word aligned')
            size = s32(p + 4 + 8 * nr)
            mark(p + 4 + 8 * nr, 4, 4)
            if size <= 0 or size & 3 or c + size > m['pdata'] + m['datasize']:
                raise WalkError('component size %d' % size)
            narrow, ptrs = layout(t, b, c, size)
            nset = set()
            for no, w in narrow:
                mark(c + no, w, w if w > 1 else 0)
                nset.update(range(no, no + w))
            for k in range(0, size, 4):
                if not any(x in nset for x in range(k, k + 4)):
                    mark(c + k, 4, 4)
                elif not all(x in nset for x in range(k, k + 4)):
                    raise WalkError('%s: narrow fields split a word at %d' % (TYPE_NAMES[t], k))
            for po, kind in ptrs.items():
                pointer_fields[c + po] = kind
            comp_at[c] = (t, size)
            types.append(t)
            info[TYPE_NAMES[t]] += 1
            c += size
            p += 4 + 8 * nr + 4
        mark(p, 4)
        if b[p + 1:p + 4] != b'\0\0\0':
            raise WalkError('end instruction')
        if c != m['pdata'] + m['datasize']:
            raise WalkError('module %d data %d bytes, components end at %d' % (mi, m['datasize'], c - m['pdata']))
        # the subscription records lead the data in CreateModuleInstance's order
        lead = [0] * m['cdp'] + [2] * m['ng'] + [1] * m['cdap'] + [37] * m['nf']
        if types[:len(lead)] != lead:
            raise WalkError('module %d subscription components out of order' % mi)
        if comp_at.get(m['pdata'] + m['destroyoff'], (None,))[0] != 4:
            raise WalkError('module %d destroy offset' % mi)
        for k, off in enumerate(m['offs']):
            want = 27 if k < m['npl'] else 38
            if comp_at.get(m['pdata'] + off, (None,))[0] != want:
                raise WalkError('module %d data offset %d is not a %s' % (mi, k, TYPE_NAMES[want]))

    # function fixups (none in the shipped banks: InterpretModule indexes sndaemsfuncs by type)
    nff = s32(funcfixupoffset)
    mark(funcfixupoffset, 4 + 4 * nff, 4)
    if nff:
        raise WalkError('function fixups')
    # static data fixups: each is one of the components' record pointers
    nsf = s32(staticdatafixupoffset)
    mark(staticdatafixupoffset, 4 + 4 * nsf, 4)
    targets = {}
    for k in range(nsf):
        f = u32(staticdatafixupoffset + 4 + 4 * k)
        if f not in pointer_fields:
            raise WalkError('static data fixup %d at %d is not a record pointer' % (k, f))
        kind = pointer_fields.pop(f)
        tgt = s32(f)
        if targets.setdefault(tgt, kind) != kind:
            raise WalkError('record at %d used as table and sample group' % tgt)
    if pointer_fields:
        raise WalkError('%d record pointers without a fixup' % len(pointer_fields))
    for tgt, kind in sorted(targets.items()):
        if kind == 'table':
            es, pad, ne = struct.unpack_from('>BBH', b, tgt)
            if es not in (1, 2, 4) or pad:
                raise WalkError('table at %d entry size %d' % (tgt, es))
            tmin, tmax, res = struct.unpack_from('>iif', b, tgt + 4)
            # numentries is a u16: a 65,536-entry table (0..65535 at resolution 1) stores 0
            if ne == 0:
                ne = 0x10000
            if res == 1.0 and ne != tmax - tmin + 1:
                raise WalkError('table at %d: %d entries for %d..%d' % (tgt, ne, tmin, tmax))
            info['tables resolution 1' if res == 1.0 else 'tables interpolated'] += 1
            mark(tgt, 2); mark(tgt + 2, 2, 2); mark(tgt + 4, 12, 4)
            mark(tgt + 16, es * ne, es if es > 1 else 0)
            mark(tgt + 16 + es * ne, A4(es * ne) - es * ne)
            info['tables %d' % es] += 1
        else:
            ne = s32(tgt)
            mark(tgt, 4, 4)
            for e in range(ne):
                q = tgt + 4 + 12 * e
                mark(q, 2, 2); mark(q + 2, 6); mark(q + 8, 4, 4)
            info['sample groups'] += 1
            info['sample entries'] += ne

    # interface references and their IDs
    nif = s32(interfaceOffset)
    mark(interfaceOffset, 4, 4)
    ids = set()
    for k in range(nif):
        q = interfaceOffset + 4 + 12 * k
        ho, ido, t = struct.unpack_from('>iiB', b, q)
        mark(q, 8, 4); mark(q + 8, 4)
        if t > 2 or ho & 3 or ho >= residentsize:
            raise WalkError('interface reference %d' % k)
        ids.add(ido)
    for ido in sorted(ids):
        e = b.index(b'\0', ido + 4)
        mark(ido, 4, 2); mark(ido + 4, e + 1 - ido - 4)
        name = b[ido + 4:e]
        if not name or any(ch < 0x20 or ch > 0x7E for ch in name):
            raise WalkError('interface name at %d' % ido)
    info['interfaces'] += nif

    # what is left: alignment padding only (zero): up to 15 bytes between records (code end / data start, the ID
    # names), up to 127 before the sample bank (128-aligned) and at the end of the file
    left = [i for i in range(len(b)) if not seen[i] and b[i]]
    if left:
        raise WalkError('%d non-zero bytes not reached, first at %d' % (len(left), left[0]))
    i = 0
    while i < len(b):
        if seen[i]:
            i += 1
            continue
        j = i
        while j < len(b) and not seen[j]:
            j += 1
        limit = 128 if j in (residentsize, len(b)) else 16
        if j - i >= limit:
            raise WalkError('%d-byte gap at %d' % (j - i, i))
        info['pad bytes'] += j - i
        i = j
    return swaps, seen, info


def iter_abk(root):
    if os.path.isfile(os.path.join(root, 'list.txt')):
        for line in open(os.path.join(root, 'list.txt')):
            fn = line.split('\t')[0].strip()
            if fn:
                yield fn, (lambda fn=fn: open(os.path.join(root, fn), 'rb').read())
        return
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    from xma_manifest import iter_blobs
    for label, name, get, path, off in iter_blobs(os.path.join(root, 'data', 'audio')):
        if name.lower().endswith('.abk'):
            yield label + ':' + name, get


def main(root):
    total = collections.Counter()
    n = bad = nbytes = 0
    for name, get in iter_abk(root):
        b = get()
        n += 1
        nbytes += len(b)
        try:
            swaps, seen, info = walk(b)
            total.update(info)
            total['swapped fields'] += len(swaps)
            total['module part bytes'] += sum(1 for x in seen if x != 2)
        except (WalkError, struct.error, IndexError, ValueError) as e:
            bad += 1
            print('%s: %s' % (name, e))
    for k, v in sorted(total.items()):
        print('  %-24s %d' % (k, v))
    print('%d banks (%d bytes), %d fail' % (n, nbytes, bad))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1]))
