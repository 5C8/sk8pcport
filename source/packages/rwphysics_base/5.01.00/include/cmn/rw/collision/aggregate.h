// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The aggregate: the base class of the volume collections (mapped arrays and procedurals).
///
/// Written as the reference (rwcollision_volumes 6.14.00 aggregate.h) where this version matches;
/// this one has no flags, volume walker or scaling, and counts the tag bits from numVolumes + 1.

#ifndef RW_COLLISION_AGGREGATE_H
#define RW_COLLISION_AGGREGATE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "volume.h"
#include "rw/core/resource/resourcetarget.h"

#include <time.h>

namespace rw {
namespace collision {

class VolumeBBoxQuery;
class VolumeLineQuery;

/**
\brief The base class for aggregate volume data.

An aggregate holds a collection of child volumes, primitive or aggregate. It is either a
MappedArray (the children stored as an array of volumes) or a Procedural (stored in a format made
for one kind of collection). The derived class's functions are reached through its VTable, so the
object can be memory dumped in an arena.
*/
class Aggregate
{
    typedef unsigned int (Aggregate::*GetSizeFn)();
    typedef unsigned int (Aggregate::*GetAlignmentFn)();
    typedef unsigned int (Aggregate::*IsProceduralFn)();
    typedef void (Aggregate::*UpdateFn)();
    typedef unsigned int (Aggregate::*LineIntersectionQueryFn)(VolumeLineQuery *, const rw::math::vpu::Matrix44Affine *);
    typedef unsigned int (Aggregate::*BBoxOverlapQueryFn)(VolumeBBoxQuery *, const rw::math::vpu::Matrix44Affine *);
public:
    /// The functions and properties of a derived aggregate type.
    struct VTable
    {
        ObjectType m_type;
        unsigned int (Aggregate::*m_GetSize)();
        unsigned int m_alignment;
        unsigned int m_isProcedural;
        void (Aggregate::*m_Update)();
        unsigned int (Aggregate::*m_LineIntersectionQuery)(VolumeLineQuery *, const rw::math::vpu::Matrix44Affine *);
        unsigned int (Aggregate::*m_BBoxOverlapQuery)(VolumeBBoxQuery *, const rw::math::vpu::Matrix44Affine *);
    };

protected:
    AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> m_AABB;
    Aggregate::VTable *m_vTable;
    unsigned int m_numTagBits;
    unsigned int m_numVolumes;
    unsigned int pad;

public:
    /**
    \brief Get the axis aligned bounding box which encloses the entire aggregate.
    \return The aggregate's bounding box.
    */
    // 0x8340EEE8
    const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> &GetBBox() const
    {
        return m_AABB;
    }

    /**
    \brief Get the number of child volumes at this level of the aggregate hierarchy (children of
           child aggregates are not counted).
    \return The child volume count.
    */
    // 0x82A1CB10
    unsigned int GetVolumeCount() const
    {
        return m_numVolumes;
    }

    unsigned int GetChildTagFromTag(unsigned int);

    unsigned int GetChildIndexFromTag(unsigned int);

    /**
    \brief Get the type of the derived aggregate object.
    \return The derived object type.
    */
    // 0x82A1CB58
    ObjectType GetType() const
    {
        return m_vTable->m_type;
    }

    rw::ResourceDescriptor GetResourceDescriptor();

    unsigned int IsProcedural();

    /**
    \brief Update the bounding box of the aggregate after child volume data has been created or
           modified (and the spatial map, if the aggregate has a dynamic one).
    */
    // 0x829E72F0
    void Update()
    {
        (this->*(m_vTable->m_Update))();
    }

    /**
    \brief Test a line query against the collision data of the derived class. Can be called again
           to get the remaining intersections when the results buffer fills up.
    \param lineQuery  Initialized line query.
    \param tm         The transform of the aggregate in the query frame.
    \return           TRUE if the query finished, FALSE if the results buffer overflowed.
    */
    // 0x8340E338
    unsigned int LineIntersectionQuery(VolumeLineQuery *lineQuery, const rw::math::vpu::Matrix44Affine *tm)
    {
        return (this->*(m_vTable->m_LineIntersectionQuery))(lineQuery, tm);
    }

    /**
    \brief Test a bounding box query against the collision data of the derived class. Can be
           called again to get the remaining overlaps when the stack or the results buffer fills up.
    \param bboxQuery  Initialized bounding box query.
    \param tm         The transform of the aggregate in the query frame.
    \return           TRUE if the query finished, FALSE if it has to be called again.
    */
    // 0x83410218
    unsigned int BBoxOverlapQuery(VolumeBBoxQuery *bboxQuery, const rw::math::vpu::Matrix44Affine *tm)
    {
        return (this->*(m_vTable->m_BBoxOverlapQuery))(bboxQuery, tm);
    }

    /**
    \brief Construct the aggregate part of a derived aggregate.
    \param numVolumes  The number of child volumes.
    \param vTable      The derived type's function table.
    */
    // 0x8340F720
    Aggregate(unsigned int numVolumes, Aggregate::VTable *vTable)
        : m_vTable(vTable),
          m_numTagBits(0),
          m_numVolumes(numVolumes)
    {
        unsigned int nv = numVolumes + 1; // a tag is the child index + 1
        while (nv)
        {
            // The number of right shifts is the number of tag bits this level of aggregate uses.
            nv >>= 1;
            m_numTagBits++;
        }
    }

protected:
    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *base, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);
};

} // namespace collision
} // namespace rw

#endif // RW_COLLISION_AGGREGATE_H
