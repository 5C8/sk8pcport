// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The constant vectors of the VMX math library (rw::math::vpu::detail): the sign masks of the
/// quaternion-from-matrix conversion, the x, y, z element mask, the byte-gather and swizzle-store
/// permute controls, the boolean masks, and pi, sqrt(2), the unit axes and 2 pi.
///
/// Written as the Xenon branch of the reference (RenderWare math src/constants.cpp), with this
/// version's set of constants (no gCosMinSlerpAngle, gLn2, gLn2Reciprocal) and without the
/// reference's #pragma init_seg(lib): the dynamic initializers of these constants run among the
/// other libraries' and the game's (user segment). The integer and permute vectors are built in
/// memory by the two helpers below (inlined into the initializers; the Xenon compiler does not
/// always generate integer vector constants properly), the float vectors are static data.

#include "rw/math/vpu/detail/vector_intrinsic_operation_inline.h"

namespace rw {
namespace math {
namespace vpu {
namespace detail {

/**
  \brief A vector of four unsigned integers, written to memory element by element.
*/
// 0x833ECE80
static VectorIntrinsic CreateIntegerVector(unsigned int x, unsigned int y, unsigned int z, unsigned int w)
{
    VectorIntrinsicUnion result;
    result.scalarUInt[0] = x;
    result.scalarUInt[1] = y;
    result.scalarUInt[2] = z;
    result.scalarUInt[3] = w;
    return result.vector;
}

const VectorIntrinsic gQuatFromMat_xSigns = CreateIntegerVector(0x00000000, 0x00000000, 0x80000000, 0x80000000);
const VectorIntrinsic gQuatFromMat_ySigns = CreateIntegerVector(0x00000000, 0x80000000, 0x00000000, 0x80000000);
const VectorIntrinsic gQuatFromMat_zSigns = CreateIntegerVector(0x00000000, 0x80000000, 0x80000000, 0x00000000);
const VectorIntrinsic gXYZMask = CreateIntegerVector(0xffffffff, 0xffffffff, 0xffffffff, 0x00000000);

// This permute constant effectively concatenates the most significant byte of each word in a
// vector. Then the 32 bit result is splatted across a vector.
const VectorIntrinsic gGatherMostSignificantBytesV4 = CreateIntegerVector(0x0004080c, 0x0004080c, 0x0004080c, 0x0004080c);

// This permute constant effectively concatenates the most significant byte of the first, second
// and third element of the vector. The third element is actually concatenated twice to create a
// full 32bit mask.
const VectorIntrinsic gGatherMostSignificantBytesV3 = CreateIntegerVector(0x00040808, 0x00040808, 0x00040808, 0x00040808);

const VectorIntrinsic gPI = { 3.14159265358979323846f, 3.14159265358979323846f, 3.14159265358979323846f, 3.14159265358979323846f };

/**
  \brief The permute control that takes element xSource, ySource, zSource, wSource of the two
         source vectors, written to memory element by element.

  This function should be unnecessary: the GET_VECTOR_PERMUTE_CONSTANT_I macro should be able to
  create global constants, but the Xenon compiler sometimes generates the constant wrongly (all
  zeros), so this was implemented as a workaround.
*/
// 0x833ECEA0
static VectorIntrinsic CreatePermuteConstant(VectorPermSource xSource, VectorPermSource ySource, VectorPermSource zSource, VectorPermSource wSource)
{
    VectorIntrinsicUnion result;
    result.scalarUInt[0] = _asmCreatePermuteInt32(xSource);
    result.scalarUInt[1] = _asmCreatePermuteInt32(ySource);
    result.scalarUInt[2] = _asmCreatePermuteInt32(zSource);
    result.scalarUInt[3] = _asmCreatePermuteInt32(wSource);
    return result.vector;
}

// sqrt(2.0f)
const VectorIntrinsic gSqrt2s = { 1.41421356237f, 1.41421356237f, 1.41421356237f, 1.41421356237f };
const VectorIntrinsic gIVector = { 1.0f, 0.0f, 0.0f, 0.0f };
const VectorIntrinsic gJVector = { 0.0f, 1.0f, 0.0f, 0.0f };
const VectorIntrinsic gKVector = { 0.0f, 0.0f, 1.0f, 0.0f };
const VectorIntrinsic gLVector = { 0.0f, 0.0f, 0.0f, 1.0f };
const VectorIntrinsic g2PI = { 6.28318530717958f, 6.28318530717958f, 6.28318530717958f, 6.28318530717958f };
const VectorIntrinsic g2PIReciprocal = { 0.1591549430918953f, 0.1591549430918953f, 0.1591549430918953f, 0.1591549430918953f };

// The swizzle-store permute controls, indexed by dest * 4 + src: each takes element src of the
// second vector into element dest of the first.
const VectorIntrinsic gSwizzleStoreConstants[NUM_SWIZZLE_STORE_CONSTANTS] =
{
    // dest = X, src = X
    CreatePermuteConstant(X1, Y0, Z0, W0),

    // dest = X, src = Y
    CreatePermuteConstant(Y1, Y0, Z0, W0),

    // dest = X, src = Z
    CreatePermuteConstant(Z1, Y0, Z0, W0),

    // dest = X, src = W
    CreatePermuteConstant(W1, Y0, Z0, W0),

    // dest = Y, src = X
    CreatePermuteConstant(X0, X1, Z0, W0),

    // dest = Y, src = Y
    CreatePermuteConstant(X0, Y1, Z0, W0),

    // dest = Y, src = Z
    CreatePermuteConstant(X0, Z1, Z0, W0),

    // dest = Y, src = W
    CreatePermuteConstant(X0, W1, Z0, W0),

    // dest = Z, src = X
    CreatePermuteConstant(X0, Y0, X1, W0),

    // dest = Z, src = Y
    CreatePermuteConstant(X0, Y0, Y1, W0),

    // dest = Z, src = Z
    CreatePermuteConstant(X0, Y0, Z1, W0),

    // dest = Z, src = W
    CreatePermuteConstant(X0, Y0, W1, W0),

    // dest = W, src = X
    CreatePermuteConstant(X0, Y0, Z0, X1),

    // dest = W, src = Y
    CreatePermuteConstant(X0, Y0, Z0, Y1),

    // dest = W, src = Z
    CreatePermuteConstant(X0, Y0, Z0, Z1),

    // dest = W, src = W
    CreatePermuteConstant(X0, Y0, Z0, W1),
};

const VectorIntrinsic gBooleanConstants[2] =
{
    CreateIntegerVector(0x00000000, 0x00000000, 0x00000000, 0x00000000),
    CreateIntegerVector(0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff)
};

} // namespace detail
} // namespace vpu
} // namespace math
} // namespace rw
