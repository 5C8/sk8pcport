// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VP6 encoder's version string and the function that returns it.
/// The vp6 libraries shipped without debug info, so this header was rebuilt: Skate 2's file lists name it
/// (source\encode\cmn\vp60eversion.h, listed by vfwcomp_if.cpp, whose module holds the static vp60eVersion);
/// the contents are an inference (UNPROVEN).

#ifndef VP6_VP60EVERSION_H
#define VP6_VP60EVERSION_H

#if defined _MSC_VER
    #pragma once
#endif

/// The encoder version (VP60E_GetVersionNumber).
static const char vp60eVersion[] = "6.0.12.0";

const char *VP60E_GetVersionNumber(void);

#endif // VP6_VP60EVERSION_H
