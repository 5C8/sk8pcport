// Pegasus AI / navigation / world-painter types and EA::ArenaDictionary: AIPATHDATA, RAINDATA,
// NAVMESHDATA, DEPTHMAPDATA, WORLDPAINTERLAYERDATA, WORLDPAINTERQUADTREEDATA,
// WORLDPAINTERDICTIONARYDATA, ARENADICTIONARY. Layouts from packages/pegasus/0.0.22 and the game code
// that reads them; the statements about the shipped data hold for every instance (tests/pegasus).
//
// Sub-struct-relative pointers: AIPATHDATA and RAINDATA use pegasus FixupAddress(p, pV) with pV the
// *sub-struct* (path, node, branch group, intersection, road, pin, curve), not the object. The
// framework has no FieldKind for "offset from the enclosing struct", so they are swapped by the
// hooks as 32-bit slots; a RW4w64 pass must treat them as pointers relative to that struct.
//
// 0xDEDEDEDE fill: the exporter fills padding in AIPATHDATA and RAINDATA with 0xDE bytes. Such a run
// is the same in either byte order, so claim_fill() accepts exactly 0x00 / 0xDE bytes there after
// every field has been claimed; any other leftover byte still fails.
#include "pegasus_util.h"

namespace sk8 {

namespace {

using namespace peg;

enum : uint32_t {
    kWPQuadTree = 0x00EB0010,
    kWPDictionary = 0x00EB0011,
};

// Every byte of the object not claimed yet must be 0x00 or 0xDE (endian-neutral padding).
void claim_fill(SwapContext& c, const char* what) {
    for (uint32_t i = 0; i < c.size(); ++i) {
        if (c.claimed(i)) continue;
        const uint8_t b = c.r8(i);
        if (b != 0 && b != 0xDE) throw Error(strf("%s: undescribed data at 0x%X", what, i));
        c.claim(i, 1);
    }
}

// =============================================================================== AIPATHDATA

// Sk8::AIPath::AIPathID (sk8/code/ai/aipaths/aipathid.h:24-60, aipathid.cpp): 16 bytes read through
// native-width casts, so its multi-byte members are big-endian in the file and must be swapped:
//   byte 0 ProgressionPath (challengestatus.h:115: 0 ambient, 1 hero, 2 antihero, 3 test, 4 freeplay)
//   ambient: bytes 1-6 MAC address, 7-14 __int64 creation time (GetAmbientCreationTime, aipathid.cpp:911;
//            written by PathManager::Generate15byteUID, aipathmanager.cpp:1280), 15 counter
//   test:    bytes 1-4 u32 test index (GetTestIndex, aipathid.cpp:238), 5-13 description chars,
//            14-15 u16 suffix
//   others:  bytes 1-4 rank, step, challenge type, index (u8), 5-13 description, 14-15 u16 suffix
//            (GetSuffix, aipathid.cpp:254)
// GetHash / operator== use the four words only as a whole (host order on both sides).
void aipath_id(SwapContext& c, uint32_t at) {
    const uint8_t kind = c.r8(at);
    switch (kind) {
    case 0:
        c.claim(at, 7);
        c.swap(at + 7, 8, 1);
        c.claim(at + 15, 1);
        break;
    case 3:
        c.claim(at, 1);
        c.swap(at + 1, 4, 1);
        c.claim(at + 5, 9);
        c.swap(at + 14, 2, 1);
        break;
    case 1:
    case 2:
    case 4:
        c.claim(at, 14);
        c.swap(at + 14, 2, 1);
        break;
    default:
        throw Error(strf("AIPathID: unknown progression path %u", kind));
    }
}

// pegasus::tAIPathData (aipathdata.h, fixup src/aipathdata.cpp:80-89): u32 m_uiNumOfPaths; tAIPath*
// m_pPaths (offset from the object); 8 bytes fill.
// tAIPath (0x50; fixup aipathdata.cpp:134-148; read in place as Sk8::AIPath::Path, aipath.h:54-62 and
// aipathmanager.cpp:819-829): 0x00 m_ID[16] (AIPathID); 0x10 tAIPathNode* m_pNodes; 0x14 int
// m_uiNumNodes; 0x18 eAIPathType; 0x1C fill; 0x20 tAABB; 0x40 tAIPathNodeExtData* m_pExtra; 0x44
// tAIPathBranchGroup* m_pBranchGroup; 0x48 int m_uiNumGroups; 0x4C fill. Pointers are offsets from
// the tAIPath.
// tAIPathNode (40 bytes, = Sk8::AIPath::Node, aipathnode.h:50-60; fixup aipathdata.cpp:183): float
// m_Position[3]; float m_Direction[3]; u8 m_BoardOrientation[4]; u8 m_SkaterOrientation[4]
// (CompressedQuaternion, compressedtypes.h: four bytes); 0x20 m_pExtData (offset from the node, or 0);
// 0x24 four u8.
// tAIPathNodeExtData (56 bytes, = ExtendedNodeData, extendednodedata.h:31-41): 12 floats; 3 short;
// 2 u8.
// tAIPathBranchGroup (12 bytes, fixup aipathdata.cpp:213; = BranchGroup, aipathbranch.h:53-56):
// tAIPathBranch* m_Branch (offset from the group); u32 m_iCount; int m_iSourceNode.
// tAIPathBranch (24 bytes, = Branch, aipathbranch.h:24-28): m_PathID[16] (AIPathID); int; float.
void aipath_custom(SwapContext& c, uint32_t base) {
    const uint32_t size = uint32_t(c.size());
    const uint32_t npaths = c.r32(base), paths = c.r32(base + 4);
    expect(paths == 0x10 && npaths <= (size - 0x10) / 0x50, "tAIPathData: path array layout");
    c.swap(base, 4, 2);
    for (uint32_t p = 0; p < npaths; ++p) {
        const uint32_t pa = paths + 0x50 * p;
        aipath_id(c, pa);
        c.swap(pa + 0x10, 4, 3);
        c.swap(pa + 0x20, 4, 8);
        c.swap(pa + 0x40, 4, 3);
        check_floats(c, pa + 0x20, 8, 1e7f, "tAIPath.m_BBox");
        expect(c.r32(pa + 0x18) < 4, "tAIPath.m_PathType is not an eAIPathType");
        const uint32_t nodes = c.r32(pa + 0x10), nnodes = c.r32(pa + 0x14);
        const uint32_t groups = c.r32(pa + 0x44), ngroups = c.r32(pa + 0x48), extra = c.r32(pa + 0x40);
        if (nnodes) {
            expect(nodes && nnodes < 0x1000000 && uint64_t(pa) + nodes + 40ull * nnodes <= size, "tAIPath: nodes outside the object");
        }
        uint32_t first_ext = 0;
        for (uint32_t n = 0; n < nnodes; ++n) {
            const uint32_t no = pa + nodes + 40 * n;
            c.swap(no, 4, 6);
            check_floats(c, no, 6, 1e7f, "tAIPathNode position / direction");
            c.claim(no + 0x18, 8);
            c.swap(no + 0x20, 4, 1);
            c.claim(no + 0x24, 4);
            if (const uint32_t ext = c.r32(no + 0x20)) {
                const uint32_t eo = no + ext;
                expect(uint64_t(eo) + 56 <= size, "tAIPathNode: extended data outside the object");
                if (!first_ext || eo < first_ext) first_ext = eo;
                c.swap(eo, 4, 12);
                check_floats(c, eo, 12, 1e7f, "tAIPathNodeExtData");
                c.swap(eo + 0x30, 2, 3);
                c.claim(eo + 0x36, 2);
            }
        }
        // m_pExtra is the first node's extended data (the block they all live in), or 0
        if (extra) expect(first_ext == pa + extra, "tAIPath.m_pExtra is not the first extended node data");
        else expect(!first_ext, "tAIPath: extended node data without m_pExtra");
        if (ngroups) expect(groups && ngroups < 0x100000 && uint64_t(pa) + groups + 12ull * ngroups <= size, "tAIPath: branch groups outside the object");
        for (uint32_t g = 0; g < ngroups; ++g) {
            const uint32_t go = pa + groups + 12 * g;
            c.swap(go, 4, 3);
            const uint32_t br = c.r32(go), nbr = c.r32(go + 4);
            if (!nbr) continue;
            expect(br && nbr < 0x100000 && uint64_t(go) + br + 24ull * nbr <= size, "tAIPathBranchGroup: branches outside the object");
            for (uint32_t b = 0; b < nbr; ++b) {
                const uint32_t bo = go + br + 24 * b;
                aipath_id(c, bo);
                c.swap(bo + 16, 4, 2);
                check_floats(c, bo + 20, 1, 1e6f, "tAIPathBranch.m_fRatio");
            }
        }
    }
    claim_fill(c, "tAIPathData");
}
const FieldDesc kAIPathDataFields[] = {
    SK8_ARRAY("header", 0x00, Bytes, 0),           // everything is walked by aipath_custom
};
SK8_STRUCT_DESC(kAIPathData, "tAIPathData", 0, kAIPathDataFields, aipath_custom);

// =============================================================================== RAINDATA

// pegasus::tRAIN* (include/pegasus/raindata.h; fixups src/raindata.cpp:103-372). Struct sizes with the
// 16-byte vpu alignment (Vector3 / Matrix44 = __vector4 rows) and 8-byte u64 alignment:
//   tRAINData (0x40): tAABB; u32 m_iNumIntersections, m_iNumRoads, m_iNumSuperRoads; offsets (from the
//     object) m_pIntersections, m_pRoads, m_pSuperRoads; 8 bytes fill. An empty table may keep a
//     stale pointer (seen: m_pIntersections = 0x9634AF1E with 0 intersections): swapped, not followed.
//   tRAINCurve (0x50): Matrix44 m_CurveMat; float m_fLength; u32 m_iNumParametricPoints; float*
//     m_pParameterArcLengths (offset from the curve); fill.
//   tRAINPin (0x38): u64 m_ItemID; u32 m_ItemType; u32 m_ItemPinIndex; u32 m_uiNumLanes; u32
//     m_iNumAvailablePassages[4]; int* m_AvailablePassages[4] (offsets from the pin; only the first
//     m_uiNumLanes are fixed up, the others may hold stale values); fill.
//   tRAINIntersection (0x260): Vector3 m_InnerVertices[4]; Vector3 m_OuterVertices[4]; tRAINPin
//     m_IncomingRoads[4], m_OutgoingRoads[4]; float; u32; u64 m_NameID; tRAINPassage* m_pPassages
//     (offset from the intersection); u32 m_iNumPassages; fill.
//   tRAINPassage (0x70): tRAINCurve; float; 4 x u32; fill.
//   tRAINRoad (0xA0): u64 m_NameID; tRAINPin m_OriginPin, m_DestinationPin; u32 m_iNumSegments;
//     tRAINRoadSegment* m_pSegments (offset from the road); float, u32, float, float, float, u32;
//     u64 m_SuperRoadID.
//   tRAINRoadSegment (0xE0): tRAINCurve; Vector3 m_Vertices[4]; Vector3 m_Tangents[4]; float; fill.
//   tRAINSuperRoad (0x40): u64, u64, u32, fill, u64, u32, 4 floats, u32, u32, fill.
void rain_curve(SwapContext& c, uint32_t at) {
    c.swap(at, 4, 19);                      // matrix, length, point count, arc length pointer
    check_floats(c, at, 17, 1e7f, "tRAINCurve");
    const uint32_t n = c.r32(at + 0x44), p = c.r32(at + 0x48);
    if (p) {
        expect(n < 0x10000 && uint64_t(at) + p + 4ull * n <= c.size(), "tRAINCurve: arc lengths outside the object");
        c.swap(at + p, 4, n);
        check_floats(c, at + p, n, 1e7f, "tRAINCurve arc length");
    } else {
        expect(n == 0, "tRAINCurve: points without an arc length table");
    }
}
void rain_pin(SwapContext& c, uint32_t at) {
    c.swap(at, 8, 1);
    c.swap(at + 8, 4, 11);
    const uint32_t lanes = c.r32(at + 0x10);
    expect(lanes <= 4, "tRAINPin: more than eMaxNumOfLanes lanes");
    expect(c.r32(at + 8) < 2 || (lanes == 0 && c.r32(at + 8) == 2), "tRAINPin.m_ItemType is not an eRAINItemType");
    for (uint32_t l = 0; l < lanes; ++l) {
        const uint32_t n = c.r32(at + 0x14 + 4 * l), p = c.r32(at + 0x24 + 4 * l);
        if (!p) {
            expect(n == 0, "tRAINPin: passages without a table");
            continue;
        }
        expect(n <= 64 && uint64_t(at) + p + 4ull * n <= c.size(), "tRAINPin: passage table outside the object");
        c.swap(at + p, 4, n);
    }
}
void rain_custom(SwapContext& c, uint32_t base) {
    const uint32_t size = uint32_t(c.size());
    c.swap(base, 4, 14);
    check_floats(c, base, 8, 1e7f, "tRAINData.m_BBox");
    const uint32_t ni = c.r32(base + 0x20), nr = c.r32(base + 0x24), ns = c.r32(base + 0x28);
    const uint32_t pi = c.r32(base + 0x2C), pr = c.r32(base + 0x30), ps = c.r32(base + 0x34);
    if (ns) {
        expect(ns < 0x100000 && uint64_t(ps) + 0x40ull * ns <= size, "tRAINData: super roads outside the object");
        for (uint32_t i = 0; i < ns; ++i) {
            const uint32_t o = ps + 0x40 * i;
            c.swap(o, 8, 2);
            c.swap(o + 0x10, 4, 1);
            c.swap(o + 0x18, 8, 1);
            c.swap(o + 0x20, 4, 7);
            check_floats(c, o + 0x24, 4, 1e7f, "tRAINSuperRoad");
        }
    }
    if (ni) expect(ni < 0x10000 && uint64_t(pi) + 0x260ull * ni <= size, "tRAINData: intersections outside the object");
    for (uint32_t i = 0; i < ni; ++i) {
        const uint32_t o = pi + 0x260 * i;
        c.swap(o, 4, 32);
        check_floats(c, o, 32, 1e7f, "tRAINIntersection vertices");
        for (uint32_t q = 0; q < 8; ++q) rain_pin(c, o + 0x80 + 0x38 * q);
        c.swap(o + 0x240, 4, 2);
        c.swap(o + 0x248, 8, 1);
        c.swap(o + 0x250, 4, 2);
        const uint32_t pp = c.r32(o + 0x250), np = c.r32(o + 0x254);
        if (np) expect(np <= 64 && uint64_t(o) + pp + 0x70ull * np <= size, "tRAINIntersection: passages outside the object");
        for (uint32_t q = 0; q < np; ++q) {
            const uint32_t po = o + pp + 0x70 * q;
            rain_curve(c, po);
            c.swap(po + 0x50, 4, 5);
        }
    }
    if (nr) expect(nr < 0x10000 && uint64_t(pr) + 0xA0ull * nr <= size, "tRAINData: roads outside the object");
    for (uint32_t i = 0; i < nr; ++i) {
        const uint32_t o = pr + 0xA0 * i;
        c.swap(o, 8, 1);
        rain_pin(c, o + 0x08);
        rain_pin(c, o + 0x40);
        c.swap(o + 0x78, 4, 8);
        c.swap(o + 0x98, 8, 1);
        const uint32_t nseg = c.r32(o + 0x78), pseg = c.r32(o + 0x7C);
        if (nseg) expect(nseg < 0x10000 && uint64_t(o) + pseg + 0xE0ull * nseg <= size, "tRAINRoad: segments outside the object");
        for (uint32_t q = 0; q < nseg; ++q) {
            const uint32_t so = o + pseg + 0xE0 * q;
            rain_curve(c, so);
            c.swap(so + 0x50, 4, 33);
            check_floats(c, so + 0x50, 33, 1e7f, "tRAINRoadSegment");
        }
    }
    claim_fill(c, "tRAINData");
}
const FieldDesc kRainFields[] = {
    SK8_ARRAY("header", 0x00, Bytes, 0),           // everything is walked by rain_custom
};
SK8_STRUCT_DESC(kRain, "tRAINData", 0, kRainFields, rain_custom);

// =============================================================================== NAVMESHDATA

// pegasus::tNavMeshData (include/pegasus/navmeshdata.h:90-205; fixup src/navmeshdata.cpp:174-207):
//   0x00 int m_iQuadTreeDepth; 0x04 float m_fSizeInMeters; 0x08 fpu Vector3 m_Location (12 bytes);
//   0x14 Parameters {u32 m_uiSizeInEdges}; 0x18 m_pPointList, 0x1C m_pEdgeList, 0x20 m_pCellList
//   (offsets from the object); 0x24 tWorldPainterQuadTreeData* id; 0x28 tWorldPainterDictionaryData* id
// Counts from m_uiSizeInEdges = n (navmeshdata.h GetNumPoints/Edges/Cells): (n+1)^2 points
// (fpu Vector3, 12 bytes), (3n+2)n edges, 2n^2 cells.
// NavMesh::tEdge (36): u16 m_uiPointID[2]; u16 m_uiCellID[2]; Vector3 m_Normal; Vector3 m_Direction;
// float m_Magnitude. NavMesh::tCell (36): u16 m_uiPointID[3], m_uiEdgeID[3], m_uiNeighborID[3]; 2
// bytes padding; Vector3 m_Centroid; tCellData {float m_fCost}.
// The blocks are contiguous after the 0x2C header; the object ends with 4 zero bytes (16-byte size).
// The quad tree / dictionary entries hold u32 cell ids (sk8/code/livingworld_ai/pathogen/meshstore.cpp:176).
void navmesh_custom(SwapContext& c, uint32_t base) {
    const uint32_t n = c.r32(base + 0x14);
    expect(n > 0 && n <= 128, "tNavMeshData: implausible m_uiSizeInEdges");
    const uint32_t np = (n + 1) * (n + 1), ne = (3 * n + 2) * n, nc = 2 * n * n;
    const uint32_t pp = c.r32(base + 0x18), pe = c.r32(base + 0x1C), pc = c.r32(base + 0x20);
    expect(pp == 0x2C && pe == pp + 12 * np && pc == pe + 36 * ne && uint64_t(pc) + 36ull * nc <= c.size(),
           "tNavMeshData: point / edge / cell list layout");
    check_floats(c, base + 4, 4, 1e7f, "tNavMeshData size / location");
    c.swap(pp, 4, 3ull * np);
    check_floats(c, pp, 3ull * np, 1e7f, "tNavMeshData point");
    for (uint32_t i = 0; i < ne; ++i) {
        const uint32_t e = pe + 36 * i;
        c.swap(e, 2, 4);
        c.swap(e + 8, 4, 7);
        expect(c.r16(e) < np && c.r16(e + 2) < np, "NavMesh::tEdge: point id out of range");
        check_floats(c, e + 8, 7, 1e7f, "NavMesh::tEdge normal / direction / magnitude");
    }
    for (uint32_t i = 0; i < nc; ++i) {
        const uint32_t e = pc + 36 * i;
        c.swap(e, 2, 9);
        claim_zero(c, e + 18, 2, "NavMesh::tCell padding");
        c.swap(e + 20, 4, 4);
        check_floats(c, e + 20, 4, 1e7f, "NavMesh::tCell centroid / cost");
        for (uint32_t k = 0; k < 3; ++k) expect(c.r16(e + 2 * k) < np && c.r16(e + 6 + 2 * k) < ne, "NavMesh::tCell: id out of range");
    }
    claim_tail_pad(c, pc + 36 * nc, 16, "tNavMeshData");
    check_object_id(c, base + 0x24, false, "tNavMeshData.m_pQuadTree", {kWPQuadTree});
    check_object_id(c, base + 0x28, false, "tNavMeshData.m_pDictionary", {kWPDictionary});
}
const FieldDesc kNavMeshFields[] = {
    SK8_FIELD("m_iQuadTreeDepth", 0x00, U32),
    SK8_FIELD("m_fSizeInMeters", 0x04, F32),
    SK8_ARRAY("m_Location", 0x08, F32, 3),
    SK8_FIELD("m_uiSizeInEdges", 0x14, U32),
    SK8_PTR_OBJ_OPAQUE("m_pPointList", 0x18),     // navmesh_custom
    SK8_PTR_OBJ_OPAQUE("m_pEdgeList", 0x1C),
    SK8_PTR_OBJ_OPAQUE("m_pCellList", 0x20),
    SK8_FIELD("m_pQuadTree", 0x24, ObjectId),
    SK8_FIELD("m_pDictionary", 0x28, ObjectId),
};
SK8_STRUCT_DESC(kNavMesh, "tNavMeshData", 0x2C, kNavMeshFields, navmesh_custom);

// =============================================================================== DEPTHMAPDATA

// pegasus::tDepthMapCPUData (include/pegasus/depthmapcpudata.h:30-58; fixup
// src/depthmapcpudata.cpp:132-139): 8 floats (height / x / y ranges, width, height); u32 m_NumOffsets;
// u32* m_pOffsetData (offset, 0x30); u32 m_NumRLEData; u8* m_pRLEData (offset). The offsets are one
// u32 per row (indices into the RLE bytes). The RLE data is a genuine byte stream: its only reader,
// cWorldShadowMan::ReadPixel_RLE (sk8/code/render/worldshadowman.cpp:202-235), reads one byte at a
// time and assembles the 13-bit lengths and the 16-bit heights from explicit low / high bytes
// (lines 213 and 223-225), so it is the same on either byte order: opaque.
void depthmap_custom(SwapContext& c, uint32_t base) {
    const uint32_t noff = c.r32(base + 0x20), poff = c.r32(base + 0x24), nrle = c.r32(base + 0x28), prle = c.r32(base + 0x2C);
    expect(poff == 0x30 && noff <= c.size() / 4 && prle == poff + 4 * noff && uint64_t(prle) + nrle == c.size(),
           "tDepthMapCPUData: offset / RLE layout");
    check_floats(c, base, 8, 1e7f, "tDepthMapCPUData ranges");
    c.swap(poff, 4, noff);
    for (uint32_t i = 0; i < noff; ++i) expect(c.r32(poff + 4 * i) < nrle, "tDepthMapCPUData: row offset past the RLE data");
    c.claim(prle, nrle);
}
const FieldDesc kDepthMapFields[] = {
    SK8_ARRAY("m_MinH..m_Height", 0x00, F32, 8),
    SK8_FIELD("m_NumOffsets", 0x20, U32),
    SK8_PTR_OBJ_OPAQUE("m_pOffsetData", 0x24),    // depthmap_custom
    SK8_FIELD("m_NumRLEData", 0x28, U32),
    SK8_PTR_OBJ_OPAQUE("m_pRLEData", 0x2C),
};
SK8_STRUCT_DESC(kDepthMap, "tDepthMapCPUData", 0x30, kDepthMapFields, depthmap_custom);

// =============================================================================== WORLD PAINTER

// pegasus::tWorldPainterLayerData (include/pegasus/wplayerdata.h:31-45; fixup src/wplayerdata.cpp:155-168):
// tWorldPainterQuadTreeData* id; tWorldPainterDictionaryData* id; __int64 m_iLayerTypeGuid.
void wplayer_custom(SwapContext& c, uint32_t base) {
    expect(c.size() == 16, "tWorldPainterLayerData: size");
    check_object_id(c, base + 0, false, "tWorldPainterLayerData.m_pQuadTree", {kWPQuadTree});
    check_object_id(c, base + 4, false, "tWorldPainterLayerData.m_pDictionary", {kWPDictionary});
}
const FieldDesc kWPLayerFields[] = {
    SK8_FIELD("m_pQuadTree", 0x00, ObjectId),
    SK8_FIELD("m_pDictionary", 0x04, ObjectId),
    SK8_FIELD("m_iLayerTypeGuid", 0x08, U64),
};
SK8_STRUCT_DESC(kWPLayer, "tWorldPainterLayerData", 16, kWPLayerFields, wplayer_custom);

// pegasus::tWorldPainterQuadTreeData (include/pegasus/wpquadtreedata.h:30-62; fixup
// src/wpquadtreedata.cpp:155-167): 0x00 vpu Vector2 m_RootNodeTestSubtractor and 0x10 vpu Vector2
// m_RootNodeHalfWidth (16 bytes each: x, y and two zero lanes); 0x20 u32 m_uiNumNodes; 0x24 tNode*
// m_pRootNode (offset, 0x30); 8 bytes padding. tNode (10 bytes): short m_Children[4] (node index or
// -1); u16 m_DictionaryLookup (entry index, 0xFFFF none). Read by sk8/code/util/WorldPainter/LayerMan.cpp
// (DoQuadTreeLookup, 525-680). Zero padding to the 16-byte object size.
void wpquad_custom(SwapContext& c, uint32_t base) {
    const uint32_t n = c.r32(base + 0x20), root = c.r32(base + 0x24);
    expect(root == 0x30 && n <= c.size() / 10 && uint64_t(root) + 10ull * n <= c.size(), "tWorldPainterQuadTreeData: node array layout");
    check_floats(c, base, 8, 1e7f, "tWorldPainterQuadTreeData vectors");
    c.swap(root, 2, 5ull * n);
    for (uint32_t i = 0; i < n; ++i)
        for (uint32_t k = 0; k < 4; ++k) {
            const uint16_t ch = c.r16(root + 10 * i + 2 * k);
            expect(ch == 0xFFFF || ch < n, "tWorldPainterQuadTreeData::tNode: child out of range");
        }
    claim_zero(c, base + 0x28, 8, "tWorldPainterQuadTreeData padding");
    claim_tail_pad(c, root + 10 * n, 16, "tWorldPainterQuadTreeData");
}
const FieldDesc kWPQuadFields[] = {
    SK8_ARRAY("m_RootNodeTestSubtractor", 0x00, F32, 4),
    SK8_ARRAY("m_RootNodeHalfWidth", 0x10, F32, 4),
    SK8_FIELD("m_uiNumNodes", 0x20, U32),
    SK8_PTR_OBJ_OPAQUE("m_pRootNode", 0x24),      // wpquad_custom
};
SK8_STRUCT_DESC(kWPQuad, "tWorldPainterQuadTreeData", 0x30, kWPQuadFields, wpquad_custom);

// pegasus::tWorldPainterDictionaryData (include/pegasus/wpdictionarydata.h:30-62; fixup
// src/wpdictionarydata.cpp:196-234; layout Initialize): 0x00 u32 m_NumTotalEntries; 0x04 u32
// m_NumEntryTableSlots; 0x08 int m_eType (only eUInt32 = 0 exists); 0x0C tEntryTable* (offset, 0x14);
// 0x10 void* m_pEntries (offset). tEntryTable {void* m_pEntry (offset from the object); u32 m_iSize}.
// Entries: m_NumTotalEntries u32 values (region ids, LayerMan.cpp:173; nav cell ids,
// meshstore.cpp:176) to the end of the object; every slot points at its run inside them.
void wpdict_custom(SwapContext& c, uint32_t base) {
    const uint32_t total = c.r32(base), slots = c.r32(base + 4), type = c.r32(base + 8);
    const uint32_t table = c.r32(base + 12), entries = c.r32(base + 16);
    expect(type == 0, "tWorldPainterDictionaryData: value type is not eUInt32");
    expect(table == 0x14 && slots <= c.size() / 8 && entries == table + 8 * slots && uint64_t(entries) + 4ull * total == c.size(),
           "tWorldPainterDictionaryData: table / entry layout");
    c.swap(table, 4, 2ull * slots);
    c.swap(entries, 4, total);
    for (uint32_t i = 0; i < slots; ++i) {
        const uint32_t p = c.r32(table + 8 * i), n = c.r32(table + 8 * i + 4);
        expect(p >= entries && (p - entries) % 4 == 0 && n <= (c.size() - p) / 4, "tEntryTable: entry run outside the entries");
    }
}
const FieldDesc kWPDictFields[] = {
    SK8_FIELD("m_NumTotalEntries", 0x00, U32),
    SK8_FIELD("m_NumEntryTableSlots", 0x04, U32),
    SK8_FIELD("m_eType", 0x08, U32),
    SK8_PTR_OBJ_OPAQUE("m_pEntryTable", 0x0C),    // wpdict_custom
    SK8_PTR_OBJ_OPAQUE("m_pEntries", 0x10),
};
SK8_STRUCT_DESC(kWPDict, "tWorldPainterDictionaryData", 0x14, kWPDictFields, wpdict_custom);

// =============================================================================== ARENADICTIONARY

// EA::ArenaDictionary (include/pegasus/arenadictionary.h, .inl:48-113; fixup src/arenadictionary.cpp:111
// -> Refix, Unfix above it): ArenaDictionaryHeader {u8 mVersion; u8 mFlags; u16 mEntryCount; u32
// mHashSeed}; mEntryCount ArenaDictionaryEntry {char* mName; RwObjectType mType; void* mObject} (12
// bytes); the name strings to the end of the object.
// mObject is an arena object id (IdToObject). mName, unless mFlags & kArenaDictionaryHashedNames
// (then a hash), is saved "relative to where the arena is written" (Unfix subtracts pointer -
// offset->base; Refix adds pointer - iterator->offset): with base = the arena start that is an offset
// from the start of the arena (resource 0), checked here against the object's own position. It is
// therefore an OffsetArena pointer and recorded so Arena::write re-targets it if the object moves.
// mType: an rw type id or a name hash (0xAC462E4A for textures); a base resource type id
// (0x10030..0x1003F, whose class numbering differs on PC) would need a remap and is refused.
void arenadict_custom(SwapContext& c, uint32_t base) {
    const uint32_t size = uint32_t(c.size());
    const uint32_t flags = c.r8(base + 1), n = c.r16(base + 2);
    expect(flags <= 1, "ArenaDictionary: unknown header flags");
    const uint32_t names = 8 + 12 * n;
    expect(names <= size, "ArenaDictionary: entries past the object end");
    c.claim(base, 2);
    c.swap(base + 2, 2, 1);
    c.swap(base + 4, 4, 1);
    uint32_t self = 0;
    bool have_self = false;
    if (c.arena()) {
        const ArenaObject& ob = c.arena()->arena().objects[c.object_index()];
        expect(ob.resource == 0, "ArenaDictionary outside main memory");
        self = ob.offset;
        have_self = true;
    }
    claim_strings(c, names, size, "ArenaDictionary names");
    for (uint32_t i = 0; i < n; ++i) {
        const uint32_t e = base + 8 + 12 * i;
        const uint32_t type = c.r32(e + 4);
        expect(!is_base_resource_type(type), "ArenaDictionaryEntry.mType is a base resource type id (class numbering differs on PC)");
        if (flags & 1) {
            c.swap(e, 4, 1);                                  // name hash
        } else {
            const uint32_t name = c.r32(e);
            if (have_self) {
                expect(name >= self && name - self < size, "ArenaDictionaryEntry.mName is not inside the dictionary");
                check_string_ref(c, name - self, names, size, "ArenaDictionaryEntry.mName");
            }
            c.arena_pointer(e);
        }
        c.swap(e + 4, 4, 1);
        c.swap(e + 8, 4, 1);
        check_object_id(c, e + 8, false, "ArenaDictionaryEntry.mObject", {});
    }
}
const FieldDesc kArenaDictFields[] = {
    SK8_ARRAY("header", 0x00, Bytes, 0),           // everything is walked by arenadict_custom
};
SK8_STRUCT_DESC(kArenaDict, "EA::ArenaDictionary", 0, kArenaDictFields, arenadict_custom);

} // namespace

void register_types_pegasus_ai() {
    register_type({0x00EB0014, "AIPATHDATA", TypeClass::Described, &kAIPathData,
                   "pegasus aipathdata.h, aipathdata.cpp:80-259; sk8 ai/aipaths aipathid.h, aipathnode.h"});
    register_type({0x00EB0013, "RAINDATA", TypeClass::Described, &kRain, "pegasus raindata.h, raindata.cpp:103-372"});
    register_type({0x00EB0012, "NAVMESHDATA", TypeClass::Described, &kNavMesh, "pegasus navmeshdata.h:90-205, navmeshdata.cpp:174"});
    register_type({0x00EB0017, "DEPTHMAPDATA", TypeClass::Described, &kDepthMap,
                   "pegasus depthmapcpudata.h:30-58, depthmapcpudata.cpp:132; RLE reader worldshadowman.cpp:202"});
    register_type({0x00EB000F, "WORLDPAINTERLAYERDATA", TypeClass::Described, &kWPLayer, "pegasus wplayerdata.h:31-45, wplayerdata.cpp:155"});
    register_type({kWPQuadTree, "WORLDPAINTERQUADTREEDATA", TypeClass::Described, &kWPQuad,
                   "pegasus wpquadtreedata.h:30-62, wpquadtreedata.cpp:155"});
    register_type({kWPDictionary, "WORLDPAINTERDICTIONARYDATA", TypeClass::Described, &kWPDict,
                   "pegasus wpdictionarydata.h:30-62, wpdictionarydata.cpp:196"});
    register_type({0x00EC0010, "ARENADICTIONARY", TypeClass::Described, &kArenaDict,
                   "pegasus arenadictionary.h, arenadictionary.inl:48-113, arenadictionary.cpp:111"});
}

} // namespace sk8
