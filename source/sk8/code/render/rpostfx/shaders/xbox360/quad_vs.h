// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Compiled Xbox 360 microcode of the quad vertex shader (shader compiler output).
///
/// Recreated (files1): the PDB names it in the file list of render_lib.obj; the array is the
/// binary's microcode (the generator had put it in rwgpfxrendertargetdebugger.cpp).

#ifndef SK8_XBOX360_QUAD_VS_H
#define SK8_XBOX360_QUAD_VS_H

#if defined _MSC_VER
    #pragma once
#endif

const unsigned long quad_VS[60] =
{
    0x102a1101, 0x00000090, 0x00000060, 0x00000000, 0x00000024, 0x00000000,
    0x00000058, 0x00000000, 0x00000000, 0x00000030, 0x0000001c, 0x00000023,
    0xfffe0300, 0x00000000, 0x00000000, 0x00000008, 0x0000001c, 0x76735f33,
    0x5f300032, 0x2e302e35, 0x3633322e, 0x3000abab, 0x00000000, 0x00000060,
    0x00010001, 0x00000000, 0x00000000, 0x00000821, 0x00000001, 0x00000002,
    0x00000001, 0x00000290, 0x00100003, 0x00305004, 0x00003050, 0x00001006,
    0x30052003, 0x00001200, 0xc2000000, 0x00001005, 0x00001200, 0xc4000000,
    0x00001006, 0x00002200, 0x00000000, 0x05f81000, 0x00000a88, 0x00000000,
    0x05f80000, 0x00000fc8, 0x00000000, 0xc80f803e, 0x00000000, 0xc2010100,
    0xc8038000, 0x00b0b000, 0xc2000000, 0x00000000, 0x00000000, 0x00000000
};

#endif // SK8_XBOX360_QUAD_VS_H
