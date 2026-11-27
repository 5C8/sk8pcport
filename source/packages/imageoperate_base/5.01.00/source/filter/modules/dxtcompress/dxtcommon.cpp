// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The DXT block compressor: compresses one 4x4 block of A8R8G8B8 texels into a DXT1 to DXT5
/// (and byte-swapped) or DXN block, and pads a partial block at an image edge to a whole one.
///
/// The colour block is fitted with a principal component analysis: the principal axis of the
/// block's colours (power iteration on their covariance matrix), a two-cluster split of the
/// colours along it for the end points, then every colour projected onto the line between the
/// end points and quantized to three or four points of it, whichever has the smaller error.
/// Alpha blocks (DXT3 explicit, DXT5 interpolated) and the DXN channels are quantized directly.
///
/// Functions sit on their PDB lines: the asserts pass __LINE__.

#include <float.h>

#include "rw/core/base/endianswap.h"
#include "rw/core/debug/debug.h"
#include "rw/graphics/imageoperate/detail/argb_inl.h"
#include "rw/graphics/imageoperate/detail/image_inl.h"
#include "rw/graphics/imageoperate/psdmeta.h"
#include "rw/math/fpu/scalar.h"
#include "rw/math/vpu/constants.h"
#include "rw/math/vpu/vec_float.h"
#include "rw/math/vpu/vector3.h"
#include "rw/math/vpu/vector4.h"
#include "rw/math/vpu/detail/constants_operation_inline.h"
#include "rw/math/vpu/detail/vec_float_operation_inline.h"
#include "rw/math/vpu/detail/vector3_operation_inline.h"
#include "rw/math/vpu/detail/vector4_operation_inline.h"

#include "source/private_vectorutil.h"
#include "private_dxtcommon.h"

namespace {

/// The number of texels in a DXT block (DxtBlock::Width * DxtBlock::Height).
const unsigned int NumPixelsInBlock = 16;

/// The number of power iterations that refine the principal axis of a block's colours.
enum
{
    kNumPrincipalAxisIterations = 20
};

/// How the colours of a block are interpolated between its two end points: two colours between
/// them (four points, opaque) or one (three points, the fourth index is transparent black).
enum InterpolationMode
{
    THREEPOINT = 0,
    FOURPOINT = 1,
    NumInterpolationModes = 2,
    INTERPOLATIONMODE_FORCEENUMSIZEINT = 2147483647,
};

/// The quantized colour block: the two end points as A8R8G8B8, the interpolation mode and one
/// index byte per texel (0 = c0, 1 = c1, 2 and 3 = the points between, in the order of the mode).
struct DxtBlockInfo
{
    typedef unsigned char IndexType;
    rw::graphics::imageoperate::ArgbTemplate<unsigned char,unsigned int,255> c0;
    rw::graphics::imageoperate::ArgbTemplate<unsigned char,unsigned int,255> c1;
    InterpolationMode interpolationMode;
    __vector4 quantizedIndices;
};

/// The colours of a block as floats in [0, 1] (red, green, blue in x, y, z), and whether any of
/// its texels is transparent (alpha below one half).
struct DxtSourceVec3
{
    rw::math::vpu::Vector3 colors[16];
    unsigned int numColors;
    bool blockContainsAlpha;
};

/// A block's colours projected onto their principal axis: the centroid and the axis, the two end
/// points found on it, and the position of every colour along the line from c0 (four per t).
struct ProjectedSource
{
    rw::math::vpu::Vector3 centroid;
    rw::math::vpu::Vector3 principalAxis;
    rw::math::vpu::Vector3 c0;
    rw::math::vpu::Vector3 c1;
    rw::math::vpu::Vector4 t[4];
    const rw::math::vpu::Vector3 *colors;
    unsigned int numColors;
    bool blockContainsAlpha;
};

/// A texel colour as an integer and as a vector.
union Vector4_ARGB_Union
{
    int argb;
    __vector4 vector;
};

/// Four integers as an array and as a vector.
union Vector4_IntArray_Union
{
    int array[4];
    __vector4 vector;
};

/// The mapping of the quantized indices of a block (DxtBlockInfo::quantizedIndices) to the indices
/// of its DXT colour block, for a vperm.
union IndexLookupTable
{
    unsigned char array[16];
    __vector4 newIndices;
};

/// The indices of the first four colours of a block.
const Vector4_IntArray_Union gInitialIndices = { { 0, 1, 2, 3 } };
/// The low byte of each word.
const Vector4_IntArray_Union SIGN_REMOVE_MASK = { { 255, 255, 255, 255 } };
/// An A8R8G8B8 texel whose alpha is below one half is less than this as an unsigned word.
const Vector4_IntArray_Union ALPHA_THRESHOLD_COMPARE = { { (int)0x80000000, (int)0x80000000, (int)0x80000000, (int)0x80000000 } };
/// Clears the x element.
const Vector4_IntArray_Union X_ELEMENT_MASK_OUT = { { 0, -1, -1, -1 } };
/// A vperm control that reverses the order of the 16 bytes.
const Vector4_IntArray_Union BYTE_SWAP = { { 0x0F0E0D0C, 0x0B0A0908, 0x07060504, 0x03020100 } };







































































































































rw::math::vpu::Vector3 CLAMP_X_ABOVE_ZERO(0.0f, -FLT_MAX, -FLT_MAX);
rw::math::vpu::Vector3 CLAMP_Y_ABOVE_ZERO(-FLT_MAX, 0.0f, -FLT_MAX);
rw::math::vpu::Vector3 CLAMP_Z_ABOVE_ZERO(-FLT_MAX, -FLT_MAX, 0.0f);

rw::math::vpu::VecFloat gZero(0.0f);
rw::math::vpu::VecFloat gThird(1.0f / 3.0f);
rw::math::vpu::VecFloat gHalf(0.5f);
rw::math::vpu::VecFloat gTwo(2.0f);
rw::math::vpu::VecFloat gThree(3.0f);
rw::math::vpu::VecFloat gReciprocal16(1.0f / 16.0f);
rw::math::vpu::VecFloat gReciprocal256(1.0f / 256.0f);
rw::math::vpu::VecFloat CONVERT_BYTE_COLOR_TO_FLOAT(1.0f / 255.0f);
rw::math::vpu::VecFloat CONVERT_FLOAT_COLOR_TO_BYTE(255.0f);

/** \brief Quantizes gamma in [0, 1] to the nearest of NumIndices evenly spaced indices. */
// 0x8346D398: __QuantizeIndex<8>
// 0x8346D420: __QuantizeIndex<6>
template <int NumIndices>
inline int __QuantizeIndex(float gamma)







































































{
    // Round to the nearest index and keep it in range.

    return rw::math::fpu::Clamp(rw::math::fpu::IntFloor(gamma * (NumIndices - 1) + 0.5f), 0, NumIndices - 1);
}

/**
  \brief The index of the interpolated point nearest to val (numInterpolatedPoints at least 1).
*/
// 0x8344E5F0
unsigned char __FindBestQuantizedIndex(unsigned int numInterpolatedPoints, const float *interpolatedPoints, const float &val)
{





    rwASSERT(numInterpolatedPoints > 0);

    const unsigned char numPoints = static_cast<unsigned char>(numInterpolatedPoints);
    unsigned char bestIndex = 0;
    float bestDistance = rw::math::fpu::Abs(val - interpolatedPoints[0]);

    for (unsigned char i = 1; i < numPoints; ++i)
    {
        const float distance = rw::math::fpu::Abs(val - interpolatedPoints[i]);
        if (distance < bestDistance)
        {
            bestIndex = i;
            bestDistance = distance;
        }
    }

    return bestIndex;
}

/**
  \brief The position of a point along a line: the distance from c0 to the projection of point
         onto the line through c0 along axis (unit length), in every element.
*/
// 0x8344E6B0
inline rw::math::vpu::VecFloat __ProjectPointOnLine(const rw::math::vpu::Vector3 &point, const rw::math::vpu::Vector3 &c0, const rw::math::vpu::Vector3 &axis)
{

    return rw::math::vpu::Dot(axis, point - c0);
}

/**
  \brief Transposes a 4x4 matrix held as four row vectors.
*/
// 0x8344E6D0
inline void TransposeVectorData(const __vector4 &inRow0, const __vector4 &inRow1, const __vector4 &inRow2, const __vector4 &inRow3, __vector4 &outRow0, __vector4 &outRow1, __vector4 &outRow2, __vector4 &outRow3)
{
    const __vector4 merge02High = __vmrghw(inRow0, inRow2);
    const __vector4 merge13High = __vmrghw(inRow1, inRow3);
    const __vector4 merge02Low = __vmrglw(inRow0, inRow2);
    const __vector4 merge13Low = __vmrglw(inRow1, inRow3);

    outRow0 = __vmrghw(merge02High, merge13High);
    outRow1 = __vmrglw(merge02High, merge13High);
    outRow2 = __vmrghw(merge02Low, merge13Low);
    outRow3 = __vmrglw(merge02Low, merge13Low);
}

/**
  \brief The positions of four points along a line (__ProjectPointOnLine of each, one element per
         point; the w elements are included).
*/
// 0x83461250
inline rw::math::vpu::Vector4 __ProjectFourPointsOnLine(const rw::math::vpu::Vector3 point[], const rw::math::vpu::Vector3 &c0, const rw::math::vpu::Vector3 &axis)


{
    __vector4 pointsX;
    __vector4 pointsY;
    __vector4 pointsZ;
    __vector4 pointsW;


    TransposeVectorData(point[0], point[1], point[2], point[3], pointsX, pointsY, pointsZ, pointsW);

    // The dot product of axis with each point minus c0, one element per point.









    return rw::math::vpu::Vector4(__vmaddfp(__vspltw(axis, 3), __vsubfp(pointsW, __vspltw(c0, 3)), __vmaddfp(__vspltw(axis, 2), __vsubfp(pointsZ, __vspltw(c0, 2)), __vmaddfp(__vspltw(axis, 1), __vsubfp(pointsY, __vspltw(c0, 1)), __vmulfp(__vspltw(axis, 0), __vsubfp(pointsX, __vspltw(c0, 0)))))));
}
// 0x8344E718: the squared lengths of four vectors (all four elements), one element per vector.
inline rw::math::vpu::Vector4 MagnitudeSquared(const rw::math::vpu::Vector3 vector[])
{
    __vector4 vectorsX;
    __vector4 vectorsY;
    __vector4 vectorsZ;
    __vector4 vectorsW;
    TransposeVectorData(vector[0], vector[1], vector[2], vector[3], vectorsX, vectorsY, vectorsZ, vectorsW);






    return rw::math::vpu::Vector4(__vmaddfp(vectorsW, vectorsW, __vmaddfp(vectorsZ, vectorsZ, __vmaddfp(vectorsY, vectorsY, __vmulfp(vectorsX, vectorsX)))));
}

/**
  \brief Unpacks four A8R8G8B8 texels into one vector each, a channel (0 to 255) per word.
  \param pixelData  The four texels.
  \param color0     Receives the first texel: alpha, red, green, blue.
  \param color1     Receives the second texel.
  \param color2     Receives the third texel.
  \param color3     Receives the fourth texel.
*/
// 0x8344E770
inline void UnpackPixelData(const __vector4 &pixelData, __vector4 &color0, __vector4 &color1, __vector4 &color2, __vector4 &color3)
















{
    // Sign extending twice spreads the bytes over the words; the mask drops the extension.
    const __vector4 texels01 = __vupkhsb(pixelData);
    const __vector4 texels23 = __vupklsb(pixelData);
    color0 = __vand(__vupkhsb(texels01), SIGN_REMOVE_MASK.vector);
    color1 = __vand(__vupklsb(texels01), SIGN_REMOVE_MASK.vector);
    color2 = __vand(__vupkhsb(texels23), SIGN_REMOVE_MASK.vector);
    color3 = __vand(__vupklsb(texels23), SIGN_REMOVE_MASK.vector);
}
/** \brief Converts a 4x4 block of A8R8G8B8 texels (rows sourcePitch bytes apart) to float colours. */
// 0x834612E0
inline void ConstructDXTSourceVec3(DxtSourceVec3 *outSourceVec3, const rw::graphics::imageoperate::ArgbTemplate<unsigned char,unsigned int,255> *source, unsigned int sourcePitch)
{






    rwASSERT(outSourceVec3 != NULL);

    const unsigned char *srcRow = reinterpret_cast<const unsigned char *>(source);
    const unsigned char *packedRow0 = srcRow;
    const unsigned char *packedRow1 = srcRow + sourcePitch;
    const unsigned char *packedRow2 = srcRow + 2 * sourcePitch;
    const unsigned char *packedRow3 = srcRow + 3 * sourcePitch;
    rw::math::vpu::Vector3 *outColor = outSourceVec3->colors;

    const __vector4 row0 = rw::graphics::imageoperate::LoadUnaligned(packedRow0, 0);
    const __vector4 row1 = rw::graphics::imageoperate::LoadUnaligned(packedRow1, 0);
    const __vector4 row2 = rw::graphics::imageoperate::LoadUnaligned(packedRow2, 0);
    const __vector4 row3 = rw::graphics::imageoperate::LoadUnaligned(packedRow3, 0);

    // The block has alpha when a texel, as an unsigned word, is below 0x80000000.
    unsigned int compareResult;
    __vcmpequwR(gZero.mV, __vor(__vor(__vor(__vcmpgtuw(ALPHA_THRESHOLD_COMPARE.vector, row0), __vcmpgtuw(ALPHA_THRESHOLD_COMPARE.vector, row1)), __vcmpgtuw(ALPHA_THRESHOLD_COMPARE.vector, row2)), __vcmpgtuw(ALPHA_THRESHOLD_COMPARE.vector, row3)), &compareResult);

    __vector4 color00, color01, color02, color03;
    __vector4 color10, color11, color12, color13;
    __vector4 color20, color21, color22, color23;
    __vector4 color30, color31, color32, color33;













    UnpackPixelData(row0, color00, color01, color02, color03);
    UnpackPixelData(row1, color10, color11, color12, color13);
    UnpackPixelData(row2, color20, color21, color22, color23);
    UnpackPixelData(row3, color30, color31, color32, color33);

    // Rotate every texel from alpha, red, green, blue to red, green, blue (vsldoi by one word)
    // and scale it to [0, 1]. The fourth word, unused, comes from the first row's texel of the
    // column.
    const __vector4 scale = CONVERT_BYTE_COLOR_TO_FLOAT.mV;













    outColor[0] = __vmulfp(__vcfsx(__vsldoi(color00, color00, 4), 0), scale);
    outColor[1] = __vmulfp(__vcfsx(__vsldoi(color01, color01, 4), 0), scale);
    outColor[2] = __vmulfp(__vcfsx(__vsldoi(color02, color02, 4), 0), scale);
    outColor[3] = __vmulfp(__vcfsx(__vsldoi(color03, color03, 4), 0), scale);

    outColor[4] = __vmulfp(__vcfsx(__vsldoi(color10, color00, 4), 0), scale);
    outColor[5] = __vmulfp(__vcfsx(__vsldoi(color11, color01, 4), 0), scale);
    outColor[6] = __vmulfp(__vcfsx(__vsldoi(color12, color02, 4), 0), scale);
    outColor[7] = __vmulfp(__vcfsx(__vsldoi(color13, color03, 4), 0), scale);
    outColor[8] = __vmulfp(__vcfsx(__vsldoi(color20, color00, 4), 0), scale);
    outColor[9] = __vmulfp(__vcfsx(__vsldoi(color21, color01, 4), 0), scale);
    outColor[10] = __vmulfp(__vcfsx(__vsldoi(color22, color02, 4), 0), scale);
    outColor[11] = __vmulfp(__vcfsx(__vsldoi(color23, color03, 4), 0), scale);
    outColor[12] = __vmulfp(__vcfsx(__vsldoi(color30, color00, 4), 0), scale);
    outColor[13] = __vmulfp(__vcfsx(__vsldoi(color31, color01, 4), 0), scale);
    outColor[14] = __vmulfp(__vcfsx(__vsldoi(color32, color02, 4), 0), scale);
    outColor[15] = __vmulfp(__vcfsx(__vsldoi(color33, color03, 4), 0), scale);






















    outSourceVec3->numColors = NumPixelsInBlock;
    outSourceVec3->blockContainsAlpha = !RWMATH_COMPARE_ALL_TRUE(compareResult);


}

/**
  \brief Finds the principal axis of a block's colours (the direction of their largest variance)
         and their centroid.
  \param outAxis      Receives the axis (unit length; the x axis when the colours do not vary).
  \param outCentroid  Receives the mean colour.
  \param source       The colours.
*/
// 0x834615F0
void ComputePrincipalAxisAndCentroid(rw::math::vpu::Vector3 *__restrict outAxis, rw::math::vpu::Vector3 *__restrict outCentroid, const DxtSourceVec3 &source)





































{
    using namespace rw::math::vpu;








    rwASSERT(outAxis != NULL);









    if (source.numColors == 0)
    {
        *outAxis = GetVector3_XAxis();
        return;
    }





    rwASSERT(source.numColors == NumPixelsInBlock);

    const Vector3 &c0 = source.colors[0];
    const Vector3 &c1 = source.colors[1];
    const Vector3 &c2 = source.colors[2];
    const Vector3 &c3 = source.colors[3];
    const Vector3 &c4 = source.colors[4];
    const Vector3 &c5 = source.colors[5];
    const Vector3 &c6 = source.colors[6];
    const Vector3 &c7 = source.colors[7];
    const Vector3 &c8 = source.colors[8];
    const Vector3 &c9 = source.colors[9];
    const Vector3 &c10 = source.colors[10];
    const Vector3 &c11 = source.colors[11];
    const Vector3 &c12 = source.colors[12];
    const Vector3 &c13 = source.colors[13];
    const Vector3 &c14 = source.colors[14];
    const Vector3 &c15 = source.colors[15];
    Vector3 cov[3];

    // The bounding box and the sum of the colours, each reduced pairwise.

















































    const Vector3 minColor = Min(Min(Min(Min(c0, c1), Min(c2, c3)), Min(Min(c4, c5), Min(c6, c7))), Min(Min(Min(c8, c9), Min(c10, c11)), Min(Min(c12, c13), Min(c14, c15))));





































    const Vector3 maxColor = Max(Max(Max(Max(c0, c1), Max(c2, c3)), Max(Max(c4, c5), Max(c6, c7))), Max(Max(Max(c8, c9), Max(c10, c11)), Max(Max(c12, c13), Max(c14, c15))));
    const Vector3 sum = ((c0 + c1) + (c2 + c3)) + ((c4 + c5) + (c6 + c7)) + (((c8 + c9) + (c10 + c11)) + ((c12 + c13) + (c14 + c15)));

    // Row i of the covariance matrix: first the sum of colour * colour[i].
    cov[0] = __vmulfp(__vspltw(c0, 0), c0);
    cov[0] = __vmaddfp(__vspltw(c1, 0), c1, cov[0]);
    cov[0] = __vmaddfp(__vspltw(c2, 0), c2, cov[0]);
    cov[0] = __vmaddfp(__vspltw(c3, 0), c3, cov[0]);
    cov[0] = __vmaddfp(__vspltw(c4, 0), c4, cov[0]);
    cov[0] = __vmaddfp(__vspltw(c5, 0), c5, cov[0]);
    cov[0] = __vmaddfp(__vspltw(c6, 0), c6, cov[0]);
    cov[0] = __vmaddfp(__vspltw(c7, 0), c7, cov[0]);
    cov[0] = __vmaddfp(__vspltw(c8, 0), c8, cov[0]);
    cov[0] = __vmaddfp(__vspltw(c9, 0), c9, cov[0]);
    cov[0] = __vmaddfp(__vspltw(c10, 0), c10, cov[0]);
    cov[0] = __vmaddfp(__vspltw(c11, 0), c11, cov[0]);
    cov[0] = __vmaddfp(__vspltw(c12, 0), c12, cov[0]);
    cov[0] = __vmaddfp(__vspltw(c13, 0), c13, cov[0]);
    cov[0] = __vmaddfp(__vspltw(c14, 0), c14, cov[0]);
    cov[0] = __vmaddfp(__vspltw(c15, 0), c15, cov[0]);
    cov[1] = __vmulfp(__vspltw(c0, 1), c0);
    cov[1] = __vmaddfp(__vspltw(c1, 1), c1, cov[1]);
    cov[1] = __vmaddfp(__vspltw(c2, 1), c2, cov[1]);
    cov[1] = __vmaddfp(__vspltw(c3, 1), c3, cov[1]);
    cov[1] = __vmaddfp(__vspltw(c4, 1), c4, cov[1]);
    cov[1] = __vmaddfp(__vspltw(c5, 1), c5, cov[1]);
    cov[1] = __vmaddfp(__vspltw(c6, 1), c6, cov[1]);
    cov[1] = __vmaddfp(__vspltw(c7, 1), c7, cov[1]);
    cov[1] = __vmaddfp(__vspltw(c8, 1), c8, cov[1]);
    cov[1] = __vmaddfp(__vspltw(c9, 1), c9, cov[1]);
    cov[1] = __vmaddfp(__vspltw(c10, 1), c10, cov[1]);
    cov[1] = __vmaddfp(__vspltw(c11, 1), c11, cov[1]);
    cov[1] = __vmaddfp(__vspltw(c12, 1), c12, cov[1]);
    cov[1] = __vmaddfp(__vspltw(c13, 1), c13, cov[1]);
    cov[1] = __vmaddfp(__vspltw(c14, 1), c14, cov[1]);
    cov[1] = __vmaddfp(__vspltw(c15, 1), c15, cov[1]);
    cov[2] = __vmulfp(__vspltw(c0, 2), c0);
    cov[2] = __vmaddfp(__vspltw(c1, 2), c1, cov[2]);
    cov[2] = __vmaddfp(__vspltw(c2, 2), c2, cov[2]);
    cov[2] = __vmaddfp(__vspltw(c3, 2), c3, cov[2]);
    cov[2] = __vmaddfp(__vspltw(c4, 2), c4, cov[2]);
    cov[2] = __vmaddfp(__vspltw(c5, 2), c5, cov[2]);
    cov[2] = __vmaddfp(__vspltw(c6, 2), c6, cov[2]);
    cov[2] = __vmaddfp(__vspltw(c7, 2), c7, cov[2]);
    cov[2] = __vmaddfp(__vspltw(c8, 2), c8, cov[2]);
    cov[2] = __vmaddfp(__vspltw(c9, 2), c9, cov[2]);
    cov[2] = __vmaddfp(__vspltw(c10, 2), c10, cov[2]);
    cov[2] = __vmaddfp(__vspltw(c11, 2), c11, cov[2]);
    cov[2] = __vmaddfp(__vspltw(c12, 2), c12, cov[2]);
    cov[2] = __vmaddfp(__vspltw(c13, 2), c13, cov[2]);
    cov[2] = __vmaddfp(__vspltw(c14, 2), c14, cov[2]);
    cov[2] = __vmaddfp(__vspltw(c15, 2), c15, cov[2]);

    rwASSERT(source.numColors == NumPixelsInBlock);

    // The covariance matrix: E[colour * colour[i]] - E[colour] * E[colour[i]]. Rounding can make a
    // diagonal element (a variance) slightly negative: clamp those to zero.








    rwASSERT(source.numColors == NumPixelsInBlock);
    cov[0] = Max(cov[0] * gReciprocal16 - (sum * sum.GetX()) * gReciprocal256, CLAMP_X_ABOVE_ZERO);
    cov[1] = Max(cov[1] * gReciprocal16 - (sum * sum.GetY()) * gReciprocal256, CLAMP_Y_ABOVE_ZERO);
    cov[2] = Max(cov[2] * gReciprocal16 - (sum * sum.GetZ()) * gReciprocal256, CLAMP_Z_ABOVE_ZERO);














    *outCentroid = sum * gReciprocal16;

    // Drop the rows and columns of the colour elements that do not vary over the block: their
    // rounding noise would otherwise pull the axis.
    const __vector4 allOnes = __vcmpeqfp(gZero.mV, gZero.mV);
    const __vector4 yElementMaskOut = __vsldoi(X_ELEMENT_MASK_OUT.vector, X_ELEMENT_MASK_OUT.vector, 12);
    const __vector4 zElementMaskOut = __vsldoi(yElementMaskOut, yElementMaskOut, 12);
    const __vector4 xIsConstant = __vcmpeqfp(__vspltw(minColor, 0), __vspltw(maxColor, 0));
    const __vector4 yIsConstant = __vcmpeqfp(__vspltw(minColor, 1), __vspltw(maxColor, 1));
    const __vector4 zIsConstant = __vcmpeqfp(__vspltw(minColor, 2), __vspltw(maxColor, 2));









    __vector4 columnMask = __vsel(allOnes, X_ELEMENT_MASK_OUT.vector, xIsConstant);
    columnMask = __vsel(columnMask, yElementMaskOut, yIsConstant);
    columnMask = __vsel(columnMask, zElementMaskOut, zIsConstant);

    const Vector3 covRow0 = __vand(cov[0], __vand(__vxor(xIsConstant, allOnes), columnMask));
    const Vector3 covRow1 = __vand(cov[1], __vand(__vxor(yIsConstant, allOnes), columnMask));
    const Vector3 covRow2 = __vand(cov[2], __vand(__vxor(zIsConstant, allOnes), columnMask));

    // No variance at all: any axis will do.








    const VecFloat trace = VecFloat(__vaddfp(__vaddfp(__vspltw(covRow0, 0), __vspltw(covRow1, 1)), __vspltw(covRow2, 2)));
    if (gZero >= trace)
    {
        *outAxis = GetVector3_XAxis();
        return;
    }

    // Power iteration, starting from the axis along which the bounding box is longest.






















    const Vector3 extent = Abs(maxColor - minColor);


    const __vector4 extentX = __vspltw(extent, 0);
    const __vector4 extentY = __vspltw(extent, 1);
    const __vector4 extentZ = __vspltw(extent, 2);
    const __vector4 xIsLonger = __vcmpgtfp(extentX, extentY);
    const __vector4 longestXY = __vsel(extentY, extentX, xIsLonger);
    Vector3 axis = __vsel(__vsel(GetVector3_YAxis(), GetVector3_XAxis(), xIsLonger), GetVector3_ZAxis(), __vcmpgtfp(extentZ, longestXY));

    for (unsigned int i = 0; i < kNumPrincipalAxisIterations; ++i)
    {



























        axis = __vmaddfp(covRow2, __vspltw(axis, 2), __vmaddfp(covRow1, __vspltw(axis, 1), __vmulfp(covRow0, __vspltw(axis, 0))));

        axis = NormalizeEstimate(axis);
    }
























    *outAxis = Normalize(axis);


}

/**
  \brief Per element, the larger of two keys (into maxKeys) and the value that goes with it (into
         maxValues; value1 where the keys are equal).
*/
// 0x8344E7C0
inline void FindMaximumKeyValue(const __vector4 &keys0, const __vector4 &value0, const __vector4 &keys1, const __vector4 &value1, __vector4 &maxKeys, __vector4 &maxValues)


{





    const __vector4 firstIsGreater = __vcmpgtfp(keys0, keys1);
    maxKeys = __vmaxfp(keys0, keys1);

    maxValues = __vsel(value1, value0, firstIsGreater);
}

/**
  \brief Finds the two end points of a block's colours: splits the colours into the two halves on
         either side of the centroid along the principal axis and takes the midpoint of each half's
         mean and its extreme colour, then sets the centroid and axis of the line through them.
  \param outProjectedSource  Holds the centroid and principal axis (ComputePrincipalAxisAndCentroid)
                             and receives the end points c0 and c1, the new centroid and axis.
  \param source              The colours.
*/
// 0x83461C88
void ComputeClusteredEndpoints(ProjectedSource *outProjectedSource, const DxtSourceVec3 &source)


{
    using namespace rw::math::vpu;








    const __vector4 zero = __vspltisw(0);
    const VecFloat half = gHalf;





    rwASSERT(outProjectedSource != NULL);

    rwASSERT(source.numColors == NumPixelsInBlock);

    // The weights (1/16 per colour) and the sums of the colours of each half.
    Vector4 leftTotalWeight = zero;
    Vector4 rightTotalWeight = zero;
    __vector4 leftSum = zero;
    __vector4 rightSum = zero;
    // The smallest and largest squared length of the colours of each half, and their indices.
    // Colours are in [0, 1]^3, so 3 is above any squared length.
    __vector4 leftMinMagnitude = __vcfsx(__vspltisw(3), 0);
    __vector4 rightMinMagnitude = leftMinMagnitude;
    __vector4 leftMaxMagnitude = zero;
    __vector4 rightMaxMagnitude = zero;
    __vector4 leftMinIndex = zero;
    __vector4 rightMinIndex = zero;
    __vector4 leftMaxIndex = zero;
    __vector4 rightMaxIndex = zero;
    __vector4 indexVector = gInitialIndices.vector;

    rwASSERT(source.numColors == NumPixelsInBlock);

    for (unsigned int i = 0; i < source.numColors; i += 4)
    {
        const Vector3 *colors = &source.colors[i];

        // Each colour goes to the right half when it lies beyond the centroid along the axis.

































        const Vector4 distances = __ProjectFourPointsOnLine(colors, outProjectedSource->centroid, outProjectedSource->principalAxis);
        const Vector4 magnitudes = MagnitudeSquared(colors);
        const __vector4 isRight = __vcmpgtfp(distances, gZero.mV);
        const __vector4 rightWeight = __vsel(gZero.mV, gReciprocal16.mV, isRight);
        const __vector4 leftWeight = __vsel(gReciprocal16.mV, gZero.mV, isRight);





        rightTotalWeight = __vaddfp(rightTotalWeight, rightWeight);
        leftTotalWeight = __vaddfp(leftTotalWeight, leftWeight);

        rightSum = __vmaddfp(colors[0], __vspltw(rightWeight, 0), __vmaddfp(colors[1], __vspltw(rightWeight, 1), __vmaddfp(colors[2], __vspltw(rightWeight, 2), __vmaddfp(colors[3], __vspltw(rightWeight, 3), rightSum))));
        leftSum = __vmaddfp(colors[0], __vspltw(leftWeight, 0), __vmaddfp(colors[1], __vspltw(leftWeight, 1), __vmaddfp(colors[2], __vspltw(leftWeight, 2), __vmaddfp(colors[3], __vspltw(leftWeight, 3), leftSum))));

        // Track the extremes of the half each colour went to.




        const __vector4 currentMin = __vsel(leftMinMagnitude, rightMinMagnitude, isRight);
        const __vector4 newMin = __vminfp(magnitudes, currentMin);
        const __vector4 isNewMin = __vcmpgtfp(currentMin, magnitudes);
        const __vector4 currentMax = __vsel(leftMaxMagnitude, rightMaxMagnitude, isRight);
        const __vector4 newMax = __vmaxfp(magnitudes, currentMax);
        const __vector4 isNewMax = __vcmpgtfp(magnitudes, currentMax);

        leftMinMagnitude = __vsel(newMin, leftMinMagnitude, isRight);
        rightMinMagnitude = __vsel(rightMinMagnitude, newMin, isRight);
        leftMaxMagnitude = __vsel(newMax, leftMaxMagnitude, isRight);
        rightMaxMagnitude = __vsel(rightMaxMagnitude, newMax, isRight);

        const __vector4 newMinIndex = __vsel(__vsel(leftMinIndex, rightMinIndex, isRight), indexVector, isNewMin);
        const __vector4 newMaxIndex = __vsel(__vsel(leftMaxIndex, rightMaxIndex, isRight), indexVector, isNewMax);
        leftMinIndex = __vsel(newMinIndex, leftMinIndex, isRight);
        rightMinIndex = __vsel(rightMinIndex, newMinIndex, isRight);
        leftMaxIndex = __vsel(newMaxIndex, leftMaxIndex, isRight);
        rightMaxIndex = __vsel(rightMaxIndex, newMaxIndex, isRight);

        indexVector = __vadduwm(indexVector, __vspltisw(4));
    }

    // Reduce the four elements of each extreme to one: transposed, the keys of element i are
    // (-leftMin, leftMax, -rightMin, rightMax) of element i, so one maximum search over the four
    // finds all four extremes.
    const __vector4 signBit = __vslw(__vspltisw(-1), __vspltisw(-1));
    __vector4 indices0, indices1, indices2, indices3;
    __vector4 keys0, keys1, keys2, keys3;

    TransposeVectorData(leftMinIndex, leftMaxIndex, rightMinIndex, rightMaxIndex, indices0, indices1, indices2, indices3);






















    TransposeVectorData(__vxor(leftMinMagnitude, signBit), leftMaxMagnitude, __vxor(rightMinMagnitude, signBit), rightMaxMagnitude, keys0, keys1, keys2, keys3);

    __vector4 maxKeys01, maxIndices01, maxKeys23, maxIndices23, maxKeys;
    Vector4_IntArray_Union maxIndices;

    FindMaximumKeyValue(keys0, indices0, keys1, indices1, maxKeys01, maxIndices01);
    FindMaximumKeyValue(keys2, indices2, keys3, indices3, maxKeys23, maxIndices23);










    FindMaximumKeyValue(maxKeys01, maxIndices01, maxKeys23, maxIndices23, maxKeys, maxIndices.vector);

    // The end points: half way between the mean of each half and its colour farthest from the
    // other end (the shortest of the left half when c0 is the shorter mean, else the longest).
    const Vector3 &leftMinColor = source.colors[maxIndices.array[0]];
    const Vector3 &leftMaxColor = source.colors[maxIndices.array[1]];
    const Vector3 &rightMinColor = source.colors[maxIndices.array[2]];
    const Vector3 &rightMaxColor = source.colors[maxIndices.array[3]];
    const Vector4 one = __vcfsx(__vspltisw(1), 0);
    const VecFloat leftTotal = Dot(leftTotalWeight, one);
    const VecFloat rightTotal = Dot(rightTotalWeight, one);

    outProjectedSource->c0 = __vand(__vcmpgtfp(leftTotal.mV, gZero.mV), __vmulfp(leftSum, Reciprocal(leftTotal).mV));
    outProjectedSource->c1 = __vand(__vcmpgtfp(rightTotal.mV, gZero.mV), __vmulfp(rightSum, Reciprocal(rightTotal).mV));

    const __vector4 c0IsLonger = __vcmpgtfp(MagnitudeSquared(outProjectedSource->c0).mV, MagnitudeSquared(outProjectedSource->c1).mV);

    outProjectedSource->c0 = outProjectedSource->c0 * half;
    outProjectedSource->c0 = __vmaddfp(__vsel(leftMinColor, leftMaxColor, c0IsLonger), half.mV, outProjectedSource->c0);
    outProjectedSource->c1 = outProjectedSource->c1 * half;
    outProjectedSource->c1 = __vmaddfp(__vsel(rightMaxColor, rightMinColor, c0IsLonger), half.mV, outProjectedSource->c1);

    // The centroid and axis of the line through the end points (kept where they coincide).
    const Vector3 c0 = outProjectedSource->c0;
    const Vector3 c1 = outProjectedSource->c1;
    const __vector4 endPointsEqual = __vcmpeqfp(c0, c1);

    outProjectedSource->centroid = __vsel((c0 + c1) * gHalf, c0, endPointsEqual);
    outProjectedSource->principalAxis = __vsel(Normalize(c1 - c0), outProjectedSource->principalAxis, endPointsEqual);








































































}

/**
  \brief Projects a block's colours onto the line between its end points.
  \param outProjectedSource  Holds the end points and axis (ComputeClusteredEndpoints) and
                             receives the colours' positions along the line from c0 (t) and the
                             colours themselves.
  \param source              The colours.
*/
// 0x834621D8
inline void ComputeProjectedSourceColors(ProjectedSource *outProjectedSource, const DxtSourceVec3 &source)







{


    rwASSERT(outProjectedSource != NULL);


    rwASSERT(source.numColors >= NumPixelsInBlock);
    for (unsigned int i = 0; i < source.numColors; i += 4)
    {









        outProjectedSource->t[i / 4] = rw::math::vpu::Vector4(__ProjectPointOnLine(source.colors[i + 0], outProjectedSource->c0, outProjectedSource->principalAxis), __ProjectPointOnLine(source.colors[i + 1], outProjectedSource->c0, outProjectedSource->principalAxis), __ProjectPointOnLine(source.colors[i + 2], outProjectedSource->c0, outProjectedSource->principalAxis), __ProjectPointOnLine(source.colors[i + 3], outProjectedSource->c0, outProjectedSource->principalAxis));
    }


    outProjectedSource->colors = source.colors;
    outProjectedSource->numColors = source.numColors;
    outProjectedSource->blockContainsAlpha = source.blockContainsAlpha;


}
/** \brief Quantizes four positions in [0, 1] to steps_minus_one + 1 points; returns the indices
           and adds the squared errors to errorVectorAccumulator. */
// 0x8344E7E8
inline rw::math::vpu::Vector4 QuantizeFourElements(const rw::math::vpu::Vector4 &tVector, rw::math::vpu::Vector4 &errorVectorAccumulator, const rw::math::vpu::VecFloat &steps_minus_one, const rw::math::vpu::VecFloat &reciprocal_steps_minus_one)
{









    const __vector4 quantized = __vmaxfp(__vminfp(__vrfin(__vmulfp(tVector, steps_minus_one.mV)), steps_minus_one.mV), __vspltisw(0));
    const __vector4 error = __vsubfp(tVector, __vmulfp(quantized, reciprocal_steps_minus_one.mV));
    errorVectorAccumulator = __vmaddfp(error, error, errorVectorAccumulator);



    return rw::math::vpu::Vector4(__vctuxs(quantized, 0));
}
/** \brief Packs the low byte of each word of the four vectors into one vector of 16 bytes. */
// 0x8344E828
inline __vector4 PackIndices(__vector4 indices[])

{



    return __vpkuhum(__vpkuhum(indices[0], indices[1]), __vpkuhum(indices[2], indices[3]));
}
/** \brief Packs 16 two-bit indices, one per byte, into the first word: the four of each word go
           to the word's low byte, the first byte's in the top bits. */
// 0x8344E858
inline __vector4 PackByteIndices(const __vector4 &indices)
{


    const __vector4 mask = __vspltisw(3);
    const __vector4 bytes = indices;
    const __vector4 shiftIndex = __vspltisb(6);
    const __vector4 shiftMask = __vspltisb(2);

    // The two bits of byte k of a word go to bits 6 - 2k and 7 - 2k of its low byte.





    const __vector4 mask2 = __vsl(mask, shiftMask);
    const __vector4 indices6 = __vsr(bytes, shiftIndex);
    const __vector4 mask4 = __vsl(mask2, shiftMask);
    const __vector4 indices12 = __vsr(indices6, shiftIndex);
    const __vector4 mask6 = __vsl(mask4, shiftMask);
    const __vector4 indices18 = __vsr(indices12, shiftIndex);
    __vector4 packed = __vor(__vor(__vor(__vand(mask, bytes), __vand(mask2, indices6)), __vand(mask4, indices12)), __vand(mask6, indices18));

    // Keep the low byte of each word.



    packed = __vpkuwum(packed, packed);
    return __vpkuhum(packed, packed);

}

/**
  \brief Converts a float colour (red, green, blue in [0, 1]) to an A8R8G8B8 texel (alpha 0).
  \param colour  The colour.
  \param argb    Receives the texel.
*/
// 0x83462350
inline void ConvertFloatColourToPackedARGB(const rw::math::vpu::Vector3 &colour, rw::graphics::imageoperate::ArgbTemplate<unsigned char,unsigned int,255> &argb)












{
    typedef rw::graphics::imageoperate::ArgbTemplate<unsigned char, unsigned int, 255> Argb;

    Vector4_ARGB_Union result;

    // Words red, green, blue, w to bytes in the order w (alpha), red, green, blue.
    const __vector4 channels = __vctuxs(__vmulfp(colour, CONVERT_FLOAT_COLOR_TO_BYTE.mV), 0);
    const __vector4 rotated = __vsldoi(channels, channels, 12);
    const __vector4 halfwords = __vpkuwum(rotated, rotated);
    result.vector = __vpkuhum(halfwords, halfwords);

    argb = reinterpret_cast<const Argb &>(result.argb);
}

/**
  \brief Quantizes the projected colours (ComputeProjectedSourceColors) into outBlockInfo: the end
         points as A8R8G8B8 and each colour mapped to the nearest of three points of the line
         between them (or four, for a block without alpha when that fits better).
*/
// 0x83462398
void ComputeDxtBlockInfo(DxtBlockInfo *outBlockInfo, const ProjectedSource &source)
{
    using namespace rw::math::vpu;









































































    VecFloat total3PointErrorSquared = gZero;
    VecFloat total4PointErrorSquared = gZero;

    ConvertFloatColourToPackedARGB(source.c0, outBlockInfo->c0);
    ConvertFloatColourToPackedARGB(source.c1, outBlockInfo->c1);

    const bool endPointsEqual = (source.c0 == source.c1);



    if (endPointsEqual)
    {
        // A single colour: every texel takes c0.
        outBlockInfo->quantizedIndices = __vspltisw(0);
        outBlockInfo->interpolationMode = THREEPOINT;
    }
    else
    {
        // The positions of the colours along the line, 0 at c0 and 1 at c1.
        const VecFloat reciprocalLength = MagnitudeRecip(source.c1 - source.c0);
        const Vector4 t0 = source.t[0] * reciprocalLength;
        const Vector4 t1 = source.t[1] * reciprocalLength;
        const Vector4 t2 = source.t[2] * reciprocalLength;
        const Vector4 t3 = source.t[3] * reciprocalLength;

        Vector4 errorVector = __vspltisw(0);
        __vector4 quantized3PointIndex[4];
        __vector4 quantized4PointIndex[4];

        quantized3PointIndex[0] = QuantizeFourElements(t0, errorVector, gTwo, gHalf);
        quantized3PointIndex[1] = QuantizeFourElements(t1, errorVector, gTwo, gHalf);
        quantized3PointIndex[2] = QuantizeFourElements(t2, errorVector, gTwo, gHalf);
        quantized3PointIndex[3] = QuantizeFourElements(t3, errorVector, gTwo, gHalf);

        if (!source.blockContainsAlpha)
        {
            Vector4 errorVector4 = __vspltisw(0);

            quantized4PointIndex[0] = QuantizeFourElements(t0, errorVector4, gThree, gThird);
            quantized4PointIndex[1] = QuantizeFourElements(t1, errorVector4, gThree, gThird);
            quantized4PointIndex[2] = QuantizeFourElements(t2, errorVector4, gThree, gThird);
            quantized4PointIndex[3] = QuantizeFourElements(t3, errorVector4, gThree, gThird);
            total4PointErrorSquared = Dot(errorVector4, Vector4(__vcfsx(__vspltisw(1), 0)));
        }

        total3PointErrorSquared = Dot(errorVector, Vector4(__vcfsx(__vspltisw(1), 0)));










        rwASSERT(source.numColors >= NumPixelsInBlock);
        if (source.blockContainsAlpha || total4PointErrorSquared > total3PointErrorSquared)
        {

            outBlockInfo->quantizedIndices = PackIndices(quantized3PointIndex);
            outBlockInfo->interpolationMode = THREEPOINT;
        }
        else
        {
            outBlockInfo->interpolationMode = FOURPOINT;
            outBlockInfo->quantizedIndices = PackIndices(quantized4PointIndex);
        }
    }


}
/**
  \brief Gives the transparent texels of a block index 3 (transparent black in a three colour
         block); the rows of source are sourcePitch bytes apart.
*/
// 0x83462758
void ComputeAlphaColorsIndices(DxtBlockInfo *outBlockInfo, const rw::graphics::imageoperate::ArgbTemplate<unsigned char,unsigned int,255> *source, unsigned int sourcePitch)
{








    DxtBlockInfo::IndexType *index = reinterpret_cast<DxtBlockInfo::IndexType *>(&outBlockInfo->quantizedIndices);

    for (unsigned int y = 0; y < rw::graphics::imageoperate::DxtBlock::Height; ++y)
    {





        const rw::graphics::imageoperate::ArgbTemplate<unsigned char, unsigned int, 255> *texel = source;

        for (unsigned int x = 0; x < rw::graphics::imageoperate::DxtBlock::Width; ++x)
        {
            if (texel->GetA() < 0x7F)
            {
#if defined(EA_PLATFORM_XENON)
                *index = 3;
#else
                // Byte k of the vector (texel k) is at memory offset k ^ 3 of its image on PC.
                const unsigned int k = static_cast<unsigned int>(index - reinterpret_cast<DxtBlockInfo::IndexType *>(&outBlockInfo->quantizedIndices));
                reinterpret_cast<DxtBlockInfo::IndexType *>(&outBlockInfo->quantizedIndices)[SK8_VMX_BYTE_INDEX(k)] = 3;
#endif
            }

            ++index;
            ++texel;
        }

        source = reinterpret_cast<const rw::graphics::imageoperate::ArgbTemplate<unsigned char, unsigned int, 255> *>(reinterpret_cast<const unsigned char *>(source) + sourcePitch);
    }
}

/**
  \brief Builds the DXT colour block of a quantized block: the end points as R5G6B5 in the order
         that selects the block's mode (col0 > col1: four colours) and the 2-bit texel indices.
  \param outBlock   Receives the colour block.
  \param blockInfo  The quantized block (ComputeDxtBlockInfo).
*/
// 0x834627A8
void ConstructColorDxtBlock(rw::graphics::imageoperate::DxtBlock::ColorBlock *outBlock, const DxtBlockInfo &blockInfo)



{
    // The DXT index of each quantized index (0 = c0, 1 = c1, 2 and 3 between), by mode and
    // end point order. Index 3 of a three colour block is transparent black.
#if defined(EA_PLATFORM_XENON)
    static const IndexLookupTable LookupTable_3 = { { 0, 2, 1, 3 } };
    static const IndexLookupTable LookupTable_4 = { { 0, 2, 3, 1 } };
    static const IndexLookupTable LookupTable_3_Swapped = { { 1, 2, 0, 3 } };
    static const IndexLookupTable LookupTable_4_Swapped = { { 1, 3, 2, 0 } };
    static const IndexLookupTable LookupTable_3_UseC0 = { { 0, 0, 0, 3 } };
    static const IndexLookupTable LookupTable_3_UseC1 = { { 1, 1, 1, 3 } };
    static const IndexLookupTable LookupTable_4_UseC0 = { { 0, 0, 0, 0 } };
#else
    // PC: the union's vector is a raw memory image; SK8_VMX_BYTES_INIT keeps the console byte order.
    static const IndexLookupTable LookupTable_3 = { { SK8_VMX_BYTES_INIT(0, 2, 1, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0) } };
    static const IndexLookupTable LookupTable_4 = { { SK8_VMX_BYTES_INIT(0, 2, 3, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0) } };
    static const IndexLookupTable LookupTable_3_Swapped = { { SK8_VMX_BYTES_INIT(1, 2, 0, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0) } };
    static const IndexLookupTable LookupTable_4_Swapped = { { SK8_VMX_BYTES_INIT(1, 3, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0) } };
    static const IndexLookupTable LookupTable_3_UseC0 = { { SK8_VMX_BYTES_INIT(0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0) } };
    static const IndexLookupTable LookupTable_3_UseC1 = { { SK8_VMX_BYTES_INIT(1, 1, 1, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0) } };
    static const IndexLookupTable LookupTable_4_UseC0 = { { SK8_VMX_BYTES_INIT(0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0) } };
#endif

    const IndexLookupTable *lookupTable;




    rwASSERT(outBlock != NULL);



    rw::graphics::imageoperate::A8R8G8B8ToRwR5G6B5(outBlock->col0, blockInfo.c0);


    rw::graphics::imageoperate::A8R8G8B8ToRwR5G6B5(outBlock->col1, blockInfo.c1);
    if (outBlock->col0 == outBlock->col1)
    {
        // A single colour: every texel takes c0 (a three colour block needs col0 <= col1, so one
        // end point is moved by one step and every texel takes the other).
        if (blockInfo.interpolationMode == FOURPOINT)
        {
            lookupTable = &LookupTable_4_UseC0;
        }
        else if (outBlock->col0 != 0)
        {
            --outBlock->col0;
            lookupTable = &LookupTable_3_UseC1;
        }
        else
        {
            ++outBlock->col1;
            lookupTable = &LookupTable_3_UseC0;


        }
    }
    else
    {
        // col0 > col1 selects four colours: swap the end points when their order does not match
        // the mode.
        if ((outBlock->col0 >= outBlock->col1) != (blockInfo.interpolationMode == FOURPOINT))
        {
            const unsigned short col0 = outBlock->col0;
            outBlock->col0 = outBlock->col1;
            outBlock->col1 = col0;
            if (blockInfo.interpolationMode == FOURPOINT)
            {
                lookupTable = &LookupTable_4_Swapped;
            }
            else
            {
                lookupTable = &LookupTable_3_Swapped;

            }
        }
        else
        {
            if (blockInfo.interpolationMode == FOURPOINT)
            {
                lookupTable = &LookupTable_4;
            }
            else
            {
                lookupTable = &LookupTable_3;
            }
        }
    }

    // Remap the indices and pack them, the first texel in the lowest bits.
    Vector4_IntArray_Union packedIndices;

    const __vector4 remappedIndices = __vperm(lookupTable->newIndices, lookupTable->newIndices, blockInfo.quantizedIndices);
    packedIndices.vector = PackByteIndices(__vperm(remappedIndices, remappedIndices, BYTE_SWAP.vector));


    outBlock->rowPair[0] = static_cast<unsigned short>(packedIndices.array[0]);
    outBlock->rowPair[1] = static_cast<unsigned short>(packedIndices.array[0] >> 16);





























}
/**
  \brief Builds a DXT3 alpha block: the top four bits of each texel's alpha (rows of source
         sourcePitch bytes apart).
*/
// 0x834629A8
void ConstructDxt3AlphaBlock(rw::graphics::imageoperate::DxtBlock::Dxt3AlphaBlock *outBlock, const rw::graphics::imageoperate::ArgbTemplate<unsigned char,unsigned int,255> *source, unsigned int sourcePitch)
{







    for (unsigned int y = 0; y < rw::graphics::imageoperate::DxtBlock::Height; ++y)
    {
        // Four bits per texel, the first texel of the row in the lowest bits.







        outBlock->row[y] = 0;
        outBlock->row[y] = static_cast<unsigned short>((outBlock->row[y] << 4) | (source[3].GetA() & 0xF0));
        outBlock->row[y] = static_cast<unsigned short>((outBlock->row[y] << 4) | (source[2].GetA() & 0xF0));
        outBlock->row[y] = static_cast<unsigned short>((outBlock->row[y] << 4) | (source[1].GetA() & 0xF0));

        outBlock->row[y] |= source[0].GetA() >> 4;
        source = reinterpret_cast<const rw::graphics::imageoperate::ArgbTemplate<unsigned char, unsigned int, 255> *>(reinterpret_cast<const unsigned char *>(source) + sourcePitch);
    }

}
/**
  \brief Builds a DXT5 alpha block: the block's smallest and largest alpha as end points and a 3-bit
         index per texel; eight alphas, or six and 0 and 255 when the block has either.
*/
// 0x83474218
void ConstructDxt5AlphaBlock(rw::graphics::imageoperate::DxtBlock::Dxt5AlphaBlock *outBlock, const rw::graphics::imageoperate::ArgbTemplate<unsigned char,unsigned int,255> *source, unsigned int sourcePitch)
{
    typedef rw::graphics::imageoperate::ArgbTemplate<unsigned char, unsigned int, 255> Argb;

    enum AlphaInterpolationMode
    {
        ALPHA_8POINT = 0,
        ALPHA_6POINT = 1,
        ALPHA_FORCEENUMSIZEINT = 2147483647,
    };

    // The range of the alphas other than 0 and 255; either of those needs the six alpha mode.
    AlphaInterpolationMode alphaInterpolationMode = ALPHA_8POINT;
    const Argb *srcRow = source;
    unsigned char maxAlpha = source->GetA();










    unsigned char minAlpha = maxAlpha;
    for (unsigned int y = 0; y < rw::graphics::imageoperate::DxtBlock::Height; ++y)
    {
        for (unsigned int x = 0; x < rw::graphics::imageoperate::DxtBlock::Width; ++x)
        {
            // The alpha of the texel.

            const unsigned char alpha = srcRow[x].GetA();
            if (alpha == 0)
            {
                alphaInterpolationMode = ALPHA_6POINT;
            }
            else if (alpha >= 255)
            {
                alphaInterpolationMode = ALPHA_6POINT;
            }
            else if (alpha < minAlpha)
            {
                minAlpha = alpha;
            }
            else if (alpha > maxAlpha)
            {
                maxAlpha = alpha;
            }
        }

        srcRow = reinterpret_cast<const Argb *>(reinterpret_cast<const unsigned char *>(srcRow) + sourcePitch);
    }
    rwASSERT(minAlpha <= maxAlpha);
    const float scale = (minAlpha == maxAlpha) ? 0.0f : 1.0f / static_cast<int>(maxAlpha - minAlpha);


    if (alphaInterpolationMode == ALPHA_8POINT)
    {
        outBlock->alpha0 = maxAlpha;
        outBlock->alpha1 = minAlpha;
    }
    else
    {
        rwASSERT(alphaInterpolationMode == ALPHA_6POINT);

        outBlock->alpha0 = minAlpha;
        outBlock->alpha1 = maxAlpha;
    }

    // The 3-bit indices, the first texel in the lowest bits, across the three halfwords. Index 0
    // is alpha0, 1 alpha1, then the points between from alpha0 (so the quantized first and last
    // points map to 0 and 1); with six alphas, 6 and 7 are 0 and 255.
    int bitIndex = 0;
    unsigned short *bitarray = outBlock->bitarray;
    bitarray[0] = 0;
    bitarray[1] = 0;
    bitarray[2] = 0;
    for (unsigned int y = 0; y < rw::graphics::imageoperate::DxtBlock::Height; ++y)
    {
        for (unsigned int x = 0; x < rw::graphics::imageoperate::DxtBlock::Width; ++x)
        {
            const unsigned char alpha = source[x].GetA();
            int alphaIndex;
            const float gamma = static_cast<int>(alpha - minAlpha) * scale;
            if (alphaInterpolationMode == ALPHA_8POINT)
            {
                alphaIndex = __QuantizeIndex<8>(1.0f - gamma);
                rwASSERT(alphaIndex < 8);
                if (alphaIndex != 0)
                {
                    if (alphaIndex == 7)
                    {
                        alphaIndex = 1;
                    }
                    else
                    {
                        ++alphaIndex;
                    }
                }
            }
            else
            {

                rwASSERT(alphaInterpolationMode == ALPHA_6POINT);
                if (alpha == 0)
                {
                    alphaIndex = 6;
                }
                else if (alpha >= 255)
                {
                    alphaIndex = 7;
                }
                else
                {
                    alphaIndex = __QuantizeIndex<6>(gamma);
                    rwASSERT(alphaIndex < 6);
                    if (alphaIndex != 0)
                    {


                        if (alphaIndex == 5)
                        {
                            alphaIndex = 1;

                        }
                        else
                        {
                            ++alphaIndex;
                        }
                    }
                }
            }

            *bitarray |= static_cast<unsigned short>((alphaIndex & 1) << bitIndex);
            if (++bitIndex >= 16)
            {
                ++bitarray;
                bitIndex = 0;
            }
            *bitarray |= static_cast<unsigned short>(((alphaIndex >> 1) & 1) << bitIndex);
            if (++bitIndex >= 16)
            {
                ++bitarray;
                bitIndex = 0;
            }
            *bitarray |= static_cast<unsigned short>(((alphaIndex >> 2) & 1) << bitIndex);
            if (++bitIndex >= 16)
            {
                ++bitarray;
                bitIndex = 0;
            }
        }

        source = reinterpret_cast<const Argb *>(reinterpret_cast<const unsigned char *>(source) + sourcePitch);
    }

}
/**
  \brief Builds a DXN channel block from the red channel, exactly as ConstructDxt5AlphaBlock does
         from alpha (the names are those of the alpha version, as the asserts show).
*/
// 0x83474758
void ConstructDxnChannelFromRed(rw::graphics::imageoperate::DxtBlock::Dxt5AlphaBlock *outBlock, const rw::graphics::imageoperate::ArgbTemplate<unsigned char,unsigned int,255> *source, unsigned int sourcePitch)
{
    typedef rw::graphics::imageoperate::ArgbTemplate<unsigned char, unsigned int, 255> Argb;

    enum AlphaInterpolationMode
    {
        ALPHA_8POINT = 0,
        ALPHA_6POINT = 1,
        ALPHA_FORCEENUMSIZEINT = 2147483647,
    };

    // The range of the alphas other than 0 and 255; either of those needs the six alpha mode.
    AlphaInterpolationMode alphaInterpolationMode = ALPHA_8POINT;
    const Argb *srcRow = source;
    unsigned char maxAlpha = source->GetR();










    unsigned char minAlpha = maxAlpha;
    for (unsigned int y = 0; y < rw::graphics::imageoperate::DxtBlock::Height; ++y)
    {
        for (unsigned int x = 0; x < rw::graphics::imageoperate::DxtBlock::Width; ++x)
        {
            // The alpha of the texel.

            const unsigned char alpha = srcRow[x].GetR();
            if (alpha == 0)
            {
                alphaInterpolationMode = ALPHA_6POINT;
            }
            else if (alpha >= 255)
            {
                alphaInterpolationMode = ALPHA_6POINT;
            }
            else if (alpha < minAlpha)
            {
                minAlpha = alpha;
            }
            else if (alpha > maxAlpha)
            {
                maxAlpha = alpha;
            }
        }

        srcRow = reinterpret_cast<const Argb *>(reinterpret_cast<const unsigned char *>(srcRow) + sourcePitch);
    }
    rwASSERT(minAlpha <= maxAlpha);
    const float scale = (minAlpha == maxAlpha) ? 0.0f : 1.0f / static_cast<int>(maxAlpha - minAlpha);


    if (alphaInterpolationMode == ALPHA_8POINT)
    {
        outBlock->alpha0 = maxAlpha;
        outBlock->alpha1 = minAlpha;
    }
    else
    {
        rwASSERT(alphaInterpolationMode == ALPHA_6POINT);

        outBlock->alpha0 = minAlpha;
        outBlock->alpha1 = maxAlpha;
    }

    // The 3-bit indices, the first texel in the lowest bits, across the three halfwords. Index 0
    // is alpha0, 1 alpha1, then the points between from alpha0 (so the quantized first and last
    // points map to 0 and 1); with six alphas, 6 and 7 are 0 and 255.
    int bitIndex = 0;
    unsigned short *bitarray = outBlock->bitarray;
    bitarray[0] = 0;
    bitarray[1] = 0;
    bitarray[2] = 0;
    for (unsigned int y = 0; y < rw::graphics::imageoperate::DxtBlock::Height; ++y)
    {
        for (unsigned int x = 0; x < rw::graphics::imageoperate::DxtBlock::Width; ++x)
        {
            const unsigned char alpha = source[x].GetR();
            int alphaIndex;
            const float gamma = static_cast<int>(alpha - minAlpha) * scale;
            if (alphaInterpolationMode == ALPHA_8POINT)
            {
                alphaIndex = __QuantizeIndex<8>(1.0f - gamma);
                rwASSERT(alphaIndex < 8);
                if (alphaIndex != 0)
                {
                    if (alphaIndex == 7)
                    {
                        alphaIndex = 1;
                    }
                    else
                    {
                        ++alphaIndex;
                    }
                }
            }
            else
            {

                rwASSERT(alphaInterpolationMode == ALPHA_6POINT);
                if (alpha == 0)
                {
                    alphaIndex = 6;
                }
                else if (alpha >= 255)
                {
                    alphaIndex = 7;
                }
                else
                {
                    alphaIndex = __QuantizeIndex<6>(gamma);
                    rwASSERT(alphaIndex < 6);
                    if (alphaIndex != 0)
                    {


                        if (alphaIndex == 5)
                        {
                            alphaIndex = 1;

                        }
                        else
                        {
                            ++alphaIndex;
                        }
                    }
                }
            }

            *bitarray |= static_cast<unsigned short>((alphaIndex & 1) << bitIndex);
            if (++bitIndex >= 16)
            {
                ++bitarray;
                bitIndex = 0;
            }
            *bitarray |= static_cast<unsigned short>(((alphaIndex >> 1) & 1) << bitIndex);
            if (++bitIndex >= 16)
            {
                ++bitarray;
                bitIndex = 0;
            }
            *bitarray |= static_cast<unsigned short>(((alphaIndex >> 2) & 1) << bitIndex);
            if (++bitIndex >= 16)
            {
                ++bitarray;
                bitIndex = 0;
            }
        }

        source = reinterpret_cast<const Argb *>(reinterpret_cast<const unsigned char *>(source) + sourcePitch);
    }

}

} // namespace

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Compresses one 4x4 block of A8R8G8B8 texels into a DXTn or DXN block.
  \param format   The DXT format of the block.
  \param out      Where the compressed block (8 or 16 bytes) is written.
  \param in       The top left texel of the block.
  \param inPitch  The distance in bytes between two rows of texels in in.
*/
// 0x83474C98
void RwDxtCompress(const Image::Format &format, void **out, const ArgbTemplate<unsigned char,unsigned int,255> *in, unsigned int inPitch)




{
    DxtBlockInfo dxtBlockInfo;
    DxtSourceVec3 vec3Source;
    ProjectedSource projectedSource;



    rwASSERT(in != NULL);
    rwASSERT(out != NULL);

    ConstructDXTSourceVec3(&vec3Source, in, inPitch);

    // Only DXT1 has a transparent colour (index 3 of a three colour block).
    if (format != Image::FORMAT_DXT1 && format != Image::FORMAT_DXT1_SWAPPED)
    {
        vec3Source.blockContainsAlpha = false;
    }

    ComputePrincipalAxisAndCentroid(&projectedSource.principalAxis, &projectedSource.centroid, vec3Source);


    ComputeClusteredEndpoints(&projectedSource, vec3Source);
    ComputeProjectedSourceColors(&projectedSource, vec3Source);

    ComputeDxtBlockInfo(&dxtBlockInfo, projectedSource);

    if (projectedSource.blockContainsAlpha)
    {
        ComputeAlphaColorsIndices(&dxtBlockInfo, in, inPitch);
    }

    // The 16-bit words of the block, byte-swapped for the _SWAPPED formats. In the 16-byte formats
    // the colour block follows the alpha block.
    unsigned short *words = reinterpret_cast<unsigned short *>(out);

    switch (format)
    {
        case Image::FORMAT_DXN:
            ConstructDxnChannelFromRed(reinterpret_cast<DxtBlock::Dxt5AlphaBlock *>(out), in, inPitch);
            ConstructDxt5AlphaBlock(reinterpret_cast<DxtBlock::Dxt5AlphaBlock *>(out) + 1, in, inPitch);
            break;

        case Image::FORMAT_DXT1:
        case Image::FORMAT_DXT1_SWAPPED:


            ConstructColorDxtBlock(reinterpret_cast<DxtBlock::ColorBlock *>(out), dxtBlockInfo);

            if (format == Image::FORMAT_DXT1_SWAPPED)
            {


                for (unsigned int i = 0; i < 4; ++i) rw::ForcedEndianSwap(words[i]);
            }
            break;

        case Image::FORMAT_DXT2:
        case Image::FORMAT_DXT3:
        case Image::FORMAT_DXT2_SWAPPED:
        case Image::FORMAT_DXT3_SWAPPED:



            ConstructColorDxtBlock(reinterpret_cast<DxtBlock::ColorBlock *>(out) + 1, dxtBlockInfo);
            ConstructDxt3AlphaBlock(reinterpret_cast<DxtBlock::Dxt3AlphaBlock *>(out), in, inPitch);


            if (format == Image::FORMAT_DXT2_SWAPPED || format == Image::FORMAT_DXT3_SWAPPED)
            {
                for (unsigned int i = 0; i < 8; ++i) rw::ForcedEndianSwap(words[i]);
            }


            break;

        case Image::FORMAT_DXT4:
        case Image::FORMAT_DXT5:
        case Image::FORMAT_DXT4_SWAPPED:
        case Image::FORMAT_DXT5_SWAPPED:



            ConstructColorDxtBlock(reinterpret_cast<DxtBlock::ColorBlock *>(out) + 1, dxtBlockInfo);
            ConstructDxt5AlphaBlock(reinterpret_cast<DxtBlock::Dxt5AlphaBlock *>(out), in, inPitch);


            if (format == Image::FORMAT_DXT4_SWAPPED || format == Image::FORMAT_DXT5_SWAPPED)
            {


                for (unsigned int i = 0; i < 8; ++i) rw::ForcedEndianSwap(words[i]);
            }
            break;

        default:
            rwASSERTM(0, ("Unknown image format specified: %d.", format));
            break;
    }


}

/**
  \brief Builds a whole 4x4 block (outBlock, rows outPitch bytes apart) from the partial width x
         height block at in (rows inPitch bytes apart) at the right or bottom edge of an image:
         copies its texels and fills the rest of the block with their average colour.
*/
// 0x83462A50
void RwDxtExpandToBlockSize(ArgbTemplate<unsigned char,unsigned int,255> *outBlock, unsigned int outPitch, const ArgbTemplate<unsigned char,unsigned int,255> *in, unsigned int inPitch, unsigned int width, unsigned int height)

{
    rwASSERT(width <= DxtBlock::Width);
    rwASSERT(height <= DxtBlock::Height);

    typedef ArgbTemplate<unsigned char, unsigned int, 255> Argb;

    Argb *outRow = outBlock;
    unsigned int sumA = 0;
    unsigned int sumR = 0;
    unsigned int sumG = 0;
    unsigned int sumB = 0;

    // Copy the texels and sum their channels.



    for (unsigned int y = 0; y < height; ++y)
    {



        for (unsigned int x = 0; x < width; ++x)
        {
            outRow[x] = in[x];


            sumA += in[x].GetA();
            sumR += in[x].GetR();
            sumG += in[x].GetG();
            sumB += in[x].GetB();
        }

        outRow = reinterpret_cast<Argb *>(reinterpret_cast<unsigned char *>(outRow) + outPitch);
        in = reinterpret_cast<const Argb *>(reinterpret_cast<const unsigned char *>(in) + inPitch);
    }

    const unsigned int numTexels = width * height;
    const unsigned int averageA = sumA / numTexels;
    const unsigned int averageR = sumR / numTexels;
    const unsigned int averageG = sumG / numTexels;
    const unsigned int averageB = sumB / numTexels;

    // Fill the rest of each row, then the missing rows, with the average.
    outRow = outBlock;

    for (unsigned int y = 0; y < height; ++y)
    {


        for (unsigned int x = width; x < DxtBlock::Width; ++x)
        {



            outRow[x].Set(static_cast<unsigned char>(averageA), static_cast<unsigned char>(averageR), static_cast<unsigned char>(averageG), static_cast<unsigned char>(averageB));
        }

        outRow = reinterpret_cast<Argb *>(reinterpret_cast<unsigned char *>(outRow) + outPitch);
    }

    for (unsigned int y = height; y < DxtBlock::Height; ++y)
    {
        Argb *texel = outRow;





        for (unsigned int x = 0; x < DxtBlock::Width; ++x, ++texel)
        {
            texel->Set(static_cast<unsigned char>(averageA), static_cast<unsigned char>(averageR), static_cast<unsigned char>(averageG), static_cast<unsigned char>(averageB));
        }

        outRow = reinterpret_cast<Argb *>(reinterpret_cast<unsigned char *>(outRow) + outPitch);
    }
}

// The size of a DXT block in texels (initialized in the class).
const unsigned int DxtBlock::Width;
const unsigned int DxtBlock::Height;

} // namespace imageoperate
} // namespace graphics
} // namespace rw
