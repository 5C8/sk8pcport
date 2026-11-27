// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ClusteredMeshBBoxQueryIterator: walks the units of a clustered mesh whose KD-tree leaves overlap
/// a bounding box, for the optimized collision's triangle ripping.

#ifndef PHYSICS_CLUSTEREDMESHQUERYINSTANCINGTASK_H
#define PHYSICS_CLUSTEREDMESHQUERYINSTANCINGTASK_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/collision/clusteredmesh.h"
#include "rw/collision/kdtree.h"
#include "physics/output/data/physout_trick.h"

/// Iterates over the units of a clustered mesh in the KD-tree leaves a box overlaps: each leaf
/// entry gives the cluster index (high bits) and data offset (low bits) of its first unit, and
/// the units of a range follow one another, moving on to the next cluster at the end of one.
class ClusteredMeshBBoxQueryIterator
{
    const rw::collision::ClusteredMesh *mClusteredMesh;
    unsigned int mShift;
    unsigned int mMask;
    rw::collision::KDTree::BBoxQuery mMapQuery;
    unsigned int mTotalUnitCount;
    unsigned int mProcessedUnitCount;
    unsigned int mClusterIndex;
    unsigned int mDataOffset;

public:
    /**
      \brief Starts a query of the mesh's KD-tree with the box.
      \param clusteredMesh  The mesh.
      \param bbox           The query box.
    */
    // 0x82D1DBA8
    ClusteredMeshBBoxQueryIterator(const rw::collision::ClusteredMesh *clusteredMesh, const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &bbox)
        : mClusteredMesh(clusteredMesh)
        , mMapQuery(clusteredMesh->mKDTree, bbox)
    {
        mTotalUnitCount = 0;
        mProcessedUnitCount = 0;

        // Meshes of more than 65536 clusters keep 20 bits of data offset in an entry, others 16.
        mShift = clusteredMesh->mMaxClusters <= 0x10000 ? 16 : 20;
        mMask = (1 << mShift) - 1;
    }

    /**
      \brief Gets the number of units of the current range not yet processed.
    */
    // 0x82D050D0
    unsigned int UnitsLeftInRange()
    {
        return mTotalUnitCount - mProcessedUnitCount;
    }

    /**
      \brief Moves on to the next range of overlapping units once the current one is processed.
      \return  Whether there is a range to process.
    */
    // 0x82D127C8
    unsigned int QueryRange()
    {
        unsigned int result = 1;
        if (UnitsLeftInRange() == 0)
        {
            rw::collision::KDTree::BBoxQuery &mapQuery = mMapQuery;
            unsigned int rangeStart;
            result = mapQuery.GetNext(rangeStart);
            if (result)
            {
                // The rest of the leaf's entries are units of the same range: take them all at once.
                mTotalUnitCount = mapQuery.m_resultCount + 1;
                mapQuery.m_resultCount = 0;
                mProcessedUnitCount = 0;
                mDataOffset = rangeStart & mMask;
                mClusterIndex = rangeStart >> mShift;
                return 1;
            }
        }

        return result;
    }

    // 0x82D050E8
    unsigned int GetClusterIndex()
    {
        return mClusterIndex;
    }

    // 0x82D050F8
    unsigned int GetDataOffset()
    {
        return mDataOffset;
    }

    /**
      \brief Steps to the next unit of the range.
      \param unitSize  The size of the current unit's data.
    */
    // 0x82D12888
    void NextUnit(unsigned int unitSize)
    {
        mDataOffset += unitSize;
        ++mProcessedUnitCount;

        // Past the end of the cluster's unit data: continue at the start of the next cluster.
        const rw::collision::ClusteredMeshCluster &cluster = mClusteredMesh->GetCluster(mClusterIndex);
        const int pastEnd = static_cast<int>(cluster.unitDataSize - mDataOffset - 1) >> 31;
        mClusterIndex += pastEnd & 1;
        mDataOffset &= ~pastEnd;
    }
};

/// game types.
class ClusteredMeshLineQueryIterator
{
    const rw::collision::ClusteredMesh *mClusteredMesh;
    unsigned int mShift;
    unsigned int mMask;
    rw::collision::KDTree::LineQuery mMapQuery;
    unsigned int mTotalUnitCount;
    unsigned int mProcessedUnitCount;
    unsigned int mClusterIndex;
    unsigned int mDataOffset;

public:
    ClusteredMeshLineQueryIterator(const rw::collision::ClusteredMesh *, const rw::math::vpu::Vector3 &, const rw::math::vpu::Vector3 &, float);

    unsigned int UnitsLeftInRange();

    unsigned int QueryRange();

    unsigned int GetClusterIndex();

    unsigned int GetDataOffset();

    void NextUnit(unsigned int);
};

#endif // PHYSICS_CLUSTEREDMESHQUERYINSTANCINGTASK_H
