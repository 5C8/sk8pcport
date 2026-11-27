// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PPMalloc's DLL linkage switch: PPM_API marks the library's exported classes and functions.
///
/// The library shipped without debug info, so this file was rebuilt (the Skate 1 PDB file lists
/// name it: every unit that includes eafixedallocator.h or eastackallocator.h lists it too, and
/// no internal/config.h existed in 1.11.03). This build is a static library, so PPM_API is empty;
/// the 1.23.04 reference's config.h defines it the same way for non-DLL builds.

#ifndef PPMALLOC_INTERNAL_DLLINFO_H
#define PPMALLOC_INTERNAL_DLLINFO_H

#if defined _MSC_VER
    #pragma once
#endif

#ifndef PPM_API
    #define PPM_API
#endif

#endif // PPMALLOC_INTERNAL_DLLINFO_H
