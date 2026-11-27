// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Skate 3 attribute types that the OffBoard classes added to Skate 1's vault use and Skate 1 does not
/// declare (skate3-offboard-decomp lane F, tools/data/vault_headers.py). Sizes = the sk83 vault type
/// table (also listed in offboard.vlt's OffBoard::TypeTableLoadData record).

#ifndef OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_OFFBOARD_VAULT_TYPES_H
#define OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_OFFBOARD_VAULT_TYPES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"

// sk83 audio content enumerations (generated from the sk83 audio project: bank / splice indices; the
// values only mean something with the sk83 audio banks). 4 bytes each.
typedef int CellPhone_Rings;
typedef int DLC_Cartoon_Collisions;
typedef int HOM_Set_1;
typedef int Skate_Collisions;
typedef int Skate_Metal;
typedef int sk82_cloth_foley;

namespace Iris {
// sk83 camera (camera_shots) enums, 4 bytes; values as stored in the vault.
typedef int AnchorID;
typedef int BlendTypeID;
typedef int CollisionHint;
typedef int CompassNorthID;
typedef int ShotTypeID;
typedef int TransitionTimeType;
} // namespace Iris

namespace Sk8 {
namespace Audio {
typedef int eEQChain;               // 4 bytes
typedef int eMaterialNicotineType;  // 4 bytes

/// aud_general hom_*_priority_tuning (8 bytes; two 32-bit words, meaning not decoded).
struct tHOMPriority
{
    int mValue[2];
};

namespace Splices {
/// aud_general Grass_Splice_Tuning[] element (0x20): splice index + the aud_cluster row that tunes
/// its filters (sk83 GetSpliceTuningKey reads +0x00 and the collection key at +0x10).
struct tCollisionSpliceAttribute
{
    int mSpliceIndex;               // +0x00
    unsigned int mPad;              // +0x04
    Attrib::RefSpec mTuning;        // +0x08 class aud_cluster, collection, run-time pointer
};
/// aud_general Metal_Splice_Tuning[] element: same layout.
struct tMetalSpliceAttribute
{
    int mSpliceIndex;
    unsigned int mPad;
    Attrib::RefSpec mTuning;
};
} // namespace Splices

namespace sk83 {
/// sk83 Sk8::AudioSurfaceMap (72 bytes; Skate 1's type of that name is 40). Vault type name
/// "Sk8::AudioSurfaceMap_sk83". Layout not decoded (no row the port carries sets it).
struct AudioSurfaceMap
{
    unsigned int mWords[18];
};
} // namespace sk83
} // namespace Audio
} // namespace Sk8

#endif // OFFBOARD_GENERATED_ATTRIBSYS_CLASSES_OFFBOARD_VAULT_TYPES_H
