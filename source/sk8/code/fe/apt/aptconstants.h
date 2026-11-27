// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Apt constants header of the game's fe\apt code: limits, depths and stage size of the game's Apt (Flash)
/// integration.
///
/// Recreated (files1): the PDB names it in the file lists of 41 modules (activity_lib.obj, ai_lib.obj, ...),
/// but no function or line record of the binary comes from it, so no code from it survives.
/// game162: the kApt* integral constants are the Skate 1 PDB's S_CONSTANT records (values and types from
/// there; the PDB keeps no module or file for them). Their home here is inferred: the kApt family's float
/// constants (kAptScreenWidth/Height) have S_CONSTANT records in 40 of this header's 41 modules, so the family
/// came from a header those modules share, and no other header of that set is a constants header.
/// game170: the float constants moved here from aptrenderingintegration.cpp (their only user). All five
/// (kDepthMask, kDepthMaskClear, kDepthGeoNormal, kAptScreenWidth, kAptScreenHeight) have S_CONSTANT records in
/// the same 40 modules (38 game libs plus be_lib and fe_lib; ui_lib lists the header but has none), and of the
/// headers those modules all list, only aptconstants.h, aptintegration.h and aptvariableintegration.h are fe\apt
/// headers. A const float has storage only where a function body names it, so other units are unchanged;
/// fe_lib -Od unity (11 apt sources) still 150/150.

#ifndef SK8_APT_APTCONSTANTS_H
#define SK8_APT_APTCONSTANTS_H

#if defined _MSC_VER
    #pragma once
#endif

/// Most extern variables AptVariableIntegration::RegisterExternVariable accepts (it keeps the last slot free).
const int kAptMaxNumExternalVariable = 16;
/// Size of an extern variable's value text, terminator included.
const unsigned int kAptMaxExternalVariableValueLength = 32;
/// Asynchronous Apt file loads in flight at once (no use survives in the binary).
const int kAptMaxAsyncLoads = 64;
/// Apt file animations active at once (no use survives in the binary).
const int kAptMaxActiveFileAnimations = 64;
/// Apt textures (no use survives in the binary).
const int kAptMaxTextures = 64;
/// Free buffer of the Apt texture pool (no use survives in the binary).
const int kAptTextureFreeBuffer = 256;
/// Depth a mask is drawn at (in front of everything: shapes behind it fail the depth test).
const float kDepthMask = 0.0f;
/// Depth the depth buffer is cleared to when a mask ends.
const float kDepthMaskClear = 1.0f;
/// Depth of normal Apt geometry and of the background.
const float kDepthGeoNormal = 0.5f;
/// Size of the Apt stage (the screens are authored at 1280x720).
const float kAptScreenWidth = 1280.0f;
const float kAptScreenHeight = 720.0f;

#endif // SK8_APT_APTCONSTANTS_H
