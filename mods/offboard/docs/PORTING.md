# OffBoard mod: how the decomp is ported (working notes for whoever continues the port)

This file records how the port tree works.

## The port tree (`src/port/`, generated)

`tools/port_copy.py` copies the Skate 3 decomp (`skate3-offboard-decomp/src`, read only) into `src/port/` and applies
mechanical rewrites (see its docstring):

- **Namespaces.** Decomp code `namespace Sk8 { namespace X {` becomes `namespace Sk8 { namespace OB { namespace X {
  using namespace ::Sk8::X;`. So inside the port every Skate 1 name is still found, but a declaration in
  `Sk8::OB::X` shadows Skate 1's name of the same spelling. Qualified `Sk8::Y` is rewritten to `Sk8::OB::Y`
  (`Sk8::OB` has `using namespace ::Sk8`, and `inc/ob_namespaces.h` mirrors every `Sk8::N`).
- **Includes.** `packages/.../include/X` -> `X`. Headers of classes Skate 1 has (same path in `source/sk8/code`) are
  not copied to `inc/` (the Skate 1 header is found); the decomp's sk83 view of them goes to `inc/obshared/<path>`
  (include guard renamed `OBSHARED_*`) and `glue/port_prelude.h` includes the ones the mod uses.
- **States.** `PhysState_*::Update()` -> `UpdateState()` (the glue base's `Update()` runs sk83's PreUpdate first).
- **PhysOut.** `x->GetPhysOut()` -> `::Sk8::OB::Physics::ViewOf(x->GetPhysOut())`: the player's sk83 PhysOut view.
- Every port file starts with `#include "glue/port_prelude.h"`.

Hand fixes are per-file patches in `port_fixes/` (`<path with / as __>.patch`):

- edit the generated file, then `python tools/port_copy.py --save-fixes --files <path below src/port> ...`;
- refresh only some files from the decomp: `python tools/port_copy.py --regen --files ...`;
- a full `python tools/port_copy.py` regenerates everything and re-applies all fixes (only when nobody has unsaved
  edits). Fixes that rewrite decomp logic are marked `// PORT-FIX:` with the reason.

Which port TUs are built: `port_sources.txt` (bring-up list; a TU joins once it compiles).
Compile check with the mod's exact flags: `python tools/ccheck.py <files>` (from `mods/offboard`).

## Binding sk83-shaped code to Skate 1 (`src/glue/`)

| sk83 class | in the mod | where |
|---|---|---|
| ProcessedPhysIn | value copy per player (`Player::ppi`, decomp layout incl. the 5 flag words). Fields Skate 1 has are copied in from Skate 1's PPI at H09 (`glue/sync.cpp`); the rest are written by the mod (second attribute pass, PhysOut_OffBoard -> PPI) | `obshared/physics/privatephysdata.h` |
| PhysOut + blocks | value copy per player (`Player::physOut` + blocks, `mOffBoard` included). Mod states/systems write it in FillPhysOut; fields Skate 1 has are copied in from Skate 1's PhysOut at H12 | `obshared/physics/output/data/physout.h`, `glue/player.cpp ViewOf()` |
| PhysicsState | `Sk8::OB::Physics::PhysicsState : ::Sk8::Physics::PhysicsState` (Skate 1 drives it through its vtable) | `glue/ob_physicsstate.h` |
| Skeleton, SkeletonBody, Skateboard, SkateboardBody, Wipeout ... | proxies: fields Skate 1 has are references into the Skate 1 object (through `Access`, friend lines F01..F09), sk83-only fields are the proxy's own; methods the decomp decompiled are defined by the port copies; the others forward to Skate 1 | `glue/ob_*.h` |
| sk83 state numbers | `PHYSICS_STATE_BIPED_GROUND` etc. are the mod constants 800..803 (category 800) | `glue/port_prelude.h` |

`Mods::OffBoard::Access` (`glue/access.h`) is the one friend of the Skate 1 classes: static accessors only.
