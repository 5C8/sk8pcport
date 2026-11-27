// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Conversions between ICE's axes and types and the game's: ICE x, y and z are the game's z, x and y.

#ifndef ICE_SK8_ICEUSERCONVERSIONS_H
#define ICE_SK8_ICEUSERCONVERSIONS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ICE/runtime/common/icemath.h"
#include "rw/math/vpu/matrix44.h"
#include "rw/math/vpu/matrix44affine.h"
#include "rw/math/vpu/vector3.h"

namespace ICE {

struct Matrix4;
struct Vector3;
struct Vector4;

namespace User {

/**
  \brief Converts a vector from the game's axes to ICE's (game x, y, z become ICE y, z, x).
  \param ice    Receives the ICE vector (may be skate).
  \param skate  The game vector.
*/
// 0x82A68BD0
inline void ConvertToIceVector(ICE::Vector4 *ice, const ICE::Vector4 *skate)
{
    // Copied first: ice may be skate.
    const ICE::Vector4 m(*skate);
    ice->y = m.x;
    ice->z = m.y;
    ice->x = m.z;
    ice->w = m.w;
}

/**
  \brief Converts a vector from ICE's axes to the game's (ICE x, y, z become game z, x, y).
  \param skate  Receives the game vector (may be ice).
  \param ice    The ICE vector.
*/
// 0x82A68C00
inline void ConvertToSkateVector(ICE::Vector4 *skate, const ICE::Vector4 *ice)
{
    // Copied first: skate may be ice.
    const ICE::Vector4 m(*ice);
    skate->z = m.x;
    skate->x = m.y;
    skate->y = m.z;
    skate->w = m.w;
}

/**
  \brief Copies a game vector into an ICE vector without changing axes.
  \param ice    Receives x, y and z.
  \param skate  The game vector.
*/
// 0x82A75638
inline void ConvertVectorType(ICE::Vector3 *ice, const rw::math::vpu::Vector3 *skate)
{
    ice->x = skate->GetX();
    ice->y = skate->GetY();
    ice->z = skate->GetZ();
}

/**
  \brief Converts a vector from the game's axes to ICE's (game x, y, z become ICE y, z, x).
  \param ice    Receives the ICE vector (may be skate).
  \param skate  The game vector.
*/
// 0x82A68C30
inline void ConvertToIceVector(ICE::Vector3 *ice, const ICE::Vector3 *skate)
{
    // Copied first: ice may be skate (the copy constructor leaves out the pad).
    const ICE::Vector3 v(*skate);
    const float pad = skate->pad;
    ice->y = v.x;
    ice->z = v.y;
    ice->x = v.z;
    ice->pad = pad;
}

/**
  \brief Copies an ICE matrix into a game matrix without changing axes.
  \param skate  Receives the matrix; nothing is done when NULL.
  \param ice    The ICE matrix; nothing is done when NULL.
*/
// 0x82A710D8
inline void ConvertMatrix4Type(rw::math::vpu::Matrix44 *skate, const ICE::Matrix4 *ice)
{
    if (ice != NULL && skate != NULL)
    {
        *skate = rw::math::vpu::Matrix44(ice->v0.x, ice->v0.y, ice->v0.z, ice->v0.w,
                                         ice->v1.x, ice->v1.y, ice->v1.z, ice->v1.w,
                                         ice->v2.x, ice->v2.y, ice->v2.z, ice->v2.w,
                                         ice->v3.x, ice->v3.y, ice->v3.z, ice->v3.w);
    }
}

/**
  \brief Copies an ICE matrix into a game affine matrix without changing axes (the w column is dropped).
  \param skate  Receives the matrix; nothing is done when NULL.
  \param ice    The ICE matrix; nothing is done when NULL.
*/
// 0x82A711E0
inline void ConvertMatrix4Type(rw::math::vpu::Matrix44Affine *skate, const ICE::Matrix4 *ice)
{
    if (ice != NULL && skate != NULL)
    {
        *skate = rw::math::vpu::Matrix44Affine(ice->v0.x, ice->v0.y, ice->v0.z,
                                               ice->v1.x, ice->v1.y, ice->v1.z,
                                               ice->v2.x, ice->v2.y, ice->v2.z,
                                               ice->v3.x, ice->v3.y, ice->v3.z);
    }
}

/**
  \brief Converts an ICE matrix to the game's axes: ICE's forward, left and up rows become the game's z, x and y
         rows, and each row's elements are converted like a vector (ConvertToSkateVector).
  \param skate  Receives the game matrix (may be ice); nothing is done when NULL.
  \param ice    The ICE matrix; nothing is done when NULL.
*/
// 0x82A68C60
inline void ConvertMatrix4ToSkate(ICE::Matrix4 *skate, const ICE::Matrix4 *ice)
{
    if (ice != NULL && skate != NULL)
    {
        // The up and left rows are copied first: skate->v1 (the game's up row) overwrites the left row when skate
        // is ice.
        const ICE::Vector4 up(ice->v2);
        const ICE::Vector4 left(ice->v1);
        ConvertToSkateVector(&skate->v1, &up);
        ConvertToSkateVector(&skate->v2, &ice->v0);
        skate->v0.x = left.y;
        skate->v0.y = left.z;
        skate->v0.z = left.x;
        skate->v0.w = left.w;
        ConvertToSkateVector(&skate->v3, &ice->v3);
    }
}

} // namespace User
} // namespace ICE

#endif // ICE_SK8_ICEUSERCONVERSIONS_H
