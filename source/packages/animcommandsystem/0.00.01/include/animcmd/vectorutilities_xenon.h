// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Xenon VMX helpers of the animation and skinning code: branchless integer minimum, cache
/// prefetches, splatted loads and partial stores of vectors, 4x4 transposes, reciprocal and
/// (reciprocal) square root estimates refined by a Newton-Raphson step, and the packing of floats
/// into fixed-point bit fields (with the constants of the 11:11:10 normalized format).

#ifndef ANIMCMD_VECTORUTILITIES_XENON_H
#define ANIMCMD_VECTORUTILITIES_XENON_H

#if defined _MSC_VER
    #pragma once
#endif

#include <ppcintrinsics.h>
#include <vectorintrinsics.h>

/// A buffer of N elements of T padded to a fixed size (the binary's only instance,
/// TemplateBuffer<Anim::SQTData,1>, is 384 bytes).
template <typename T, int N>
struct TemplateBuffer
{
private:
    T mData[N];
    char mPad[336];

public:
    TemplateBuffer(const T &);

    // 0x82848B98: TemplateBuffer<Anim::SQTData,1>
    TemplateBuffer()
    {
    }

    // 0x82840AE0: TemplateBuffer<Anim::SQTData,1>
    ~TemplateBuffer()
    {
    }

    // 0x82840AE8: TemplateBuffer<Anim::SQTData,1>
    T *GetDataPointer()
    {
        return mData;
    }

    unsigned int GetDataSize();
};

/**
  \brief The smaller of x and y, without a branch: the sign of the 64-bit difference masks the
         difference in or out.
*/
// 0x82841438: fast_minint<unsigned int>
// 0x82F4A188: fast_minint<int>
template <typename T>
inline T fast_minint(T x, T y)
{
    __int64 difference = (__int64)x - (__int64)y;
    return y + (T)(difference & (difference >> 31));
}

/**
  \brief Prefetches the start of a table into the data cache.
  \param ptr     The table.
  \param length  Its length (not used).
  \return        ptr.
*/
// 0x82841468: vec_cache_table<float const>
template <typename T>
inline T *vec_cache_table(T *ptr, unsigned int length)
{
    __dcbt(0, ptr);
    return ptr;
}

/**
  \brief Prefetches element index (of size bytes) of the array at baseptr.
  \return The element's address.
*/
// 0x8283F8F8
inline const char *__restrict fetchmainmemory(const void *__restrict baseptr, unsigned int index, unsigned int size)
{
    __dcbt(index * size, baseptr);
    return (const char *)baseptr + index * size;
}

/**
  \brief Loads the 32-bit word at ptr (any 4-byte aligned address) into all four elements.
*/
// 0x8283F910
inline __vector4 vec_loadsplatword(const void *__restrict src)
{
    // lvewx leaves the word at its offset in the quadword; lvsl rotates it to element 0.
    __vector4 result = __lvewx(src, 0);
    result = __vperm(result, result, __lvsl(src, 0));
    return __vspltw(result, 0);
}

/**
  \brief Loads the 16-bit value at ptr into all eight halfwords.
*/
// 0x8283F930
inline __vector4 vec_loadsplatushort(const unsigned short *__restrict src)
{
    __vector4 result = __lvehx(src, 0);
    result = __vperm(result, result, __lvsl(src, 0));
    return __vsplth(result, 0);
}

/**
  \brief Stores data at dst + offset (16-byte aligned; index is not used).
*/
// 0x82F48460
inline void vec_put_qword(__vector4 data, unsigned int index, void *dst, unsigned int offset)
{
    __stvx(data, dst, offset);
}

/**
  \brief Stores the 64-bit element index of data at dst + offset (8-byte aligned).
*/
// 0x82F48470
inline void vec_put_dword(__vector4 data, unsigned int index, void *dst, unsigned int offset)
{
    // Rotate the element to the word positions stvewx stores at the destination address.
    __vector4 rotated = __vperm(data, data, __lvsl(dst, index * 8 + offset));
    __stvewx(rotated, dst, offset);
    __stvewx(rotated, dst, offset + 4);
}

/**
  \brief Stores the 32-bit element index of data at dst + offset (4-byte aligned).
*/
// 0x82F484B0
inline void vec_put_word(__vector4 data, unsigned int index, void *dst, unsigned int offset)
{
    __stvewx(__vperm(data, data, __lvsl(dst, index * 4 + offset)), dst, offset);
}

/**
  \brief Whether any element of a is greater than the same element of b.
*/
// 0x82F484D0
inline bool vec_any_gt(__vector4 a, __vector4 b)
{
    unsigned int cr;
    __vcmpgtfpR(a, b, &cr);
    return (~cr & 0x20) != 0;   // CR6 bit "all false" clear
}

/**
  \brief Transposes the 4x4 matrix of rows _a.._d into the rows a..d.
*/
// 0x8283F950
inline void vec_transpose(__vector4 _a, __vector4 _b, __vector4 _c, __vector4 _d, __vector4 &a, __vector4 &b, __vector4 &c, __vector4 &d)
{
    __vector4 acHigh = __vmrghw(_a, _c);
    __vector4 bdHigh = __vmrghw(_b, _d);
    __vector4 acLow = __vmrglw(_a, _c);
    __vector4 bdLow = __vmrglw(_b, _d);
    a = __vmrghw(acHigh, bdHigh);
    b = __vmrglw(acHigh, bdHigh);
    c = __vmrghw(acLow, bdLow);
    d = __vmrglw(acLow, bdLow);
}

/**
  \brief Transposes the 4x4 matrix of rows _a.._d into its first three columns a..c.
*/
// 0x82EEABB8
inline void vec_transpose(__vector4 _a, __vector4 _b, __vector4 _c, __vector4 _d, __vector4 &a, __vector4 &b, __vector4 &c)
{
    __vector4 acHigh = __vmrghw(_a, _c);
    __vector4 bdHigh = __vmrghw(_b, _d);
    a = __vmrghw(acHigh, bdHigh);
    b = __vmrglw(acHigh, bdHigh);
    c = __vmrghw(__vmrglw(_a, _c), __vmrglw(_b, _d));
}

/**
  \brief The z elements of _a.._d.
*/
// 0x82F484F0
inline __vector4 vec_extract3(__vector4 _a, __vector4 _b, __vector4 _c, __vector4 _d)
{
    return __vmrglw(__vmrglw(_a, _c), __vmrglw(_b, _d));
}

/**
  \brief Transforms the point v: v.x * xrow + v.y * yrow + v.z * zrow + wrow.
*/
// 0x82F48508
inline __vector4 vec_transform_point(const __vector4 v, const __vector4 xrow, const __vector4 yrow, const __vector4 zrow, const __vector4 wrow)
{
    __vector4 result = __vmaddfp(__vspltw(v, 0), xrow, wrow);
    result = __vmaddfp(__vspltw(v, 1), yrow, result);
    return __vmaddfp(__vspltw(v, 2), zrow, result);
}

/**
  \brief 1 / v: the estimate refined by one Newton-Raphson step.
  \param one  1.0f in each element.
*/
// 0x8283F998
inline __vector4 vec_recip(__vector4 v, __vector4 fpOne)
{
    __vector4 estimate = __vrefp(v);
    return __vmaddfp(estimate, __vnmsubfp(estimate, v, fpOne), estimate);
}

/**
  \brief 1 / sqrt(v): the estimate refined by one Newton-Raphson step.
  \param zero  0 in each element (not used).
  \param one   1.0f in each element.
  \param half  0.5f in each element.
*/
// 0x8283F9B0
inline __vector4 vec_recip_sqrt(__vector4 v, __vector4 zero, __vector4 one, __vector4 half)
{
    __vector4 estimate = __vrsqrtefp(v);
    return __vmaddfp(__vnmsubfp(v, __vmulfp(estimate, estimate), one), __vmulfp(estimate, half), estimate);
}

/**
  \brief sqrt(v), as v / sqrt(v) (0 where v is 0, which the reciprocal would turn into NaN).
*/
// 0x8283F9D0
inline __vector4 vec_sqrt(__vector4 v, __vector4 zero, __vector4 one, __vector4 half)
{
    // The bounds compare against 0 gives 0 only for elements equal to 0.
    __vector4 isZero = __vcmpequw(zero, __vcmpbfp(v, zero));
    return __vsel(__vmulfp(v, vec_recip_sqrt(v, zero, one, half)), zero, isZero);
}

/**
  \brief Packs the eight elements of src0 and src1 (-1 to 1) into eight normalized shorts.
*/
// 0x82EEABF0
inline __vector4 vec_pack_short8n(__vector4 src0, __vector4 src1)
{
    __vector4 shift = __vspltisw(-16);  // vsrw shifts by the low 5 bits: 16
    return __vpkuwum(__vsrw(__vctsxs(src0, 31), shift), __vsrw(__vctsxs(src1, 31), shift));
}

/**
  \brief The first four bytes of src as floats from 0 to 1 (byte / 256, approximately).
*/
// 0x82EEAC18
inline __vector4 internal_unpack_byte16n(__vector4 src)
{
    // Each byte repeated over its word, then read as an unsigned 1.31 fixed-point value.
    __vector4 words = __vmrghb(src, src);
    words = __vmrghh(words, words);
    return __vcfux(__vsrw(words, __vspltisw(1)), 31);
}

/**
  \brief Packs element i of udata0..udata3 into the bit field i of one word per element:
         ((udata + offsets) * scales) as an integer, masked and shifted (the constants of
         vec_pack_fp_compute_constants, one field per element).
*/
// 0x82F48530
inline __vector4 vec_pack_fp_s32(__vector4 udata0, __vector4 udata1, __vector4 udata2, __vector4 udata3, __vector4 shifts, __vector4 masks, __vector4 scales, __vector4 offsets)
{
    __vector4 field0 = __vslw(__vand(__vctsxs(__vmulfp(__vaddfp(udata0, __vspltw(offsets, 0)), __vspltw(scales, 0)), 0), __vspltw(masks, 0)), __vspltw(shifts, 0));
    __vector4 field1 = __vslw(__vand(__vctsxs(__vmulfp(__vaddfp(udata1, __vspltw(offsets, 1)), __vspltw(scales, 1)), 0), __vspltw(masks, 1)), __vspltw(shifts, 1));
    __vector4 field2 = __vslw(__vand(__vctsxs(__vmulfp(__vaddfp(udata2, __vspltw(offsets, 2)), __vspltw(scales, 2)), 0), __vspltw(masks, 2)), __vspltw(shifts, 2));
    __vector4 field3 = __vslw(__vand(__vctsxs(__vmulfp(__vaddfp(udata3, __vspltw(offsets, 3)), __vspltw(scales, 3)), 0), __vspltw(masks, 3)), __vspltw(shifts, 3));
    return __vor(__vor(field0, field1), __vor(field2, field3));
}

/**
  \brief vec_pack_fp_s32 for three fields.
*/
// 0x82EEAC38
inline __vector4 vec_pack_fp_s32(__vector4 udata0, __vector4 udata1, __vector4 udata2, __vector4 shifts, __vector4 masks, __vector4 scales, __vector4 offsets)
{
    __vector4 field0 = __vslw(__vand(__vctsxs(__vmulfp(__vaddfp(udata0, __vspltw(offsets, 0)), __vspltw(scales, 0)), 0), __vspltw(masks, 0)), __vspltw(shifts, 0));
    __vector4 field1 = __vslw(__vand(__vctsxs(__vmulfp(__vaddfp(udata1, __vspltw(offsets, 1)), __vspltw(scales, 1)), 0), __vspltw(masks, 1)), __vspltw(shifts, 1));
    __vector4 field2 = __vslw(__vand(__vctsxs(__vmulfp(__vaddfp(udata2, __vspltw(offsets, 2)), __vspltw(scales, 2)), 0), __vspltw(masks, 2)), __vspltw(shifts, 2));
    return __vor(__vor(field0, field1), field2);
}

/**
  \brief Unpacks three bit fields of each word of pdata into udata0..udata2: the field is moved to
         the top (shifts), masked, shifted down with its sign (rshifts) and converted to float,
         times scales plus offsets (the constants of vec_unpack_fp_compute_constants).
*/
// 0x82EEACD0
inline void vec_unpack_fp_s32(__vector4 pdata, __vector4 &udata0, __vector4 &udata1, __vector4 &udata2, __vector4 shifts, __vector4 rshifts, __vector4 masks, __vector4 scales, __vector4 offsets)
{
    udata0 = __vmaddfp(__vcfsx(__vsraw(__vand(__vslw(pdata, __vspltw(shifts, 0)), __vspltw(masks, 0)), __vspltw(rshifts, 0)), 0), __vspltw(scales, 0), __vspltw(offsets, 0));
    udata1 = __vmaddfp(__vcfsx(__vsraw(__vand(__vslw(pdata, __vspltw(shifts, 1)), __vspltw(masks, 1)), __vspltw(rshifts, 1)), 0), __vspltw(scales, 1), __vspltw(offsets, 1));
    udata2 = __vmaddfp(__vcfsx(__vsraw(__vand(__vslw(pdata, __vspltw(shifts, 2)), __vspltw(masks, 2)), __vspltw(rshifts, 2)), 0), __vspltw(scales, 2), __vspltw(offsets, 2));
}

/**
  \brief The packing constants of signed normalized bit fields: each element of _shifts is a
         field's position, of _bits its width, of _offsets the value added before scaling.
         The scale maps 1.0 to the largest positive value of the field (2^(bits-1) - 1; 0 for
         an empty field).
*/
// 0x82EEAD80
inline void vec_pack_fp_compute_constants(__vector4 _shifts, __vector4 _bits, __vector4 _offsets, __vector4 &shifts, __vector4 &masks, __vector4 &scales, __vector4 &offsets)
{
    __vector4 one = __vspltisw(1);
    __vector4 zero = __vspltisw(0);
    shifts = _shifts;
    __vector4 allBits = __vslw(__vspltisw(-1), _bits);
    masks = __vnor(allBits, allBits);
    scales = __vsel(__vcfux(__vsubuwm(__vslw(one, __vsubuwm(_bits, one)), one), 0), zero, __vcmpequw(zero, _bits));
    offsets = _offsets;
}

/**
  \brief The unpacking constants of the fields of vec_pack_fp_compute_constants: shifts moves a
         field to the top of the word, rshifts back down (with its sign), masks keeps its bits;
         scales is 1 / (2^(bits-1) - 1) (0 for an empty field) and offsets is -_offsets.
*/
// 0x82EEADD8
inline void vec_unpack_fp_compute_constants(__vector4 _shifts, __vector4 _bits, __vector4 _offsets, __vector4 &shifts, __vector4 &rshifts, __vector4 &masks, __vector4 &scales, __vector4 &offsets)
{
    __vector4 one = __vspltisw(1);
    __vector4 minusOne = __vspltisw(-1);
    __vector4 zero = __vspltisw(0);
    __vector4 wordBits = __vslw(__vspltisw(8), __vspltisw(2));   // 32 (vspltisw goes up to 15)
    shifts = __vsubuwm(wordBits, __vadduwm(_shifts, _bits));
    rshifts = __vsubuwm(wordBits, _bits);
    masks = __vslw(minusOne, rshifts);
    scales = __vcfux(__vsubuwm(__vslw(one, __vsubuwm(_bits, one)), one), 0);
    __vector4 noScale = __vor(__vcmpeqfp(zero, scales), __vcmpequw(zero, _bits));
    scales = vec_recip(scales, __vcfsx(one, 0));
    scales = __vsel(scales, zero, noScale);
    offsets = __vmulfp(_offsets, __vcfsx(minusOne, 0));
}

/**
  \brief The fields of the 11:11:10 normalized format: x in bits 0-10, y in 11-21, z in 22-31.
*/
// 0x82EEAE80
inline void vec_fp_constants_norm_11_11_10(__vector4 &shifts, __vector4 &bits, __vector4 &offsets)
{
    __declspec(align(16)) static const struct
    {
        unsigned int shifts[4];
        unsigned int bits[4];
#if defined(EA_PLATFORM_XENON)
    } kConstants = { { 0, 11, 22, 0 }, { 11, 11, 10, 0 } };
#else
    // PC: the packed normal format is DEC3N (10:10:10, w = 0; sk8 render/dec3n_pc.h): the same
    // pack / unpack code with these fields reads and writes it (skinning, cloth, morph streams).
    } kConstants = { { 0, 10, 20, 0 }, { 10, 10, 10, 0 } };
#endif
    shifts = *(const __vector4 *)kConstants.shifts;
    bits = *(const __vector4 *)kConstants.bits;
    offsets = __vspltisw(0);
}

/**
  \brief The packing constants of the 11:11:10 normalized format.
*/
// 0x82EEAEB8
inline void vec_pack_fp_constants_norm_11_11_10(__vector4 &shifts, __vector4 &masks, __vector4 &scales, __vector4 &offsets)
{
    __vector4 fieldShifts;
    __vector4 fieldBits;
    __vector4 fieldOffsets;
    vec_fp_constants_norm_11_11_10(fieldShifts, fieldBits, fieldOffsets);
    vec_pack_fp_compute_constants(fieldShifts, fieldBits, fieldOffsets, shifts, masks, scales, offsets);
}

/**
  \brief The unpacking constants of the 11:11:10 normalized format.
*/
// 0x82EEAF28
inline void vec_unpack_fp_constants_norm_11_11_10(__vector4 &shifts, __vector4 &rshifts, __vector4 &masks, __vector4 &scales, __vector4 &offsets)
{
    __vector4 fieldShifts;
    __vector4 fieldBits;
    __vector4 fieldOffsets;
    vec_fp_constants_norm_11_11_10(fieldShifts, fieldBits, fieldOffsets);
    vec_unpack_fp_compute_constants(fieldShifts, fieldBits, fieldOffsets, shifts, rshifts, masks, scales, offsets);
}

#endif // ANIMCMD_VECTORUTILITIES_XENON_H
