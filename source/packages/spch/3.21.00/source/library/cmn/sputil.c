// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SPCH utilities: access to the external vectors (abort, print and tick hooks) the game installs.
/// The library shipped without debug info, so this file was rebuilt from the binary (built as C++; names from the
/// Skate 2 PDB and the Skate It DWARF, spch 3.21.00).

#include "Spchlib.h"

/**
  \brief The library's external vectors, for the game to fill in.
*/
// 0x831B4028
SPCHType_ExtVecs *SPCH_GetExtVecs()
{
    return &gExtVecs;
}
