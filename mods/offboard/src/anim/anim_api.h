// anim/anim_api.h - what the rest of the OffBoard mod (graph behaviours, physics glue) may call in the mod's animation
// part (src/anim/). The hook entry points H02..H06 themselves are declared in include/offboard_hooks.h.
//
// ---- Cadence (phase) of phase-driven clips --------------------------------------------------------------------------
// sk83 keeps the gait phase in Animatable::mCadence (+0x393C), written every frame by the BipedCadence behaviour
// (0x82E374C8) through IAnimatable::SetCadence (vtable slot 10, Animatable::SetCadence 0x826A55F8) and handed to the
// tree by Animatable::AddTime 0x826A5540 as the phase argument; Clip::AddTime 0x82FE9A70 then plays a clip whose
// AnimationData has 0x40000000 at clamp(phase, 0, 1) * length (Clip::SetPhase 0x826F9770).
//
// Skate 1's Animatable has no such member (no class grows, docs/MOD_DESIGN.md 1.7), so the mod keeps the value in a
// small map, keyed by the animatable:
//
//   KEY = const Anim::IAnimatable *  -- exactly what a Skate 1 graph behaviour holds after
//         `context.GetEntity()->QueryInterface(&animatable)` (state/content/MotionGraphBehaviours.cpp does this for every
//         behaviour that drives the skater's tree, e.g. AddSettableAtt). H06 (Animatable::AddTime) converts its `this`
//         (Anim::Animatable *, whose base IAnimatable is that same interface) with an implicit upcast, so both sides
//         agree whatever the class layout is.
//
// Differences to sk83, both only for animatables the mod never gave a cadence (Skate 1's own characters):
//   - sk83 starts every Animatable at mCadence = 0 (ctor 0x82FFA088) and always plays phase-driven clips by phase.
//     Here an animatable WITHOUT an entry keeps Skate 1's time-driven clip update (lane F's looping fallback,
//     0x10000000 on those clips), so nothing changes before the BipedCadence behaviour first runs.
//   - The entry persists (like sk83's member) until ClearCadence: call it when the animatable dies (H08 / player
//     destroyed), so a new object at the same address does not inherit the value.
// Thread safety: Set / Clear / Get may run on any thread (lock-free slots); a value is read once per
// Animatable::AddTime.
#pragma once

namespace Anim {
struct IAnimatable;
class DataBase;
}

namespace Mods {
namespace OffBoard {

/// sk83 Animatable::SetCadence 0x826A55F8 (IAnimatable slot 10): the gait phase, normally 0..1 (Clip::SetPhase clamps).
/// Does nothing for NULL or when the map is full (then the clip stays time-driven; logged once).
void SetCadence(const ::Anim::IAnimatable *animatable, float cadence);

/// The cadence last set for the animatable. false (and *cadence untouched) when it has none.
bool GetCadence(const ::Anim::IAnimatable *animatable, float *cadence);

/// Forgets the animatable's cadence: its phase-driven clips go back to playing by time.
void ClearCadence(const ::Anim::IAnimatable *animatable);

/// Forgets every cadence (mod switched off, world teardown).
void ClearAllCadences();

/// SkaterOffBoardDB (data\anim/SkaterOffBoardDB.abin), loaded by H02; NULL before that or when it did not load.
const ::Anim::DataBase *OffBoardAnimDataBase();

} // namespace OffBoard
} // namespace Mods
