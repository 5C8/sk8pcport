// (c) Electronic Arts. All Rights Reserved.

/// \file
/// World painter types shared with the tools and the attribute classes: the layer IDs.
///
/// The header has no code in the binary; the PDB lists it in 48 modules, among them every module that includes
/// util/WorldPainter/quadtree.h and the attribute modules (codegen, challenges_lib) whose challenges class has a
/// WorldPainter::eLayerID field but do not include quadtree.h, where the generator had put the enum.

#ifndef SK8EXTERN_UTIL_WORLDPAINTER_WORLDPAINTERTYPES_H
#define SK8EXTERN_UTIL_WORLDPAINTER_WORLDPAINTERTYPES_H

#if defined _MSC_VER
    #pragma once
#endif

namespace WorldPainter {

/// The world painter layers: census and class probabilities of pedestrians and vehicles, districts, front-end
/// location triggers, security guard areas, audio ambience/emitters/reverb, race challenge zones, colour cubes.
enum eLayerID
{
    eTestLayer0 = 0,
    eAnotherTestLayer = 1,
    eNPC_Census = 2,
    eNPC_ClassProbabilities = 3,
    eVehicle_ClassProbabilities = 4,
    eVehicle_Census = 5,
    eDistricts = 6,
    eFE_LocationTriggers = 7,
    eSecurityGuardAreas = 8,
    eAudio_Ambience = 9,
    eAudio_Emitters = 10,
    eChallengeZone_Races = 11,
    eAudio_Reverb = 12,
    eColorCube = 13,
    eNUMLAYERTYPES = 14,
};

} // namespace WorldPainter

#endif // SK8EXTERN_UTIL_WORLDPAINTER_WORLDPAINTERTYPES_H
