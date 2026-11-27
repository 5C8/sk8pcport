// (c) Electronic Arts. All Rights Reserved.

/// \file
/// VecFloat (a float held in all four elements of a vector register), the element references
/// VecFloatRef<INDEX> and VecFloatRefIndex, and their inline functions.
///
/// This tree has no rw/math/vpu/vec_float.h, so the classes are defined here, ahead of their
/// functions (the generated file had one class per VecFloatRef instantiation; this is the one
/// template). The generator also put here the classes that have no code in the binary and no home
/// header in the tree: Mask2, MatrixType, Plane (declared at the end of this file) and
/// Matrix44AffinePacked (now in rw/math/vpu/matrix44affinepacked.h, which can include vector4.h;
/// a forward declaration stays here). The functions follow the order of the PDB line numbers,
/// which is the reference order without the later platform branches; the alignment-check asserts
/// of the reference are compiled out in this build.

#ifndef RW_MATH_VPU_DETAIL_VEC_FLOAT_TYPE_INLINE_H
#define RW_MATH_VPU_DETAIL_VEC_FLOAT_TYPE_INLINE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/detail/vector_intrinsic_operation_inline.h"

namespace rw {
namespace math {
namespace vpu {

class MaskScalar;
class Matrix44;
class Matrix44Affine;
class Matrix44AffinePacked;
class Vector3;

class VecFloat;
class VecFloatRefIndex;
template <VectorAxis INDEX> class VecFloatRef;

typedef VecFloatRef<VectorAxisX> VecFloatRefX;
typedef VecFloatRef<VectorAxisY> VecFloatRefY;
typedef VecFloatRef<VectorAxisZ> VecFloatRefZ;
typedef VecFloatRef<VectorAxisW> VecFloatRefW;

/**
    \brief A float stored in an intrinsic vector (the same value in all four elements).

    Calculations with VecFloat stay in the vector unit, where moving a value between the float
    and vector registers would go through memory. A VecFloat must be aligned on 16 bytes.
*/
class VecFloat
{
public:

    typedef const VecFloat &InParam;
    typedef VecFloat &OutParam;
    typedef VecFloat &InOutParam;

    template <VectorAxis INDEX>
    VecFloat(VecFloatRef<INDEX> v);
    VecFloat(VecFloatRefIndex v);
    VecFloat();
#if !RW_MATH_VPU_IMPLICIT_COPY
    VecFloat(const VecFloat &v);
#endif
    VecFloat &operator=(const VecFloat &f);
    VecFloat(VectorIntrinsicInParam v);
    VecFloat(VectorIntrinsicInParam v, int index);
    VecFloat(const float &f);

    float GetFloat() const;
    void SetFloat(float f);
    const VectorIntrinsic &GetVector() const;
    operator float() const;

    template <VectorAxis INDEX>
    VecFloat &operator=(const VecFloatRef<INDEX> &v);
    VecFloat &operator=(const float &f);
    VecFloat &operator=(const VecFloatRefIndex &v);

public:

    VectorIntrinsic mV;
};

/**
    \brief A reference to the element INDEX of a vector, chosen at compile time.

    A proxy that reads and writes one element of a vector in place.
*/
template <VectorAxis INDEX>
class VecFloatRef
{
public:

    typedef const VecFloatRef &InParam;
    typedef VecFloatRef &OutParam;
    typedef VecFloatRef &InOutParam;

    VecFloatRef(VectorIntrinsic &v);
    VecFloatRef(const VecFloatRef<INDEX> &v);

    float GetFloat() const;
    void SetFloat(float f);
    const VectorIntrinsic &GetVector() const;
    int GetIndex() const;

    VecFloatRef<INDEX> &operator=(VecFloatRefX rhs);
    VecFloatRef<INDEX> &operator=(VecFloatRefY rhs);
    VecFloatRef<INDEX> &operator=(VecFloatRefZ rhs);
    VecFloatRef<INDEX> &operator=(VecFloatRefW rhs);
    VecFloatRef<INDEX> &operator=(VecFloatRefIndex rhs);
    VecFloatRef<INDEX> &operator=(VecFloat::InParam rhs);
    VecFloatRef<INDEX> &operator=(float f);

    operator float() const;

    template <VectorAxis INDEX_OTHER>
    VecFloatRef<INDEX> &operator+=(VecFloatRef<INDEX_OTHER> b);
    VecFloatRef<INDEX> &operator+=(VecFloat::InParam b);
    VecFloatRef<INDEX> &operator+=(const VecFloatRefIndex &b);
    VecFloatRef<INDEX> &operator+=(const float &b);

    template <VectorAxis INDEX_OTHER>
    VecFloatRef<INDEX> &operator/=(VecFloatRef<INDEX_OTHER> b);
    VecFloatRef<INDEX> &operator/=(VecFloat::InParam b);
    VecFloatRef<INDEX> &operator/=(const VecFloatRefIndex &b);
    VecFloatRef<INDEX> &operator/=(const float &b);

    template <VectorAxis INDEX_OTHER>
    VecFloatRef<INDEX> &operator-=(VecFloatRef<INDEX_OTHER> b);
    VecFloatRef<INDEX> &operator-=(VecFloat::InParam b);
    VecFloatRef<INDEX> &operator-=(const VecFloatRefIndex &b);
    VecFloatRef<INDEX> &operator-=(const float &b);

    template <VectorAxis INDEX_OTHER>
    VecFloatRef<INDEX> &operator*=(VecFloatRef<INDEX_OTHER> b);
    VecFloatRef<INDEX> &operator*=(VecFloat::InParam b);
    VecFloatRef<INDEX> &operator*=(const VecFloatRefIndex &b);
    VecFloatRef<INDEX> &operator*=(const float &b);

public:

    VectorIntrinsic &mV;

    enum
    {
        mIndex = INDEX
    };
};

/**
    \brief A reference to an element of a vector chosen at run time.

    The run-time counterpart of VecFloatRef: when the index is known at compile time,
    VecFloatRef<INDEX> is faster.
*/
class VecFloatRefIndex
{
public:

    typedef const VecFloatRefIndex &InParam;
    typedef VecFloatRefIndex &OutParam;
    typedef VecFloatRefIndex &InOutParam;

    VecFloatRefIndex(VectorIntrinsic &v, int index);
#if !RW_MATH_VPU_IMPLICIT_COPY
    VecFloatRefIndex(const VecFloatRefIndex &v);
#endif

    float GetFloat() const;
    void SetFloat(float f);
    const VectorIntrinsic &GetVector() const;
    int GetIndex() const;

    template <VectorAxis INDEX>
    VecFloatRefIndex &operator=(VecFloatRef<INDEX> rhs);
    VecFloatRefIndex &operator=(VecFloatRefIndex rhs);
    VecFloatRefIndex &operator=(VecFloat::InParam rhs);
    VecFloatRefIndex &operator=(float f);

    operator float() const;

    template <VectorAxis INDEX1>
    VecFloatRefIndex &operator+=(VecFloatRef<INDEX1> b);
    VecFloatRefIndex &operator+=(VecFloat::InParam b);
    VecFloatRefIndex &operator+=(VecFloatRefIndex::InParam b);
    VecFloatRefIndex &operator+=(const float &b);

    template <VectorAxis INDEX1>
    VecFloatRefIndex &operator-=(VecFloatRef<INDEX1> b);
    VecFloatRefIndex &operator-=(VecFloat::InParam b);
    VecFloatRefIndex &operator-=(VecFloatRefIndex::InParam b);
    VecFloatRefIndex &operator-=(const float &b);

    template <VectorAxis INDEX1>
    VecFloatRefIndex &operator*=(VecFloatRef<INDEX1> b);
    VecFloatRefIndex &operator*=(VecFloat::InParam b);
    VecFloatRefIndex &operator*=(VecFloatRefIndex::InParam b);
    VecFloatRefIndex &operator*=(const float &b);

    template <VectorAxis INDEX1>
    VecFloatRefIndex &operator/=(VecFloatRef<INDEX1> b);
    VecFloatRefIndex &operator/=(VecFloat::InParam b);
    VecFloatRefIndex &operator/=(VecFloatRefIndex::InParam b);
    VecFloatRefIndex &operator/=(const float &b);

public:

    VectorIntrinsic &mV;
    VectorAxis mIndex;
};

//------------------------------------------------------------------------------------------------
// The compound assignments of the element references (vec_float_macros.h in the reference).
// op is an RW_MATH_VPU_* macro (Add, Subtract, Mult, Divide). The operation runs on the whole
// vector, with the other operand splatted when it is an element, and only the referenced
// element of the result is stored back; INDEX and INDEX_OTHER are the template parameters of the
// function the macro expands in.
//------------------------------------------------------------------------------------------------

#define RWMATH_DETAIL_SELF_OPERATION_VECFLOAT_VECFLOAT(op, a, b) \
    VectorIntrinsic r; \
    op(r, (a).mV, b.mV); \
    const_cast<VectorIntrinsic&>((a).mV) = r; \
    return a;

#define RWMATH_DETAIL_SELF_OPERATION_VECFLOAT_VECFLOATREF(op, a, b) \
    VectorIntrinsic r; \
    VectorIntrinsic bVI; \
    RW_MATH_VPU_Splat_I( bVI, (b).mV, INDEX ); \
    op(r, (a).mV, bVI); \
    const_cast<VectorIntrinsic&>((a).mV) = r; \
    return a;

#define RWMATH_DETAIL_SELF_OPERATION_VECFLOAT_VECFLOATREFINDEX(op, a, b) \
    VectorIntrinsic r; \
    VectorIntrinsic bVI; \
    RW_MATH_VPU_Splat( bVI, (b).mV, (b).mIndex ); \
    op(r, (a).mV, bVI); \
    const_cast<VectorIntrinsic&>((a).mV) = r; \
    return a;

#define RWMATH_DETAIL_SELF_OPERATION_VECFLOAT_FLOAT(op, a, b) \
    VectorIntrinsic r; \
    VectorIntrinsic bVI = RW_MATH_VPU_CreateVectorFromScalar_R(b); \
    op(r, (a).mV, bVI); \
    const_cast<VectorIntrinsic&>((a).mV) = r; \
    return a;

#define RWMATH_DETAIL_SELF_OPERATION_VECFLOATREF_VECFLOAT(op, a, b) \
    VectorIntrinsic r; \
    op(r, (a).mV, b.mV); \
    const_cast<VectorIntrinsic&>((a).mV) = _asmSwizzleStore<INDEX, INDEX>((a).mV, r); \
    return a;

#define RWMATH_DETAIL_SELF_OPERATION_VECFLOATREF_VECFLOATREF(op, a, b) \
    VectorIntrinsic r; \
    VectorIntrinsic bVI; \
    RW_MATH_VPU_Splat_I( bVI, (b).mV, INDEX_OTHER ); \
    op(r, (a).mV, bVI); \
    const_cast<VectorIntrinsic&>((a).mV) = _asmSwizzleStore<INDEX, INDEX>((a).mV, r); \
    return a;

#define RWMATH_DETAIL_SELF_OPERATION_VECFLOATREF_VECFLOATREFINDEX(op, a, b) \
    VectorIntrinsic r; \
    VectorIntrinsic bVI; \
    RW_MATH_VPU_Splat( bVI, (b).mV, (b).mIndex ); \
    op(r, (a).mV, bVI); \
    const_cast<VectorIntrinsic&>((a).mV) = _asmSwizzleStore<INDEX, INDEX>((a).mV, r); \
    return a;

#define RWMATH_DETAIL_SELF_OPERATION_VECFLOATREF_FLOAT(op, a, b) \
    VectorIntrinsic r; \
    VectorIntrinsic bVI = RW_MATH_VPU_CreateVectorFromScalar_R(b); \
    op(r, (a).mV, bVI); \
    const_cast<VectorIntrinsic&>((a).mV) = _asmSwizzleStore<INDEX, INDEX>((a).mV, r); \
    return a;

#define RWMATH_DETAIL_SELF_OPERATION_VECFLOATREFINDEX_VECFLOAT(op, a, b) \
    VectorIntrinsic r; \
    VectorIntrinsic aVI; \
    RW_MATH_VPU_Splat( aVI, (a).mV, (a).mIndex ); \
    op(r, aVI, (b).mV); \
    const_cast<VectorIntrinsic&>((a).mV) = _asmSwizzleStore((a).mV, (a).mIndex, r, (a).mIndex); \
    return a;

#define RWMATH_DETAIL_SELF_OPERATION_VECFLOATREFINDEX_VECFLOATREF(op, a, b) \
    VectorIntrinsic r; \
    VectorIntrinsic bVI; \
    RW_MATH_VPU_Splat_I( bVI, (b).mV, INDEX ); \
    op(r, (a).mV, bVI); \
    const_cast<VectorIntrinsic&>((a).mV) = _asmSwizzleStore((a).mV, (a).mIndex, r, (a).mIndex); \
    return a;

#define RWMATH_DETAIL_SELF_OPERATION_VECFLOATREFINDEX_VECFLOATREFINDEX(op, a, b) \
    VectorIntrinsic r; \
    VectorIntrinsic bVI; \
    RW_MATH_VPU_Splat( bVI, (b).mV, (b).mIndex ); \
    op(r, (a).mV, bVI); \
    const_cast<VectorIntrinsic&>((a).mV) = _asmSwizzleStore((a).mV, (a).mIndex, r, (a).mIndex); \
    return a;

#define RWMATH_DETAIL_SELF_OPERATION_VECFLOATREFINDEX_FLOAT(op, a, b) \
    VectorIntrinsic r; \
    VectorIntrinsic bVI = RW_MATH_VPU_CreateVectorFromScalar_R(b); \
    op(r, (a).mV, bVI); \
    const_cast<VectorIntrinsic&>((a).mV) = _asmSwizzleStore((a).mV, (a).mIndex, r, (a).mIndex); \
    return a;

//------------------------------------------------------------------------------------------------
// VecFloatRefIndex
//------------------------------------------------------------------------------------------------

/**
  \brief References element index of v.
*/
// 0x827EEC90
inline VecFloatRefIndex::VecFloatRefIndex(VectorIntrinsic &v, int index)
    : mV(v)
{
    mIndex = (VectorAxis)index;
}

/**
  \brief References the element v references.
*/
// 0x82E47738
#if !RW_MATH_VPU_IMPLICIT_COPY
inline VecFloatRefIndex::VecFloatRefIndex(const VecFloatRefIndex &v)
    : mV(v.mV)
{
    mIndex = v.mIndex;
}
#endif

/**
  \brief The referenced element.
*/
// 0x82D6EF90
inline float VecFloatRefIndex::GetFloat() const
{
    // copy to temp to avoid aliasing, should be optimized out in release mode on platform/compiler
    // that doesn't have aliasing issue.
    detail::VectorIntrinsicUnion temp;
    temp.vector = mV;
    return temp.scalarFloat[mIndex];
}

/**
  \brief Sets the referenced element to f (the other elements are kept).
*/
inline void VecFloatRefIndex::SetFloat(float f)
{
    // Built like operator=(float) of this version: f in all four elements.
    VectorIntrinsic vf;
    RW_MATH_VPU_CreateVectorV4(vf, f, f, f, f);
    RW_MATH_VPU_SwizzleStore_V_I(mV, mV, mIndex, vf, VectorAxisX);
}

/**
  \brief The vector the element belongs to.
*/
inline const VectorIntrinsic &VecFloatRefIndex::GetVector() const
{
    return mV;
}

/**
  \brief The index of the referenced element.
*/
inline int VecFloatRefIndex::GetIndex() const
{
    return mIndex;
}

/**
  \brief Copies the element rhs references into the referenced element.
*/
// 0x82E47758
inline VecFloatRefIndex &VecFloatRefIndex::operator=(VecFloatRefIndex rhs)
{
    RW_MATH_VPU_SwizzleStore_V_V(mV, mV, mIndex, rhs.mV, rhs.mIndex);
    return *this;
}

/**
  \brief Copies element INDEX of rhs into the referenced element.
*/
template <VectorAxis INDEX>
VecFloatRefIndex &VecFloatRefIndex::operator=(VecFloatRef<INDEX> rhs)
{
    RW_MATH_VPU_SwizzleStore_V_I(mV, mV, mIndex, rhs.mV, INDEX);
    return *this;
}

/**
  \brief Sets the referenced element to rhs.
*/
inline VecFloatRefIndex &VecFloatRefIndex::operator=(VecFloat::InParam rhs)
{
    RW_MATH_VPU_SwizzleStore_V_I(mV, mV, mIndex, rhs.mV, VectorAxisX);
    return *this;
}

/**
  \brief The referenced element.
*/
// 0x827EECA0
inline VecFloatRefIndex::operator float() const
{
    // copy to temp to avoid aliasing, should be optimized out in release mode on platform/compiler
    // that doesn't have aliasing issue.
    detail::VectorIntrinsicUnion temp;
    temp.vector = mV;
    return temp.scalarFloat[mIndex];
}

/**
  \brief Sets the referenced element to f.
*/
// 0x82A7C2B0
inline VecFloatRefIndex &VecFloatRefIndex::operator=(float f)
{
    // This version writes f to all four words of the temporary (four stfs) where the reference
    // writes one and splats it; only element x is used.
    VectorIntrinsic vf;
    RW_MATH_VPU_CreateVectorV4(vf, f, f, f, f);
    RW_MATH_VPU_SwizzleStore_V_I(mV, mV, mIndex, vf, VectorAxisX);
    return *this;
}

//------------------------------------------------------------------------------------------------
// VecFloat
//------------------------------------------------------------------------------------------------

/**
  \brief An uninitialized VecFloat.
*/
// 0x827EECD0
inline VecFloat::VecFloat()
{
}

/**
  \brief A VecFloat of v, loaded straight from memory and splatted.
*/
// 0x827A7108
inline VecFloat::VecFloat(const float &v)
{
    RW_MATH_VPU_CreateVectorV1_FromMemory(mV, &v);
}

/**
  \brief A VecFloat of element index of v.
*/
inline VecFloat::VecFloat(VectorIntrinsicInParam v, int index)
{
    RW_MATH_VPU_Splat(mV, v, index);
}

/**
  \brief A VecFloat of the element v references.
*/
// 0x829644B0
inline VecFloat::VecFloat(VecFloatRefIndex v)
{
    RW_MATH_VPU_Splat(mV, v.mV, v.mIndex);
}

/**
  \brief A VecFloat of element INDEX of the vector v references.
*/
// 0x828428C0: VecFloat<0> (0x828428E0 <1>, 0x82842900 <2>, 0x82D0A240 <3>)
template <VectorAxis INDEX>
inline VecFloat::VecFloat(VecFloatRef<INDEX> v)
{
    RW_MATH_VPU_Splat_I(mV, v.mV, INDEX);
}

/**
  \brief Copy constructor.
*/
// 0x827EECD8
#if !RW_MATH_VPU_IMPLICIT_COPY
inline VecFloat::VecFloat(const VecFloat &v)
{
    mV = v.mV;
}
#endif

/**
  \brief Sets the value to v.
*/
// 0x82AC8750
inline void VecFloat::SetFloat(float v)
{
    RW_MATH_VPU_CreateVectorV1(mV, v);
}

/**
  \brief The value.
*/
// 0x827EECE8
inline float VecFloat::GetFloat() const
{
    float ret;
    RW_MATH_VPU_GetFloatAxis_I(ret, mV, VectorAxisX);
    return ret;
}

/**
  \brief Copy assignment.
*/
// 0x827EED08
inline VecFloat &VecFloat::operator=(const VecFloat &f)
{
    mV = f.mV;
    return *this;
}

/**
  \brief The value.
*/
// 0x827EED18
inline VecFloat::operator float() const
{
    float ret;
    RW_MATH_VPU_GetFloatAxis_I(ret, mV, VectorAxisX);
    return ret;
}

/**
  \brief Sets the value to f.
*/
// 0x82AC8788
inline VecFloat &VecFloat::operator=(const float &f)
{
    SetFloat(f);
    return *this;
}

/**
  \brief Sets the value to element INDEX of the vector v references.
*/
// 0x82975A30: operator=<0> (0x82AD6C60 <1>, 0x82975A50 <2>)
template <VectorAxis INDEX>
inline VecFloat &VecFloat::operator=(const VecFloatRef<INDEX> &v)
{
    *this = VecFloat(v);
    return *this;
}

/**
  \brief Sets the value to the element v references.
*/
inline VecFloat &VecFloat::operator=(const VecFloatRefIndex &v)
{
    *this = VecFloat(v);
    return *this;
}

//------------------------------------------------------------------------------------------------
// VecFloatRef
//------------------------------------------------------------------------------------------------

/**
  \brief References element INDEX of v.
*/
// 0x827F4720: VecFloatRef<0> (0x827F4770 <1>, 0x827F4780 <2>, 0x827F47D0 <3>)
template <VectorAxis INDEX>
inline VecFloatRef<INDEX>::VecFloatRef(VectorIntrinsic &v)
    : mV(v)
{
}

/**
  \brief References the element v references.
*/
// 0x827FC740: VecFloatRef<0> (0x827FC750 <1>, 0x827FC780 <2>, 0x82EF0F00 <3>)
template <VectorAxis INDEX>
inline VecFloatRef<INDEX>::VecFloatRef(const VecFloatRef<INDEX> &v)
    : mV(v.mV)
{
}

/**
  \brief The referenced element.
*/
// 0x827F4730: VecFloatRef<0> (0x827FC760 <1>, 0x827F4790 <2>, 0x827FC790 <3>)
template <VectorAxis INDEX>
inline float VecFloatRef<INDEX>::GetFloat() const
{
    float ret;
    RW_MATH_VPU_GetFloatAxis_I(ret, mV, INDEX);
    return ret;
}

/**
  \brief Sets the referenced element to f.
*/
// 0x82922278: VecFloatRef<0> (0x82EEE6A0 <1>, 0x829222C0 <2>, 0x827FC7B0 <3>)
template <VectorAxis INDEX>
inline void VecFloatRef<INDEX>::SetFloat(float f)
{
    VectorIntrinsic vec;
    RW_MATH_VPU_CreateVectorV1(vec, f);
    RW_MATH_VPU_SwizzleStore_I_I(mV, mV, INDEX, vec, VectorAxisX);
}

/**
  \brief The vector the element belongs to.
*/
template <VectorAxis INDEX>
inline const VectorIntrinsic &VecFloatRef<INDEX>::GetVector() const
{
    return mV;
}

/**
  \brief The index of the referenced element.
*/
template <VectorAxis INDEX>
inline int VecFloatRef<INDEX>::GetIndex() const
{
    return INDEX;
}

/**
  \brief Copies element x of the vector rhs references into the referenced element.
*/
// 0x830A53B0: VecFloatRef<0>
template <VectorAxis INDEX>
inline VecFloatRef<INDEX> &VecFloatRef<INDEX>::operator=(VecFloatRefX rhs)
{
    RW_MATH_VPU_SwizzleStore_I_I(mV, mV, INDEX, rhs.mV, VectorAxisX);
    return *this;
}

/**
  \brief Copies element y of the vector rhs references into the referenced element.
*/
// 0x830A53D8: VecFloatRef<1>
template <VectorAxis INDEX>
inline VecFloatRef<INDEX> &VecFloatRef<INDEX>::operator=(VecFloatRefY rhs)
{
    RW_MATH_VPU_SwizzleStore_I_I(mV, mV, INDEX, rhs.mV, VectorAxisY);
    return *this;
}

/**
  \brief Copies element z of the vector rhs references into the referenced element.
*/
template <VectorAxis INDEX>
inline VecFloatRef<INDEX> &VecFloatRef<INDEX>::operator=(VecFloatRefZ rhs)
{
    RW_MATH_VPU_SwizzleStore_I_I(mV, mV, INDEX, rhs.mV, VectorAxisZ);
    return *this;
}

/**
  \brief Copies element w of the vector rhs references into the referenced element.
*/
template <VectorAxis INDEX>
inline VecFloatRef<INDEX> &VecFloatRef<INDEX>::operator=(VecFloatRefW rhs)
{
    RW_MATH_VPU_SwizzleStore_I_I(mV, mV, INDEX, rhs.mV, VectorAxisW);
    return *this;
}

/**
  \brief Copies the element rhs references into the referenced element.
*/
template <VectorAxis INDEX>
inline VecFloatRef<INDEX> &VecFloatRef<INDEX>::operator=(VecFloatRefIndex rhs)
{
    RW_MATH_VPU_SwizzleStore_I_V(mV, mV, INDEX, rhs.mV, rhs.mIndex);
    return *this;
}

/**
  \brief Sets the referenced element to rhs.
*/
// 0x82D8D8E0: VecFloatRef<0> (0x82D8D900 <1>, 0x82D8D920 <2>, 0x83433370 <3>)
template <VectorAxis INDEX>
inline VecFloatRef<INDEX> &VecFloatRef<INDEX>::operator=(VecFloat::InParam rhs)
{
    RW_MATH_VPU_SwizzleStore_I_I(mV, mV, INDEX, rhs.mV, VectorAxisX);
    return *this;
}

/**
  \brief The referenced element.
*/
// 0x827F4750: VecFloatRef<0> (0x82803468 <1>, 0x827F47B0 <2>, 0x828034D0 <3>)
template <VectorAxis INDEX>
inline VecFloatRef<INDEX>::operator float() const
{
    return GetFloat();
}

/**
  \brief Sets the referenced element to f.
*/
// 0x82EF4E58: VecFloatRef<0> (0x82EF4EF8 <1>, 0x82EF4F98 <2>, 0x82803488 <3>)
template <VectorAxis INDEX>
inline VecFloatRef<INDEX> &VecFloatRef<INDEX>::operator=(float f)
{
    SetFloat(f);
    return *this;
}

//------------------------------------------------------------------------------------------------
// Compound assignments of VecFloatRef<INDEX> and VecFloatRefIndex
//------------------------------------------------------------------------------------------------

// operator +=

/**
  \brief Adds b to the referenced element.
*/
// 0x830B31F0: VecFloatRef<0> (0x830B3218 <1>)
template <VectorAxis INDEX>
inline VecFloatRef<INDEX> &VecFloatRef<INDEX>::operator+=(VecFloat::InParam b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREF_VECFLOAT(RW_MATH_VPU_Add, *this, b);
}

/**
  \brief Adds the element b references to the referenced element.
*/
// 0x82F4B5A8: VecFloatRef<0>::operator+=<0> (0x82F4B5E0 <1><1>, 0x82F4B618 <2><2>, 0x82F4B650 <3><3>)
template <VectorAxis INDEX>
template <VectorAxis INDEX_OTHER>
inline VecFloatRef<INDEX> &VecFloatRef<INDEX>::operator+=(VecFloatRef<INDEX_OTHER> b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREF_VECFLOATREF(RW_MATH_VPU_Add, *this, b);
}

/**
  \brief Adds the element b references to the referenced element.
*/
template <VectorAxis INDEX>
inline VecFloatRef<INDEX> &VecFloatRef<INDEX>::operator+=(VecFloatRefIndex::InParam b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREF_VECFLOATREFINDEX(RW_MATH_VPU_Add, *this, b);
}

/**
  \brief Adds b to the referenced element.
*/
// 0x82A7DB48: VecFloatRef<1>
template <VectorAxis INDEX>
inline VecFloatRef<INDEX> &VecFloatRef<INDEX>::operator+=(const float &b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREF_FLOAT(RW_MATH_VPU_Add, *this, b);
}

/**
  \brief Adds b to the referenced element.
*/
inline VecFloatRefIndex &VecFloatRefIndex::operator+=(VecFloat::InParam b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREFINDEX_VECFLOAT(RW_MATH_VPU_Add, *this, b);
}

/**
  \brief Adds element INDEX of the vector b references to the referenced element.
*/
template <VectorAxis INDEX>
inline VecFloatRefIndex &VecFloatRefIndex::operator+=(VecFloatRef<INDEX> b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREFINDEX_VECFLOATREF(RW_MATH_VPU_Add, *this, b);
}

/**
  \brief Adds the element b references to the referenced element.
*/
inline VecFloatRefIndex &VecFloatRefIndex::operator+=(VecFloatRefIndex::InParam b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREFINDEX_VECFLOATREFINDEX(RW_MATH_VPU_Add, *this, b);
}

/**
  \brief Adds b to the referenced element.
*/
inline VecFloatRefIndex &VecFloatRefIndex::operator+=(const float &b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREFINDEX_FLOAT(RW_MATH_VPU_Add, *this, b);
}

// operator -=

/**
  \brief Subtracts b from the referenced element.
*/
template <VectorAxis INDEX>
inline VecFloatRef<INDEX> &VecFloatRef<INDEX>::operator-=(VecFloat::InParam b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREF_VECFLOAT(RW_MATH_VPU_Subtract, *this, b);
}

/**
  \brief Subtracts the element b references from the referenced element.
*/
// 0x82DF0FE0: VecFloatRef<1>::operator-=<1>
template <VectorAxis INDEX>
template <VectorAxis INDEX_OTHER>
inline VecFloatRef<INDEX> &VecFloatRef<INDEX>::operator-=(VecFloatRef<INDEX_OTHER> b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREF_VECFLOATREF(RW_MATH_VPU_Subtract, *this, b);
}

/**
  \brief Subtracts the element b references from the referenced element.
*/
template <VectorAxis INDEX>
inline VecFloatRef<INDEX> &VecFloatRef<INDEX>::operator-=(VecFloatRefIndex::InParam b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREF_VECFLOATREFINDEX(RW_MATH_VPU_Subtract, *this, b);
}

/**
  \brief Subtracts b from the referenced element.
*/
// 0x82A7DAF0: VecFloatRef<0>
template <VectorAxis INDEX>
inline VecFloatRef<INDEX> &VecFloatRef<INDEX>::operator-=(const float &b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREF_FLOAT(RW_MATH_VPU_Subtract, *this, b);
}

/**
  \brief Subtracts b from the referenced element.
*/
inline VecFloatRefIndex &VecFloatRefIndex::operator-=(VecFloat::InParam b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREFINDEX_VECFLOAT(RW_MATH_VPU_Subtract, *this, b);
}

/**
  \brief Subtracts element INDEX of the vector b references from the referenced element.
*/
template <VectorAxis INDEX>
inline VecFloatRefIndex &VecFloatRefIndex::operator-=(VecFloatRef<INDEX> b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREFINDEX_VECFLOATREF(RW_MATH_VPU_Subtract, *this, b);
}

/**
  \brief Subtracts the element b references from the referenced element.
*/
inline VecFloatRefIndex &VecFloatRefIndex::operator-=(VecFloatRefIndex::InParam b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREFINDEX_VECFLOATREFINDEX(RW_MATH_VPU_Subtract, *this, b);
}

/**
  \brief Subtracts b from the referenced element.
*/
// 0x82DEFFB0
inline VecFloatRefIndex &VecFloatRefIndex::operator-=(const float &b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREFINDEX_FLOAT(RW_MATH_VPU_Subtract, *this, b);
}

// operator *=

/**
  \brief Multiplies the referenced element by b.
*/
template <VectorAxis INDEX>
inline VecFloatRef<INDEX> &VecFloatRef<INDEX>::operator*=(VecFloat::InParam b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREF_VECFLOAT(RW_MATH_VPU_Mult, *this, b);
}

/**
  \brief Multiplies the referenced element by the element b references.
*/
// 0x838441C8: VecFloatRef<0>::operator*=<0> (0x83844288 <1><1>, 0x83844348 <2><2>,
// 0x83844408 <3><3>; unoptimized copies, which call _asmSwizzleStore<INDEX, INDEX>)
template <VectorAxis INDEX>
template <VectorAxis INDEX_OTHER>
inline VecFloatRef<INDEX> &VecFloatRef<INDEX>::operator*=(VecFloatRef<INDEX_OTHER> b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREF_VECFLOATREF(RW_MATH_VPU_Mult, *this, b);
}

/**
  \brief Multiplies the referenced element by the element b references.
*/
template <VectorAxis INDEX>
inline VecFloatRef<INDEX> &VecFloatRef<INDEX>::operator*=(VecFloatRefIndex::InParam b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREF_VECFLOATREFINDEX(RW_MATH_VPU_Mult, *this, b);
}

/**
  \brief Multiplies the referenced element by b.
*/
// 0x82EF4EA0: VecFloatRef<0> (0x82EF4F40 <1>, 0x829759D8 <2>, 0x82A24AF0 <3>)
template <VectorAxis INDEX>
inline VecFloatRef<INDEX> &VecFloatRef<INDEX>::operator*=(const float &b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREF_FLOAT(RW_MATH_VPU_Mult, *this, b);
}

/**
  \brief Multiplies the referenced element by b.
*/
inline VecFloatRefIndex &VecFloatRefIndex::operator*=(VecFloat::InParam b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREFINDEX_VECFLOAT(RW_MATH_VPU_Mult, *this, b);
}

/**
  \brief Multiplies the referenced element by element INDEX of the vector b references.
*/
template <VectorAxis INDEX>
inline VecFloatRefIndex &VecFloatRefIndex::operator*=(VecFloatRef<INDEX> b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREFINDEX_VECFLOATREF(RW_MATH_VPU_Mult, *this, b);
}

/**
  \brief Multiplies the referenced element by the element b references.
*/
inline VecFloatRefIndex &VecFloatRefIndex::operator*=(VecFloatRefIndex::InParam b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREFINDEX_VECFLOATREFINDEX(RW_MATH_VPU_Mult, *this, b);
}

/**
  \brief Multiplies the referenced element by b.
*/
// 0x838309A8 (an unoptimized copy, which calls macro_impl_asmCreateVector and _asmSwizzleStore)
inline VecFloatRefIndex &VecFloatRefIndex::operator*=(const float &b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREFINDEX_FLOAT(RW_MATH_VPU_Mult, *this, b);
}

// operator /=

/**
  \brief Divides the referenced element by b.
*/
template <VectorAxis INDEX>
inline VecFloatRef<INDEX> &VecFloatRef<INDEX>::operator/=(VecFloat::InParam b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREF_VECFLOAT(RW_MATH_VPU_Divide, *this, b);
}

/**
  \brief Divides the referenced element by the element b references.
*/
template <VectorAxis INDEX>
template <VectorAxis INDEX_OTHER>
inline VecFloatRef<INDEX> &VecFloatRef<INDEX>::operator/=(VecFloatRef<INDEX_OTHER> b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREF_VECFLOATREF(RW_MATH_VPU_Divide, *this, b);
}

/**
  \brief Divides the referenced element by the element b references.
*/
template <VectorAxis INDEX>
inline VecFloatRef<INDEX> &VecFloatRef<INDEX>::operator/=(VecFloatRefIndex::InParam b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREF_VECFLOATREFINDEX(RW_MATH_VPU_Divide, *this, b);
}

/**
  \brief Divides the referenced element by b.
*/
template <VectorAxis INDEX>
inline VecFloatRef<INDEX> &VecFloatRef<INDEX>::operator/=(const float &b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREF_FLOAT(RW_MATH_VPU_Divide, *this, b);
}

/**
  \brief Divides the referenced element by b.
*/
inline VecFloatRefIndex &VecFloatRefIndex::operator/=(VecFloat::InParam b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREFINDEX_VECFLOAT(RW_MATH_VPU_Divide, *this, b);
}

/**
  \brief Divides the referenced element by element INDEX of the vector b references.
*/
template <VectorAxis INDEX>
inline VecFloatRefIndex &VecFloatRefIndex::operator/=(VecFloatRef<INDEX> b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREFINDEX_VECFLOATREF(RW_MATH_VPU_Divide, *this, b);
}

/**
  \brief Divides the referenced element by the element b references.
*/
inline VecFloatRefIndex &VecFloatRefIndex::operator/=(VecFloatRefIndex::InParam b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREFINDEX_VECFLOATREFINDEX(RW_MATH_VPU_Divide, *this, b);
}

/**
  \brief Divides the referenced element by b.
*/
inline VecFloatRefIndex &VecFloatRefIndex::operator/=(const float &b)
{
    RWMATH_DETAIL_SELF_OPERATION_VECFLOATREFINDEX_FLOAT(RW_MATH_VPU_Divide, *this, b);
}

//------------------------------------------------------------------------------------------------
// Types without code in the binary that the generator placed here
//------------------------------------------------------------------------------------------------

class Mask2
{
    typedef const Mask2 &InParam;
public:
    __vector4 mV;

    Mask2(const MaskScalar &, const MaskScalar &);

    Mask2(unsigned int, unsigned int);

    Mask2(bool, bool);

    Mask2(const __vector4 &);

    Mask2();

    MaskScalar GetX() const;

    MaskScalar GetY() const;

    void SetX(const MaskScalar &);

    void SetY(const MaskScalar &);
};

enum MatrixType
{
    MATRIXTYPE_NA = 0,
    MATRIXTYPE_NORMAL = 1,
    MATRIXTYPE_ORTHOGONAL = 2,
    MATRIXTYPE_ORTHONORMAL = 3,
    MATRIXTYPE_IDENTITY = 4,
};

class Plane
{
public:
    enum
    {
        IsAligned = 1,
    };

    typedef const Plane &InParam;
    typedef Plane &OutParam;
    typedef Plane &InOutParam;
    __vector4 mV;

    Plane(const VecFloatRefIndex &, const VecFloatRefIndex &, const VecFloatRefIndex &, const VecFloatRefIndex &);

    Plane(const VecFloat &, const VecFloat &, const VecFloat &, const VecFloat &);

    Plane(float, float, float, float);

    Plane(const __vector4 &);

    Plane(const float *);

    Plane(const Vector3 &, const VecFloat &);

    Plane();

    Plane &operator=(const __vector4 &);

    operator struct __vector4 &();

    operator const struct __vector4 &() const;

    void SetVector(const __vector4 &);

    const __vector4 &GetVector() const;

    __vector4 &GetVector();

    void Set(const VecFloatRefIndex &, const VecFloatRefIndex &, const VecFloatRefIndex &, const VecFloatRefIndex &);

    void Set(const VecFloat &, const VecFloat &, const VecFloat &, const VecFloat &);

    void Set(float, float, float, float);

    void Set(const Vector3 &, const VecFloat &);

    void SetZero();

    void SetNormal(const Vector3 &);

    void SetComponent(int, const VecFloatRefIndex &);

    void SetComponent(int, const VecFloat &);

    void SetComponent(int, float);

    void SetA(const VecFloatRefIndex &);

    void SetA(const VecFloat &);

    void SetA(float);

    void SetB(const VecFloatRefIndex &);

    void SetB(const VecFloat &);

    void SetB(float);

    void SetC(const VecFloatRefIndex &);

    void SetC(const VecFloat &);

    void SetC(float);

    void SetD(const VecFloatRefIndex &);

    void SetD(const VecFloat &);

    void SetD(float);

    VecFloatRef<VectorAxisX> A();

    const VecFloatRef<VectorAxisX> A() const;

    void A(const VecFloatRefIndex &);

    void A(const VecFloat &);

    void A(float);

    VecFloatRef<VectorAxisY> B();

    const VecFloatRef<VectorAxisY> B() const;

    void B(const VecFloatRefIndex &);

    void B(const VecFloat &);

    void B(float);

    VecFloatRef<VectorAxisZ> C();

    const VecFloatRef<VectorAxisZ> C() const;

    void C(const VecFloatRefIndex &);

    void C(const VecFloat &);

    void C(float);

    VecFloatRef<VectorAxisW> D();

    const VecFloatRef<VectorAxisW> D() const;

    void D(const VecFloatRefIndex &);

    void D(const VecFloat &);

    void D(float);

    VecFloatRef<VectorAxisX> GetA();

    const VecFloatRef<VectorAxisX> GetA() const;

    VecFloatRef<VectorAxisY> GetB();

    const VecFloatRef<VectorAxisY> GetB() const;

    VecFloatRef<VectorAxisZ> GetC();

    const VecFloatRef<VectorAxisZ> GetC() const;

    VecFloatRef<VectorAxisW> GetD();

    const VecFloatRef<VectorAxisW> GetD() const;

    const VecFloatRefIndex GetComponent(int) const;

    VecFloatRefIndex GetComponent(int);

    const VecFloatRefIndex operator[](int) const;

    VecFloatRefIndex operator[](int);

    const Vector3 &GetNormal() const;

    Vector3 &GetNormal();

    const VecFloatRef<VectorAxisW> SignedDistance() const;

    VecFloatRef<VectorAxisW> SignedDistance();

    VecFloat Distance() const;
};

} // namespace vpu
} // namespace math
} // namespace rw

// VecFloat(VectorIntrinsicInParam) and VecFloat::GetVector
#include "rw/math/vpu/detail/vec_float_type_platform_inline.h"

#endif // RW_MATH_VPU_DETAIL_VEC_FLOAT_TYPE_INLINE_H
