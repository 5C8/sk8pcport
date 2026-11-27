// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AABBoxTemplate, the axis aligned bounding box of RenderWare collision, with the Xbox 360 vector
/// versions of its overlap and containment tests.
///
/// RenderWare Physics 5.01; the bodies follow the later rwcollision_volumes aabbox.h, which this
/// version matches. The binary has one instance, AABBoxTemplate<rw::math::vpu::Matrix44Affine,
/// rw::math::vpu::Vector3, rw::collision::AABBoxMemoryDumpPolicy> (the runtime AABBox); the addresses
/// below are its members. Transform uses TransformPoint (rw/math/vpu/detail/
/// matrix44affine_operation_inline.h), which the code that instantiates it includes. The #line
/// directives give the asserts the line numbers the binary passes.

#ifndef RW_COLLISION_AABBOX_H
#define RW_COLLISION_AABBOX_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/debug/debug.h"
#include "rw/math/math.h"
#include "rw/math/vpu/detail/vec_float_type_inline.h"
#include "rw/math/vpu/detail/xbox2/vector_intrinsic_operation_macros.h"
#include "rw/math/vpu/matrix44affine.h"
#include "rw/math/vpu/scalar.h"
#include "rw/math/vpu/vector3.h"
#include "rw/math/vpu/detail/vector3_operation_inline.h"
#include "rw/math/vpu/vector4.h"
#include "rw/math/vpu/detail/vector4_operation_inline.h"

namespace rw { namespace core { namespace arena { class ArenaIterator; struct SizeAndAlignment; } } }
namespace rw {
namespace collision {

/// Memory dump policy of the runtime AABBox (arena type RWCOBJECTTYPE_BBOX), which needs no pointer fixups: Unfix
/// returns the offset unchanged, Refix does nothing and Fixup returns 1. RegisterArenaReadCallbacks sets the type's
/// fixup callback, RegisterArenaWriteCallbacks its unfix and refix callbacks (rwcaabbox.cpp).
struct AABBoxMemoryDumpPolicy
{
    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *, rw::core::arena::ArenaIterator *);

    static unsigned int Fixup(void *, rw::core::arena::ArenaIterator *);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();
};

} // namespace collision
} // namespace rw

/// Axis aligned bounding box: the minimum and maximum corners of an extent, with overlap,
/// containment, union and transform tests. MemoryDumpPolicy gives it the arena memory dump
/// callbacks (Unfix, Refix, Fixup), so a box can be an arena object of its own.
template <typename MATRIX4X3TYPE, typename VECTOR3TYPE, typename MemoryDumpPolicy>
class AABBoxTemplate
{
    typedef MATRIX4X3TYPE Matrix4x3Type;
    typedef VECTOR3TYPE Vector3Type;
    typedef float FloatType;
    typedef rw::math::vpu::VecFloat FastFloatType;
public:
    VECTOR3TYPE m_min;
    VECTOR3TYPE m_max;

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *offset, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();

    AABBoxTemplate(float minx, float miny, float minz, float maxx, float maxy, float maxz);

    AABBoxTemplate(const VECTOR3TYPE &min_, const VECTOR3TYPE &max_);

    AABBoxTemplate();

    void Set(const VECTOR3TYPE &min, const VECTOR3TYPE &max);

    unsigned int IsValid() const;

    const VECTOR3TYPE &Min() const;

    const VECTOR3TYPE &Max() const;

    AABBoxTemplate<MATRIX4X3TYPE,VECTOR3TYPE,MemoryDumpPolicy> Scale(float scale) const;

    unsigned int Overlaps(const AABBoxTemplate<MATRIX4X3TYPE,VECTOR3TYPE,MemoryDumpPolicy> &bb2) const;

    float Distance(const AABBoxTemplate<MATRIX4X3TYPE,VECTOR3TYPE,MemoryDumpPolicy> &other) const;

    unsigned int Contains(const VECTOR3TYPE &point) const;

    unsigned int Contains(const AABBoxTemplate<MATRIX4X3TYPE,VECTOR3TYPE,MemoryDumpPolicy> &bb2) const;

    AABBoxTemplate<MATRIX4X3TYPE,VECTOR3TYPE,MemoryDumpPolicy> Transform(const MATRIX4X3TYPE *mtx) const;

    void Union(const AABBoxTemplate<MATRIX4X3TYPE,VECTOR3TYPE,MemoryDumpPolicy> &bbox);

    void Union(const VECTOR3TYPE &point);
};

/**
  \brief Arena callback: turns the box's pointers into offsets before it is written (forwards to
  the memory dump policy).
  \param ptr     The box.
  \param offset  The size and alignment record of the object.
  \return        What the policy returns.
*/
// 0x83428270
template <typename MATRIX4X3TYPE, typename VECTOR3TYPE, typename MemoryDumpPolicy>
inline rw::core::arena::SizeAndAlignment *AABBoxTemplate<MATRIX4X3TYPE,VECTOR3TYPE,MemoryDumpPolicy>::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
    return MemoryDumpPolicy::Unfix(ptr, offset);
}

/**
  \brief Arena callback: restores the box's pointers after it was written (forwards to the memory
  dump policy).
  \param ptr       The box.
  \param offset    The offset record Unfix returned.
  \param iterator  The arena iterator.
*/
// 0x83428278
template <typename MATRIX4X3TYPE, typename VECTOR3TYPE, typename MemoryDumpPolicy>
inline void AABBoxTemplate<MATRIX4X3TYPE,VECTOR3TYPE,MemoryDumpPolicy>::Refix(void *ptr, void *offset, rw::core::arena::ArenaIterator *iterator)
{
    MemoryDumpPolicy::Refix(ptr, offset, iterator);
}

/**
  \brief Arena callback: fixes up the box's pointers after it was read (forwards to the memory
  dump policy).
  \param ptr       The box.
  \param iterator  The arena iterator.
  \return          What the policy returns.
*/
// 0x83428280
template <typename MATRIX4X3TYPE, typename VECTOR3TYPE, typename MemoryDumpPolicy>
inline unsigned int AABBoxTemplate<MATRIX4X3TYPE,VECTOR3TYPE,MemoryDumpPolicy>::Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
{
    return MemoryDumpPolicy::Fixup(ptr, iterator);
}

/**
  \brief Default constructor, which does nothing, so that arrays of boxes cost no construction.
*/
// 0x82881298
template <typename MATRIX4X3TYPE, typename VECTOR3TYPE, typename MemoryDumpPolicy>
inline AABBoxTemplate<MATRIX4X3TYPE,VECTOR3TYPE,MemoryDumpPolicy>::AABBoxTemplate()
{
}

/**
  \brief Constructs the box from its minimum and maximum corners.
  \param min_  Minimum 3D extent.
  \param max_  Maximum 3D extent.
*/
// 0x827FB5A0
template <typename MATRIX4X3TYPE, typename VECTOR3TYPE, typename MemoryDumpPolicy>
inline AABBoxTemplate<MATRIX4X3TYPE,VECTOR3TYPE,MemoryDumpPolicy>::AABBoxTemplate(const VECTOR3TYPE &min_, const VECTOR3TYPE &max_)
{
    m_min = min_;
    m_max = max_;
}

/**
  \brief Constructs the box from the components of its minimum and maximum corners (no instance in
  the binary; body as in the reference).
*/
template <typename MATRIX4X3TYPE, typename VECTOR3TYPE, typename MemoryDumpPolicy>
inline AABBoxTemplate<MATRIX4X3TYPE,VECTOR3TYPE,MemoryDumpPolicy>::AABBoxTemplate(float minx, float miny, float minz, float maxx, float maxy, float maxz)
    : m_min(VECTOR3TYPE(minx, miny, minz)),
      m_max(VECTOR3TYPE(maxx, maxy, maxz))
{
}

/**
  \brief Sets the minimum and maximum corners of the box.
  \param min  Minimum 3D extent.
  \param max  Maximum 3D extent.
*/
// 0x82882120
template <typename MATRIX4X3TYPE, typename VECTOR3TYPE, typename MemoryDumpPolicy>
inline void AABBoxTemplate<MATRIX4X3TYPE,VECTOR3TYPE,MemoryDumpPolicy>::Set(const VECTOR3TYPE &min, const VECTOR3TYPE &max)
{
    m_min = min;
    m_max = max;
}

/**
  \brief Checks the validity of the box: it is invalid if any component of its minimum is greater
  than the same component of its maximum.
  \return TRUE if the minimum and maximum are valid.
*/
// 0x828D39C8
template <typename MATRIX4X3TYPE, typename VECTOR3TYPE, typename MemoryDumpPolicy>
inline unsigned int AABBoxTemplate<MATRIX4X3TYPE,VECTOR3TYPE,MemoryDumpPolicy>::IsValid() const
{
    unsigned int result = static_cast<unsigned int>(
            (static_cast<float>(m_min.X()) <= static_cast<float>(m_max.X()))
        &&  (static_cast<float>(m_min.Y()) <= static_cast<float>(m_max.Y()))
        &&  (static_cast<float>(m_min.Z()) <= static_cast<float>(m_max.Z())));

    return result;
}

/**
  \brief Gets the corner of the box nearest to the origin.
  \return Minimum extent of the box.
*/
// 0x827FB5C0
template <typename MATRIX4X3TYPE, typename VECTOR3TYPE, typename MemoryDumpPolicy>
inline const VECTOR3TYPE &AABBoxTemplate<MATRIX4X3TYPE,VECTOR3TYPE,MemoryDumpPolicy>::Min() const
{
    return m_min;
}

/**
  \brief Gets the corner of the box farthest from the origin.
  \return Maximum extent of the box.
*/
// 0x827FB5C8
template <typename MATRIX4X3TYPE, typename VECTOR3TYPE, typename MemoryDumpPolicy>
inline const VECTOR3TYPE &AABBoxTemplate<MATRIX4X3TYPE,VECTOR3TYPE,MemoryDumpPolicy>::Max() const
{
    return m_max;
}

/**
  \brief Scales the box about its center.
  \param scale  Scale factor.
  \return       The scaled box.
*/
// 0x828E6CF0
template <typename MATRIX4X3TYPE, typename VECTOR3TYPE, typename MemoryDumpPolicy>
inline AABBoxTemplate<MATRIX4X3TYPE,VECTOR3TYPE,MemoryDumpPolicy> AABBoxTemplate<MATRIX4X3TYPE,VECTOR3TYPE,MemoryDumpPolicy>::Scale(float scale) const
{
#line 244
    rwASSERT(IsValid());

    // Each corner moves away from the center by (scale - 1) half diagonals.
    FastFloatType scalefactor((scale - static_cast<FloatType>(1.0)) * static_cast<FloatType>(0.5));
    Vector3Type offset = (m_max - m_min) * scalefactor;
    AABBoxTemplate sclBox(m_min - offset, m_max + offset);

    return sclBox;
}

/**
  \brief Calculates the axis aligned distance between two boxes: the largest separation of the
  two on the three axes, or, when they overlap, the smallest penetration (a negative number).
  \param other  Second box.
  \return       Axis aligned distance between the boxes, or the penetration distance (negative).
*/
// 0x82D27418
template <typename MATRIX4X3TYPE, typename VECTOR3TYPE, typename MemoryDumpPolicy>
inline float AABBoxTemplate<MATRIX4X3TYPE,VECTOR3TYPE,MemoryDumpPolicy>::Distance(const AABBoxTemplate<MATRIX4X3TYPE,VECTOR3TYPE,MemoryDumpPolicy> &other) const
{
#line 298
    rwASSERT(IsValid() && other.IsValid());

    Vector3Type temp = rw::math::vpu::Max(m_min - other.m_max, other.m_min - m_max);

    return rw::math::vpu::Max(static_cast<float>(temp.X()), static_cast<float>(temp.Y()), static_cast<float>(temp.Z()));
}

/**
  \brief Computes the box that contains this box after the given transformation.
  \param mtx  The transformation matrix, or NULL for none.
  \return     New box around the transformed box (this box when mtx is NULL).
*/
// 0x8340F0A0
template <typename MATRIX4X3TYPE, typename VECTOR3TYPE, typename MemoryDumpPolicy>
inline AABBoxTemplate<MATRIX4X3TYPE,VECTOR3TYPE,MemoryDumpPolicy> AABBoxTemplate<MATRIX4X3TYPE,VECTOR3TYPE,MemoryDumpPolicy>::Transform(const MATRIX4X3TYPE *mtx) const
{
#line 381
    rwASSERT(IsValid());

    if (!mtx)
    {
        return *this;
    }

    // New center
    Vector3Type center = (m_max + m_min) * FastFloatType(0.5f);
    center = TransformPoint(center, *mtx);

    // New half diagonal: each transformed axis scaled by its half extent, with all signs made
    // positive, gives the extent of the transformed box along the world axes.
    Vector3Type diag = (m_max - m_min) * FastFloatType(0.5f);
    diag =  Abs(mtx->XAxis()) * diag.X()
         +  Abs(mtx->YAxis()) * diag.Y()
         +  Abs(mtx->ZAxis()) * diag.Z();

    AABBoxTemplate result(center - diag, center + diag);

    return result;
}

/**
  \brief Expands the box so that it contains another box (no instance in the binary; body as in
  the reference).
  \param bbox  The box to contain.
*/
template <typename MATRIX4X3TYPE, typename VECTOR3TYPE, typename MemoryDumpPolicy>
inline void AABBoxTemplate<MATRIX4X3TYPE,VECTOR3TYPE,MemoryDumpPolicy>::Union(const AABBoxTemplate<MATRIX4X3TYPE,VECTOR3TYPE,MemoryDumpPolicy> &bbox)
{
    m_min = rw::math::vpu::Min(m_min, bbox.m_min);
    m_max = rw::math::vpu::Max(m_max, bbox.m_max);
}

/**
  \brief Expands the box so that it contains a point (no instance in the binary; body as in the
  reference).
  \param point  The point to contain.
*/
template <typename MATRIX4X3TYPE, typename VECTOR3TYPE, typename MemoryDumpPolicy>
inline void AABBoxTemplate<MATRIX4X3TYPE,VECTOR3TYPE,MemoryDumpPolicy>::Union(const VECTOR3TYPE &point)
{
    m_min = rw::math::vpu::Min(m_min, point);
    m_max = rw::math::vpu::Max(m_max, point);
}

/**
  \brief Calculates the box that is the union of two others.
  \param bb1  First box.
  \param bb2  Second box.
  \return     New box containing both.
*/
// 0x82882E78: Union<AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> >
template <class AABBoxType>
inline AABBoxType Union(const AABBoxType &bb1, const AABBoxType &bb2)
{
    AABBoxType bb;
    bb.m_min = Min(bb1.m_min, bb2.m_min);
    bb.m_max = Max(bb1.m_max, bb2.m_max);

    return bb;
}

// The runtime box's overlap and containment tests compare all three axes at once with VMX: a
// vector compare per bound, the w lane shifted out, then one record-form compare against zero.
// The last step goes through rwmath's Vector4 == (a bool), as in the reference: out of line any
// all-equal compare gives the same vcmpeqfp., but only this form gives the binary's code where the
// tests are inlined (BBoxQuery::GetNext).

/**
  \brief Tests whether the box overlaps another box.
  \param bb2  Second box.
  \return     TRUE if the boxes overlap.
*/
// 0x827F2178
template <>
inline unsigned int AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy>::Overlaps(const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &bb2) const
{
    __vector4 zero   = __vspltisw(0);
    __vector4 cmpgt1 = __vcmpgtfp(m_min.GetVector(), bb2.m_max.GetVector());
    __vector4 cmpgt2 = __vcmpgtfp(bb2.m_min.GetVector(), m_max.GetVector());
    __vector4 both   = __vor(cmpgt1, cmpgt2);
    __vector4 chop   = __vsldoi(zero, both, 12); // remove 'w' field
    return static_cast<unsigned int>(static_cast<rw::math::vpu::Vector4>(zero) == static_cast<rw::math::vpu::Vector4>(chop));
}

/**
  \brief Tests whether the box contains another box.
  \param bb2  Second box.
  \return     TRUE if the second box is contained.
*/
// 0x8340C408
template <>
inline unsigned int AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy>::Contains(const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &bb2) const
{
    __vector4 zero   = __vspltisw(0);
    __vector4 cmpgt1 = __vcmpgtfp(bb2.m_max.GetVector(), m_max.GetVector());
    __vector4 cmpgt2 = __vcmpgtfp(m_min.GetVector(), bb2.m_min.GetVector());
    __vector4 both   = __vor(cmpgt1, cmpgt2);
    __vector4 chop   = __vsldoi(zero, both, 12); // remove 'w' field
    return static_cast<unsigned int>(static_cast<rw::math::vpu::Vector4>(zero) == static_cast<rw::math::vpu::Vector4>(chop));
}

/**
  \brief Tests whether the box contains a point.
  \param point  The point.
  \return       TRUE if the point is contained in the box.
*/
// 0x82D8D5A0
template <>
inline unsigned int AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy>::Contains(const rw::math::vpu::Vector3 &point) const
{
    __vector4 zero   = __vspltisw(0);
    __vector4 cmpgt1 = __vcmpgtfp(point.GetVector(), m_max.GetVector());
    __vector4 cmpgt2 = __vcmpgtfp(m_min.GetVector(), point.GetVector());
    __vector4 both   = __vor(cmpgt1, cmpgt2);
    __vector4 chop   = __vsldoi(zero, both, 12); // remove 'w' field
    return static_cast<unsigned int>(static_cast<rw::math::vpu::Vector4>(zero) == static_cast<rw::math::vpu::Vector4>(chop));
}

#endif // RW_COLLISION_AABBOX_H
