// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::eAudioMaterialTypes: the surface materials the audio system tells apart.
///
/// Recreated (files1): the PDB names it in the file lists of 37 modules (activity_lib.obj, ai_lib.obj, ...),
/// but no function or line record of the binary comes from it. game322: the enum moved here from
/// audio/music/musictasks.h (named by one module list only), as the file name and lists indicate.

#ifndef SK8_AUDIO_MATERIALTYPES_H
#define SK8_AUDIO_MATERIALTYPES_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {
namespace Audio {

/// Surface materials the audio system tells apart (asphalt, concrete, wood, ...).
enum eAudioMaterialTypes : int
{
    eAudioMaterialType_Asphalt_Smooth = 0,
    eAudioMaterialType_Asphalt_Rough = 1,
    eAudioMaterialType_Concrete_Polished = 2,
    eAudioMaterialType_Concrete_Rough = 3,
    eAudioMaterialType_Concrete_Aggregate = 4,
    eAudioMaterialType_Wood_Ramp = 5,
    eAudioMaterialType_Plywood = 6,
    eAudioMaterialType_Dirt = 7,
    eAudioMaterialType_Metal = 8,
    eAudioMaterialType_Grass = 9,
    eAudioMaterialType_Metal_Solid_Round_1 = 10,
    eAudioMaterialType_Metal_Solid_Round_1_Up = 11,
    eAudioMaterialType_Metal_Solid_Round_2 = 12,
    eAudioMaterialType_Metal_Solid_Square_1 = 13,
    eAudioMaterialType_Metal_Solid_Square_2 = 14,
    eAudioMaterialType_Metal_Hollow_Round_1 = 15,
    eAudioMaterialType_Metal_Hollow_Round_1_Dead = 16,
    eAudioMaterialType_Metal_Hollow_Round_1_Dn = 17,
    eAudioMaterialType_Metal_Hollow_Round_2 = 18,
    eAudioMaterialType_Metal_Hollow_Round_2_Dead = 19,
    eAudioMaterialType_Metal_Hollow_Round_2_Dn = 20,
    eAudioMaterialType_Metal_Hollow_Round_3 = 21,
    eAudioMaterialType_Metal_Hollow_Round_4 = 22,
    eAudioMaterialType_Metal_Hollow_Square_1 = 23,
    eAudioMaterialType_Metal_Hollow_Square_2 = 24,
    eAudioMaterialType_Metal_Hollow_Square_3 = 25,
    eAudioMaterialType_Metal_Hollow_Square_3_Dead = 26,
    eAudioMaterialType_Metal_Hollow_Square_4 = 27,
    eAudioMaterialType_Metal_Hollow_1 = 28,
    eAudioMaterialType_Metal_Hollow_2 = 29,
    eAudioMaterialType_Metal_Sheet = 30,
    eAudioMaterialType_Metal_Complex_1 = 31,
    eAudioMaterialType_Metal_Complex_2 = 32,
    eAudioMaterialType_Metal_Complex_3 = 33,
    eAudioMaterialType_Metal_Complex_4 = 34,
    eAudioMaterialType_Metal_Complex_5 = 35,
    eAudioMaterialType_Metal_Complex_6 = 36,
    eAudioMaterialType_Metal_Complex_7 = 37,
    eAudioMaterialType_Metal_Complex_8 = 38,
    eAudioMaterialType_Metal_Complex_Debris = 39,
    eAudioMaterialType_Wood_1 = 40,
    eAudioMaterialType_Wood_1_Up = 41,
    eAudioMaterialType_Wood_2 = 42,
    eAudioMaterialType_Wood_3 = 43,
    eAudioMaterialType_Wood_3_Up = 44,
    eAudioMaterialType_Wood_4 = 45,
    eAudioMaterialType_Plastic_1 = 46,
    eAudioMaterialType_Plastic_2 = 47,
    eAudioMaterialType_Plastic_3 = 48,
    eAudioMaterialType_Plastic_4 = 49,
    eAudioMaterialType_Glass_Thick_Large = 50,
    eAudioMaterialType_Glass_Thin_Small = 51,
    eAudioMaterialType_Concrete_Curb = 52,
    eAudioMaterialType_Concrete_Bench = 53,
    eAudioMaterialType_Leaves = 54,
    eAudioMaterialType_Bush = 55,
    eAudioMaterialType_Pottery = 56,
    eAudioMaterialType_Paper = 57,
    eAudioMaterialType_Cardboard = 58,
    eAudioMaterialType_Garbage_Bag = 59,
    eAudioMaterialType_Garbage_Spill = 60,
    eAudioMaterialType_Bottle = 61,
    eAudioMaterialType_Tile_Ceramic = 62,
    eAudioMaterialType_Marble_or_Slate = 63,
    eAudioMaterialType_Brick_Smooth = 64,
    eAudioMaterialType_Brick_Course = 65,
    eAudioMaterialType_Manhole_Metal = 66,
    eAudioMaterialType_Metal_Grate_Sewer = 67,
    eAudioMaterialType_Metal_Grate_Planter = 68,
    eAudioMaterialType_Board = 69,
    eAudioMaterialType_Truck = 70,
    eAudioMaterialType_Head = 71,
    eAudioMaterialType_Torso = 72,
    eAudioMaterialType_Leg = 73,
    eAudioMaterialType_Arm = 74,
    eAudioMaterialType_Foot = 75,
    eAudioMaterialType_Skin = 76,
    eAudioMaterialType_Denim = 77,
    eAudioMaterialType_Cotton = 78,
    eAudioMaterialType_BoneCrack = 79,
    eAudioMaterialType_BoneSnap = 80,
    eAudioMaterialType_FaceHit = 81,
    eAudioMaterialType_GroinHit = 82,
    eAudioMaterialType_Max = 83,
};

} // namespace Audio
} // namespace Sk8

#endif // SK8_AUDIO_MATERIALTYPES_H
