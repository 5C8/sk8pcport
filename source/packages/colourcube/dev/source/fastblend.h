// (c) Electronic Arts. All Rights Reserved.

/// \file
/// VMX kernels of colourcube::Blender: copy or blend colour cube pixels 16 at a time.

#ifndef SOURCE_FASTBLEND_H
#define SOURCE_FASTBLEND_H

#if defined _MSC_VER
    #pragma once
#endif

// PC: sources are loaded in memory byte order (sk8_vmx_bytes); the results are stored as raw word
// images, so each destination pixel is the little-endian uint32 0xAARRGGBB, the PC A8R8G8B8 texture
// layout (B, G, R, A bytes; docs/design_render_pc.md 2.2), as the console stored A, R, G, B.
// Source cubes hold 24-bit pixels (three colour bytes), 16 of them in three vectors (48 bytes); the
// destination holds 32-bit pixels (the alpha byte, then the three colour bytes), 16 of them in four
// vectors (64 bytes).
// The tables below are the constant vectors the kernels load with __lvx (16-byte aligned: lvx ignores
// the low four address bits), mostly __vperm byte selectors: an index 0x00-0x0f picks a byte of the
// first operand, 0x10-0x1f one of the second.

/// All zero bytes: the upper bytes of the words VMXUnpack makes.
__declspec(align(16)) static const unsigned char g_zeroRegister[16] = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };

/// All 0xff bytes: the opaque alpha bytes.
__declspec(align(16)) static const unsigned char g_0xffRegister[16] = { 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff };

#if defined(EA_PLATFORM_XENON)
/// VMXUnpack: bytes 0-3, 4-7, 8-11 and 12-15 of the second operand into the low bytes of four
/// words, the upper bytes from g_zeroRegister.
__declspec(align(16)) static const unsigned char g_permuteUnpack0[16] = { 0x00, 0x00, 0x00, 0x10, 0x00, 0x00, 0x00, 0x11, 0x00, 0x00, 0x00, 0x12, 0x00, 0x00, 0x00, 0x13 };
__declspec(align(16)) static const unsigned char g_permuteUnpack1[16] = { 0x00, 0x00, 0x00, 0x14, 0x00, 0x00, 0x00, 0x15, 0x00, 0x00, 0x00, 0x16, 0x00, 0x00, 0x00, 0x17 };
__declspec(align(16)) static const unsigned char g_permuteUnpack2[16] = { 0x00, 0x00, 0x00, 0x18, 0x00, 0x00, 0x00, 0x19, 0x00, 0x00, 0x00, 0x1a, 0x00, 0x00, 0x00, 0x1b };
__declspec(align(16)) static const unsigned char g_permuteUnpack3[16] = { 0x00, 0x00, 0x00, 0x1c, 0x00, 0x00, 0x00, 0x1d, 0x00, 0x00, 0x00, 0x1e, 0x00, 0x00, 0x00, 0x1f };

/// VMXPack: the low bytes of the words of three channel vectors into four 32-bit pixels, one
/// vector per step; the bytes not replaced (the alpha bytes) come from g_0xffRegister.
__declspec(align(16)) static const unsigned char g_permutePack0[16] = { 0x00, 0x13, 0x17, 0x1b, 0x04, 0x1f, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f };
__declspec(align(16)) static const unsigned char g_permutePack1[16] = { 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x13, 0x17, 0x08, 0x1b, 0x1f, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f };
__declspec(align(16)) static const unsigned char g_permutePack2[16] = { 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x13, 0x0c, 0x17, 0x1b, 0x1f };

/// VMXCopy: pixels 0-3, 4-7, 8-11 and 12-15 of three source vectors into 32-bit pixels. The
/// alpha selectors (0x00, 0x07, 0x0a, 0x0f) pick from the first operand: g_0xffRegister for
/// pixels 0-3 and 12-15, but the previous source vector for pixels 4-11.
__declspec(align(16)) static const unsigned char g_permuteConvert0[16] = { 0x00, 0x10, 0x11, 0x12, 0x07, 0x13, 0x14, 0x15, 0x0a, 0x16, 0x17, 0x18, 0x0f, 0x19, 0x1a, 0x1b };
__declspec(align(16)) static const unsigned char g_permuteConvert1[16] = { 0x00, 0x0c, 0x0d, 0x0e, 0x07, 0x0f, 0x10, 0x11, 0x0a, 0x12, 0x13, 0x14, 0x0f, 0x15, 0x16, 0x17 };
__declspec(align(16)) static const unsigned char g_permuteConvert2[16] = { 0x00, 0x08, 0x09, 0x0a, 0x07, 0x0b, 0x0c, 0x0d, 0x0a, 0x0e, 0x0f, 0x10, 0x0f, 0x11, 0x12, 0x13 };
__declspec(align(16)) static const unsigned char g_permuteConvert3[16] = { 0x00, 0x14, 0x15, 0x16, 0x07, 0x17, 0x18, 0x19, 0x0a, 0x1a, 0x1b, 0x1c, 0x0f, 0x1d, 0x1e, 0x1f };
#else
// PC: __lvx of these tables is a raw memory image (logical vector byte j = array[j ^ 3]);
// SK8_VMX_BYTES_INIT stores each word reversed so the kernels see the console selectors.
#include <vectorintrinsics.h> // SK8_VMX_BYTES_INIT (included at file scope again below)
// g_zeroRegister and g_0xffRegister are uniform and need no change.
/// VMXUnpack: bytes 0-3, 4-7, 8-11 and 12-15 of the second operand into the low bytes of four
/// words, the upper bytes from g_zeroRegister.
__declspec(align(16)) static const unsigned char g_permuteUnpack0[16] = { SK8_VMX_BYTES_INIT(0x00, 0x00, 0x00, 0x10, 0x00, 0x00, 0x00, 0x11, 0x00, 0x00, 0x00, 0x12, 0x00, 0x00, 0x00, 0x13) };
__declspec(align(16)) static const unsigned char g_permuteUnpack1[16] = { SK8_VMX_BYTES_INIT(0x00, 0x00, 0x00, 0x14, 0x00, 0x00, 0x00, 0x15, 0x00, 0x00, 0x00, 0x16, 0x00, 0x00, 0x00, 0x17) };
__declspec(align(16)) static const unsigned char g_permuteUnpack2[16] = { SK8_VMX_BYTES_INIT(0x00, 0x00, 0x00, 0x18, 0x00, 0x00, 0x00, 0x19, 0x00, 0x00, 0x00, 0x1a, 0x00, 0x00, 0x00, 0x1b) };
__declspec(align(16)) static const unsigned char g_permuteUnpack3[16] = { SK8_VMX_BYTES_INIT(0x00, 0x00, 0x00, 0x1c, 0x00, 0x00, 0x00, 0x1d, 0x00, 0x00, 0x00, 0x1e, 0x00, 0x00, 0x00, 0x1f) };

/// VMXPack: the low bytes of the words of three channel vectors into four 32-bit pixels, one
/// vector per step; the bytes not replaced (the alpha bytes) come from g_0xffRegister.
__declspec(align(16)) static const unsigned char g_permutePack0[16] = { SK8_VMX_BYTES_INIT(0x00, 0x13, 0x17, 0x1b, 0x04, 0x1f, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f) };
__declspec(align(16)) static const unsigned char g_permutePack1[16] = { SK8_VMX_BYTES_INIT(0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x13, 0x17, 0x08, 0x1b, 0x1f, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f) };
__declspec(align(16)) static const unsigned char g_permutePack2[16] = { SK8_VMX_BYTES_INIT(0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x13, 0x0c, 0x17, 0x1b, 0x1f) };

/// VMXCopy: pixels 0-3, 4-7, 8-11 and 12-15 of three source vectors into 32-bit pixels. The
/// alpha selectors (0x00, 0x07, 0x0a, 0x0f) pick from the first operand: g_0xffRegister for
/// pixels 0-3 and 12-15, but the previous source vector for pixels 4-11.
__declspec(align(16)) static const unsigned char g_permuteConvert0[16] = { SK8_VMX_BYTES_INIT(0x00, 0x10, 0x11, 0x12, 0x07, 0x13, 0x14, 0x15, 0x0a, 0x16, 0x17, 0x18, 0x0f, 0x19, 0x1a, 0x1b) };
__declspec(align(16)) static const unsigned char g_permuteConvert1[16] = { SK8_VMX_BYTES_INIT(0x00, 0x0c, 0x0d, 0x0e, 0x07, 0x0f, 0x10, 0x11, 0x0a, 0x12, 0x13, 0x14, 0x0f, 0x15, 0x16, 0x17) };
__declspec(align(16)) static const unsigned char g_permuteConvert2[16] = { SK8_VMX_BYTES_INIT(0x00, 0x08, 0x09, 0x0a, 0x07, 0x0b, 0x0c, 0x0d, 0x0a, 0x0e, 0x0f, 0x10, 0x0f, 0x11, 0x12, 0x13) };
__declspec(align(16)) static const unsigned char g_permuteConvert3[16] = { SK8_VMX_BYTES_INIT(0x00, 0x14, 0x15, 0x16, 0x07, 0x17, 0x18, 0x19, 0x0a, 0x1a, 0x1b, 0x1c, 0x0f, 0x1d, 0x1e, 0x1f) };
#endif

// Off the console vectorintrinsics.h is the VMX compat layer, which includes C and C++ library
// headers: those cannot be opened inside a namespace, so it comes in here, at file scope, and the
// include in the namespace below finds it already done (the vector type is then ::__vector4).
#if !defined(EA_PLATFORM_XENON)
    #include <vectorintrinsics.h>
#endif

namespace colourcube {

// Included inside the namespace, so in this unit the vector type is colourcube::__vector4, as the
// binary's symbols name it. This only works while blend.cpp includes no other XDK header that
// brings in vectorintrinsics.h first (xtl.h): the PDB lists none for blend.cpp besides CRT headers.
#include <vectorintrinsics.h>

/**
  \brief Unpacks 16 bytes into four vectors of four floats; each byte b becomes b / 256.
  \param src   The 16 bytes.
  \param out0  Receives bytes 0-3.
  \param out1  Receives bytes 4-7.
  \param out2  Receives bytes 8-11.
  \param out3  Receives bytes 12-15.
*/
// 0x834A29E8
inline void VMXUnpack(__vector4 &src, __vector4 &out0, __vector4 &out1, __vector4 &out2, __vector4 &out3)
{
    // Zero-extend the bytes to words...
#if defined(EA_PLATFORM_XENON)
    out0 = __vperm(__lvx(g_zeroRegister, 0), src, __lvx(g_permuteUnpack0, 0));
    out1 = __vperm(__lvx(g_zeroRegister, 0), src, __lvx(g_permuteUnpack1, 0));
    out2 = __vperm(__lvx(g_zeroRegister, 0), src, __lvx(g_permuteUnpack2, 0));
    out3 = __vperm(__lvx(g_zeroRegister, 0), src, __lvx(g_permuteUnpack3, 0));
#else
    // PC: src is the raw image of 16 .rgb file bytes; sk8_vmx_bytes gives the byte order of memory.
    const __vector4 bytes = sk8_vmx_bytes(src);
    out0 = __vperm(__lvx(g_zeroRegister, 0), bytes, __lvx(g_permuteUnpack0, 0));
    out1 = __vperm(__lvx(g_zeroRegister, 0), bytes, __lvx(g_permuteUnpack1, 0));
    out2 = __vperm(__lvx(g_zeroRegister, 0), bytes, __lvx(g_permuteUnpack2, 0));
    out3 = __vperm(__lvx(g_zeroRegister, 0), bytes, __lvx(g_permuteUnpack3, 0));
#endif

    // ...and convert them to floats as unsigned fixed point with 8 fraction bits.
    out0 = __vcfux(out0, 8);
    out1 = __vcfux(out1, 8);
    out2 = __vcfux(out2, 8);
    out3 = __vcfux(out3, 8);
}

/**
  \brief Packs twelve colour channels (three vectors of floats, as VMXUnpack makes them) into four
         32-bit pixels with opaque alpha.
  \param s0  Channels 0-3; converted in place to fixed point.
  \param s1  Channels 4-7; converted in place to fixed point.
  \param s2  Channels 8-11; converted in place to fixed point.
  \return    The four pixels.
*/
// 0x834A2A88
inline __vector4 VMXPack(__vector4 &s0, __vector4 &s1, __vector4 &s2)
{
    // Back to unsigned fixed point with 8 fraction bits. The conversion saturates to 32 bits only:
    // a value of 1.0 or more does not clamp to 0xff, the pixel keeps the word's low byte.
    s0 = __vctuxs(s0, 8);
    s1 = __vctuxs(s1, 8);
    s2 = __vctuxs(s2, 8);

    __vector4 result = __vperm(__lvx(g_0xffRegister, 0), s0, __lvx(g_permutePack0, 0));
    result = __vperm(result, s1, __lvx(g_permutePack1, 0));
    result = __vperm(result, s2, __lvx(g_permutePack2, 0));
    return result;
}

/**
  \brief Copies 16 pixels from a source cube to the destination, adding the alpha bytes.
  \param dst  Receives the 16 pixels (four vectors).
  \param src  The 16 source pixels (three vectors).
*/
// 0x834A2AE8
inline void VMXCopy(__vector4 *dst, __vector4 *src)
{
#if defined(EA_PLATFORM_XENON)
    __vector4 in0 = src[0];
    __vector4 in1 = src[1];
    __vector4 in2 = src[2];
#else
    // PC: the source is .rgb file bytes (memory order), see VMXUnpack.
    __vector4 in0 = sk8_vmx_bytes(src[0]);
    __vector4 in1 = sk8_vmx_bytes(src[1]);
    __vector4 in2 = sk8_vmx_bytes(src[2]);
#endif

    __vector4 out0 = __vperm(__lvx(g_0xffRegister, 0), in0, __lvx(g_permuteConvert0, 0));
    __vector4 out1 = __vperm(in0, in1, __lvx(g_permuteConvert1, 0));
    __vector4 out2 = __vperm(in1, in2, __lvx(g_permuteConvert2, 0));
    __vector4 out3 = __vperm(__lvx(g_0xffRegister, 0), in2, __lvx(g_permuteConvert3, 0));

    dst[0] = out0;
    dst[1] = out1;
    dst[2] = out2;
    dst[3] = out3;
}

/**
  \brief Blends 16 pixels of two source cubes: dst = src0 * factor0 + src1 * factor1.
  \param dst      Receives the 16 blended pixels (four vectors).
  \param src0     16 pixels of the first source (three vectors).
  \param src1     16 pixels of the second source (three vectors).
  \param factor0  Weight of src0 in all four lanes.
  \param factor1  Weight of src1 in all four lanes.
*/
// 0x834A2B50
inline void VMXBlend2(__vector4 *dst, __vector4 *src0, __vector4 *src1, __vector4 &factor0, __vector4 &factor1)
{
    // The 16 pixels of each source: three vectors of colour bytes...
    __vector4 inA0 = src0[0], inA1 = src0[1], inA2 = src0[2];
    __vector4 inB0 = src1[0], inB1 = src1[1], inB2 = src1[2];

    // ...as twelve vectors of four channels each (the 48 bytes in order).
    __vector4 a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11;
    __vector4 b0, b1, b2, b3, b4, b5, b6, b7, b8, b9, b10, b11;

    VMXUnpack(inA0, a0, a1, a2, a3);
    VMXUnpack(inA1, a4, a5, a6, a7);
    VMXUnpack(inA2, a8, a9, a10, a11);
    VMXUnpack(inB0, b0, b1, b2, b3);
    VMXUnpack(inB1, b4, b5, b6, b7);
    VMXUnpack(inB2, b8, b9, b10, b11);

    // The weighted sum, accumulated in order: ((a * factor0 + b * factor1) + c * factor2) ...
    a0 = __vmaddfp(b0, factor1, __vmulfp(a0, factor0));
    a1 = __vmaddfp(b1, factor1, __vmulfp(a1, factor0));
    a2 = __vmaddfp(b2, factor1, __vmulfp(a2, factor0));
    a3 = __vmaddfp(b3, factor1, __vmulfp(a3, factor0));
    a4 = __vmaddfp(b4, factor1, __vmulfp(a4, factor0));
    a5 = __vmaddfp(b5, factor1, __vmulfp(a5, factor0));
    a6 = __vmaddfp(b6, factor1, __vmulfp(a6, factor0));
    a7 = __vmaddfp(b7, factor1, __vmulfp(a7, factor0));
    a8 = __vmaddfp(b8, factor1, __vmulfp(a8, factor0));
    a9 = __vmaddfp(b9, factor1, __vmulfp(a9, factor0));
    a10 = __vmaddfp(b10, factor1, __vmulfp(a10, factor0));
    a11 = __vmaddfp(b11, factor1, __vmulfp(a11, factor0));

    // Every three vectors of channels make one vector of four pixels.
    __vector4 result0 = VMXPack(a0, a1, a2);
    __vector4 result1 = VMXPack(a3, a4, a5);
    __vector4 result2 = VMXPack(a6, a7, a8);
    __vector4 result3 = VMXPack(a9, a10, a11);
    dst[0] = result0;
    dst[1] = result1;
    dst[2] = result2;
    dst[3] = result3;
}

/**
  \brief Blends 16 pixels of three source cubes: dst = src0 * factor0 + src1 * factor1 + src2 * factor2.
  \param dst      Receives the 16 blended pixels (four vectors).
  \param src0     16 pixels of the first source (three vectors).
  \param src1     16 pixels of the second source (three vectors).
  \param src2     16 pixels of the third source (three vectors).
  \param factor0  Weight of src0 in all four lanes.
  \param factor1  Weight of src1 in all four lanes.
  \param factor2  Weight of src2 in all four lanes.
*/
// 0x834A2D60
inline void VMXBlend3(__vector4 *dst, __vector4 *src0, __vector4 *src1, __vector4 *src2, __vector4 &factor0, __vector4 &factor1, __vector4 &factor2)
{
    // The 16 pixels of each source: three vectors of colour bytes...
    __vector4 inA0 = src0[0], inA1 = src0[1], inA2 = src0[2];
    __vector4 inB0 = src1[0], inB1 = src1[1], inB2 = src1[2];
    __vector4 inC0 = src2[0], inC1 = src2[1], inC2 = src2[2];

    // ...as twelve vectors of four channels each (the 48 bytes in order).
    __vector4 a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11;
    __vector4 b0, b1, b2, b3, b4, b5, b6, b7, b8, b9, b10, b11;
    __vector4 c0, c1, c2, c3, c4, c5, c6, c7, c8, c9, c10, c11;

    VMXUnpack(inA0, a0, a1, a2, a3);
    VMXUnpack(inA1, a4, a5, a6, a7);
    VMXUnpack(inA2, a8, a9, a10, a11);
    VMXUnpack(inB0, b0, b1, b2, b3);
    VMXUnpack(inB1, b4, b5, b6, b7);
    VMXUnpack(inB2, b8, b9, b10, b11);
    VMXUnpack(inC0, c0, c1, c2, c3);
    VMXUnpack(inC1, c4, c5, c6, c7);
    VMXUnpack(inC2, c8, c9, c10, c11);

    // The weighted sum, accumulated in order: ((a * factor0 + b * factor1) + c * factor2) ...
    a0 = __vmaddfp(c0, factor2, __vmaddfp(b0, factor1, __vmulfp(a0, factor0)));
    a1 = __vmaddfp(c1, factor2, __vmaddfp(b1, factor1, __vmulfp(a1, factor0)));
    a2 = __vmaddfp(c2, factor2, __vmaddfp(b2, factor1, __vmulfp(a2, factor0)));
    a3 = __vmaddfp(c3, factor2, __vmaddfp(b3, factor1, __vmulfp(a3, factor0)));
    a4 = __vmaddfp(c4, factor2, __vmaddfp(b4, factor1, __vmulfp(a4, factor0)));
    a5 = __vmaddfp(c5, factor2, __vmaddfp(b5, factor1, __vmulfp(a5, factor0)));
    a6 = __vmaddfp(c6, factor2, __vmaddfp(b6, factor1, __vmulfp(a6, factor0)));
    a7 = __vmaddfp(c7, factor2, __vmaddfp(b7, factor1, __vmulfp(a7, factor0)));
    a8 = __vmaddfp(c8, factor2, __vmaddfp(b8, factor1, __vmulfp(a8, factor0)));
    a9 = __vmaddfp(c9, factor2, __vmaddfp(b9, factor1, __vmulfp(a9, factor0)));
    a10 = __vmaddfp(c10, factor2, __vmaddfp(b10, factor1, __vmulfp(a10, factor0)));
    a11 = __vmaddfp(c11, factor2, __vmaddfp(b11, factor1, __vmulfp(a11, factor0)));

    // Every three vectors of channels make one vector of four pixels.
    __vector4 result0 = VMXPack(a0, a1, a2);
    __vector4 result1 = VMXPack(a3, a4, a5);
    __vector4 result2 = VMXPack(a6, a7, a8);
    __vector4 result3 = VMXPack(a9, a10, a11);
    dst[0] = result0;
    dst[1] = result1;
    dst[2] = result2;
    dst[3] = result3;
}

/**
  \brief Blends 16 pixels of four source cubes: dst = src0 * factor0 + src1 * factor1 + src2 * factor2 + src3 * factor3.
  \param dst      Receives the 16 blended pixels (four vectors).
  \param src0     16 pixels of the first source (three vectors).
  \param src1     16 pixels of the second source (three vectors).
  \param src2     16 pixels of the third source (three vectors).
  \param src3     16 pixels of the fourth source (three vectors).
  \param factor0  Weight of src0 in all four lanes.
  \param factor1  Weight of src1 in all four lanes.
  \param factor2  Weight of src2 in all four lanes.
  \param factor3  Weight of src3 in all four lanes.
*/
// 0x834A3080
inline void VMXBlend4(__vector4 *dst, __vector4 *src0, __vector4 *src1, __vector4 *src2, __vector4 *src3, __vector4 &factor0, __vector4 &factor1, __vector4 &factor2, __vector4 &factor3)
{
    // The 16 pixels of each source: three vectors of colour bytes...
    __vector4 inA0 = src0[0], inA1 = src0[1], inA2 = src0[2];
    __vector4 inB0 = src1[0], inB1 = src1[1], inB2 = src1[2];
    __vector4 inC0 = src2[0], inC1 = src2[1], inC2 = src2[2];
    __vector4 inD0 = src3[0], inD1 = src3[1], inD2 = src3[2];

    // ...as twelve vectors of four channels each (the 48 bytes in order).
    __vector4 a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11;
    __vector4 b0, b1, b2, b3, b4, b5, b6, b7, b8, b9, b10, b11;
    __vector4 c0, c1, c2, c3, c4, c5, c6, c7, c8, c9, c10, c11;
    __vector4 d0, d1, d2, d3, d4, d5, d6, d7, d8, d9, d10, d11;

    VMXUnpack(inA0, a0, a1, a2, a3);
    VMXUnpack(inA1, a4, a5, a6, a7);
    VMXUnpack(inA2, a8, a9, a10, a11);
    VMXUnpack(inB0, b0, b1, b2, b3);
    VMXUnpack(inB1, b4, b5, b6, b7);
    VMXUnpack(inB2, b8, b9, b10, b11);
    VMXUnpack(inC0, c0, c1, c2, c3);
    VMXUnpack(inC1, c4, c5, c6, c7);
    VMXUnpack(inC2, c8, c9, c10, c11);
    VMXUnpack(inD0, d0, d1, d2, d3);
    VMXUnpack(inD1, d4, d5, d6, d7);
    VMXUnpack(inD2, d8, d9, d10, d11);

    // The weighted sum, accumulated in order: ((a * factor0 + b * factor1) + c * factor2) ...
    a0 = __vmaddfp(d0, factor3, __vmaddfp(c0, factor2, __vmaddfp(b0, factor1, __vmulfp(a0, factor0))));
    a1 = __vmaddfp(d1, factor3, __vmaddfp(c1, factor2, __vmaddfp(b1, factor1, __vmulfp(a1, factor0))));
    a2 = __vmaddfp(d2, factor3, __vmaddfp(c2, factor2, __vmaddfp(b2, factor1, __vmulfp(a2, factor0))));
    a3 = __vmaddfp(d3, factor3, __vmaddfp(c3, factor2, __vmaddfp(b3, factor1, __vmulfp(a3, factor0))));
    a4 = __vmaddfp(d4, factor3, __vmaddfp(c4, factor2, __vmaddfp(b4, factor1, __vmulfp(a4, factor0))));
    a5 = __vmaddfp(d5, factor3, __vmaddfp(c5, factor2, __vmaddfp(b5, factor1, __vmulfp(a5, factor0))));
    a6 = __vmaddfp(d6, factor3, __vmaddfp(c6, factor2, __vmaddfp(b6, factor1, __vmulfp(a6, factor0))));
    a7 = __vmaddfp(d7, factor3, __vmaddfp(c7, factor2, __vmaddfp(b7, factor1, __vmulfp(a7, factor0))));
    a8 = __vmaddfp(d8, factor3, __vmaddfp(c8, factor2, __vmaddfp(b8, factor1, __vmulfp(a8, factor0))));
    a9 = __vmaddfp(d9, factor3, __vmaddfp(c9, factor2, __vmaddfp(b9, factor1, __vmulfp(a9, factor0))));
    a10 = __vmaddfp(d10, factor3, __vmaddfp(c10, factor2, __vmaddfp(b10, factor1, __vmulfp(a10, factor0))));
    a11 = __vmaddfp(d11, factor3, __vmaddfp(c11, factor2, __vmaddfp(b11, factor1, __vmulfp(a11, factor0))));

    // Every three vectors of channels make one vector of four pixels.
    __vector4 result0 = VMXPack(a0, a1, a2);
    __vector4 result1 = VMXPack(a3, a4, a5);
    __vector4 result2 = VMXPack(a6, a7, a8);
    __vector4 result3 = VMXPack(a9, a10, a11);
    dst[0] = result0;
    dst[1] = result1;
    dst[2] = result2;
    dst[3] = result3;
}

/**
  \brief Blends 16 pixels of five source cubes: dst = src0 * factor0 + src1 * factor1 + src2 * factor2 + src3 * factor3 + src4 * factor4.
  \param dst      Receives the 16 blended pixels (four vectors).
  \param src0     16 pixels of the first source (three vectors).
  \param src1     16 pixels of the second source (three vectors).
  \param src2     16 pixels of the third source (three vectors).
  \param src3     16 pixels of the fourth source (three vectors).
  \param src4     16 pixels of the fifth source (three vectors).
  \param factor0  Weight of src0 in all four lanes.
  \param factor1  Weight of src1 in all four lanes.
  \param factor2  Weight of src2 in all four lanes.
  \param factor3  Weight of src3 in all four lanes.
  \param factor4  Weight of src4 in all four lanes.
*/
// 0x834A3478
inline void VMXBlend5(__vector4 *dst, __vector4 *src0, __vector4 *src1, __vector4 *src2, __vector4 *src3, __vector4 *src4, __vector4 &factor0, __vector4 &factor1, __vector4 &factor2, __vector4 &factor3, __vector4 &factor4)
{
    // The 16 pixels of each source: three vectors of colour bytes...
    __vector4 inA0 = src0[0], inA1 = src0[1], inA2 = src0[2];
    __vector4 inB0 = src1[0], inB1 = src1[1], inB2 = src1[2];
    __vector4 inC0 = src2[0], inC1 = src2[1], inC2 = src2[2];
    __vector4 inD0 = src3[0], inD1 = src3[1], inD2 = src3[2];
    __vector4 inE0 = src4[0], inE1 = src4[1], inE2 = src4[2];

    // ...as twelve vectors of four channels each (the 48 bytes in order).
    __vector4 a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11;
    __vector4 b0, b1, b2, b3, b4, b5, b6, b7, b8, b9, b10, b11;
    __vector4 c0, c1, c2, c3, c4, c5, c6, c7, c8, c9, c10, c11;
    __vector4 d0, d1, d2, d3, d4, d5, d6, d7, d8, d9, d10, d11;
    __vector4 e0, e1, e2, e3, e4, e5, e6, e7, e8, e9, e10, e11;

    VMXUnpack(inA0, a0, a1, a2, a3);
    VMXUnpack(inA1, a4, a5, a6, a7);
    VMXUnpack(inA2, a8, a9, a10, a11);
    VMXUnpack(inB0, b0, b1, b2, b3);
    VMXUnpack(inB1, b4, b5, b6, b7);
    VMXUnpack(inB2, b8, b9, b10, b11);
    VMXUnpack(inC0, c0, c1, c2, c3);
    VMXUnpack(inC1, c4, c5, c6, c7);
    VMXUnpack(inC2, c8, c9, c10, c11);
    VMXUnpack(inD0, d0, d1, d2, d3);
    VMXUnpack(inD1, d4, d5, d6, d7);
    VMXUnpack(inD2, d8, d9, d10, d11);
    VMXUnpack(inE0, e0, e1, e2, e3);
    VMXUnpack(inE1, e4, e5, e6, e7);
    VMXUnpack(inE2, e8, e9, e10, e11);

    // The weighted sum, accumulated in order: ((a * factor0 + b * factor1) + c * factor2) ...
    a0 = __vmaddfp(e0, factor4, __vmaddfp(d0, factor3, __vmaddfp(c0, factor2, __vmaddfp(b0, factor1, __vmulfp(a0, factor0)))));
    a1 = __vmaddfp(e1, factor4, __vmaddfp(d1, factor3, __vmaddfp(c1, factor2, __vmaddfp(b1, factor1, __vmulfp(a1, factor0)))));
    a2 = __vmaddfp(e2, factor4, __vmaddfp(d2, factor3, __vmaddfp(c2, factor2, __vmaddfp(b2, factor1, __vmulfp(a2, factor0)))));
    a3 = __vmaddfp(e3, factor4, __vmaddfp(d3, factor3, __vmaddfp(c3, factor2, __vmaddfp(b3, factor1, __vmulfp(a3, factor0)))));
    a4 = __vmaddfp(e4, factor4, __vmaddfp(d4, factor3, __vmaddfp(c4, factor2, __vmaddfp(b4, factor1, __vmulfp(a4, factor0)))));
    a5 = __vmaddfp(e5, factor4, __vmaddfp(d5, factor3, __vmaddfp(c5, factor2, __vmaddfp(b5, factor1, __vmulfp(a5, factor0)))));
    a6 = __vmaddfp(e6, factor4, __vmaddfp(d6, factor3, __vmaddfp(c6, factor2, __vmaddfp(b6, factor1, __vmulfp(a6, factor0)))));
    a7 = __vmaddfp(e7, factor4, __vmaddfp(d7, factor3, __vmaddfp(c7, factor2, __vmaddfp(b7, factor1, __vmulfp(a7, factor0)))));
    a8 = __vmaddfp(e8, factor4, __vmaddfp(d8, factor3, __vmaddfp(c8, factor2, __vmaddfp(b8, factor1, __vmulfp(a8, factor0)))));
    a9 = __vmaddfp(e9, factor4, __vmaddfp(d9, factor3, __vmaddfp(c9, factor2, __vmaddfp(b9, factor1, __vmulfp(a9, factor0)))));
    a10 = __vmaddfp(e10, factor4, __vmaddfp(d10, factor3, __vmaddfp(c10, factor2, __vmaddfp(b10, factor1, __vmulfp(a10, factor0)))));
    a11 = __vmaddfp(e11, factor4, __vmaddfp(d11, factor3, __vmaddfp(c11, factor2, __vmaddfp(b11, factor1, __vmulfp(a11, factor0)))));

    // Every three vectors of channels make one vector of four pixels.
    __vector4 result0 = VMXPack(a0, a1, a2);
    __vector4 result1 = VMXPack(a3, a4, a5);
    __vector4 result2 = VMXPack(a6, a7, a8);
    __vector4 result3 = VMXPack(a9, a10, a11);
    dst[0] = result0;
    dst[1] = result1;
    dst[2] = result2;
    dst[3] = result3;
}

/**
  \brief Blends 16 pixels of six source cubes: dst = src0 * factor0 + src1 * factor1 + src2 * factor2 + src3 * factor3 + src4 * factor4 + src5 * factor5.
  \param dst      Receives the 16 blended pixels (four vectors).
  \param src0     16 pixels of the first source (three vectors).
  \param src1     16 pixels of the second source (three vectors).
  \param src2     16 pixels of the third source (three vectors).
  \param src3     16 pixels of the fourth source (three vectors).
  \param src4     16 pixels of the fifth source (three vectors).
  \param src5     16 pixels of the sixth source (three vectors).
  \param factor0  Weight of src0 in all four lanes.
  \param factor1  Weight of src1 in all four lanes.
  \param factor2  Weight of src2 in all four lanes.
  \param factor3  Weight of src3 in all four lanes.
  \param factor4  Weight of src4 in all four lanes.
  \param factor5  Weight of src5 in all four lanes.
*/
// 0x834A3948
inline void VMXBlend6(__vector4 *dst, __vector4 *src0, __vector4 *src1, __vector4 *src2, __vector4 *src3, __vector4 *src4, __vector4 *src5, __vector4 &factor0, __vector4 &factor1, __vector4 &factor2, __vector4 &factor3, __vector4 &factor4, __vector4 &factor5)
{
    // The 16 pixels of each source: three vectors of colour bytes...
    __vector4 inA0 = src0[0], inA1 = src0[1], inA2 = src0[2];
    __vector4 inB0 = src1[0], inB1 = src1[1], inB2 = src1[2];
    __vector4 inC0 = src2[0], inC1 = src2[1], inC2 = src2[2];
    __vector4 inD0 = src3[0], inD1 = src3[1], inD2 = src3[2];
    __vector4 inE0 = src4[0], inE1 = src4[1], inE2 = src4[2];
    __vector4 inF0 = src5[0], inF1 = src5[1], inF2 = src5[2];

    // ...as twelve vectors of four channels each (the 48 bytes in order).
    __vector4 a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11;
    __vector4 b0, b1, b2, b3, b4, b5, b6, b7, b8, b9, b10, b11;
    __vector4 c0, c1, c2, c3, c4, c5, c6, c7, c8, c9, c10, c11;
    __vector4 d0, d1, d2, d3, d4, d5, d6, d7, d8, d9, d10, d11;
    __vector4 e0, e1, e2, e3, e4, e5, e6, e7, e8, e9, e10, e11;
    __vector4 f0, f1, f2, f3, f4, f5, f6, f7, f8, f9, f10, f11;

    VMXUnpack(inA0, a0, a1, a2, a3);
    VMXUnpack(inA1, a4, a5, a6, a7);
    VMXUnpack(inA2, a8, a9, a10, a11);
    VMXUnpack(inB0, b0, b1, b2, b3);
    VMXUnpack(inB1, b4, b5, b6, b7);
    VMXUnpack(inB2, b8, b9, b10, b11);
    VMXUnpack(inC0, c0, c1, c2, c3);
    VMXUnpack(inC1, c4, c5, c6, c7);
    VMXUnpack(inC2, c8, c9, c10, c11);
    VMXUnpack(inD0, d0, d1, d2, d3);
    VMXUnpack(inD1, d4, d5, d6, d7);
    VMXUnpack(inD2, d8, d9, d10, d11);
    VMXUnpack(inE0, e0, e1, e2, e3);
    VMXUnpack(inE1, e4, e5, e6, e7);
    VMXUnpack(inE2, e8, e9, e10, e11);
    VMXUnpack(inF0, f0, f1, f2, f3);
    VMXUnpack(inF1, f4, f5, f6, f7);
    VMXUnpack(inF2, f8, f9, f10, f11);

    // The weighted sum, accumulated in order: ((a * factor0 + b * factor1) + c * factor2) ...
    a0 = __vmaddfp(f0, factor5, __vmaddfp(e0, factor4, __vmaddfp(d0, factor3, __vmaddfp(c0, factor2, __vmaddfp(b0, factor1, __vmulfp(a0, factor0))))));
    a1 = __vmaddfp(f1, factor5, __vmaddfp(e1, factor4, __vmaddfp(d1, factor3, __vmaddfp(c1, factor2, __vmaddfp(b1, factor1, __vmulfp(a1, factor0))))));
    a2 = __vmaddfp(f2, factor5, __vmaddfp(e2, factor4, __vmaddfp(d2, factor3, __vmaddfp(c2, factor2, __vmaddfp(b2, factor1, __vmulfp(a2, factor0))))));
    a3 = __vmaddfp(f3, factor5, __vmaddfp(e3, factor4, __vmaddfp(d3, factor3, __vmaddfp(c3, factor2, __vmaddfp(b3, factor1, __vmulfp(a3, factor0))))));
    a4 = __vmaddfp(f4, factor5, __vmaddfp(e4, factor4, __vmaddfp(d4, factor3, __vmaddfp(c4, factor2, __vmaddfp(b4, factor1, __vmulfp(a4, factor0))))));
    a5 = __vmaddfp(f5, factor5, __vmaddfp(e5, factor4, __vmaddfp(d5, factor3, __vmaddfp(c5, factor2, __vmaddfp(b5, factor1, __vmulfp(a5, factor0))))));
    a6 = __vmaddfp(f6, factor5, __vmaddfp(e6, factor4, __vmaddfp(d6, factor3, __vmaddfp(c6, factor2, __vmaddfp(b6, factor1, __vmulfp(a6, factor0))))));
    a7 = __vmaddfp(f7, factor5, __vmaddfp(e7, factor4, __vmaddfp(d7, factor3, __vmaddfp(c7, factor2, __vmaddfp(b7, factor1, __vmulfp(a7, factor0))))));
    a8 = __vmaddfp(f8, factor5, __vmaddfp(e8, factor4, __vmaddfp(d8, factor3, __vmaddfp(c8, factor2, __vmaddfp(b8, factor1, __vmulfp(a8, factor0))))));
    a9 = __vmaddfp(f9, factor5, __vmaddfp(e9, factor4, __vmaddfp(d9, factor3, __vmaddfp(c9, factor2, __vmaddfp(b9, factor1, __vmulfp(a9, factor0))))));
    a10 = __vmaddfp(f10, factor5, __vmaddfp(e10, factor4, __vmaddfp(d10, factor3, __vmaddfp(c10, factor2, __vmaddfp(b10, factor1, __vmulfp(a10, factor0))))));
    a11 = __vmaddfp(f11, factor5, __vmaddfp(e11, factor4, __vmaddfp(d11, factor3, __vmaddfp(c11, factor2, __vmaddfp(b11, factor1, __vmulfp(a11, factor0))))));

    // Every three vectors of channels make one vector of four pixels.
    __vector4 result0 = VMXPack(a0, a1, a2);
    __vector4 result1 = VMXPack(a3, a4, a5);
    __vector4 result2 = VMXPack(a6, a7, a8);
    __vector4 result3 = VMXPack(a9, a10, a11);
    dst[0] = result0;
    dst[1] = result1;
    dst[2] = result2;
    dst[3] = result3;
}

} // namespace colourcube

#endif // SOURCE_FASTBLEND_H
