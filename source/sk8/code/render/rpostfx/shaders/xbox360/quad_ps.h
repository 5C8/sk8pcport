// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Compiled Xbox 360 microcode of the quad pixel shader (shader compiler output).
///
/// Recreated (files1): the PDB names it in the file list of render_lib.obj; the array is the
/// binary's microcode (the generator had put it in rwgpfxrendertargetdebugger.cpp).

#ifndef SK8_XBOX360_QUAD_PS_H
#define SK8_XBOX360_QUAD_PS_H

#if defined _MSC_VER
    #pragma once
#endif

const unsigned long quad_PS[59] =
{
    0x102a1100, 0x000000b0, 0x0000003c, 0x00000000, 0x00000024, 0x00000000,
    0x0000008c, 0x00000000, 0x00000000, 0x00000064, 0x0000001c, 0x00000057,
    0xffff0300, 0x00000001, 0x0000001c, 0x00000008, 0x00000050, 0x00000030,
    0x00030000, 0x00010000, 0x00000040, 0x00000000, 0x64657074, 0x68546578,
    0x74757265, 0x00ababab, 0x0004000c, 0x00010001, 0x00010000, 0x00000000,
    0x70735f33, 0x5f300032, 0x2e302e35, 0x3633322e, 0x3000abab, 0x00000000,
    0x0000003c, 0x10000000, 0x00000004, 0x00000000, 0x00000821, 0x00010001,
    0x00000001, 0x00003050, 0x00011002, 0x00001200, 0xc4000000, 0x00001003,
    0x00002200, 0x00000000, 0x10080001, 0x1f1ffe88, 0x00004000, 0xc88fc000,
    0x00c0c000, 0xc2000000, 0x00000000, 0x00000000, 0x00000000
};

#endif // SK8_XBOX360_QUAD_PS_H
