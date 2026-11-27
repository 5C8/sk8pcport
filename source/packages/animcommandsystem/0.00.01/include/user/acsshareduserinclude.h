// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ACS shared user include header of animcommandsystem (0.00.01\include\user).
///
/// Recreated (files1): the PDB names it in the file lists of 47 modules (activity_lib.obj, ai_lib.obj, ...),
/// but no function or line record of the binary comes from it, so no code from it survives. Its includes are
/// unknown (the PDB keeps no type source lines). The per-vehicle animation command averages below live here:
/// their S_CONSTANT records are in exactly the game modules that list this header (43 of its 47; Skate 2 the
/// same), while their one stored copy is in livingworldpresentation_lib.obj, whose InitVehicleAnimSys names them.

#ifndef ANIMCOMMANDSYSTEM_USER_ACSSHAREDUSERINCLUDE_H
#define ANIMCOMMANDSYSTEM_USER_ACSSHAREDUSERINCLUDE_H

#if defined _MSC_VER
    #pragma once
#endif

// Expected number of pose fetch, set/replace SQT node and other SQT commands of one vehicle (the
// anim command system averages of the vehicle ACS). Internal linkage: each including file that names
// them gets its own copy (.rdata 0x821844BC, 0x821844C0, 0x821844C4 in livingworldpresentation_lib).
const float AverageFetchesPerVehicle = 0.0f;
const float AverageSetReplaceSQTNodesPerVehicle = 1.0f;
const float AverageOtherSQTsPerVehicle = 1.0f;

// The same averages for one pedestrian (pool size = count * number of pedestrians). Same 43-module
// S_CONSTANT set as the vehicle ones; stored copies in livingworld_lib (0x820BF6D8) and
// livingworldpresentation_lib (0x821844B0).
const float AverageFetchesPerPedestrian = 1.2f;
const float AverageSetReplaceSQTNodesPerPedestrian = 0.6f;
const float AverageOtherSQTsPerPedestrian = 1.8f;

#endif // ANIMCOMMANDSYSTEM_USER_ACSSHAREDUSERINCLUDE_H
