// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Irradiance as second-order spherical harmonics (Ramamoorthi and Hanrahan, "An Efficient
/// Representation for Irradiance Environment Maps", 2001), kept in the quadratic polynomial form a
/// shader evaluates directly: E(n) = k + Axx x^2 + Ayy y^2 + Azz z^2 + Axy xy + Axz xz + Ayz yz +
/// Ax x + Ay y + Az z, per colour channel.

#include "irradiance.h"

#include "xcore/impl/assert.h"
#include "xcore/impl/colour.h"
#include "rw/math/vpu/detail/vector4_operation_inline.h"

// The irradiance filter constants of the paper: c1 L22 is the x^2 - y^2 term, c2 the linear terms
// (the coefficient of x, y, z is 2 c2 L1m), c3 L20 the z^2 term, c4 L00 - c5 L20 the constant term.
static const float c1 = 0.429043f;
static const float c2 = 0.511664f;
static const float c3 = 0.743125f;
static const float c4 = 0.886227f;
static const float c5 = 0.247708f;
static const float c4i = 1.12837911f;   // 1 / c4: the radiance of a constant (ambient) irradiance

namespace Sk8 {
namespace Render {

/// Index of each polynomial term in cIrradiance::coeffs (one row of red, green, blue, alpha each).
enum
{
    kConstant = 0,
    kXX = 1,
    kYY = 2,
    kZZ = 3,
    kXY = 4,
    kXZ = 5,
    kYZ = 6,
    kX = 7,
    kY = 8,
    kZ = 9,
    kNumTerms = 10
};

/**
  \brief Irradiance from its ten polynomial terms (red, green and blue each; alpha cleared).
*/
// 0x82EDC328
cIrradiance::cIrradiance(float r0, float g0, float b0, float r1, float g1, float b1, float r2, float g2, float b2, float r3, float g3, float b3, float r4, float g4, float b4, float r5, float g5, float b5, float r6, float g6, float b6, float r7, float g7, float b7, float r8, float g8, float b8, float r9, float g9, float b9)
{
    coeffs[0][0] = r0;
    coeffs[1][0] = r1;
    coeffs[2][0] = r2;
    coeffs[3][0] = r3;
    coeffs[4][0] = r4;
    coeffs[5][0] = r5;
    coeffs[6][0] = r6;
    coeffs[7][0] = r7;
    coeffs[8][0] = r8;
    coeffs[9][0] = r9;

    coeffs[0][1] = g0;
    coeffs[1][1] = g1;
    coeffs[2][1] = g2;
    coeffs[3][1] = g3;
    coeffs[4][1] = g4;
    coeffs[5][1] = g5;
    coeffs[6][1] = g6;
    coeffs[7][1] = g7;
    coeffs[8][1] = g8;
    coeffs[9][1] = g9;

    coeffs[0][2] = b0;
    coeffs[1][2] = b1;
    coeffs[2][2] = b2;
    coeffs[3][2] = b3;
    coeffs[4][2] = b4;
    coeffs[5][2] = b5;
    coeffs[6][2] = b6;
    coeffs[7][2] = b7;
    coeffs[8][2] = b8;
    coeffs[9][2] = b9;

    coeffs[0][3] = 0.0f;
    coeffs[1][3] = 0.0f;
    coeffs[2][3] = 0.0f;
    coeffs[3][3] = 0.0f;
    coeffs[4][3] = 0.0f;
    coeffs[5][3] = 0.0f;
    coeffs[6][3] = 0.0f;
    coeffs[7][3] = 0.0f;
    coeffs[8][3] = 0.0f;
    coeffs[9][3] = 0.0f;
}

/**
  \brief Clears every term (no light).
*/
// 0x82EDC458
void cIrradiance::Clear()
{
    for (int term = 0; term < kNumTerms; ++term)
    {
        coeffs[term][0] = coeffs[term][1] = coeffs[term][2] = coeffs[term][3] = 0.0f;
    }
}

/**
  \brief Sets the irradiance of a constant (ambient) radiance.
  \param ambientRGBA  The ambient radiance.
*/
// 0x82F03C20
void cIrradiance::Clear(const xcore::tRGBA &ambientRGBA)
{
    coeffs[kConstant][0] = ambientRGBA.Red() * c4;
    coeffs[kConstant][1] = ambientRGBA.Green() * c4;
    coeffs[kConstant][2] = ambientRGBA.Blue() * c4;
    coeffs[kConstant][3] = ambientRGBA.Alpha() * c4;

    for (int term = 1; term < kNumTerms; ++term)
    {
        coeffs[term][0] = coeffs[term][1] = coeffs[term][2] = coeffs[term][3] = 0.0f;
    }
}

/**
  \brief The ambient radiance the constant term stands for (the inverse of Clear(ambientRGBA)).
  \param ambientRGBA  Receives the radiance.
*/
// 0x82F03DA0
void cIrradiance::GetAmbient(xcore::tRGBA &ambientRGBA) const
{
    ambientRGBA.Red() = coeffs[kConstant][0] * c4i;
    ambientRGBA.Green() = coeffs[kConstant][1] * c4i;
    ambientRGBA.Blue() = coeffs[kConstant][2] * c4i;
    ambientRGBA.Alpha() = coeffs[kConstant][3] * c4i;
}

/**
  \brief Not implemented (asserts).
*/
// 0x82EDC4A0
void cIrradiance::InitByHarmonics(float *harmonics)
{
#line 138
    XCORE_ASSERT(0);
}

/**
  \brief Adds a light from one direction to the red, green and blue terms (one sample of the
         paper's prefiltering integral, converted to the polynomial form).
  \param colRGB  The light's radiance.
  \param domega  The solid angle the sample covers.
  \param x       The light direction.
  \param y
  \param z
*/
// 0x82EDC4E8
void cIrradiance::UpdateRGBCoeffs(const xcore::tRGBA &colRGB, float domega, float x, float y, float z)
{
    // The spherical harmonic basis: Y00 = 0.282095, Y1m = 0.488603 (y, z, x), Y2-2/Y2-1/Y21 =
    // 1.092548 (xy, yz, xz), Y20 = 0.315392 (3z^2 - 1), Y22 = 0.546274 (x^2 - y^2).
    const float kY00 = 0.282095f;
    const float kY1 = 0.488603f;
    const float kY2Cross = 1.092548f;
    const float kY20 = 0.315392f;
    const float kY22 = 0.546274f;
    const float kTwoC1 = 0.858086f;     // 2 c1: the cross terms
    const float kTwoC2 = 1.023328f;     // 2 c2: the linear terms

    const float *radiance = reinterpret_cast<const float *>(&colRGB);
    const float z2 = 3.0f * z * z - 1.0f;
    const float x2y2 = x * x - y * y;

    for (int col = 0; col < 3; ++col)
    {
        const float light = radiance[col] * domega;
        const float l00 = light * kY00;
        const float l1 = light * kY1;
        const float l2Cross = light * kY2Cross;
        const float l20 = light * kY20 * z2;
        const float l22 = light * kY22 * x2y2;

        coeffs[kConstant][col] += c4 * l00 - c5 * l20;
        coeffs[kXX][col] += c1 * l22;
        coeffs[kYY][col] -= c1 * l22;
        coeffs[kZZ][col] += c3 * l20;
        coeffs[kXY][col] += l2Cross * x * y * kTwoC1;
        coeffs[kXZ][col] += l2Cross * x * z * kTwoC1;
        coeffs[kYZ][col] += l2Cross * y * z * kTwoC1;
        coeffs[kX][col] += l1 * x * kTwoC2;
        coeffs[kY][col] += l1 * y * kTwoC2;
        coeffs[kZ][col] += l1 * z * kTwoC2;
    }
}

/**
  \brief Adds a light from one direction to the red, green and blue channels as raw spherical
         harmonic coefficients (Y00, the three Y1m, the five Y2m in rows 0 to 8; row 9 is not
         touched), each band weighted (4/17, 8/17, 15/17, 5/68, 15/68). The light's alpha is not
         used, and this is not the polynomial form UpdateRGBCoeffs writes.
  \param colRGBA  The light's radiance.
  \param domega   The solid angle the sample covers (not used).
  \param x        The light direction.
  \param y
  \param z
*/
// 0x82F03EB0
void cIrradiance::UpdateRGBACoeffs(const xcore::tRGBA &colRGBA, float domega, float x, float y, float z)
{
    using rw::math::vpu::Vector4;

    const Vector4 radiance(colRGBA.Red(), colRGBA.Green(), colRGBA.Blue(), 0.0f);
    Vector4 *harmonics = reinterpret_cast<Vector4 *>(coeffs);

    harmonics[0] += radiance * 0.23529412f;
    harmonics[1] += radiance * 0.47058824f * x;
    harmonics[2] += radiance * 0.47058824f * y;
    harmonics[3] += radiance * 0.47058824f * z;
    harmonics[4] += radiance * 0.88235295f * (x * z);
    harmonics[5] += radiance * 0.88235295f * (y * z);
    harmonics[6] += radiance * 0.88235295f * (x * y);
    harmonics[7] += radiance * 0.07352941f * (3.0f * z * z - 1.0f);
    harmonics[8] += radiance * 0.22058824f * (x * x - y * y);
}

/**
  \brief Adds irradiance, scaled per channel.
  \param irr      The irradiance to add.
  \param scale    Scale of all channels.
  \param colRGBA  Scale of each channel.
*/
// 0x82F04308
void cIrradiance::Add(const cIrradiance &irr, float scale, const xcore::tRGBA &colRGBA)
{
    const float red = colRGBA.Red() * scale;
    const float green = colRGBA.Green() * scale;
    const float blue = colRGBA.Blue() * scale;
    const float alpha = colRGBA.Alpha() * scale;

    for (int term = 0; term < kNumTerms; ++term)
    {
        coeffs[term][0] += irr.coeffs[term][0] * red;
        coeffs[term][1] += irr.coeffs[term][1] * green;
        coeffs[term][2] += irr.coeffs[term][2] * blue;
        coeffs[term][3] += irr.coeffs[term][3] * alpha;
    }
}

/**
  \brief Adds the alpha (rim light) channel of another irradiance, scaled.
  \param a      The irradiance whose alpha channel is added.
  \param scale  The scale.
*/
// 0x82EDC6F8
void cIrradiance::AddRim(const cIrradiance &a, float scale)
{
    for (int term = 0; term < kNumTerms; ++term)
    {
        coeffs[term][3] += a.coeffs[term][3] * scale;
    }
}

/**
  \brief Multiplies each channel by a colour.
  \param tintRGBA  The colour.
*/
// 0x82F04740
void cIrradiance::Tint(const xcore::tRGBA &tintRGBA)
{
    for (int term = 0; term < kNumTerms; ++term)
    {
        coeffs[term][0] = tintRGBA.Red() * coeffs[term][0];
        coeffs[term][1] = tintRGBA.Green() * coeffs[term][1];
        coeffs[term][2] = tintRGBA.Blue() * coeffs[term][2];
        coeffs[term][3] = tintRGBA.Alpha() * coeffs[term][3];
    }
}

/**
  \brief Multiplies each channel by a scale and a colour.
  \param scale    Scale of all channels.
  \param colRGBA  Scale of each channel.
*/
// 0x82F048B0
void cIrradiance::Scale(float scale, const xcore::tRGBA &colRGBA)
{
    for (int term = 0; term < kNumTerms; ++term)
    {
        coeffs[term][0] = colRGBA.Red() * (coeffs[term][0] * scale);
        coeffs[term][1] = colRGBA.Green() * (coeffs[term][1] * scale);
        coeffs[term][2] = colRGBA.Blue() * (coeffs[term][2] * scale);
        coeffs[term][3] = colRGBA.Alpha() * (coeffs[term][3] * scale);
    }
}

/**
  \brief The sum of two irradiances.
*/
// 0x82EDC7C8
cIrradiance operator+(const cIrradiance &lhs, const cIrradiance &rhs)
{
    cIrradiance result;

    for (int term = 0; term < kNumTerms; ++term)
    {
        result.coeffs[term][0] = lhs.coeffs[term][0] + rhs.coeffs[term][0];
        result.coeffs[term][1] = lhs.coeffs[term][1] + rhs.coeffs[term][1];
        result.coeffs[term][2] = lhs.coeffs[term][2] + rhs.coeffs[term][2];
        result.coeffs[term][3] = lhs.coeffs[term][3] + rhs.coeffs[term][3];
    }

    return result;
}

/**
  \brief An irradiance scaled.
*/
// 0x82EDCB18
cIrradiance operator*(const cIrradiance &lhs, float scale)
{
    cIrradiance result;

    for (int term = 0; term < kNumTerms; ++term)
    {
        result.coeffs[term][0] = lhs.coeffs[term][0] * scale;
        result.coeffs[term][1] = lhs.coeffs[term][1] * scale;
        result.coeffs[term][2] = lhs.coeffs[term][2] * scale;
        result.coeffs[term][3] = lhs.coeffs[term][3] * scale;
    }

    return result;
}

/**
  \brief Scales this irradiance in place.
  \return  This irradiance.
*/
// 0x82EDCDA0
cIrradiance &cIrradiance::operator*(float scale)
{
    for (int term = 0; term < kNumTerms; ++term)
    {
        coeffs[term][0] *= scale;
        coeffs[term][1] *= scale;
        coeffs[term][2] *= scale;
        coeffs[term][3] *= scale;
    }

    return *this;
}

/**
  \brief Moves the alpha channel of source into the red, green and blue channels of dest (alpha
         holds monochrome light; source's alpha is cleared).
*/
// 0x82EDD028
void cIrradiance::MoveMonochromeAdd(cIrradiance &source, cIrradiance &dest)
{
    for (int term = 0; term < kNumTerms; ++term)
    {
        dest.coeffs[term][0] += source.coeffs[term][3];
        dest.coeffs[term][1] += source.coeffs[term][3];
        dest.coeffs[term][2] += source.coeffs[term][3];
        source.coeffs[term][3] = 0.0f;
    }
}

/**
  \brief Rotates the irradiance: the quadratic terms are a symmetric matrix Q (E = n^T Q n + ...),
         which becomes m Q m^T; the linear terms are a vector, which becomes m times it; the constant
         term does not change. Asserts first (not meant to be used).
  \param m         The rotation (rows x, y, z used).
  \param FirstCol  First channel to rotate.
  \param LastCol   Last channel to rotate.
*/
// 0x82EF1D20
void cIrradiance::Transform(const rw::math::vpu::Matrix44 &m, int FirstCol, int LastCol)
{
#line 605
    XCORE_ASSERT(0);

    const float m00 = m.XAxis().GetX();
    const float m01 = m.XAxis().GetY();
    const float m02 = m.XAxis().GetZ();
    const float m10 = m.YAxis().GetX();
    const float m11 = m.YAxis().GetY();
    const float m12 = m.YAxis().GetZ();
    const float m20 = m.ZAxis().GetX();
    const float m21 = m.ZAxis().GetY();
    const float m22 = m.ZAxis().GetZ();

    for (int col = FirstCol; col <= LastCol; ++col)
    {
        const float xx = coeffs[kXX][col];
        const float yy = coeffs[kYY][col];
        const float zz = coeffs[kZZ][col];
        const float xy = coeffs[kXY][col];
        const float xz = coeffs[kXZ][col];
        const float yz = coeffs[kYZ][col];
        const float lx = coeffs[kX][col];
        const float ly = coeffs[kY][col];
        const float lz = coeffs[kZ][col];

        // m Q m^T expanded term by term, with the products of rows y and z of m and the quadratic terms
        // that several results share computed once (the binary's evaluation order: floating-point
        // results depend on it).
        const float yXX = m10 * xx;
        const float yYY = m11 * yy;
        const float yZZ = m12 * zz;
        const float zXX = m20 * xx;
        const float zYY = m21 * yy;
        const float zZZ = m22 * zz;
        const float zXY0 = m20 * xy;
        const float zXY1 = m21 * xy;
        const float zXZ0 = m20 * xz;
        const float zXZ2 = m22 * xz;
        const float zYZ1 = m21 * yz;
        const float zYZ2 = m22 * yz;
        const float xyLower = (m01 * yYY) * 2.0f + ((m10 * m01) * xy + ((m12 * m01) * yz + (m10 * m02) * xz));

        coeffs[kXX][col] = (m01 * m01) * yy + ((m00 * xx + (m02 * xz + m01 * xy)) * m00 + (m01 * yz + m02 * zz) * m02);
        coeffs[kYY][col] = m11 * yYY + (((yXX + m11 * xy) + m12 * xz) * m10 + (m11 * yz + yZZ) * m12);
        coeffs[kZZ][col] = m21 * zYY + (((zXX + m21 * xy) + zXZ2) * m20 + (zYZ1 + zZZ) * m22);
        coeffs[kXY][col] = m00 * (m12 * xz)
                         + (m00 * (m11 * xy) + ((m00 * yXX) * 2.0f + ((m02 * yZZ) * 2.0f + (m02 * (m11 * yz) + xyLower))));
        coeffs[kXZ][col] = m00 * zXZ2
                         + (m00 * zXY1 + ((m00 * zXX) * 2.0f + ((m02 * zZZ) * 2.0f + (m02 * zYZ1
                         + ((m01 * zYY) * 2.0f + (m01 * zYZ2 + (m01 * zXY0 + m02 * zXZ0)))))));
        coeffs[kYZ][col] = m10 * zXZ2
                         + (m10 * zXY1 + ((m10 * zXX) * 2.0f + ((m12 * zZZ) * 2.0f + (m12 * zYZ1
                         + ((m11 * zYY) * 2.0f + (m11 * zYZ2 + (m11 * zXY0 + m12 * zXZ0)))))));
        coeffs[kX][col] = m00 * lx + (m02 * lz + m01 * ly);
        coeffs[kY][col] = m10 * lx + (m12 * lz + m11 * ly);
        coeffs[kZ][col] = m20 * lx + (m22 * lz + m21 * ly);
    }
}

/**
  \brief Adds a directional light to the red, green and blue channels.
  \param direction  The direction the light comes from.
  \param colRGB     The light's radiance.
*/
// 0x82F04A38
void cIrradiance::UpdateByRGBDirectionalLight(const rw::math::vpu::Vector3 &direction, const xcore::tRGBA &colRGB)
{
    const float x = direction.GetX();
    const float y = direction.GetY();
    const float z = direction.GetZ();

    UpdateRGBCoeffs(colRGB, 1.0f, x, y, z);
}

/**
  \brief Adds a directional light to all four channels.
  \param direction  The direction the light comes from.
  \param colRGBA    The light's radiance.
*/
// 0x82F04AA8
void cIrradiance::UpdateByRGBADirectionalLight(const rw::math::vpu::Vector3 &direction, const xcore::tRGBA &colRGBA)
{
    const float x = direction.GetX();
    const float y = direction.GetY();
    const float z = direction.GetZ();

    UpdateRGBACoeffs(colRGBA, 1.0f, x, y, z);
}

/**
  \brief Adds a constant (ambient) radiance.
  \param colRGBA  The radiance.
*/
// 0x82F04B18
void cIrradiance::UpdateByAmbientLight(const xcore::tRGBA &colRGBA)
{
    coeffs[kConstant][0] += colRGBA.Red() * c4;
    coeffs[kConstant][1] += colRGBA.Green() * c4;
    coeffs[kConstant][2] += colRGBA.Blue() * c4;
    coeffs[kConstant][3] += colRGBA.Alpha() * c4;
}

} // namespace Render
} // namespace Sk8
