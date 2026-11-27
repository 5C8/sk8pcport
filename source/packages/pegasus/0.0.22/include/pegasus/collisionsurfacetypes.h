// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Collision surface types (audio, physics, pattern) and cSurfaceID, their 16-bit packing per collision triangle.

#ifndef PEGASUS_COLLISIONSURFACETYPES_H
#define PEGASUS_COLLISIONSURFACETYPES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/base/detail/hosttype.h"   // RwInt32
#include "rw/core/debug/debug.h"

namespace pegasus {

/// Surface types the audio system distinguishes for a material.
enum tAudioSurfaceType
{
    eAudioSurfaceType_Undefined = 0,
    eAudioSurfaceType_AsphaltSmooth = 1,
    eAudioSurfaceType_AsphaltRough = 2,
    eAudioSurfaceType_ConcretePolished = 3,
    eAudioSurfaceType_ConcreteRough = 4,
    eAudioSurfaceType_ConcreteAggregate = 5,
    eAudioSurfaceType_WoodRamp = 6,
    eAudioSurfaceType_Plywood = 7,
    eAudioSurfaceType_Dirt = 8,
    eAudioSurfaceType_Metal = 9,
    eAudioSurfaceType_Grass = 10,
    eAudioSurfaceType_MetalSolidRound1 = 11,
    eAudioSurfaceType_MetalSolidRound1Up = 12,
    eAudioSurfaceType_MetalSolidRound2 = 13,
    eAudioSurfaceType_MetalSolidSquare1 = 14,
    eAudioSurfaceType_MetalSolidSquare2 = 15,
    eAudioSurfaceType_MetalHollowRound1 = 16,
    eAudioSurfaceType_MetalHollowRound1Dead = 17,
    eAudioSurfaceType_MetalHollowRound1Dn = 18,
    eAudioSurfaceType_MetalHollowRound2 = 19,
    eAudioSurfaceType_MetalHollowRound2Dead = 20,
    eAudioSurfaceType_MetalHollowRound2Dn = 21,
    eAudioSurfaceType_MetalHollowRound3 = 22,
    eAudioSurfaceType_MetalHollowRound4 = 23,
    eAudioSurfaceType_MetalHollowSquare1 = 24,
    eAudioSurfaceType_MetalHollowSquare2 = 25,
    eAudioSurfaceType_MetalHollowSquare3 = 26,
    eAudioSurfaceType_MetalHollowSquare3Dead = 27,
    eAudioSurfaceType_MetalHollowSquare4 = 28,
    eAudioSurfaceType_MetalHollow1 = 29,
    eAudioSurfaceType_MetalHollow2 = 30,
    eAudioSurfaceType_MetalSheet = 31,
    eAudioSurfaceType_MetalComplex1 = 32,
    eAudioSurfaceType_MetalComplex2 = 33,
    eAudioSurfaceType_MetalComplex3 = 34,
    eAudioSurfaceType_MetalComplex4 = 35,
    eAudioSurfaceType_MetalComplex5 = 36,
    eAudioSurfaceType_MetalComplex6 = 37,
    eAudioSurfaceType_MetalComplex7 = 38,
    eAudioSurfaceType_MetalComplex8 = 39,
    eAudioSurfaceType_MetalComplexDebris = 40,
    eAudioSurfaceType_Wood1 = 41,
    eAudioSurfaceType_Wood1Up = 42,
    eAudioSurfaceType_Wood2 = 43,
    eAudioSurfaceType_Wood3 = 44,
    eAudioSurfaceType_Wood3Up = 45,
    eAudioSurfaceType_Wood4 = 46,
    eAudioSurfaceType_Plastic1 = 47,
    eAudioSurfaceType_Plastic2 = 48,
    eAudioSurfaceType_Plastic3 = 49,
    eAudioSurfaceType_Plastic4 = 50,
    eAudioSurfaceType_GlassThickLarge = 51,
    eAudioSurfaceType_GlassThinSmall = 52,
    eAudioSurfaceType_ConcreteCurb = 53,
    eAudioSurfaceType_ConcreteBench = 54,
    eAudioSurfaceType_Leaves = 55,
    eAudioSurfaceType_Bush = 56,
    eAudioSurfaceType_Pottery = 57,
    eAudioSurfaceType_Paper = 58,
    eAudioSurfaceType_Cardboard = 59,
    eAudioSurfaceType_GarbageBag = 60,
    eAudioSurfaceType_GarbageSpill = 61,
    eAudioSurfaceType_Bottle = 62,
    eAudioSurfaceType_TileCeramic = 63,
    eAudioSurfaceType_MarbleOrSlate = 64,
    eAudioSurfaceType_BrickSmooth = 65,
    eAudioSurfaceType_BrickCoarse = 66,
    eAudioSurfaceType_ManholeMetal = 67,
    eAudioSurfaceType_MetalGrateSewer = 68,
    eAudioSurfaceType_MetalGratePlanter = 69,
    eAudioSurfaceType_DeepSnow = 70,
    eAudioSurfaceType_PackedSnow = 71,
    eAudioSurfaceType_Ice = 72,
    kAudioSurfaceTypeCount = 73,
};

/// Surface types the physics distinguishes for a material (smooth, rough, slow, slippery, ...).
enum tPhysicsSurfaceType
{
    ePhysicsSurfaceType_Undefined = 0,
    ePhysicsSurfaceType_Smooth = 1,
    ePhysicsSurfaceType_Rough = 2,
    ePhysicsSurfaceType_Slow = 3,
    ePhysicsSurfaceType_Slippery = 4,
    ePhysicsSurfaceType_VerySlow = 5,
    ePhysicsSurfaceType_Unrideable = 6,
    ePhysicsSurfaceType_DoNotAlign = 7,
    ePhysicsSurfaceType_Stair = 8,
    kPhysicsSurfaceTypeCount = 9,
};

/// Surface patterns a material can be drawn with (cracks, squares, tiles, bricks, slats, ...).
enum tSurfacePatternType
{
    eSurfacePatternType_None = 0,
    eSurfacePatternType_SpiderCrack = 1,
    eSurfacePatternType_Square2x2 = 2,
    eSurfacePatternType_Square4x4 = 3,
    eSurfacePatternType_Square8x8 = 4,
    eSurfacePatternType_Square12x12 = 5,
    eSurfacePatternType_Square24x24 = 6,
    eSurfacePatternType_IrregularSmall = 7,
    eSurfacePatternType_IrregularMedium = 8,
    eSurfacePatternType_IrregularLarge = 9,
    eSurfacePatternType_Slats = 10,
    eSurfacePatternType_Sidewalk = 11,
    eSurfacePatternType_BrickTileRandomSize = 12,
    eSurfacePatternType_MiniTile = 13,
    eSurfacePatternType_Special1 = 14,
    eSurfacePatternType_Special2 = 15,
    kSurfacePatternTypeCount = 16,
};

/// Packs and unpacks the surface ID stored per collision triangle: audio surface type in bits 0-6,
/// physics surface type in bits 7-11, surface pattern in bits 12-15.
class cSurfaceID
{
    typedef unsigned short tSurfaceID;
    typedef tAudioSurfaceType tAudio;
    typedef tPhysicsSurfaceType tPhysics;
    typedef tSurfacePatternType tPattern;
public:
    static const unsigned int kSurfaceIDSize = sizeof(tSurfaceID);
private:
    static const unsigned int kAudioSize = 7;
    static const unsigned int kMaxAudio = (1 << kAudioSize) - 1;
    static const unsigned int kAudioPosition = 0;
    static const unsigned int kAudioMask = kMaxAudio << kAudioPosition;
    static const unsigned int kPhysicsSize = 5;
    static const unsigned int kMaxPhysics = (1 << kPhysicsSize) - 1;
    static const unsigned int kPhysicsPosition = kAudioPosition + kAudioSize;
    static const unsigned int kPhysicsMask = kMaxPhysics << kPhysicsPosition;
    static const unsigned int kPatternSize = 4;
    static const unsigned int kMaxPattern = (1 << kPatternSize) - 1;
    static const unsigned int kPatternPosition = kPhysicsPosition + kPhysicsSize;
    static const unsigned int kPatternMask = kMaxPattern << kPatternPosition;

public:
    /**
      \brief Packs the three surface types into one surface ID.
      \param eAudio    Audio surface type (7 bits).
      \param ePhysics  Physics surface type (5 bits).
      \param ePattern  Surface pattern (4 bits).
      \return          The packed surface ID.
    */
    // 0x829E5CD0
    static unsigned short GetSurfaceID(const tAudioSurfaceType eAudio, const tPhysicsSurfaceType ePhysics, const tSurfacePatternType ePattern)
    {
        rwASSERT(eAudio <= (RwInt32)kMaxAudio);
        rwASSERT(ePhysics <= (RwInt32)kMaxPhysics);
        rwASSERT(ePattern <= (RwInt32)kMaxPattern);
        return (unsigned short)((ePattern << kPatternPosition) | (ePhysics << kPhysicsPosition) | (eAudio << kAudioPosition));
    }

    /**
      \brief Unpacks the audio surface type of a surface ID.
    */
    // 0x82D04DA8
    static tAudioSurfaceType GetAudioSurface(const unsigned short SurfaceID)
    {
        return (tAudioSurfaceType)((SurfaceID & kAudioMask) >> kAudioPosition);
    }

    /**
      \brief Unpacks the physics surface type of a surface ID.
    */
    // 0x82A3A7C8
    static tPhysicsSurfaceType GetPhysicsSurface(const unsigned short SurfaceID)
    {
        return (tPhysicsSurfaceType)((SurfaceID & kPhysicsMask) >> kPhysicsPosition);
    }

    /**
      \brief Unpacks the surface pattern of a surface ID.
    */
    // 0x82D04DB8
    static tSurfacePatternType GetSurfacePattern(const unsigned short SurfaceID)
    {
        return (tSurfacePatternType)((SurfaceID & kPatternMask) >> kPatternPosition);
    }
};

} // namespace pegasus

#endif // PEGASUS_COLLISIONSURFACETYPES_H
