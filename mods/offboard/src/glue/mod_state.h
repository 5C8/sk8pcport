// glue/mod_state.h - the OffBoard mod's global switches (mod.cpp).
#pragma once

namespace Mods {
namespace OffBoard {

/// The mod's data (overlay, offboard.vlt, SkaterOffBoardDB, audio bank) was loaded at boot. Only then can the
/// mod do anything; everything it adds to Skate 1 answers "unchanged" otherwise.
bool DataLoaded();

/// DataLoaded() and the mod is switched on now (MODS settings page / mods.ini / --mod). Physics, input and audio
/// gates test this every frame; switching it off at run time puts an off-board skater back on the board.
bool Active();

} // namespace OffBoard
} // namespace Mods
