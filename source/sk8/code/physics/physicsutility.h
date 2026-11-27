// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Physics helpers: rotating vectors, line tests against the world, creating collision volumes,
/// assemblies and bodies, and debug drawing (PhysicsDebugObject).

#ifndef PHYSICS_PHYSICSUTILITY_H
#define PHYSICS_PHYSICSUTILITY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/resource/resourcetarget.h"
#include "rw/math/vpu/detail/quaternion_operation_inline.h"
#include "rw/math/vpu/matrix44affine.h"
#include "scaffold/core/math/math.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/colour.h"
#include "physics/optimizedcollision_shared.h"
#include "physics/physicsworld.h"
#line 21
namespace Sk8 {
namespace Physics { class Body; class Island; class World; }
namespace Render { namespace Debug { class Mesh; } }
} // namespace Sk8

namespace rw {
class IResourceAllocator;
namespace collision { class BoxVolume; class CapsuleVolume; struct PrimitivePairIntersectResult; class SphereVolume; class Volume; }
namespace physics { class Assembly; class AssemblyDefinition; class Pair; class PartDefinition; }
} // namespace rw

namespace Sk8 {
namespace Physics {
namespace PhysicsUtility {
/**
  \brief vec rotated by angleRadians about axis, which must be a unit vector.
*/
// 0x82D4B338
inline rw::math::vpu::Vector3 RotateVector(const rw::math::vpu::Vector3 &axis, float angleRadians, const rw::math::vpu::Vector3 &vector)
{
    XCORE_ASSERT(Math::Magnitude( axis ) > 0.98f && Math::Magnitude( axis ) < 1.02f);
    return rw::math::vpu::TransformVector(vector, rw::math::vpu::QuaternionFromAxisRotationAngle(axis, angleRadians));
}

/// The result of LineWorldCollisionTest: hit or not, where along the line, position, normal, surface.
struct CollTestResult
{
    // 0x82A3FD20
    CollTestResult() : mHit(false), mSurfaceID(0)
    {
    }

    bool mHit;
    float mLineParam;
    rw::math::vpu::Vector3 mPosition;
    rw::math::vpu::Vector3 mNormal;
    unsigned int mSurfaceID;
};

/// A shape to debug draw (box, capsule, sphere, triangle or cylinder) with an offset and a colour.
struct PhysicsDebugObject
{
    enum PhysicsDebugObjectType
    {
        NOTHING = 0,
        BOX = 1,
        CAPSULE = 2,
        SPHERE = 3,
        TRIANGLE = 4,
        CYLINDER = 5,
    };

private:
    PhysicsDebugObject::PhysicsDebugObjectType mType;
    rw::math::vpu::Matrix44Affine mOffset;
    rw::math::vpu::Vector3 mSize;
    float mRadius;
    float mHalfLength;
    rw::math::vpu::Vector3 mP1;
    rw::math::vpu::Vector3 mP2;
    rw::math::vpu::Vector3 mP3;
    xcore::tRGBA mCol;

public:
    /**
      \brief Nothing to draw yet: no offset, zero sizes, white.
    */
    // 0x82D715D8
    PhysicsDebugObject()
      : mType(NOTHING),
        mOffset(rw::math::vpu::GetMatrix44Affine_Identity()),
        mSize(0.0f, 0.0f, 0.0f),
        mRadius(0.0f),
        mHalfLength(0.0f),
        mCol(xcore::tRGBA::kWhite)
    {
    }

    // 0x82D716A8
    void SetBox(rw::math::vpu::Vector3 size)
    {
        mType = BOX;
        mSize = size;
    }

    // 0x82D6E9C0
    void SetCapsule(float halfLength, float radius)
    {
        mHalfLength = halfLength;
        mRadius = radius;
        mType = CAPSULE;
    }

    // 0x82D6E9E0
    void SetSphere(float radius)
    {
        mRadius = radius;
        mType = SPHERE;
    }

    void SetTriangle(rw::math::vpu::Vector3 p1, rw::math::vpu::Vector3 p2, rw::math::vpu::Vector3 p3, float radius);

    // 0x82D8C1A0
    void SetCylinder(float halfLength, float radius)
    {
        mHalfLength = halfLength;
        mRadius = radius;
        mType = CYLINDER;
    }

    // 0x82D716C8
    void SetOffset(const rw::math::vpu::Matrix44Affine &offset)
    {
        mOffset = offset;
    }

    // 0x82D71710
    void SetColor(xcore::tRGBA col)
    {
        mCol = col;
    }

    void Draw(rw::math::vpu::Matrix44Affine transform);

    void Draw(rw::math::vpu::Matrix44Affine transform, xcore::tRGBA color);
};

void DebugDrawVector(const char *str, const rw::math::vpu::Vector3 &v, int x, int y, int time);

void DebugDrawMtx(const char *name, const rw::math::vpu::Matrix44Affine &temp, int x, int y);

void DebugDrawGnomen(const char *name, const rw::math::vpu::Matrix44Affine &temp, xcore::tRGBA color, float scale);

rw::math::vpu::Vector3 ClampVectorWithinAngleRange(const rw::math::vpu::Vector3 &vect, const rw::math::vpu::Vector3 &target, float range);

rw::math::vpu::Vector3 ClampVectorWithinMaxLength(const rw::math::vpu::Vector3 &vect, float maxLength);

rw::math::vpu::Vector3 ClampVectorAWithinRangeOfVectorB(const rw::math::vpu::Vector3 &vectA, const rw::math::vpu::Vector3 &vectB, float range);

bool LineWorldCollisionTest(const rw::math::vpu::Vector3 &startPos, const rw::math::vpu::Vector3 &endPos, const Sk8::Physics::World &world, CollTestResult *collTestResult_outArg);

bool LineWorldCollisionTest(const rw::math::vpu::Vector3 &startPos, const rw::math::vpu::Vector3 &endPos, const Sk8::Physics::Island &island, CollTestResult *collTestResult_outArg);

rw::physics::AssemblyDefinition *CreateAssemblyDefinition(rw::IResourceAllocator &allocator, int nbBones, int nbJoints);

rw::physics::Assembly *CreateAssembly(rw::IResourceAllocator &allocator, rw::physics::AssemblyDefinition *assemblyDefinition);

rw::collision::BoxVolume *CreateCollisionBox(rw::IResourceAllocator &allocator, float x, float y, float z);

rw::collision::BoxVolume *CreateCollisionBox(rw::IResourceAllocator &allocator, const rw::math::vpu::Vector3 &halfsize);

rw::collision::SphereVolume *CreateCollisionSphere(rw::IResourceAllocator &allocator, float radius);

rw::collision::CapsuleVolume *CreateCollisionCapsule(rw::IResourceAllocator &allocator, float radius, float length);

void DrawGroupId(const unsigned int gID);

Sk8::Render::Debug::Mesh *CreateMeshFromVolume(const rw::collision::Volume *vol, const unsigned int gID);

Sk8::Render::Debug::Mesh *CreateMeshFromVolume(const rw::collision::Volume *vol);

void DebugMultiplyInertiaTensor(rw::physics::PartDefinition &partDef, float factor);

void DebugMultiplyInertiaTensor2(rw::physics::PartDefinition &partDef, float factor);

void DebugDrawContacts(rw::collision::PrimitivePairIntersectResult &ppir, rw::physics::Pair &pair, int life);

rw::collision::CapsuleVolume *InitializeCapsule(rw::Resource resource, const rw::math::vpu::Vector3 &p1, const rw::math::vpu::Vector3 &p2, const float radius);

void DrawJoint(rw::physics::Assembly *assembly, int index, float size);

void GetAnimSwingTwist(rw::physics::Assembly *assembly, int index, const rw::math::vpu::Matrix44Affine &parentMtx, const rw::math::vpu::Matrix44Affine &childMtx, float &swing, float &twist);

void GetPhysSwingTwist(rw::physics::Assembly *assembly, int index, float &swing, float &twist);

Sk8::Physics::Body *CreateStaticBody(const rw::collision::Volume *volume, const char *name);

} // namespace PhysicsUtility
} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_PHYSICSUTILITY_H
