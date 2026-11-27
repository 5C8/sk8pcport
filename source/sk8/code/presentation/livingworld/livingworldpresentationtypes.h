// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Replay data types of the living world presentation: the per-entity replay record and the
/// blend pose data blocks.

#ifndef PRESENTATION_LIVINGWORLD_LIVINGWORLDPRESENTATIONTYPES_H
#define PRESENTATION_LIVINGWORLD_LIVINGWORLDPRESENTATIONTYPES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "assman/assetid.h"
#include "livingworld/entity/livingworldentitytypes.h"
#include "rw/math/vpu/quatpos.h"

namespace Sk8 {
namespace LivingWorld {

struct tLivingWorldReplayBlendPoseBufferGroup; // defined below

/// The blend pose data of a recorded frame: the pose buffer groups and the pose tokens.
struct tLivingWorldBlendPoseDataBlock
{
    int BlendPoseGroupCount;
    const tLivingWorldReplayBlendPoseBufferGroup *BlendPoseGroupData;
    unsigned int BlendPoseTokenCount;
    const unsigned int *BlendPoseTokenArray;

    // 0x82E8C900
    tLivingWorldBlendPoseDataBlock()
    : BlendPoseGroupCount(0),
          BlendPoseGroupData(NULL),
          BlendPoseTokenCount(0),
          BlendPoseTokenArray(NULL)
    {
    }
};

/// Where an entity's blend pose tokens start in the token array, and how many there are.
struct tLivingWorldReplayBlendPoseTokenOffsets
{
    unsigned short BlendPoseTokenStartOffset;
    unsigned short NumBlendPoseTokens;

    // 0x82E8C8E8
    tLivingWorldReplayBlendPoseTokenOffsets()
    : BlendPoseTokenStartOffset(0),
          NumBlendPoseTokens(0)
    {
    }
};

/// The replay record of one living world entity: id, transform, model, recipe and colours, then
/// the pedestrian or the vehicle data (they share their storage).
struct tLivingWorldReplayData
{
    enum
    {
        kReplayColourIndexCount = 2,
    };

    tEntityLivingWorldID ID;
    rw::math::vpu::QuatPos Transform;
    unsigned __int64 ModelKey;
    assman::cAssetID RecipeID;
    unsigned char ColorIndex[2];
    union
    {
        tPedestrianReplayData PedestrianData;
        tVehicleReplayData VehicleData;
    };

    // 0x82E8C8A8
    tLivingWorldReplayData(tEntityLivingWorldID id, const rw::math::vpu::QuatPos &transform, unsigned __int64 modelKey, assman::cAssetID recipe, unsigned char colourIndex0, unsigned char colourIndex1)
    : ID(id),
      Transform(transform),
      ModelKey(modelKey),
      RecipeID(recipe)
    {
        ColorIndex[0] = colourIndex0;
        ColorIndex[1] = colourIndex1;
    }
};

} // namespace LivingWorld
} // namespace Sk8

namespace Sk8 {
namespace LivingWorld {

/// The blend pose token ranges of one living world replay pose (12 bytes): left hand, right hand and
/// face; tLivingWorldBlendPoseDataBlock points to an array of them.
struct tLivingWorldReplayBlendPoseBufferGroup
{
    tLivingWorldReplayBlendPoseTokenOffsets LeftHand;
    tLivingWorldReplayBlendPoseTokenOffsets RightHand;
    tLivingWorldReplayBlendPoseTokenOffsets Face;
};

} // namespace LivingWorld
} // namespace Sk8

#endif // PRESENTATION_LIVINGWORLD_LIVINGWORLDPRESENTATIONTYPES_H
