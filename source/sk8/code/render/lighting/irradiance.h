// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Irradiance as second-order spherical harmonics in polynomial form (cIrradiance).

#ifndef RENDER_LIGHTING_IRRADIANCE_H
#define RENDER_LIGHTING_IRRADIANCE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/vector3.h"
#include "rw/math/vpu/matrix44.h"

namespace xcore {

struct tRGBA;

} // namespace xcore

namespace Sk8 {
namespace Render {

/// Irradiance (light arriving at a surface by normal direction) of one probe or light set: the ten terms
/// of the polynomial a shader evaluates (constant, x^2, y^2, z^2, xy, xz, yz, x, y, z), each for red,
/// green, blue and alpha (alpha: monochrome rim light), from second-order spherical harmonics.
class cIrradiance
{
public:
    float coeffs[10][4];

    cIrradiance(float r0, float g0, float b0, float r1, float g1, float b1, float r2, float g2, float b2, float r3, float g3, float b3, float r4, float g4, float b4, float r5, float g5, float b5, float r6, float g6, float b6, float r7, float g7, float b7, float r8, float g8, float b8, float r9, float g9, float b9);

    cIrradiance()
    {
    }

    void Clear(const xcore::tRGBA &ambientRGBA);

    void Clear();

    void InitByHarmonics(float *harmonics);

    void CopyCoeffs(rw::math::vpu::Vector4 *) const;

    void UpdateByRGBDirectionalLight(const rw::math::vpu::Vector3 &direction, const xcore::tRGBA &colRGB);

    void UpdateByRGBADirectionalLight(const rw::math::vpu::Vector3 &direction, const xcore::tRGBA &colRGBA);

    void UpdateByAmbientLight(const xcore::tRGBA &colRGBA);

    void calcRadiance(const rw::math::vpu::Vector3 &, xcore::tRGBA &) const;

    void Tint(const xcore::tRGBA &tintRGBA);

    void Scale(float scale, const xcore::tRGBA &colRGBA);

    cIrradiance &operator*(float scale);

    void Add(const cIrradiance &irr, float scale, const xcore::tRGBA &colRGBA);

    void AddRim(const cIrradiance &a, float scale);

    void Transform(const rw::math::vpu::Matrix44 &m, int FirstCol, int LastCol);

    static void MoveMonochromeAdd(cIrradiance &source, cIrradiance &dest);

    void GetAmbient(xcore::tRGBA &ambientRGBA) const;

private:
    void UpdateRGBACoeffs(const xcore::tRGBA &colRGBA, float domega, float x, float y, float z);

    void UpdateRGBCoeffs(const xcore::tRGBA &colRGB, float domega, float x, float y, float z);
};

cIrradiance operator+(const cIrradiance &lhs, const cIrradiance &rhs);

cIrradiance operator*(const cIrradiance &lhs, float scale);

} // namespace Render
} // namespace Sk8

#endif // RENDER_LIGHTING_IRRADIANCE_H
