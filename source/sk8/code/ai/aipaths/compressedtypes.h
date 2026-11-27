// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Compact storage types for AI path nodes: float position vectors and byte-packed quaternions.

#ifndef AI_AIPATHS_COMPRESSEDTYPES_H
#define AI_AIPATHS_COMPRESSEDTYPES_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace math {
namespace vpu {

class Quaternion;
class Vector3;
class Vector4;

} // namespace vpu
} // namespace math
} // namespace rw

namespace Sk8 {
namespace Xml {

class Writer;

} // namespace Xml

namespace AIPath {

/// A position or direction stored as three floats (12 bytes instead of a 16-byte vector).
class CompressedPositionVector
{
    float mX;
    float mY;
    float mZ;

public:
    CompressedPositionVector(float x, float y, float z);

    CompressedPositionVector operator=(const rw::math::vpu::Vector3 &rhs);

    operator rw::math::vpu::Vector3() const;

    operator rw::math::vpu::Vector4() const;

    void Save(Sk8::Xml::Writer &xmlWriter, const char *name) const;
};

/// A unit quaternion with each component packed into one byte, (c + 1) * 127.5 (4 bytes).
class CompressedQuaternion
{
    unsigned char mX;
    unsigned char mY;
    unsigned char mZ;
    unsigned char mW;

public:
    CompressedQuaternion();

    CompressedQuaternion operator=(const rw::math::vpu::Quaternion &rhs);

    operator rw::math::vpu::Quaternion() const;

    void Save(Sk8::Xml::Writer &xmlWriter, const char *name) const;
};

unsigned char PackComponent(float component);

float UnpackComponent(unsigned char component);

float PackPositionVectorComponent(float component);

float UnpackPositionVectorComponent(float component);

} // namespace AIPath
} // namespace Sk8

#endif // AI_AIPATHS_COMPRESSEDTYPES_H
