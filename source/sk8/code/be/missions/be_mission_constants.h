// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Constants shared by the mission back ends and the code that reads their trick tracking.

#ifndef BE_MISSIONS_BE_MISSION_CONSTANTS_H
#define BE_MISSIONS_BE_MISSION_CONSTANTS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "sk8extern/be/objectivetypes.h"
#include "be/be_players.h"
// Recreated (game79): the PDB module lists name this header (17 modules: be_lib, fe_lib, ai_lib,
// script_lib, ...) but the generator never wrote it. These constants have no storage in the binary;
// their values come from the asserts that name them ("numPatterns <= BE::kMaxTracked",
// "index < kMaxTracked", "index < kMaxTricksPerSequence" all compare with 3).

namespace Sk8 {
namespace BE {

/// Number of trick patterns a skate mission tracks (SkateMissionBackEnd::mAlreadyBeenDone).
const int kMaxTracked = 3;

/// Number of tricks in a skate mission's scratch-pad trick sequence.
const int kMaxTricksPerSequence = 3;

} // namespace BE
} // namespace Sk8

#endif // BE_MISSIONS_BE_MISSION_CONSTANTS_H
