// anim/anim_internal.h - shared between the mod's animation TUs (src/anim/*.cpp) only.
#pragma once

namespace Mods {
namespace OffBoard {

/// sk83 animformats HT_SELECTIONSPACE (Skate 1's HeaderTypes ends at HT_SWITCHNODE = 8; the mod keeps its own
/// constant instead of growing Skate 1's enum, docs/MOD_DESIGN.md 1.8 "Andale").
enum { kHT_SelectionSpace = 11 };

/// sk83 AnimationData::mBitField bit 30: the clip's time follows the tree's phase (Clip::Init 0x82943868 stores it in
/// Clip::mPhaseDriven +0x31, next to mLoopingAnim = bit 28 0x10000000).
enum { kIsPhaseDrivenFlag = 0x40000000u };

/// "[offboard] anim: " + printf to OutputDebugStringA (the sk8pc log sink).
void AnimLog(const char *format, ...);

} // namespace OffBoard
} // namespace Mods
