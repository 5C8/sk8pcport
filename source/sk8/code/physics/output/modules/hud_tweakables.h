// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::HUDTweaks: tweakable fudge values of the HUD trick counters.

#ifndef PHYSICS_OUTPUT_MODULES_HUD_TWEAKABLES_H
#define PHYSICS_OUTPUT_MODULES_HUD_TWEAKABLES_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {
namespace Physics {

/// Fudge values of the HUD trick counters (12 bytes): RefreshTweaks reads the player twist, player flip and board flip
/// values from the global scoring attributes. NumberOfRotations counts how many steps of `through` a rotation covers (one
/// more when the remainder is above through - fudge), with the rotation's sign. The three getters and the NumberOfBoardFlips,
/// NumberOfPlayerFlips and NumberOfPlayerTwists wrappers are declared by the PDB but are not in the binary.
class HUDTweaks
{
    int mPlayerTwistFudge;
    int mPlayerFlipFudge;
    int mBoardFlipFudge;

public:
    HUDTweaks();

    void RefreshTweaks();

    int GetPlayerFlipFudge() const;

    int GetPlayerTwistFudge() const;

    int GetBoardFlipFudge() const;

    int NumberOfRotations(float rotation, int through, int fudge);

    int NumberOfBoardFlips(float);

    int NumberOfPlayerFlips(float);

    int NumberOfPlayerTwists(float);
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_OUTPUT_MODULES_HUD_TWEAKABLES_H
