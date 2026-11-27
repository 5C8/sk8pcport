// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Types: plain value types (colours, vectors, matrix, quaternion, symbol) stored in attribute data.

#ifndef EXT_INCLUDE_MATHS_MATRIX_H
#define EXT_INCLUDE_MATHS_MATRIX_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Attrib {
namespace Types {

/// 8-bit ARGB colour attribute.
struct Colour
{
    unsigned char a;
    unsigned char r;
    unsigned char g;
    unsigned char b;
};

/// Floating-point ARGB colour attribute.
struct FloatColour
{
    float a;
    float r;
    float g;
    float b;
};

/// Four-component vector attribute (defined before Matrix, which holds four of them by value).
struct Vector4
{
    float x;
    float y;
    float z;
    float w;
};

/// 4x4 matrix attribute: sixteen floats, or the same storage seen as four row vectors.
struct Matrix
{
    union
    {
        float m[16];
        struct
        {
            Vector4 v0;
            Vector4 v1;
            Vector4 v2;
            Vector4 v3;
        } v;
    };
};

/// Quaternion attribute.
struct Quaternion
{
    float v[4];
};

/// Floating-point RGBA colour attribute in shader component order.
struct ShaderColour
{
    float r;
    float g;
    float b;
    float a;
};

/// Symbol attribute (a single pointer).
struct Symbol
{
    void *ptr;
};

/// Two-component vector attribute.
struct Vector2
{
    float x;
    float y;
};

/// Three-component vector attribute.
struct Vector3
{
    float x;
    float y;
    float z;
};

} // namespace Types
} // namespace Attrib

#endif // EXT_INCLUDE_MATHS_MATRIX_H
