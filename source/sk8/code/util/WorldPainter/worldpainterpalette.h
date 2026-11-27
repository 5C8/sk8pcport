// (c) Electronic Arts. All Rights Reserved.

/// \file
/// WorldPainter::Palette: the world painter's region palette helpers, with the layer types and the palette
/// table-of-contents entry (types the PDB has without a source line; the static constants of the layer types are
/// defined in worldpainterpalette.cpp).

#ifndef UTIL_WORLDPAINTER_WORLDPAINTERPALETTE_H
#define UTIL_WORLDPAINTER_WORLDPAINTERPALETTE_H

#if defined _MSC_VER
    #pragma once
#endif

namespace WorldPainter {
namespace LayerType {

/// WorldPainter layer types: each describes one region grid painted in the WorldPainter editor by static constants (layer type
/// GUID, grid cells per side, quad tree depth = log2 of the grid size, cell width) and holds the region guid of its
/// instance (plus a test field in some). The Test, Temp and Again named ones are leftovers of the editor's tests; the others
/// are the audio, challenge, colour cube, district, front-end trigger, NPC, security guard and vehicle layers.
struct AnotherTestAgain
{
    static const __int64 ms_iLayerTypeGuid;
    static const int ms_iGridSize;
    static const int ms_iQuadSizeDepth;
    static const float ms_fGridElementWidth;
    __int64 m_iRegionGuid;
};

struct AnotherTestLayerType
{
    static const __int64 ms_iLayerTypeGuid;
    static const int ms_iGridSize;
    static const int ms_iQuadSizeDepth;
    static const float ms_fGridElementWidth;
    __int64 m_iRegionGuid;
    const char *m_szName;
    float m_fvDirection[2];
};

struct Audio_Ambience
{
    static const __int64 ms_iLayerTypeGuid;
    static const int ms_iGridSize;
    static const int ms_iQuadSizeDepth;
    static const float ms_fGridElementWidth;
    __int64 m_iRegionGuid;
};

struct Audio_Emitters
{
    static const __int64 ms_iLayerTypeGuid;
    static const int ms_iGridSize;
    static const int ms_iQuadSizeDepth;
    static const float ms_fGridElementWidth;
    __int64 m_iRegionGuid;
};

struct Audio_Reverb
{
    static const __int64 ms_iLayerTypeGuid;
    static const int ms_iGridSize;
    static const int ms_iQuadSizeDepth;
    static const float ms_fGridElementWidth;
    __int64 m_iRegionGuid;
};

struct ChallengeZone_Races
{
    static const __int64 ms_iLayerTypeGuid;
    static const int ms_iGridSize;
    static const int ms_iQuadSizeDepth;
    static const float ms_fGridElementWidth;
    __int64 m_iRegionGuid;
};

struct ColourCube
{
    static const __int64 ms_iLayerTypeGuid;
    static const int ms_iGridSize;
    static const int ms_iQuadSizeDepth;
    static const float ms_fGridElementWidth;
    __int64 m_iRegionGuid;
};

struct Districts
{
    static const __int64 ms_iLayerTypeGuid;
    static const int ms_iGridSize;
    static const int ms_iQuadSizeDepth;
    static const float ms_fGridElementWidth;
    __int64 m_iRegionGuid;
};

struct FE_LocationTriggers
{
    static const __int64 ms_iLayerTypeGuid;
    static const int ms_iGridSize;
    static const int ms_iQuadSizeDepth;
    static const float ms_fGridElementWidth;
    __int64 m_iRegionGuid;
};

struct LastTempLayerType
{
    static const __int64 ms_iLayerTypeGuid;
    static const int ms_iGridSize;
    static const int ms_iQuadSizeDepth;
    static const float ms_fGridElementWidth;
    __int64 m_iRegionGuid;
    int m_iTestData;
};

struct NPC_Census
{
    static const __int64 ms_iLayerTypeGuid;
    static const int ms_iGridSize;
    static const int ms_iQuadSizeDepth;
    static const float ms_fGridElementWidth;
    __int64 m_iRegionGuid;
};

struct NPC_ClassProbabilities
{
    static const __int64 ms_iLayerTypeGuid;
    static const int ms_iGridSize;
    static const int ms_iQuadSizeDepth;
    static const float ms_fGridElementWidth;
    __int64 m_iRegionGuid;
};

struct OneTestAgain
{
    static const __int64 ms_iLayerTypeGuid;
    static const int ms_iGridSize;
    static const int ms_iQuadSizeDepth;
    static const float ms_fGridElementWidth;
    __int64 m_iRegionGuid;
};

struct SecurityGuardAreas
{
    static const __int64 ms_iLayerTypeGuid;
    static const int ms_iGridSize;
    static const int ms_iQuadSizeDepth;
    static const float ms_fGridElementWidth;
    __int64 m_iRegionGuid;
};

struct TempTestLayerType
{
    static const __int64 ms_iLayerTypeGuid;
    static const int ms_iGridSize;
    static const int ms_iQuadSizeDepth;
    static const float ms_fGridElementWidth;
    __int64 m_iRegionGuid;
    int m_iLastTestRegion1;
};

struct Test1
{
    static const __int64 ms_iLayerTypeGuid;
    static const int ms_iGridSize;
    static const int ms_iQuadSizeDepth;
    static const float ms_fGridElementWidth;
    __int64 m_iRegionGuid;
};

struct TestLayerType
{
    static const __int64 ms_iLayerTypeGuid;
    static const int ms_iGridSize;
    static const int ms_iQuadSizeDepth;
    static const float ms_fGridElementWidth;
    __int64 m_iRegionGuid;
    int m_iTestValue;
};

struct Vehicle_Census
{
    static const __int64 ms_iLayerTypeGuid;
    static const int ms_iGridSize;
    static const int ms_iQuadSizeDepth;
    static const float ms_fGridElementWidth;
    __int64 m_iRegionGuid;
};

struct Vehicle_ClassProbabilities
{
    static const __int64 ms_iLayerTypeGuid;
    static const int ms_iGridSize;
    static const int ms_iQuadSizeDepth;
    static const float ms_fGridElementWidth;
    __int64 m_iRegionGuid;
};

} // namespace LayerType

namespace Palette {

/// Table-of-contents entry of a WorldPainter palette: region name, region guid and the pointer to its data.
struct TOC
{
    const char *m_szRegionName;
    __int64 m_iRegionGuid;
    void *m_pRegionData;
};

enum
{
    kNumTOCEntries = 140,   ///< Entries in kaTOC.
};

/// The palette's table of contents: name, GUID and data of every region (defined in
/// worldpainterpalette.cpp).
extern const TOC kaTOC[kNumTOCEntries];

/**
  \brief The region id held in a region guid: its high 32 bits.
*/
// 0x830A2E18
inline int RegionGuidToID(__int64 iRegionGuid)
{
    return (int)((unsigned __int64)iRegionGuid >> 32);
}

} // namespace Palette
} // namespace WorldPainter

#endif // UTIL_WORLDPAINTER_WORLDPAINTERPALETTE_H
