// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SPCH tick source: the game's tick vector.
/// The library shipped without debug info, so this file was rebuilt from the binary (built as C++; names from the
/// Skate 2 PDB and the Skate It DWARF, spch 3.21.00).

#include "Spchlib.h"

/**
  \brief The current tick from the game's tick vector.
  \return  The tick, or 0 (with a message) when the game installed none.
*/
// 0x831B7A48
unsigned int SPCHEXT_gettick()
{
    unsigned int tick = 0;

    if (gExtVecs.spchGetTick)
    {
        tick = gExtVecs.spchGetTick();
    }
    else
    {
        SPCHDBG_print("gettick vector not installed.");
    }

    return tick;
}
