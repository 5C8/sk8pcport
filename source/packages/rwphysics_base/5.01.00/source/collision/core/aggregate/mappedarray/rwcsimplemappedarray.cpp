// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The simple mapped array: an aggregate whose volumes are kept in an array after it and are all
/// tested by every query (no spatial map).
///
/// Written as the reference (rwcollision_volumes 6.14.00 rwcsimplemappedarray.cpp) where this
/// version matches: this one has no line clipper in the line query, ignores the result of
/// AddVolumeRef, and has the arena callbacks. Each function's opening brace is on its line in the
/// original source (blank stretches keep that layout).

#include "rw/collision/simplemappedarray.h"
#include "rw/collision/volumebboxquery.h"
#include "rw/collision/volumelinequery.h"
#include "rw/core/arena/arena.h"

#include <new>
#include <time.h>

namespace rw {
namespace collision {

/// The bounding box of the collision library (the template has no shorter name in this version).
typedef AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,AABBoxMemoryDumpPolicy> AABBox;

// ***********************************************************************************************************
// Static Variables + Static Data Member Definitions

/// The function table of the simple mapped array (the m_vTable of every SimpleMappedArray; Fixup
/// sets it again in one read from an arena): the object type, the size, the alignment, whether it
/// is procedural (it is not), the update, and the line and box queries.
Aggregate::VTable SimpleMappedArray::sm_vTable =
{
    RWCOBJECTTYPE_SIMPLEMAPPEDARRAY,
    // GetSizeThis is const and the table's slot is not: only a reinterpret_cast converts it.
    reinterpret_cast<unsigned int (Aggregate::*)()>(&SimpleMappedArray::GetSizeThis),
    rwcSIMPLEMAPPEDARRAYALIGNMENT,
    FALSE,
    static_cast<void (Aggregate::*)()>(&SimpleMappedArray::UpdateThis),
    static_cast<unsigned int (Aggregate::*)(VolumeLineQuery *, const rw::math::vpu::Matrix44Affine *)>(&SimpleMappedArray::LineIntersectionQueryThis),
    static_cast<unsigned int (Aggregate::*)(VolumeBBoxQuery *, const rw::math::vpu::Matrix44Affine *)>(&SimpleMappedArray::BBoxOverlapQueryThis)
};

// ***********************************************************************************************************
// Class Member Functions































/**
\internal

\brief Constructor for an rw::collision::SimpleMappedArray. User code should use
       SimpleMappedArray::Initialize.
\param numVols    The number of volumes in this SimpleMappedArray.
\param vTable     Pointer to the function table.
\param classSize  Size of the actual class (might be derived). The volume array is placed after
                  this in memory.
*/
// 0x8340F790
SimpleMappedArray::SimpleMappedArray(unsigned int numVols, Aggregate::VTable *vTable, unsigned int classSize)
    : MappedArray(numVols, vTable)
{
    rw::HostPtr addr = reinterpret_cast<rw::HostPtr>(this);

    // Class structure
    addr += classSize;

    // Set the pointer to the volume array
    addr = rw::SizeAlign(addr, rwcVOLUMEALIGNMENT);
    m_volumes = reinterpret_cast<Volume *>(addr);
}









/**
\brief Get the resource requirements for the SimpleMappedArray.
\param numVols  The number of volumes in this SimpleMappedArray.
\return         The resource descriptor: the class, aligned, followed by the volume array.
*/
// 0x8340F9D0
rw::ResourceDescriptor SimpleMappedArray::GetResourceDescriptor(unsigned int numVols, const Aggregate::VTable * /*vTable*/, unsigned int /*classSize*/)
{
    unsigned int size = rw::SizeAlign(sizeof(SimpleMappedArray), rwcSIMPLEMAPPEDARRAYALIGNMENT);
    size += numVols * sizeof(Volume);
    return rw::ResourceDescriptor(size, rwcSIMPLEMAPPEDARRAYALIGNMENT);
}








/**
\brief Initializes a block of memory to be a SimpleMappedArray.
\param resource   The memory resource that this SimpleMappedArray will occupy.
\param numVols    The number of volumes in this SimpleMappedArray.
\param vTable     Pointer to the function table (derived classes pass their own).
\param classSize  Size of the actual derived class. The volume array is placed after this in
                  memory.
\return           The new SimpleMappedArray, or NULL when the resource has no memory.
*/
// 0x8340F7D8
SimpleMappedArray *SimpleMappedArray::Initialize(const rw::Resource &resource, unsigned int numVols, Aggregate::VTable *vTable, unsigned int classSize)
{
    SimpleMappedArray *agg = new (resource.GetMemoryResource()) SimpleMappedArray(numVols, vTable, classSize);

    return agg;
}





/**
\brief Releases a block of memory that was being used for a SimpleMappedArray (nothing to do).
*/
// 0x8340F310
void SimpleMappedArray::Release()
{
}





/**
\internal

\brief Internal vTable function: recomputes the bounding box of the aggregate from those of its
       volumes.
*/
// 0x8340FA18
void SimpleMappedArray::UpdateThis()
{
    // Update the overall bounding box
    for (unsigned int i = 0; i < m_numVolumes; i++)
    {
        if (i == 0)
        {
            m_volumes[i].GetBBox(NULL, FALSE, m_AABB);
        }
        else
        {
            AABBox bbox;
            m_volumes[i].GetBBox(NULL, FALSE, bbox);
            m_AABB = Union(m_AABB, bbox);
        }
    }
}



/**
\internal

\brief Internal vTable function: adds the volumes to a line query, from the one the query got to.
       Every volume is added (there is no spatial map to cull with); the query tests them.
\param lineQuery  The line query.
\param tm         The transform of this aggregate in the query frame.
\return           TRUE when every volume was added, FALSE when the query's primitive buffer is full
                  (the query resumes from that volume).
\see rw::collision::Aggregate::LineIntersectionQuery.
*/
// 0x8340F318
unsigned int SimpleMappedArray::LineIntersectionQueryThis(VolumeLineQuery *lineQuery, const rw::math::vpu::Matrix44Affine *tm)
{
    // Add elements to primitive array
    while (lineQuery->m_aggIndex < GetVolumeCount())
    {
        // Add aggregate components to stack
        Volume *childVol = GetVolume(static_cast<unsigned short>(lineQuery->m_aggIndex));

        // Get the new tag for the child at this level: its index + 1 above the bits used so far.
        unsigned int tag = ((lineQuery->m_aggIndex + 1) << lineQuery->m_numTagBits) | lineQuery->m_tag;
        unsigned char numTagBits = static_cast<unsigned char>(m_numTagBits + lineQuery->m_numTagBits);

        // If the aggregate element is another container then add it to the stack (a full stack
        // is reported by AddVolumeRef and the child skipped), otherwise process like individual
        // vols.
        if (childVol->GetType() == VOLUMETYPEAGGREGATE)
        {
            lineQuery->AddVolumeRef(childVol, tm, tag, numTagBits);
        }
        else if (!lineQuery->AddPrimitiveRef(childVol, tm, tag, numTagBits))
        {
            // We couldn't add this vol: try processing some primitives
            return FALSE;
        }

        lineQuery->m_aggIndex++;
    }

    // We are finished
    return TRUE;
}



/**
\internal

\brief Internal vTable function: adds the enabled volumes whose bounding box overlaps the query
       box to a bounding box query, from the one the query got to.
\param bboxQuery  The bounding box query.
\param tm         The transform of this aggregate in the query frame.
\return           TRUE when every volume was processed, FALSE when the query's primitive buffer is
                  full (the query resumes from that volume).
\see rw::collision::Aggregate::BBoxOverlapQuery.
*/
// 0x8340F830
unsigned int SimpleMappedArray::BBoxOverlapQueryThis(VolumeBBoxQuery *bboxQuery, const rw::math::vpu::Matrix44Affine *tm)
{
    // Add elements to primitive array
    while (bboxQuery->m_aggIndex < GetVolumeCount())
    {
        // Add aggregate components to stack
        Volume *childVol = GetVolume(static_cast<unsigned short>(bboxQuery->m_aggIndex));

        // See if the child volume is enabled
        if (childVol->IsEnabled())
        {
            // Get the child volume bounding box
            AABBox bb;
            childVol->GetBBox(tm, FALSE, bb);

            // If input bb overlaps the childvol bb then process
            if (bboxQuery->m_aabb.Overlaps(bb))
            {
                // Get the new tag for the child at this level: its index + 1 above the bits used
                // so far.
                unsigned int tag = ((bboxQuery->m_aggIndex + 1) << bboxQuery->m_numTagBits) | bboxQuery->m_tag;
                unsigned char numTagBits = static_cast<unsigned char>(m_numTagBits + bboxQuery->m_numTagBits);

                // If the aggregate element is another container then add it to the stack (a full
                // stack is reported by AddVolumeRef and the child skipped), otherwise process
                // like individual vols.
                if (childVol->GetType() == VOLUMETYPEAGGREGATE)
                {
                    bboxQuery->AddVolumeRef(childVol, tm, bb, tag, numTagBits);
                }
                else if (!bboxQuery->AddPrimitiveRef(childVol, tm, bb, tag, numTagBits))
                {
                    // Can't fit primitive in buffer. Resume later.
                    return FALSE;
                }
            }
        }

        bboxQuery->m_aggIndex++;
    }

    // We are finished
    return TRUE;
}


/**
\internal

\brief Internal vTable function.
\return  The size of this SimpleMappedArray's block.
\see rw::collision::Aggregate::GetSize.
*/
// 0x8340FAE8
unsigned int SimpleMappedArray::GetSizeThis() const
{
    return SimpleMappedArray::GetResourceDescriptor(m_numVolumes).GetMemoryResourceDescriptor().GetSize();
}



/**
\brief Arena unfix callback (that of the mapped array).
\param ptr     The SimpleMappedArray.
\param offset  The unfix context.
\return        The unfix context.
*/
// 0x8340F438
rw::core::arena::SizeAndAlignment *SimpleMappedArray::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
    return MappedArray::Unfix(ptr, offset);
}





/**
\brief Arena refix callback (that of the mapped array).
\param ptr       The SimpleMappedArray.
\param base      The address the pointers were made relative to.
\param iterator  The arena iterator.
*/
// 0x8340F440
void SimpleMappedArray::Refix(void *ptr, void *offset, rw::core::arena::ArenaIterator *iterator)
{
    MappedArray::Refix(ptr, offset, iterator);
}







/**
\brief Arena fixup callback: fixes up the mapped array and sets the function table.
\param ptr       The SimpleMappedArray.
\param iterator  The arena iterator.
\return          TRUE on success.
*/
// 0x8340F448
unsigned int SimpleMappedArray::Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
{
    if (!MappedArray::Fixup(ptr, iterator))
    {
        return FALSE;
    }

    // The function table is not part of the arena data: it is that of this executable.
    reinterpret_cast<SimpleMappedArray *>(ptr)->m_vTable = &sm_vTable;
    return TRUE;
}

} // namespace collision
} // namespace rw
