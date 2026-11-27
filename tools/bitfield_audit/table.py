"""Prints the per-record markdown table for docs/bitfield_audit.md from bf.json + the classification."""
import json, sys, collections

d = json.load(open(sys.argv[1]))
recs = collections.OrderedDict()
for o in d:
    recs.setdefault((o['file'], o['record'], o['rline']), []).append(o)

# record (last name component or anon path) -> (class, access, decision)
A = 'a'
C = {
 'BasicCommand': (A, 'anim command words built and read by the ACS job through the named fields; every command class has mType:5 first, so GetType through any of them reads the same bits', 'fine'),
 'DataCommand': (A, 'as BasicCommand', 'fine'),
 'FetchCommand': (A, 'as BasicCommand', 'fine'),
 '_AptValueGC_MemItem::<anon union@99>::<anon struct@101>': ('b', 'free GC block shares the AptValue flag word: bIsAllocated overlays AptValue::mbIsAllocated (both bit 0 on PC, bit 31 on Xbox); DOGMA writes nSize as a plain word', 'fixed earlier (63a10a2): GetSize shifts on PC'),
 '_AptValueGC_MemItem::<anon union@99>::<anon struct@108>': ('b', 'as above', 'fixed earlier (63a10a2)'),
 'AptObject': (A, 'named fields only', 'fine'),
 'AptValue::<anon union@131>::<anon struct@133>': (A, 'union with mnValueData; mnValueData is only used for its address (StaticInitialize offset probe); flags/refcount/type via the named fields; never in file data (.const items are AptConstantTable {eType; value} plain words, converter-swapped)', 'fine; overlap with the GC free-block word checked (bit 0 = allocated on both views)'),
 'AptCharacterInst': (A, 'named field (enum bit-field, signed: values <= 17)', 'fine'),
 'AptCharacterSpriteInstBase': (A, 'named fields', 'fine'),
 'AptRenderItem': (A, 'named fields', 'fine'),
 'AptRenderItemDynamicText': (A, 'named fields', 'fine'),
 'AptCharacterShapeData_t': ('c', '16-bit flag word of AptCharacter in .apt data', 'converter re-packs the bits (fmt_apt.cpp flags())'),
 'AptCharacterBitmapData_t': ('c', 'as above', 'converter re-packs'),
 'AptCharacterData_t': ('c', 'as above', 'converter re-packs'),
 'AptCIH': (A, 'named fields', 'fine'),
 'AptPseudoData_t': (A, 'named fields (pool object built at runtime)', 'fine'),
 'Vault::DataBlock': (A, 'built at runtime by Set(); not part of the vault file image', 'fine (vault verified 7d9322c)'),
 'tSerializedTableVar': ('b*', 'whole byte written into / read from the Lua table serialisation buffer (activity state blobs)', 'self-consistent: written and read by the PC build only; a console save blob would not read back (not supported anyway)'),
 'DataProvider': (A, 'named fields', 'fine'),
 'IRestoreable::RestoreData::StaticFrameRestoreData': (A, 'named fields', 'fine'),
 'IRestoreable::RestoreData': (A, 'named fields', 'fine'),
 'DataBuffer': (A, 'named fields', 'fine'),
 'FrameHeader': ('b*', 'replay frame headers in the dataman buffers; serialised whole by Serializer (replay save/upload)', 'self-consistent (PC writes and reads)'),
 'StaticDataTracker::Implementation::StaticDataHeader': ('b*', 'as FrameHeader', 'self-consistent'),
 'Subframe': ('b*', 'as FrameHeader', 'self-consistent'),
 'ref_count_sp': (A, 'named fields', 'fine'),
 'vechashmap_base': (A, 'named fields', 'fine'),
 'Data': None,  # resolved per file below
 'Group': ('b*', 'eventsys pipe group; Serialize/Deserialize of pipe buffers; the only loader (EventSequencer::RegisterEngines) has no caller in the game', 'self-consistent; no shipped data reaches it'),
 'Connection': (A, 'named fields', 'fine'),
 'GameTalkProtocol::Flags': (A, 'named fields', 'fine'),
 'PriorityQueueEntry::<anon union@108>::<anon struct@114>': ('b', 'union with the 64-bit mValue/mSubmissionId compared/CAS-ed as a word', 'fixed earlier (fe035e7): declared bottom-up on little-endian hosts'),
 'PriorityQueueEntry::<anon union@108>::<anon struct@123>': ('b', 'Xbox branch of the above', 'fixed earlier (fe035e7)'),
 'cParticleBucket': (A, 'named field', 'fine'),
 'PPM_API::HandleInfo::<anon struct@121>': (A, 'named fields', 'fine'),
 'SNDPACKET': (A, 'filled field by field by the stream players', 'fine'),
 'SNDPACKETENTRY': (A, 'named fields', 'fine'),
 'FoldDownMapper::FoldDownMap': (A, 'named fields', 'fine'),
 'tInputOpCodeBase': (A, 'input-map byte code compiled at runtime from text; union members all start with opcode:6', 'fine'),
 'tInputOpCodeBinary': (A, 'as above', 'fine'),
 'tInputOpCodeBranch': (A, 'as above', 'fine'),
 'tInputOpCodeLoad': (A, 'as above', 'fine'),
 'tInputOpCodeUnary': (A, 'as above', 'fine'),
 'Queue::EventDataQueue': (A, 'named field', 'fine'),
 'FRAG_INFO': (A, 'named fields', 'fine'),
 '_tokenorptr': (A, 'union with char l/r, but only .left/.right (named) are read', 'fine'),
 '_DcUnpackLut': (A, 'named fields', 'fine'),
 'CompressedNormal::<anon struct@105>': ('b*', 'union; .value written to / read from Sk8::ByteStream (sim command records, debug recordings)', 'self-consistent (PC writes and reads); no shipped data'),
 'tVehicleReplayData': (A, 'named fields (replay data provider)', 'fine'),
 'tEntityLivingWorldID': ('b', 'operator unsigned int / constructor from unsigned int read the raw word', 'fixed earlier (c94e844)'),
 'tShape': ('c', 'font .gfn shape header read by a raw cast', 'converter re-packs both words (fmt_font.cpp); re_arena_viewer.cpp copy is a tool'),
 '_D3DBLENDSTATE': ('c', 'blend words of RWG_BLENDSTATE arena objects, also decoded by RW4_BLEND_* masks', 'PC header declares SrcBlend first = the Xenos register order from bit 0 (the XDK header lists them top-down for the MSB-first compiler); converter swaps the word'),
}
PATHI = ('c', 'PathFinder .mpf music map structs, read in place', 'fixed earlier (b58bba3): declared per host order, byte-for-byte checked')
DEFAULT = (A, 'named fields only (in-memory state)', 'fine')

def cls(f, r):
    last = r if r else '(file scope)'
    key = r.split('::', 0)[0] if r else ''
    if 'path/5.03.00-sk8' in f:
        return PATHI
    if key in C and C[key]:
        return C[key]
    tail = r.split('::')[-1] if r else ''
    if tail in C and C[tail]:
        return C[tail]
    for k, v in C.items():
        if v and r.endswith(k):
            return v
    if 'eventsyspipe.h' in f:
        return C['Group']
    return DEFAULT

counts = collections.Counter()
rows = []
for (f, r, l), v in recs.items():
    c = cls(f, r)
    counts[c[0]] += 1
    rows.append('| `%s` | %s:%s | %d | %s | %s | %s |' % (r or '(anon)', f, v[0]['line'], len(v), c[0], c[1], c[2]))
print('counts', dict(counts), 'fields', len(d), 'records', len(recs), file=sys.stderr)
print('| record | file:line | bit-fields | class | storage access | decision |')
print('|---|---|---|---|---|---|')
print('\n'.join(rows))
