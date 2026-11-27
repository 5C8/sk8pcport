// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sizes of the virtual keyboard's key grid (Sk8::FE::VKB_NUM_ROWS, VKB_NUM_COLS).
///
/// Recreated (files1): the PDB names it in the file lists of 3 modules (be_lib.obj, fe_lib.obj, ...), the same
/// modules that list bestate_virtualkeyboard.h, which includes it. No function or line record comes from it. The
/// two constants are Skate 1 PDB constants (S_CONSTANT, const unsigned int, no storage; game224); their names are
/// in bestate_virtualkeyboard.cpp's assert strings.

#ifndef SK8_VIRTUALKEYBOARD_VKB_ENUMS_H
#define SK8_VIRTUALKEYBOARD_VKB_ENUMS_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {
namespace FE {

const unsigned int VKB_NUM_ROWS = 5;     ///< Key rows of the virtual keyboard.
const unsigned int VKB_NUM_COLS = 10;    ///< Keys per row.

} // namespace FE
} // namespace Sk8

#endif // SK8_VIRTUALKEYBOARD_VKB_ENUMS_H
