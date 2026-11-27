// (c) Electronic Arts. All Rights Reserved.

/// \file
/// pegasus::tCollisionBezier: the Bezier patches of the collision data of the pegasus asset.

#ifndef PEGASUS_COLLISIONBEZIER_H
#define PEGASUS_COLLISIONBEZIER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/collision/aabbox.h"
#include "rw/core/objecttypes.h"
#include "rw/core/resource/resourcetarget.h"
#include "rw/math/fpu/vector4.h"
#include "rw/math/vpu/matrix44.h"
#include "rw/math/vpu/matrix44affine.h"

namespace rw {
namespace collision {

class VolumeBBoxQuery;
class VolumeLineQuery;

} // namespace collision

namespace core {
namespace arena {

class ArenaIterator;
struct SizeAndAlignment;

} // namespace arena
} // namespace core
} // namespace rw

namespace pegasus {

/// Pegasus arena object (type 15400972): a Bezier patch of the collision data, 496 bytes: its 16 control points (m_Points), the
/// matrices m_Ax, m_Ay and m_Az, its bounding box and its surface ID. Only the arena object functions are in the binary; the
/// accessors and the two volume queries (LineIntersectionQueryThis, BBoxOverlapQueryThis) are not.
struct tCollisionBezier
{
    /// A tCollisionBezier has a fixed size, so there is nothing to size.
    struct Parameters
    {
        Parameters();
    };

    enum
    {
        NUM_CONTROL_POINTS = 16,
    };

private:
    rw::math::fpu::Vector4Template<float> m_Points[16];
    rw::math::vpu::Matrix44 m_Ax;
    rw::math::vpu::Matrix44 m_Ay;
    rw::math::vpu::Matrix44 m_Az;
    AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> m_AABB;
    unsigned short m_SurfaceID;

public:
    static rw::ResourceDescriptor GetResourceDescriptor();

    static void Release(tCollisionBezier *pCollisionBezier);

    void Release();

    tCollisionBezier();

    static tCollisionBezier *Initialize(const rw::Resource &resource, const tCollisionBezier::Parameters &Params);

    static tCollisionBezier *Initialize(const rw::Resource &resource);

    static RwObjectType GetRwType();

    static unsigned int GetAlignment(unsigned int numValues);

    static unsigned int GetSize(const tCollisionBezier::Parameters &Params);

    static unsigned int GetSize(unsigned int numValues);

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *base, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();

    unsigned int LineIntersectionQueryThis(rw::collision::VolumeLineQuery *, const rw::math::vpu::Matrix44Affine *);

    unsigned int BBoxOverlapQueryThis(rw::collision::VolumeBBoxQuery *, const rw::math::vpu::Matrix44Affine *);

    const rw::math::fpu::Vector4Template<float> *GetPoints() const;

    const rw::math::fpu::Vector4Template<float> *GetPoint(const int) const;

    const unsigned int SetPoint(const int, const float, const float, const float, const float);

    AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &GetBBox();

    rw::math::vpu::Matrix44 &GetAx();

    rw::math::vpu::Matrix44 &GetAy();

    rw::math::vpu::Matrix44 &GetAz();

    unsigned short &GetSurfaceID();
};

} // namespace pegasus

#include "pegasus/cmaterialdata.h"

#endif // PEGASUS_COLLISIONBEZIER_H
