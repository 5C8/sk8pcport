// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Compressed AI path types: positions as three floats, unit quaternions packed into four bytes.

#include "compressedtypes.h"

#include "rw/math/vpu/detail/quaternion_operation_inline.h"
#include "rw/math/vpu/detail/vector3_operation_inline.h"
#include "rw/math/vpu/detail/vector4_operation_inline.h"
#include "scaffold/core/math/mathstd.h" // Math::MagnitudeSquared (the asserts spell it so)
#include "util/xml/xmlwriter.h"
#include "xcore/impl/assert.h"





namespace Sk8 {
namespace AIPath {

/**
    \brief Packs a quaternion component in [-1, 1] into a byte, (c + 1) * 127.5; asserts that a component
           clearly away from zero keeps its sign.
    \param component  The component.
    \return           The packed component.
*/
// 0x82804520
#line 15
unsigned char PackComponent(float component)
{
    const unsigned char packedComponent = static_cast<unsigned char>((component + 1.0f) * 127.5f);

    // Packed values below 127 unpack negative and above 127 positive.
#line 20
    XCORE_ASSERT_MSG(((component < 0.001f) && (packedComponent < 130)) || ((component > -0.001f) && (packedComponent > 126)), "Packed component %f will under or overflow to %f", component, UnpackComponent(packedComponent));
    return packedComponent;
}

/**
    \brief Unpacks a byte packed by PackComponent.
    \param component  The packed component.
    \return           The component in [-1, 1].
*/
// 0x827F69C0
#line 26
float UnpackComponent(unsigned char component)
{
    return (static_cast<float>(component) * (1.0f / 127.5f)) - 1.0f;
}

/**
    \brief Makes the identity quaternion (0, 0, 0, 1), packed as (0, 0, 0, 255) as the binary stores it.
*/
// 0x827F6A00
#line 38
CompressedQuaternion::CompressedQuaternion()
    : mX(0)
    , mY(0)
    , mZ(0)
    , mW(255)
#line 39
{
}

/**
    \brief Packs a unit quaternion.
    \param rhs  The quaternion.
    \return     A copy of this.
*/
// 0x82804638
#line 43
CompressedQuaternion CompressedQuaternion::operator=(const rw::math::vpu::Quaternion &rhs)
{
    mX = PackComponent(rhs.GetX());
    mY = PackComponent(rhs.GetY());
    mZ = PackComponent(rhs.GetZ());
    mW = PackComponent(rhs.GetW());
    return *this;
}

/**
    \brief Unpacks the quaternion and normalizes it (packing loses precision).
    \return  The unit quaternion.
*/
// 0x827F6A28
#line 54
CompressedQuaternion::operator rw::math::vpu::Quaternion() const
{
    rw::math::vpu::Quaternion quaternion;
    quaternion.SetX(UnpackComponent(mX));
    quaternion.SetY(UnpackComponent(mY));
    quaternion.SetZ(UnpackComponent(mZ));
    quaternion.SetW(UnpackComponent(mW));

#line 63
    XCORE_ASSERT(Math::MagnitudeSquared(quaternion) > 0.001f);
    XCORE_ASSERT(!IsAnyNaN( quaternion ));
    quaternion = rw::math::vpu::Normalize(quaternion);
    return quaternion;
}

/**
    \brief Packs a position vector component (stored as is).
*/
// 0x827F6C80
#line 71
float PackPositionVectorComponent(float component)
{
    return component;
}

/**
    \brief Unpacks a position vector component (stored as is).
*/
// 0x827F6C88
#line 77
float UnpackPositionVectorComponent(float component)
{
    return component;
}

// 0x827F6C90
#line 86
CompressedPositionVector::CompressedPositionVector(float x, float y, float z)
    : mX(x)
    , mY(y)
    , mZ(z)
#line 87
{
}

/**
    \brief Stores a vector's x, y and z.
    \param rhs  The vector.
    \return     A copy of this.
*/
// 0x82804710
#line 91
CompressedPositionVector CompressedPositionVector::operator=(const rw::math::vpu::Vector3 &rhs)
{
    mX = rhs.GetX();
    mY = rhs.GetY();
    mZ = rhs.GetZ();
    return *this;
}

/**
    \brief Unpacks the position as a Vector3.
*/
// 0x827F6CA8
#line 101
CompressedPositionVector::operator rw::math::vpu::Vector3() const
{
    rw::math::vpu::Vector3 vec;
    vec.SetX(UnpackPositionVectorComponent(mX));
    vec.SetY(UnpackPositionVectorComponent(mY));
    vec.SetZ(UnpackPositionVectorComponent(mZ));

#line 109
    XCORE_ASSERT(!IsAnyNaN( vec ));
    return vec;
}

/**
    \brief Unpacks the position as a Vector4 with w = 0.
*/
// 0x827F6D90
#line 115
CompressedPositionVector::operator rw::math::vpu::Vector4() const
{
    rw::math::vpu::Vector4 vec;
    vec.SetX(UnpackPositionVectorComponent(mX));
    vec.SetY(UnpackPositionVectorComponent(mY));
    vec.SetZ(UnpackPositionVectorComponent(mZ));
    vec.SetW(0.0f);

#line 124
    XCORE_ASSERT(!IsAnyNaN( vec ));
    return vec;
}

/**
    \brief Writes the position as an XML element.
    \param xmlWriter  The writer.
    \param name       The element name.
*/
// 0x827F6E98
#line 131
void CompressedPositionVector::Save(Sk8::Xml::Writer &xmlWriter, const char *name) const
{
    const rw::math::vpu::Vector3 vector = *this;
    xmlWriter.WriteElement(name, vector);
}

/**
    \brief Writes the (unpacked) quaternion as an XML element.
    \param xmlWriter  The writer.
    \param name       The element name.
*/
// 0x827F6F10
#line 147
void CompressedQuaternion::Save(Sk8::Xml::Writer &xmlWriter, const char *name) const
{
    const rw::math::vpu::Quaternion quaternion = *this;
    xmlWriter.WriteElement(name, quaternion);
}

} // namespace AIPath
} // namespace Sk8
