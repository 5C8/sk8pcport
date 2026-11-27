// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The file extensions of the platform's asset containers (PC port).  The Xbox 360 build names
/// RenderWare arenas .rx2 and the stream files .xsf / .xsm / .xss / .xst / .xmm; the PC data
/// (port/converter, pc_output_name) uses .rw4 and .csf / .csm / .css / .cst / .cmm.  Code that
/// builds such a name uses these macros (string literals, so they concatenate:
/// "data\\maps\\minimap" ASSMANEX_ARENA_EXT); on the console they expand to the original names.

#ifndef ASSMANEX_PLATFORMFILEEXT_H
#define ASSMANEX_PLATFORMFILEEXT_H

#if defined _MSC_VER
    #pragma once
#endif

#if defined(EA_PLATFORM_XENON)
    #define ASSMANEX_ARENA_EXT          ".rx2"
    #define ASSMANEX_STREAM_FILE_EXT    "xsf"
    #define ASSMANEX_STREAM_MAP_EXT     "xsm"
    #define ASSMANEX_STREAM_SPACE_EXT   "xss"
    #define ASSMANEX_STREAM_TABLE_EXT   "xst"
    #define ASSMANEX_STREAM_MINIMAP_EXT "xmm"
#else
    #define ASSMANEX_ARENA_EXT          ".rw4"
    #define ASSMANEX_STREAM_FILE_EXT    "csf"
    #define ASSMANEX_STREAM_MAP_EXT     "csm"
    #define ASSMANEX_STREAM_SPACE_EXT   "css"
    #define ASSMANEX_STREAM_TABLE_EXT   "cst"
    #define ASSMANEX_STREAM_MINIMAP_EXT "cmm"
#endif

#endif // ASSMANEX_PLATFORMFILEEXT_H
