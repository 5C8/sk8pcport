// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::ArenaStatsMan: debug overlay with the memory statistics of the loaded art arenas.

#ifndef UTIL_ARENASTATSMAN_H
#define UTIL_ARENASTATSMAN_H

#if defined _MSC_VER
    #pragma once
#endif

class cArena;
namespace rw {

class ResourceDescriptor;
namespace core {
namespace arena {

class Arena;

} // namespace arena
} // namespace core
} // namespace rw

namespace Sk8 {

/// Debug overlay of the memory art assets use, per group of arenas (World, characters, front end). AddArena and RemoveArena add
/// or subtract the pegasus statistics (pegasus::tStatsData) of an arena to the sums of its group, which GetStatsGroup picks from
/// the memory category the arena was loaded into; UpdateDisplayCategories rolls the sums up into the display categories next to
/// the category's total, high water mark and limit (xcore::XAllocator), and Render draws them in megabytes with the debug font
/// while the console variable Asset_ArtStats / kArenaStatsDisplayMode names a group (kArenaStatsVerbose adds the counts and
/// sizes of the individual object types).
class ArenaStatsMan
{
public:
    /// The groups of arenas the statistics are kept for, one per memory category the arenas are loaded into (WorldStream,
    /// CharMarquee, CharLW, CharVehicle, CharCAC, FE); kStatsGroup_Unknown for any other category.
    enum eStatsGroup
    {
        kStatsGroup_Unknown = -1,
        kStatsGroup_World = 0,
        kStatsGroup_CharMarquee = 1,
        kStatsGroup_CharLW = 2,
        kStatsGroup_CharVehicle = 3,
        kStatsGroup_CharCAC = 4,
        kStatsGroup_FE = 5,
        kStatsGroup_NUM = 6,
    };

    /// The memory totals shown for a group: allocated size, high water mark and limit of its memory category.
    enum eDisplayTotals
    {
        kDT_Total = 0,
        kDT_HighWater = 1,
        kDT_Limit = 2,
        kDT_NUM = 3,
    };

    /// The display categories the pegasus statistics are rolled up into; Untracked is what the memory category holds beyond the
    /// others.
    enum eDisplayCategories
    {
        kDC_RenderGeo = 0,
        kDC_Collision = 1,
        kDC_Texture = 2,
        kDC_LightMap = 3,
        kDC_Other = 4,
        kDC_Untracked = 5,
        kDC_NUM = 6,
    };

    /// The verbose rows: counts and sizes of the individual object types in each display category.
    enum eDisplayCategoriesVerbose
    {
        kDCVerbose_RenderGeo_NumInstances = 0,
        kDCVerbose_RenderGeo_NumTris = 1,
        kDCVerbose_RenderGeo_NumVerts = 2,
        kDCVerbose_RenderGeo_NumIndices = 3,
        kDCVerbose_Collision_NumCMesh = 4,
        kDCVerbose_Collision_NumCVerts = 5,
        kDCVerbose_Texture_NumDiffuse = 6,
        kDCVerbose_Texture_Diffuse = 7,
        kDCVerbose_Texture_NumNormal = 8,
        kDCVerbose_Texture_Normal = 9,
        kDCVerbose_Texture_NumSpec = 10,
        kDCVerbose_Texture_Spec = 11,
        kDCVerbose_LightMap_NumPages = 12,
        kDCVerbose_Other_NumAIPath = 13,
        kDCVerbose_Other_AIPath = 14,
        kDCVerbose_Other_NumRAIN = 15,
        kDCVerbose_Other_RAIN = 16,
        kDCVerbose_Other_NumLION = 17,
        kDCVerbose_Other_LION = 18,
        kDCVerbose_Other_NumNavMesh = 19,
        kDCVerbose_Other_NavMesh = 20,
        kDCVerbose_Other_NumWPTile = 21,
        kDCVerbose_Other_WPTile = 22,
        kDCVerbose_Other_BookKeeping = 23,
        kDCVerbose_NUM = 24,
    };

    /// Whether a verbose row is shown as a size (in megabytes) or as a count.
    enum eDisplayCategoriesVerboseType
    {
        kDCVerboseType_Size = 0,
        kDCVerboseType_Count = 1,
        kDCVerboseType_NUM = 2,
    };

    /// The name shown in the title of a stats group.
    struct tArenaStatsDisplayName
    {
        ArenaStatsMan::eStatsGroup mStatsGroup;
        const char *mStatsName;
    };

private:
    static ArenaStatsMan::tArenaStatsDisplayName mArenaStatsNames[6];
    unsigned int mNumArenas;
    unsigned int mStats[6][77];
    static const char *mDisplayTotalsNames[3];
    static const char *mDisplayCategoriesNames[6];
    static const char *mDisplayCategoriesVerboseNames[24];
    static ArenaStatsMan::eDisplayCategoriesVerboseType mDisplayCategoriesVerboseTypes[24];
    unsigned int mDisplayTotalsValues[6][3];
    unsigned int mDisplayCategoriesValues[6][6];
    unsigned int mDisplayCategoriesVerboseValues[6][24];

public:
    ArenaStatsMan();

    void AddArena(cArena *arena);

    void RemoveArena(cArena *arena);

    void Render(float fStartX, float fStartY);

    bool DisplayEnabled() const;

private:
    ArenaStatsMan::eStatsGroup GetStatsGroup(rw::core::arena::Arena *pArena) const;

    void UpdateDisplayCategories(ArenaStatsMan::eStatsGroup group);

    unsigned int GetStatsSize(int *pegasus_stats);

    void PrintStatsSize(int *pegasus_stats);

    void PrintResrouceSize(rw::ResourceDescriptor &resDesc);
};

} // namespace Sk8

#endif // UTIL_ARENASTATSMAN_H
