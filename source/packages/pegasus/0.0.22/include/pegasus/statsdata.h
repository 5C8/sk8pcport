// (c) Electronic Arts. All Rights Reserved.

/// \file
/// pegasus::tStatsData: the build statistics block of a pegasus arena (counts and sizes per data kind).

#ifndef PEGASUS_STATSDATA_H
#define PEGASUS_STATSDATA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/objecttypes.h"
#include "rw/core/resource/resourcetarget.h"

namespace rw {
namespace core {
namespace arena {

class Arena;
class ArenaIterator;
struct SizeAndAlignment;

} // namespace arena
} // namespace core
} // namespace rw

namespace pegasus {

/// Pegasus arena object: m_iNumStats integers indexed by eStats (the exporter's counts and byte sizes of each kind of
/// data in the arena); GetFromArena finds it in a loaded arena.
struct tStatsData
{
    /// Construction parameters: the number of statistics.
    struct Parameters
    {
        unsigned int m_iNumStats;

        Parameters();
    };

    /// Index of each statistic in m_pStats (eNumStats of them); eStatsVersion is the format version.
    enum eStats
    {
        eType = 0,
        eVersion = 1,
        eDiffuseCount = 2,
        eAmbientCount = 3,
        eNormalCount = 4,
        eSpecularCount = 5,
        eVertexCount = 6,
        eIndex16Count = 7,
        eIndex32Count = 8,
        eIndexBuffer16Count = 9,
        eIndexBuffer32Count = 10,
        eInstanceCount = 11,
        eRModelCount = 12,
        eRMeshCount = 13,
        eCModelCount = 14,
        eClusteredMeshCount = 15,
        eClusteredMeshClusterCount = 16,
        eClusteredMeshVertexCount = 17,
        eCollisionBezierCount = 18,
        eBoxVolumeCount = 19,
        eClusteredMeshTriangleCount = 20,
        eRenderMeshTriangleCount = 21,
        eAIPathCount = 22,
        eRAINCount = 23,
        eLIONCount = 24,
        eNavMeshCount = 25,
        eWorldPainterLayerCount = 26,
        eWorldPainterQuadTreeCount = 27,
        eWorldPainterDictionaryCount = 28,
        eBlendShapeCount = 29,
        eBlendShapeVertexCount = 30,
        eBlendShapeZeroDeltaCount = 31,
        eSplineCount = 32,
        eSplineHeaderCount = 33,
        eSplineSegmentCount = 34,
        eStatsCount = 35,
        eWayPointCount = 36,
        eDictionaryCount = 37,
        eMassiveCount = 38,
        eLocationCount = 39,
        eTableOfContentCount = 40,
        eCollisionMaterialCount = 41,
        eRenderMaterialCount = 42,
        eDiffuseSize = 43,
        eAmbientSize = 44,
        eNormalSize = 45,
        eSpecularSize = 46,
        eVertexBufferSize = 47,
        eIndexBuffer16Size = 48,
        eIndexBuffer32Size = 49,
        eInstanceSize = 50,
        eRModelSize = 51,
        eRMeshSize = 52,
        eCModelSize = 53,
        eClusteredMeshSize = 54,
        eCollisionBezierSize = 55,
        eBoxVolumeSize = 56,
        eAIPathSize = 57,
        eRAINSize = 58,
        eLIONSize = 59,
        eNavMeshSize = 60,
        eWorldPainterLayerSize = 61,
        eWorldPainterQuadTreeSize = 62,
        eWorldPainterDictionarySize = 63,
        eBlendShapeSize = 64,
        eBlendShapeVertexSize = 65,
        eBlendShapeZeroDeltaSize = 66,
        eSplineSize = 67,
        eStatsSize = 68,
        eWayPointSize = 69,
        eDictionarySize = 70,
        eMassiveSize = 71,
        eLocationSize = 72,
        eTableOfContentSize = 73,
        eCollisionMaterialSize = 74,
        eRenderMaterialSize = 75,
        eJunk = 76,
        eNumStats = 77,
        eStatsVersion = 8,
    };

    int m_iNumStats;
    int *m_pStats;

    static rw::ResourceDescriptor GetResourceDescriptor();

    void Release();

    tStatsData();

    static tStatsData *Initialize(const rw::Resource &resource, const tStatsData::Parameters &Params);

    static tStatsData *Initialize(const rw::Resource &);

    static RwObjectType GetRwType();

    // 0x8375E6A8
    static unsigned int GetAlignment()
    {
        return 16;
    }

    static unsigned int GetAlignment(unsigned int numValues);

    static unsigned int GetSize(const tStatsData::Parameters &Params);

    static unsigned int GetSize(unsigned int noneed);

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *formal, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();

    static const tStatsData *GetFromArena(rw::core::arena::Arena *pArena);
};

} // namespace pegasus

#endif // PEGASUS_STATSDATA_H
