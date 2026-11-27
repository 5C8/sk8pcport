// (c) Electronic Arts. All Rights Reserved.

/// \file
/// External data header of the game's physics\output\conditioners code.
///
/// Recreated (files1): the PDB names it in the file lists of 3 modules (output_lib.obj, physics_lib.obj,
/// ...), but no function or line record of the binary comes from it, so no code from it survives. Its
/// declarations and includes are unknown (the PDB keeps no type source lines).

#ifndef SK8_CONDITIONERS_EXTERNALDATA_H
#define SK8_CONDITIONERS_EXTERNALDATA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "physics/output/data/physout_filtered.h"
#include "physics/output/data/physout_trick.h"

namespace Sk8 {
namespace Physics {

/// Input of the physics output conditioners (IPhysical::UpdateConditioners): the trick patterns to
/// activate or deactivate and the per-frame flags.
struct PhysOutConditionerExternalInput
{
    bool mActivateTrickPatterns[3];
    bool mDeactivateTrickPatterns[3];
    Sk8::Score::TrickPattern mTrickPatterns[3];
    unsigned int mResetSequence : 1;
    unsigned int mManualsAreConnectors : 1;
    unsigned int mIsRecordingAIPath : 1;
    unsigned int mResetPathRecording : 1;
    unsigned int mIsCrouching : 1;
    unsigned int mIsMultiplierActive : 1;
    unsigned int mResetScoring : 1;
};

} // namespace Physics
} // namespace Sk8

#endif // SK8_CONDITIONERS_EXTERNALDATA_H
