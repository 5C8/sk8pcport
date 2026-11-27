// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The front end's mini map console variable.

#ifndef FE_FE_MINIMAP_H
#define FE_FE_MINIMAP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scaffold/core/confman/consolevar.h"

namespace Sk8 {
namespace FE {
namespace {

// Every unit that includes this header has its own copy (the binary has 22 dynamic initializers, PDB line 26).

/// Whether the HUD mini map rotates with the skater (console variable FE_MiniMap/kFEMiniMapRotate).





cVarBoolRef kFEMiniMapRotate("FE_MiniMap", "kFEMiniMapRotate", "-Rotate Map", true, NULL);

}
} // namespace FE
} // namespace Sk8

#endif // FE_FE_MINIMAP_H
