// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VecFloat arithmetic functions: Negate, Add, Subtract, Mult, Divide and the in-place
/// SelfAdd, SelfSubtract, SelfMult and SelfDivide, for every combination of VecFloat,
/// VecFloatRef<INDEX>, VecFloatRefIndex and float operands.
///
/// Written as the reference (RenderWare math vpu/detail/vec_float_operation_platform_inline.h, its
/// vector-unit branch): the 1.04 file has the same functions in the same order (its PDB line numbers
/// are the reference's less four); a float operand is written to a zeroed vector and splatted
/// (RW_MATH_VPU_CreateVectorV1), as in this version's operators.

#ifndef RW_MATH_VPU_DETAIL_VEC_FLOAT_OPERATION_PLATFORM_INLINE_H
#define RW_MATH_VPU_DETAIL_VEC_FLOAT_OPERATION_PLATFORM_INLINE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/detail/vec_float_type_inline.h"
#include "rw/math/vpu/detail/vec_float_operation_inline.h"

namespace rw {
namespace math {
namespace vpu {

// Negate: -a, the operand splatted first when it is an element reference.

// 0x834230B0
inline VecFloat Negate(VecFloat::InParam a)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Negate(ret, a.mV);
    return VecFloat(ret);
}

// 0x83423930: Negate<2>
template<VectorAxis INDEX>
inline VecFloat Negate(VecFloatRef<INDEX> a)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX);
    RW_MATH_VPU_Negate(ret, aVF);
    return VecFloat(ret);
}

inline VecFloat Negate(VecFloatRefIndex::InParam a)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    RW_MATH_VPU_Negate(ret, aVF);
    return VecFloat(ret);
}

// SelfAdd, SelfSubtract, SelfMult, SelfDivide: a op= b for every combination of operand types,
// computed in the vector unit (on the FPU when a is a float); an element reference as the
// left operand has the result written back to its element only.

inline VecFloat& SelfAdd(VecFloat& a, VecFloat::InParam b)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Add(ret, a.mV, b.mV);
    const_cast<VectorIntrinsic&>(a.mV) = ret;
    return a;
}

template<VectorAxis INDEX>
inline VecFloat& SelfAdd(VecFloat& a, VecFloatRef<INDEX> b)
{
    VectorIntrinsic ret;
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX);
    RW_MATH_VPU_Add(ret, a.mV, bVF);
    const_cast<VectorIntrinsic&>(a.mV) = ret;
    return a;
}

inline VecFloat& SelfAdd(VecFloat& a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic ret;
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    RW_MATH_VPU_Add(ret, a.mV, bVF);
    const_cast<VectorIntrinsic&>(a.mV) = ret;
    return a;
}

inline VecFloat& SelfAdd(VecFloat& a, const float& b)
{
    VectorIntrinsic ret;
    VectorIntrinsic bVec;
    RW_MATH_VPU_CreateVectorV1(bVec, b);
    RW_MATH_VPU_Add(ret, a.mV, bVec);
    const_cast<VectorIntrinsic&>(a.mV) = ret;
    return a;
}

template<VectorAxis INDEX>
inline VecFloatRef<INDEX>& SelfAdd(VecFloatRef<INDEX> &a, VecFloat::InParam b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREF_VECFLOAT(RW_MATH_VPU_Add, a, b);
}

template<VectorAxis INDEX, VectorAxis INDEX_OTHER>
inline VecFloatRef<INDEX>& SelfAdd(VecFloatRef<INDEX> &a, VecFloatRef<INDEX_OTHER> b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREF_VECFLOATREF(RW_MATH_VPU_Add, a, b);
}

template<VectorAxis INDEX>
inline VecFloatRef<INDEX>& SelfAdd(VecFloatRef<INDEX> &a, VecFloatRefIndex::InParam b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREF_VECFLOATREFINDEX(RW_MATH_VPU_Add, a, b);
}

template<VectorAxis INDEX>
inline VecFloatRef<INDEX>& SelfAdd(VecFloatRef<INDEX> &a, const float& b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREF_FLOAT(RW_MATH_VPU_Add, a, b);
}

inline VecFloatRefIndex& SelfAdd(VecFloatRefIndex& a, VecFloat::InParam b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREFINDEX_VECFLOAT(RW_MATH_VPU_Add, a, b);
}

template<VectorAxis INDEX>
inline VecFloatRefIndex& SelfAdd(VecFloatRefIndex& a, VecFloatRef<INDEX> b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREFINDEX_VECFLOATREF(RW_MATH_VPU_Add, a, b);
}

inline VecFloatRefIndex& SelfAdd(VecFloatRefIndex& a, VecFloatRefIndex::InParam b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREFINDEX_VECFLOATREFINDEX(RW_MATH_VPU_Add, a, b);
}

inline VecFloatRefIndex& SelfAdd(VecFloatRefIndex& a, const float& b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREFINDEX_FLOAT(RW_MATH_VPU_Add, a, b);
}

inline float& SelfAdd(float& a, VecFloat::InParam b)
{
    a += b.GetFloat();
    return a;
}

template<VectorAxis INDEX>
inline float& SelfAdd(float& a, VecFloatRef<INDEX> b)
{
    a += b.GetFloat();
    return a;
}

inline float& SelfAdd(float& a, VecFloatRefIndex::InParam b)
{
    a += b.GetFloat();
    return a;
}

inline float& SelfAdd(float& a, const float& b)
{
    a += b;
    return a;
}

inline VecFloat& SelfSubtract(VecFloat& a, VecFloat::InParam b)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Subtract(ret, a.mV, b.mV);
    const_cast<VectorIntrinsic&>(a.mV) = ret;
    return a;
}

template<VectorAxis INDEX>
inline VecFloat& SelfSubtract(VecFloat& a, VecFloatRef<INDEX> b)
{
    VectorIntrinsic ret;
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX);
    RW_MATH_VPU_Subtract(ret, a.mV, bVF);
    const_cast<VectorIntrinsic&>(a.mV) = ret;
    return a;
}

inline VecFloat& SelfSubtract(VecFloat& a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic ret;
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    RW_MATH_VPU_Subtract(ret, a.mV, bVF);
    const_cast<VectorIntrinsic&>(a.mV) = ret;
    return a;
}

inline VecFloat& SelfSubtract(VecFloat& a, const float& b)
{
    VectorIntrinsic ret;
    VectorIntrinsic bVec;
    RW_MATH_VPU_CreateVectorV1(bVec, b);
    RW_MATH_VPU_Subtract(ret, a.mV, bVec);
    const_cast<VectorIntrinsic&>(a.mV) = ret;
    return a;
}

template<VectorAxis INDEX>
inline VecFloatRef<INDEX>& SelfSubtract(VecFloatRef<INDEX> &a, VecFloat::InParam b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREF_VECFLOAT(RW_MATH_VPU_Subtract, a, b);
}

template<VectorAxis INDEX, VectorAxis INDEX_OTHER>
inline VecFloatRef<INDEX>& SelfSubtract(VecFloatRef<INDEX> &a, VecFloatRef<INDEX_OTHER> b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREF_VECFLOATREF(RW_MATH_VPU_Subtract, a, b);
}

template<VectorAxis INDEX>
inline VecFloatRef<INDEX>& SelfSubtract(VecFloatRef<INDEX> &a, VecFloatRefIndex::InParam b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREF_VECFLOATREFINDEX(RW_MATH_VPU_Subtract, a, b);
}

template<VectorAxis INDEX>
inline VecFloatRef<INDEX>& SelfSubtract(VecFloatRef<INDEX> &a, const float& b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREF_FLOAT(RW_MATH_VPU_Subtract, a, b);
}

inline VecFloatRefIndex& SelfSubtract(VecFloatRefIndex& a, VecFloat::InParam b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREFINDEX_VECFLOAT(RW_MATH_VPU_Subtract, a, b);
}

template<VectorAxis INDEX>
inline VecFloatRefIndex& SelfSubtract(VecFloatRefIndex& a, VecFloatRef<INDEX> b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREFINDEX_VECFLOATREF(RW_MATH_VPU_Subtract, a, b);
}

inline VecFloatRefIndex& SelfSubtract(VecFloatRefIndex& a, VecFloatRefIndex::InParam b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREFINDEX_VECFLOATREFINDEX(RW_MATH_VPU_Subtract, a, b);
}

inline VecFloatRefIndex& SelfSubtract(VecFloatRefIndex& a, const float& b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREFINDEX_FLOAT(RW_MATH_VPU_Subtract, a, b);
}

inline float& SelfSubtract(float& a, VecFloat::InParam b)
{
    a -= b.GetFloat();
    return a;
}

template<VectorAxis INDEX>
inline float& SelfSubtract(float& a, VecFloatRef<INDEX> b)
{
    a -= b.GetFloat();
    return a;
}

inline float& SelfSubtract(float& a, VecFloatRefIndex::InParam b)
{
    a -= b.GetFloat();
    return a;
}

inline float& SelfSubtract(float& a, const float& b)
{
    a -= b;
    return a;
}

inline VecFloat& SelfMult(VecFloat& a, VecFloat::InParam b)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Mult(ret, a.mV, b.mV);
    const_cast<VectorIntrinsic&>(a.mV) = ret;
    return a;
}

template<VectorAxis INDEX>
inline VecFloat& SelfMult(VecFloat& a, VecFloatRef<INDEX> b)
{
    VectorIntrinsic ret;
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX);
    RW_MATH_VPU_Mult(ret, a.mV, bVF);
    const_cast<VectorIntrinsic&>(a.mV) = ret;
    return a;
}

inline VecFloat& SelfMult(VecFloat& a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic ret;
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    RW_MATH_VPU_Mult(ret, a.mV, bVF);
    const_cast<VectorIntrinsic&>(a.mV) = ret;
    return a;
}

inline VecFloat& SelfMult(VecFloat& a, const float& b)
{
    VectorIntrinsic ret;
    VectorIntrinsic bVec;
    RW_MATH_VPU_CreateVectorV1(bVec, b);
    RW_MATH_VPU_Mult(ret, a.mV, bVec);
    const_cast<VectorIntrinsic&>(a.mV) = ret;
    return a;
}

template<VectorAxis INDEX>
inline VecFloatRef<INDEX>& SelfMult(VecFloatRef<INDEX> &a, VecFloat::InParam b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREF_VECFLOAT(RW_MATH_VPU_Mult, a, b);
}

template<VectorAxis INDEX, VectorAxis INDEX_OTHER>
inline VecFloatRef<INDEX>& SelfMult(VecFloatRef<INDEX> &a, VecFloatRef<INDEX_OTHER> b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREF_VECFLOATREF(RW_MATH_VPU_Mult, a, b);
}

template<VectorAxis INDEX>
inline VecFloatRef<INDEX>& SelfMult(VecFloatRef<INDEX> &a, VecFloatRefIndex::InParam b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREF_VECFLOATREFINDEX(RW_MATH_VPU_Mult, a, b);
}

template<VectorAxis INDEX>
inline VecFloatRef<INDEX>& SelfMult(VecFloatRef<INDEX> &a, const float& b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREF_FLOAT(RW_MATH_VPU_Mult, a, b);
}

inline VecFloatRefIndex& SelfMult(VecFloatRefIndex& a, VecFloat::InParam b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREFINDEX_VECFLOAT(RW_MATH_VPU_Mult, a, b);
}

template<VectorAxis INDEX>
inline VecFloatRefIndex& SelfMult(VecFloatRefIndex& a, VecFloatRef<INDEX> b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREFINDEX_VECFLOATREF(RW_MATH_VPU_Mult, a, b);
}

inline VecFloatRefIndex& SelfMult(VecFloatRefIndex& a, VecFloatRefIndex::InParam b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREFINDEX_VECFLOATREFINDEX(RW_MATH_VPU_Mult, a, b);
}

inline VecFloatRefIndex& SelfMult(VecFloatRefIndex& a, const float& b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREFINDEX_FLOAT(RW_MATH_VPU_Mult, a, b);
}

inline float& SelfMult(float& a, VecFloat::InParam b)
{
    a *= b.GetFloat();
    return a;
}

template<VectorAxis INDEX>
inline float& SelfMult(float& a, VecFloatRef<INDEX> b)
{
    a *= b.GetFloat();
    return a;
}

inline float& SelfMult(float& a, VecFloatRefIndex::InParam b)
{
    a *= b.GetFloat();
    return a;
}

inline float& SelfMult(float& a, const float& b)
{
    a *= b;
    return a;
}

inline VecFloat& SelfDivide(VecFloat& a, VecFloat::InParam b)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Divide(ret, a.mV, b.mV);
    const_cast<VectorIntrinsic&>(a.mV) = ret;
    return a;
}

template<VectorAxis INDEX>
inline VecFloat& SelfDivide(VecFloat& a, VecFloatRef<INDEX> b)
{
    VectorIntrinsic ret;
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX);
    RW_MATH_VPU_Divide(ret, a.mV, bVF);
    const_cast<VectorIntrinsic&>(a.mV) = ret;
    return a;
}

inline VecFloat& SelfDivide(VecFloat& a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic ret;
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    RW_MATH_VPU_Divide(ret, a.mV, bVF);
    const_cast<VectorIntrinsic&>(a.mV) = ret;
    return a;
}

inline VecFloat& SelfDivide(VecFloat& a, const float& b)
{
    VectorIntrinsic ret;
    VectorIntrinsic bVec;
    RW_MATH_VPU_CreateVectorV1(bVec, b);
    RW_MATH_VPU_Divide(ret, a.mV, bVec);
    const_cast<VectorIntrinsic&>(a.mV) = ret;
    return a;
}

template<VectorAxis INDEX>
inline VecFloatRef<INDEX>& SelfDivide(VecFloatRef<INDEX> &a, VecFloat::InParam b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREF_VECFLOAT(RW_MATH_VPU_Divide, a, b);
}

template<VectorAxis INDEX, VectorAxis INDEX_OTHER>
inline VecFloatRef<INDEX>& SelfDivide(VecFloatRef<INDEX> &a, VecFloatRef<INDEX_OTHER> b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREF_VECFLOATREF(RW_MATH_VPU_Divide, a, b);
}

template<VectorAxis INDEX>
inline VecFloatRef<INDEX>& SelfDivide(VecFloatRef<INDEX> &a, VecFloatRefIndex::InParam b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREF_VECFLOATREFINDEX(RW_MATH_VPU_Divide, a, b);
}

template<VectorAxis INDEX>
inline VecFloatRef<INDEX>& SelfDivide(VecFloatRef<INDEX> &a, const float& b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREF_FLOAT(RW_MATH_VPU_Divide, a, b);
}

inline VecFloatRefIndex& SelfDivide(VecFloatRefIndex& a, VecFloat::InParam b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREFINDEX_VECFLOAT(RW_MATH_VPU_Divide, a, b);
}

template<VectorAxis INDEX>
inline VecFloatRefIndex& SelfDivide(VecFloatRefIndex& a, VecFloatRef<INDEX> b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREFINDEX_VECFLOATREF(RW_MATH_VPU_Divide, a, b);
}

inline VecFloatRefIndex& SelfDivide(VecFloatRefIndex& a, VecFloatRefIndex::InParam b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREFINDEX_VECFLOATREFINDEX(RW_MATH_VPU_Divide, a, b);
}

inline VecFloatRefIndex& SelfDivide(VecFloatRefIndex& a, const float& b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREFINDEX_FLOAT(RW_MATH_VPU_Divide, a, b);
}

inline float& SelfDivide(float& a, VecFloat::InParam b)
{
    a /= b.GetFloat();
    return a;
}

template<VectorAxis INDEX>
inline float& SelfDivide(float& a, VecFloatRef<INDEX> b)
{
    a /= b.GetFloat();
    return a;
}

inline float& SelfDivide(float& a, VecFloatRefIndex::InParam b)
{
    a /= b.GetFloat();
    return a;
}

inline float& SelfDivide(float& a, const float& b)
{
    a /= b;
    return a;
}

// The return statements of the binary operations, per combination of operand types.
#define RWMATH_DETAIL_OPERATION_VECFLOAT_VECFLOAT(op, a, b) \
    return VecFloat(op(a.mV, b.mV));

#define RWMATH_DETAIL_OPERATION_VECFLOAT_VECFLOATREF(op, a, b) \
    return VecFloat(op(a.mV, VecFloat(b).mV));

#define RWMATH_DETAIL_OPERATION_VECFLOAT_VECFLOATREFINDEX(op, a, b) \
    return VecFloat(op(a.mV, VecFloat(b).mV));

#define RWMATH_DETAIL_OPERATION_VECFLOAT_FLOAT(op, a, b) \
    return VecFloat(op(a.mV, VecFloat(b).mV));

#define RWMATH_DETAIL_OPERATION_VECFLOATREF_VECFLOAT(op, a, b) \
    return VecFloat(op(VecFloat(a).mV, b.mV));

#define RWMATH_DETAIL_OPERATION_VECFLOATREF_VECFLOATREF(op, a, b) \
    return VecFloat(op(VecFloat(a).mV, VecFloat(b).mV));

#define RWMATH_DETAIL_OPERATION_VECFLOATREF_VECFLOATREFINDEX(op, a, b) \
return VecFloat(op(VecFloat(a).mV, VecFloat(b).mV));

#define RWMATH_DETAIL_OPERATION_VECFLOATREF_FLOAT(op, a, b) \
return VecFloat(op(VecFloat(a).mV, VecFloat(b).mV));

#define RWMATH_DETAIL_OPERATION_VECFLOATREFINDEX_VECFLOAT(op, a, b) \
    return VecFloat(op(VecFloat(a).mV, b.mV));

#define RWMATH_DETAIL_OPERATION_VECFLOATREFINDEX_VECFLOATREF(op, a, b) \
    return VecFloat(op(VecFloat(a).mV, VecFloat(b).mV));

#define RWMATH_DETAIL_OPERATION_VECFLOATREFINDEX_VECFLOATREFINDEX(op, a, b) \
    return VecFloat(op(VecFloat(a).mV, VecFloat(b).mV));

#define RWMATH_DETAIL_OPERATION_VECFLOATREFINDEX_FLOAT(op, a, b) \
    return VecFloat(op(VecFloat(a).mV, VecFloat(b).mV));

// Add, Subtract, Mult, Divide: a op b for every combination of operand types; element references
// are splatted and floats are written to a vector first (RW_MATH_VPU_CreateVectorV1), and a float
// left operand goes through VecFloat(a) and the VecFloat operators.

// 0x829645E0
inline VecFloat Add(VecFloat::InParam a, VecFloat::InParam b)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Add(ret, a.mV, b.mV);
    return VecFloat(ret);
}

template<VectorAxis INDEX>
inline VecFloat Add(VecFloat::InParam a, VecFloatRef<INDEX> b)
{
    VectorIntrinsic ret;
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX);
    RW_MATH_VPU_Add(ret, a.mV, bVF);
    return VecFloat(ret);
}

inline VecFloat Add(VecFloat::InParam a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic ret;
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    RW_MATH_VPU_Add(ret, a.mV, bVF);
    return VecFloat(ret);
}

inline VecFloat Add(VecFloat::InParam a, const float& b)
{
    VectorIntrinsic bVec;
    RW_MATH_VPU_CreateVectorV1(bVec, b);
    VectorIntrinsic ret;
    RW_MATH_VPU_Add(ret, a.mV, bVec);
    return VecFloat(ret);
}

template<VectorAxis INDEX>
inline VecFloat Add(VecFloatRef<INDEX> a, VecFloat::InParam b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX);
    RW_MATH_VPU_Add(ret, aVF, b.mV);
    return VecFloat(ret);
}

template<VectorAxis INDEX, VectorAxis INDEX_OTHER>
inline VecFloat Add(VecFloatRef<INDEX> a, VecFloatRef<INDEX_OTHER> b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX_OTHER);
    RW_MATH_VPU_Add(ret, aVF, bVF);
    return VecFloat(ret);
}

template<VectorAxis INDEX>
inline VecFloat Add(VecFloatRef<INDEX> a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    RW_MATH_VPU_Add(ret, aVF, bVF);
    return VecFloat(ret);
}

template<VectorAxis INDEX>
inline VecFloat Add(VecFloatRef<INDEX> a, const float& b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX);
    VectorIntrinsic bVec;
    RW_MATH_VPU_CreateVectorV1(bVec, b);
    RW_MATH_VPU_Add(ret, aVF, bVec);
    return VecFloat(ret);
}

inline VecFloat Add(VecFloatRefIndex::InParam a, VecFloat::InParam b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    RW_MATH_VPU_Add(ret, aVF, b.mV);
    return VecFloat(ret);
}

template<VectorAxis INDEX>
inline VecFloat Add(VecFloatRefIndex::InParam a, VecFloatRef<INDEX> b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX);
    RW_MATH_VPU_Add(ret, aVF, bVF);
    return VecFloat(ret);
}

inline VecFloat Add(VecFloatRefIndex::InParam a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    RW_MATH_VPU_Add(ret, aVF, bVF);
    return VecFloat(ret);
}

inline VecFloat Add(VecFloatRefIndex::InParam a, const float& b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    VectorIntrinsic bVec;
    RW_MATH_VPU_CreateVectorV1(bVec, b);
    RW_MATH_VPU_Add(ret, aVF, bVec);
    return VecFloat(ret);
}

inline VecFloat Add(const float& a, VecFloat::InParam b)
{
    return VecFloat(a) + b;
}

template<VectorAxis INDEX>
inline VecFloat Add(const float& a, VecFloatRef<INDEX> b)
{
    return VecFloat(a) + b;
}

inline VecFloat Add(const float& a, VecFloatRefIndex::InParam b)
{
    return VecFloat(a) + b;
}

inline VecFloat Add(const float& a, const float& b)
{
    return VecFloat(a) + b;
}

// 0x82964600
inline VecFloat Subtract(VecFloat::InParam a, VecFloat::InParam b)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Subtract(ret, a.mV, b.mV);
    return VecFloat(ret);
}

template<VectorAxis INDEX>
inline VecFloat Subtract(VecFloat::InParam a, VecFloatRef<INDEX> b)
{
    VectorIntrinsic ret;
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX);
    RW_MATH_VPU_Subtract(ret, a.mV, bVF);
    return VecFloat(ret);
}

inline VecFloat Subtract(VecFloat::InParam a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic ret;
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    RW_MATH_VPU_Subtract(ret, a.mV, bVF);
    return VecFloat(ret);
}

// 0x82D05208
inline VecFloat Subtract(VecFloat::InParam a, const float& b)
{
    VectorIntrinsic bVec;
    RW_MATH_VPU_CreateVectorV1(bVec, b);
    VectorIntrinsic ret;
    RW_MATH_VPU_Subtract(ret, a.mV, bVec);
    return VecFloat(ret);
}

template<VectorAxis INDEX>
inline VecFloat Subtract(VecFloatRef<INDEX> a, VecFloat::InParam b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX);
    RW_MATH_VPU_Subtract(ret, aVF, b.mV);
    return VecFloat(ret);
}

template<VectorAxis INDEX, VectorAxis INDEX_OTHER>
inline VecFloat Subtract(VecFloatRef<INDEX> a, VecFloatRef<INDEX_OTHER> b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX_OTHER);
    RW_MATH_VPU_Subtract(ret, aVF, bVF);
    return VecFloat(ret);
}

template<VectorAxis INDEX>
inline VecFloat Subtract(VecFloatRef<INDEX> a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    RW_MATH_VPU_Subtract(ret, aVF, bVF);
    return VecFloat(ret);
}

template<VectorAxis INDEX>
inline VecFloat Subtract(VecFloatRef<INDEX> a, const float& b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX);
    VectorIntrinsic bVec;
    RW_MATH_VPU_CreateVectorV1(bVec, b);
    RW_MATH_VPU_Subtract(ret, aVF, bVec);
    return VecFloat(ret);
}

inline VecFloat Subtract(VecFloatRefIndex::InParam a, VecFloat::InParam b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    RW_MATH_VPU_Subtract(ret, aVF, b.mV);
    return VecFloat(ret);
}

template<VectorAxis INDEX>
inline VecFloat Subtract(VecFloatRefIndex::InParam a, VecFloatRef<INDEX> b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX);
    RW_MATH_VPU_Subtract(ret, aVF, bVF);
    return VecFloat(ret);
}

inline VecFloat Subtract(VecFloatRefIndex::InParam a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    RW_MATH_VPU_Subtract(ret, aVF, bVF);
    return VecFloat(ret);
}

inline VecFloat Subtract(VecFloatRefIndex::InParam a, const float& b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    VectorIntrinsic bVec;
    RW_MATH_VPU_CreateVectorV1(bVec, b);
    RW_MATH_VPU_Subtract(ret, aVF, bVec);
    return VecFloat(ret);
}

inline VecFloat Subtract(const float& a, VecFloat::InParam b)
{
    return VecFloat(a) - b;
}

template<VectorAxis INDEX>
inline VecFloat Subtract(const float& a, VecFloatRef<INDEX> b)
{
    return VecFloat(a) - b;
}

inline VecFloat Subtract(const float& a, VecFloatRefIndex::InParam b)
{
    return VecFloat(a) - b;
}

inline VecFloat Subtract(const float& a, const float& b)
{
    return VecFloat(a) - b;
}

// 0x82964620
inline VecFloat Mult(VecFloat::InParam a, VecFloat::InParam b)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Mult(ret, a.mV, b.mV);
    return VecFloat(ret);
}

template<VectorAxis INDEX>
inline VecFloat Mult(VecFloat::InParam a, VecFloatRef<INDEX> b)
{
    VectorIntrinsic ret;
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX);
    RW_MATH_VPU_Mult(ret, a.mV, bVF);
    return VecFloat(ret);
}

inline VecFloat Mult(VecFloat::InParam a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic ret;
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    RW_MATH_VPU_Mult(ret, a.mV, bVF);
    return VecFloat(ret);
}

// 0x82964640
inline VecFloat Mult(VecFloat::InParam a, const float& b)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_MultFloat(ret, a.mV, b);
    return VecFloat(ret);
}

template<VectorAxis INDEX>
inline VecFloat Mult(VecFloatRef<INDEX> a, VecFloat::InParam b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX);
    RW_MATH_VPU_Mult(ret, aVF, b.mV);
    return VecFloat(ret);
}

template<VectorAxis INDEX, VectorAxis INDEX_OTHER>
inline VecFloat Mult(VecFloatRef<INDEX> a, VecFloatRef<INDEX_OTHER> b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX_OTHER);
    RW_MATH_VPU_Mult(ret, aVF, bVF);
    return VecFloat(ret);
}

template<VectorAxis INDEX>
inline VecFloat Mult(VecFloatRef<INDEX> a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    RW_MATH_VPU_Mult(ret, aVF, bVF);
    return VecFloat(ret);
}

template<VectorAxis INDEX>
inline VecFloat Mult(VecFloatRef<INDEX> a, const float& b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX);
    RW_MATH_VPU_MultFloat(ret, aVF, b);
    return VecFloat(ret);
}

inline VecFloat Mult(VecFloatRefIndex::InParam a, VecFloat::InParam b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    RW_MATH_VPU_Mult(ret, aVF, b.mV);
    return VecFloat(ret);
}

template<VectorAxis INDEX>
inline VecFloat Mult(VecFloatRefIndex::InParam a, VecFloatRef<INDEX> b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX);
    RW_MATH_VPU_Mult(ret, aVF, bVF);
    return VecFloat(ret);
}

inline VecFloat Mult(VecFloatRefIndex::InParam a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    RW_MATH_VPU_Mult(ret, aVF, bVF);
    return VecFloat(ret);
}

inline VecFloat Mult(VecFloatRefIndex::InParam a, const float& b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    RW_MATH_VPU_MultFloat(ret, aVF, b);
    return VecFloat(ret);
}

inline VecFloat Mult(const float& a, VecFloat::InParam b)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_MultFloat(ret, b.mV, a);
    return VecFloat(ret);
}

template<VectorAxis INDEX>
inline VecFloat Mult(const float& a, VecFloatRef<INDEX> b)
{
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX);
    VectorIntrinsic ret;
    RW_MATH_VPU_MultFloat(ret, bVF, a);
    return VecFloat(ret);
}

inline VecFloat Mult(const float& a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    VectorIntrinsic ret;
    RW_MATH_VPU_MultFloat(ret, bVF, a);
    return VecFloat(ret);
}

inline VecFloat Mult(const float& a, const float& b)
{
    return VecFloat(a) * b;
}

inline VecFloat Divide(VecFloat::InParam a, VecFloat::InParam b)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_Divide(ret, a.mV, b.mV);
    return VecFloat(ret);
}

template<VectorAxis INDEX>
inline VecFloat Divide(VecFloat::InParam a, VecFloatRef<INDEX> b)
{
    VectorIntrinsic ret;
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX);
    RW_MATH_VPU_Divide(ret, a.mV, bVF);
    return VecFloat(ret);
}

inline VecFloat Divide(VecFloat::InParam a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic ret;
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    RW_MATH_VPU_Divide(ret, a.mV, bVF);
    return VecFloat(ret);
}

inline VecFloat Divide(VecFloat::InParam a, const float& b)
{
    VectorIntrinsic ret;
    RW_MATH_VPU_DivideFloat(ret, a.mV, b);
    return VecFloat(ret);
}

template<VectorAxis INDEX>
inline VecFloat Divide(VecFloatRef<INDEX> a, VecFloat::InParam b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX);
    RW_MATH_VPU_Divide(ret, aVF, b.mV);
    return VecFloat(ret);
}

template<VectorAxis INDEX, VectorAxis INDEX_OTHER>
inline VecFloat Divide(VecFloatRef<INDEX> a, VecFloatRef<INDEX_OTHER> b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX_OTHER);
    RW_MATH_VPU_Divide(ret, aVF, bVF);
    return VecFloat(ret);
}

template<VectorAxis INDEX>
inline VecFloat Divide(VecFloatRef<INDEX> a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    RW_MATH_VPU_Divide(ret, aVF, bVF);
    return VecFloat(ret);
}

template<VectorAxis INDEX>
inline VecFloat Divide(VecFloatRef<INDEX> a, const float& b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat_I(aVF, a.mV, INDEX);
    RW_MATH_VPU_DivideFloat(ret, aVF, b);
    return VecFloat(ret);
}

inline VecFloat Divide(VecFloatRefIndex::InParam a, VecFloat::InParam b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    RW_MATH_VPU_Divide(ret, aVF, b.mV);
    return VecFloat(ret);
}

template<VectorAxis INDEX>
inline VecFloat Divide(VecFloatRefIndex::InParam a, VecFloatRef<INDEX> b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat_I(bVF, b.mV, INDEX);
    RW_MATH_VPU_Divide(ret, aVF, bVF);
    return VecFloat(ret);
}

inline VecFloat Divide(VecFloatRefIndex::InParam a, VecFloatRefIndex::InParam b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    VectorIntrinsic bVF;
    RW_MATH_VPU_Splat(bVF, b.mV, b.mIndex);
    RW_MATH_VPU_Divide(ret, aVF, bVF);
    return VecFloat(ret);
}

inline VecFloat Divide(VecFloatRefIndex::InParam a, const float& b)
{
    VectorIntrinsic ret;
    VectorIntrinsic aVF;
    RW_MATH_VPU_Splat(aVF, a.mV, a.mIndex);
    RW_MATH_VPU_DivideFloat(ret, aVF, b);
    return VecFloat(ret);
}

inline VecFloat Divide(const float& a, VecFloat::InParam b)
{
    return VecFloat(a) / b;
}

template<VectorAxis INDEX>
inline VecFloat Divide(const float& a, VecFloatRef<INDEX> b)
{
    return VecFloat(a) / b;
}

inline VecFloat Divide(const float& a, VecFloatRefIndex::InParam b)
{
    return VecFloat(a) / b;
}

inline VecFloat Divide(const float& a, const float& b)
{
    return VecFloat(a) / b;
}

} // namespace vpu
} // namespace math
} // namespace rw

#endif // RW_MATH_VPU_DETAIL_VEC_FLOAT_OPERATION_PLATFORM_INLINE_H
