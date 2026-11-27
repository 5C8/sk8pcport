// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ArenaStatsMan: debug overlay of the memory art asset arenas use, per memory category.

#include "arenastatsman.h"

#include "assets/gameassetmanager.h"
#include "assets/gameassets.h"
#include "pegasus/statsdata.h"
#include "render/font/font.h"
#include "render/font/fontmanager.h"
#include "render/graphicsman.h"
#include "render/renderman.h"
#include "render/xbox2graphicsman.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/core/confman/consolevarman.h"
#include "scaffold/core/memory/memcategories.h"

/// game types.
enum eArenaStatsDisplayMode
{
    eArenaStatsDisplayMode_World = 0,
    eArenaStatsDisplayMode_CharMarquee = 1,
    eArenaStatsDisplayMode_CharLW = 2,
    eArenaStatsDisplayMode_CharVehicle = 3,
    eArenaStatsDisplayMode_CharCAC = 4,
    eArenaStatsDisplayMode_FE = 5,
    eArenaStatsDisplayMode_Off = 6,
    eArenaStatsDisplayMode_NUM = 7,
};


typedef SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> > XAllocatorSingleton;
typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > GameAssetManagerSingleton;

/// The display modes of kArenaStatsDisplayMode: one per stats group (the order of mArenaStatsNames), then Off.
enum { kArenaStatsDisplayMode_Off = Sk8::ArenaStatsMan::kStatsGroup_NUM };

/// Bytes per megabyte: the overlay shows sizes in megabytes.
#define ARENASTATS_BYTES_PER_MB (1024.0f * 1024.0f)

/// Horizontal offset of the value column from the name column, in screen units
/// (the names are left aligned at the start position, the values at this offset).
#define ARENASTATS_VALUE_COLUMN 120.0f

// The console variables sit on the lines the binary's initializers have (49 and 51); the
// display names follow them.

static cVarEnumRef kArenaStatsDisplayMode("Asset_ArtStats", "kArenaStatsDisplayMode", "Display Mode", kArenaStatsDisplayMode_Off, "World,CharMarquee,CharLW,CharVehicle,CharCAC,FE,Off", NULL);

static cVarBoolRef kArenaStatsVerbose("Asset_ArtStats", "kArenaStatsVerbose", "Verbose", false, NULL);

namespace Sk8 {

const char *ArenaStatsMan::mDisplayTotalsNames[3] = { "Total", "HighWater", "Limit" };
const char *ArenaStatsMan::mDisplayCategoriesNames[6] = { "RenderGeo", "Collision", "Texture", "LightMap", "Other", "Untracked" };
const char *ArenaStatsMan::mDisplayCategoriesVerboseNames[24] = {
    "NumInstances", "NumTris", "NumVerts", "NumIndices",
    "NumCMesh", "NumCVerts",
    "NumDiffuse", "Diffuse", "NumNormal", "Normal", "NumSpec", "Spec",
    "NumPages",
    "NumAIPath", "AIPath", "NumRAIN", "RAIN", "NumLION", "LION", "NumNavMesh", "NavMesh", "NumWPTile", "WPTile", "BookKeeping"
};
ArenaStatsMan::eDisplayCategoriesVerboseType ArenaStatsMan::mDisplayCategoriesVerboseTypes[24] = {
    // RenderGeo
    kDCVerboseType_Count, kDCVerboseType_Count, kDCVerboseType_Count, kDCVerboseType_Count,
    // Collision
    kDCVerboseType_Count, kDCVerboseType_Count,
    // Texture
    kDCVerboseType_Count, kDCVerboseType_Size, kDCVerboseType_Count, kDCVerboseType_Size, kDCVerboseType_Count, kDCVerboseType_Size,
    // LightMap
    kDCVerboseType_Count,
    // Other
    kDCVerboseType_Count, kDCVerboseType_Size, kDCVerboseType_Count, kDCVerboseType_Size, kDCVerboseType_Count, kDCVerboseType_Size,
    kDCVerboseType_Count, kDCVerboseType_Size, kDCVerboseType_Count, kDCVerboseType_Size, kDCVerboseType_Size
};
ArenaStatsMan::tArenaStatsDisplayName ArenaStatsMan::mArenaStatsNames[6] = {
    { kStatsGroup_World, "World" },
    { kStatsGroup_CharMarquee, "CharMarquee" },
    { kStatsGroup_CharLW, "CharLW" },
    { kStatsGroup_CharVehicle, "CharVehicle" },
    { kStatsGroup_CharCAC, "CharCAC" },
    { kStatsGroup_FE, "FE" }
};

/**
  \brief Starts with no arenas and all statistics zero.
*/
// 0x830A4108
ArenaStatsMan::ArenaStatsMan()
{
    mNumArenas = 0;

    rw::core::stdc::MemClear(mStats, sizeof(mStats));
    rw::core::stdc::MemClear(mDisplayTotalsValues, sizeof(mDisplayTotalsValues));
    rw::core::stdc::MemClear(mDisplayCategoriesValues, sizeof(mDisplayCategoriesValues));
    rw::core::stdc::MemClear(mDisplayCategoriesVerboseValues, sizeof(mDisplayCategoriesVerboseValues));
}

/**
  \brief Finds the stats group of an arena from the memory category it was allocated in.
         The world group is the WorldStream category; the character and front end groups have
         categories of their own names.
  \param pArena  The arena.
  \return        The group, or kStatsGroup_Unknown when the category has none.
*/
// 0x830BC608
ArenaStatsMan::eStatsGroup ArenaStatsMan::GetStatsGroup(rw::core::arena::Arena *pArena) const
{
    // The arena's memory category tells which kind of asset it holds.
    xcore::MemCategoryID catID = XAllocatorSingleton::Get().GetCategory(pArena);
    eStatsGroup group = kStatsGroup_Unknown;

    switch (catID.GetID())
    {
        case _kCategoryIndex_WorldStream:
            group = kStatsGroup_World;
            break;
        case _kCategoryIndex_CharMarquee:
            group = kStatsGroup_CharMarquee;
            break;
        case _kCategoryIndex_CharLW:
            group = kStatsGroup_CharLW;
            break;
        case _kCategoryIndex_CharVehicle:
            group = kStatsGroup_CharVehicle;
            break;
        case _kCategoryIndex_CharCAC:
            group = kStatsGroup_CharCAC;
            break;
        case _kCategoryIndex_FE:
            group = kStatsGroup_FE;
            break;
        default:
            break;
    }

    return group;
}

/**
  \brief Adds up the byte sizes in a pegasus statistics block (eDiffuseSize to eRenderMaterialSize).
         The counts before them and the eJunk entry after them are not sizes.
         (The summed sizes are what the arena's objects occupy; the arena header and
         alignment padding are not in them.)
  \param pegasus_stats  The statistics, indexed by pegasus::tStatsData::eStats.
  \return               The total size in bytes.
*/
// 0x830A4188
unsigned int ArenaStatsMan::GetStatsSize(int *pegasus_stats)
{
    return pegasus_stats[pegasus::tStatsData::eDiffuseSize]
        + pegasus_stats[pegasus::tStatsData::eAmbientSize]
        + pegasus_stats[pegasus::tStatsData::eNormalSize]
        + pegasus_stats[pegasus::tStatsData::eSpecularSize]
        + pegasus_stats[pegasus::tStatsData::eVertexBufferSize]
        + pegasus_stats[pegasus::tStatsData::eIndexBuffer16Size]
        + pegasus_stats[pegasus::tStatsData::eIndexBuffer32Size]
        + pegasus_stats[pegasus::tStatsData::eInstanceSize]
        + pegasus_stats[pegasus::tStatsData::eRModelSize]
        + pegasus_stats[pegasus::tStatsData::eRMeshSize]
        + pegasus_stats[pegasus::tStatsData::eCModelSize]
        + pegasus_stats[pegasus::tStatsData::eClusteredMeshSize]
        + pegasus_stats[pegasus::tStatsData::eCollisionBezierSize]
        + pegasus_stats[pegasus::tStatsData::eBoxVolumeSize]
        + pegasus_stats[pegasus::tStatsData::eAIPathSize]
        + pegasus_stats[pegasus::tStatsData::eRAINSize]
        + pegasus_stats[pegasus::tStatsData::eLIONSize]
        + pegasus_stats[pegasus::tStatsData::eNavMeshSize]
        + pegasus_stats[pegasus::tStatsData::eWorldPainterLayerSize]
        + pegasus_stats[pegasus::tStatsData::eWorldPainterQuadTreeSize]
        + pegasus_stats[pegasus::tStatsData::eWorldPainterDictionarySize]
        + pegasus_stats[pegasus::tStatsData::eBlendShapeSize]
        + pegasus_stats[pegasus::tStatsData::eBlendShapeVertexSize]
        + pegasus_stats[pegasus::tStatsData::eBlendShapeZeroDeltaSize]
        + pegasus_stats[pegasus::tStatsData::eSplineSize]
        + pegasus_stats[pegasus::tStatsData::eStatsSize]
        + pegasus_stats[pegasus::tStatsData::eWayPointSize]
        + pegasus_stats[pegasus::tStatsData::eDictionarySize]
        + pegasus_stats[pegasus::tStatsData::eMassiveSize]
        + pegasus_stats[pegasus::tStatsData::eLocationSize]
        + pegasus_stats[pegasus::tStatsData::eTableOfContentSize]
        + pegasus_stats[pegasus::tStatsData::eCollisionMaterialSize]
        + pegasus_stats[pegasus::tStatsData::eRenderMaterialSize];
}

/**
  \brief Prints the byte sizes in a pegasus statistics block, one line per kind of data.
  \param pegasus_stats  The statistics, indexed by pegasus::tStatsData::eStats.
*/
// 0x830A42E0
void ArenaStatsMan::PrintStatsSize(int *pegasus_stats)
{
    XCORE_SPAM("Pegasus Stats:\n");
    XCORE_SPAM("\teDiffuseSize\t\t\t\t= %d\n", pegasus_stats[pegasus::tStatsData::eDiffuseSize]);
    XCORE_SPAM("\teAmbientSize\t\t\t\t= %d\n", pegasus_stats[pegasus::tStatsData::eAmbientSize]);
    XCORE_SPAM("\teNormalSize\t\t\t\t\t= %d\n", pegasus_stats[pegasus::tStatsData::eNormalSize]);
    XCORE_SPAM("\teSpecularSize\t\t\t\t= %d\n", pegasus_stats[pegasus::tStatsData::eSpecularSize]);
    XCORE_SPAM("\teVertexBufferSize\t\t\t= %d\n", pegasus_stats[pegasus::tStatsData::eVertexBufferSize]);
    XCORE_SPAM("\teIndexBuffer16Size\t\t\t= %d\n", pegasus_stats[pegasus::tStatsData::eIndexBuffer16Size]);
    XCORE_SPAM("\teIndexBuffer32Size\t\t\t= %d\n", pegasus_stats[pegasus::tStatsData::eIndexBuffer32Size]);
    XCORE_SPAM("\teInstanceSize\t\t\t\t= %d\n", pegasus_stats[pegasus::tStatsData::eInstanceSize]);
    XCORE_SPAM("\teRModelSize\t\t\t\t\t= %d\n", pegasus_stats[pegasus::tStatsData::eRModelSize]);
    XCORE_SPAM("\teRMeshSize\t\t\t\t\t= %d\n", pegasus_stats[pegasus::tStatsData::eRMeshSize]);
    XCORE_SPAM("\teCModelSize\t\t\t\t\t= %d\n", pegasus_stats[pegasus::tStatsData::eCModelSize]);
    XCORE_SPAM("\teClusteredMeshSize\t\t\t= %d\n", pegasus_stats[pegasus::tStatsData::eClusteredMeshSize]);
    XCORE_SPAM("\teCollisionBezierSize\t\t= %d\n", pegasus_stats[pegasus::tStatsData::eCollisionBezierSize]);
    XCORE_SPAM("\teBoxVolumeSize\t\t\t\t= %d\n", pegasus_stats[pegasus::tStatsData::eBoxVolumeSize]);
    XCORE_SPAM("\teAIPathSize\t\t\t\t\t= %d\n", pegasus_stats[pegasus::tStatsData::eAIPathSize]);
    XCORE_SPAM("\teRAINSize\t\t\t\t\t= %d\n", pegasus_stats[pegasus::tStatsData::eRAINSize]);
    XCORE_SPAM("\teLIONSize\t\t\t\t\t= %d\n", pegasus_stats[pegasus::tStatsData::eLIONSize]);
    XCORE_SPAM("\teNavMeshSize\t\t\t\t= %d\n", pegasus_stats[pegasus::tStatsData::eNavMeshSize]);
    XCORE_SPAM("\teWorldPainterLayerSize\t\t= %d\n", pegasus_stats[pegasus::tStatsData::eWorldPainterLayerSize]);
    XCORE_SPAM("\teWorldPainterQuadTreeSize\t= %d\n", pegasus_stats[pegasus::tStatsData::eWorldPainterQuadTreeSize]);
    XCORE_SPAM("\teWorldPainterDictionarySize\t= %d\n", pegasus_stats[pegasus::tStatsData::eWorldPainterDictionarySize]);
    XCORE_SPAM("\teBlendShapeSize\t\t\t\t= %d\n", pegasus_stats[pegasus::tStatsData::eBlendShapeSize]);
    XCORE_SPAM("\teBlendShapeVertexSize\t\t= %d\n", pegasus_stats[pegasus::tStatsData::eBlendShapeVertexSize]);
    XCORE_SPAM("\teBlendShapeZeroDeltaSize\t= %d\n", pegasus_stats[pegasus::tStatsData::eBlendShapeZeroDeltaSize]);
    XCORE_SPAM("\teSplineSize\t\t\t\t\t= %d\n", pegasus_stats[pegasus::tStatsData::eSplineSize]);
    XCORE_SPAM("\teStatsSize\t\t\t\t\t= %d\n", pegasus_stats[pegasus::tStatsData::eStatsSize]);
    XCORE_SPAM("\teWayPointSize\t\t\t\t= %d\n", pegasus_stats[pegasus::tStatsData::eWayPointSize]);
    XCORE_SPAM("\teDictionarySize\t\t\t\t= %d\n", pegasus_stats[pegasus::tStatsData::eDictionarySize]);
    XCORE_SPAM("\teMassiveSize\t\t\t\t= %d\n", pegasus_stats[pegasus::tStatsData::eMassiveSize]);
    XCORE_SPAM("\teLocationSize\t\t\t\t= %d\n", pegasus_stats[pegasus::tStatsData::eLocationSize]);
    XCORE_SPAM("\teTableOfContentSize\t\t\t= %d\n", pegasus_stats[pegasus::tStatsData::eTableOfContentSize]);
    XCORE_SPAM("\teCollisionMaterialSize\t\t= %d\n", pegasus_stats[pegasus::tStatsData::eCollisionMaterialSize]);
    XCORE_SPAM("\teRenderMaterialSize\t\t\t= %d\n", pegasus_stats[pegasus::tStatsData::eRenderMaterialSize]);
}
/// \brief Prints the non-empty memory sizes of a resource descriptor, one line per base resource type.
// 0x830A4908
void ArenaStatsMan::PrintResrouceSize(rw::ResourceDescriptor &resDesc)
{
    XCORE_SPAM("Arena Resrouce Descriptor::\n");
    for (unsigned int memType = 0; memType < rw::BASERESOURCE_NUMBEROFBASERESOURCETYPES; ++memType)
    {
        const rw::BaseResourceDescriptor baseResDesc = resDesc.GetBaseResourceDescriptor(memType);
        if (baseResDesc.GetSize() != 0)
        {
            XCORE_SPAM("    MemType %d: = %d\n", memType, baseResDesc.GetSize());
        }
    }
}

/**
  \brief Adds the pegasus statistics of a loaded arena to the sums of its stats group.
  \param arena  The arena; ignored when it has no statistics of the current format or no group.
*/
// 0x830BF118
void ArenaStatsMan::AddArena(cArena *arena)
{
    rw::core::arena::Arena *rwArena = arena->GetRwArena();
    const pegasus::tStatsData *statsData = pegasus::tStatsData::GetFromArena(rwArena);

    if (statsData != NULL && statsData->m_pStats[pegasus::tStatsData::eVersion] == pegasus::tStatsData::eStatsVersion)
    {
        eStatsGroup group = GetStatsGroup(rwArena);
        if (group != kStatsGroup_Unknown)
        {
            // Everything after the type and version fields is summed.
            unsigned int *groupStats = mStats[group];
            for (unsigned int stat = pegasus::tStatsData::eDiffuseCount; stat < pegasus::tStatsData::eNumStats; ++stat)
            {
                groupStats[stat] += statsData->m_pStats[stat];
            }

            UpdateDisplayCategories(group);
        }
    }
}

/**
  \brief Subtracts the pegasus statistics of an arena being unloaded from the sums of its stats group.
  \param arena  The arena; ignored when it has no statistics of the current format or no group.
*/
// 0x830BF268
void ArenaStatsMan::RemoveArena(cArena *arena)
{
    rw::core::arena::Arena *rwArena = arena->GetRwArena();
    const pegasus::tStatsData *statsData = pegasus::tStatsData::GetFromArena(rwArena);

    if (statsData != NULL && statsData->m_pStats[pegasus::tStatsData::eVersion] == pegasus::tStatsData::eStatsVersion)
    {
        eStatsGroup group = GetStatsGroup(rwArena);
        if (group != kStatsGroup_Unknown)
        {
            unsigned int *groupStats = mStats[group];
            for (unsigned int stat = pegasus::tStatsData::eDiffuseCount; stat < pegasus::tStatsData::eNumStats; ++stat)
            {
                groupStats[stat] -= statsData->m_pStats[stat];
            }

            UpdateDisplayCategories(group);
        }
    }
}

/**
  \brief Whether the overlay is on (kArenaStatsDisplayMode names a stats group).
*/
// 0x830A49C0
bool ArenaStatsMan::DisplayEnabled() const
{
    return kArenaStatsDisplayMode != kArenaStatsDisplayMode_Off;
}

/**
  \brief Rolls the summed statistics of a stats group up into its display values: the memory totals of the group's
         memory category, the display categories and the verbose rows.
  \param group  The stats group.
*/
// 0x830BC7B8
void ArenaStatsMan::UpdateDisplayCategories(ArenaStatsMan::eStatsGroup group)
{
    const unsigned int *stats = mStats[group];

    xcore::MemCategoryID catID = xcore::kMemCategoryID_Undefined;
    switch (group)
    {
        case kStatsGroup_CharMarquee:
            catID = kMemCategory_CharMarquee;
            break;
        case kStatsGroup_CharLW:
            catID = kMemCategory_CharLW;
            break;
        case kStatsGroup_CharVehicle:
            catID = kMemCategory_CharVehicle;
            break;
        case kStatsGroup_CharCAC:
            catID = kMemCategory_CharCAC;
            break;
        case kStatsGroup_World:
            catID = kMemCategory_WorldStream;
            break;
        case kStatsGroup_FE:
            catID = kMemCategory_FE;
            break;
        default:
            break;
    }

    const xcore::tCategoryInfo *categoryInfo = XAllocatorSingleton::Get().GetCategoryInfo(catID);

    // Memory totals of the category: heap, physical and small block memory together.
    const unsigned int highWaterSize = categoryInfo->mMemStats[xcore::kMemType_Heap].mHighWaterSize
        + categoryInfo->mMemStats[xcore::kMemType_Physical].mHighWaterSize
        + categoryInfo->mMemStatsSmallBlock.mHighWaterSize;
    const unsigned int totalSize = categoryInfo->mMemStats[xcore::kMemType_Heap].mAllocSize
        + categoryInfo->mMemStats[xcore::kMemType_Physical].mAllocSize
        + categoryInfo->mMemStatsSmallBlock.mAllocSize;
    mDisplayTotalsValues[group][kDT_HighWater] = highWaterSize;
    mDisplayTotalsValues[group][kDT_Total] = totalSize;
    mDisplayTotalsValues[group][kDT_Limit] = categoryInfo->mLimit;

    // Display categories: the pegasus sizes by kind of data.
    mDisplayCategoriesValues[group][kDC_RenderGeo] = stats[pegasus::tStatsData::eVertexBufferSize]
        + stats[pegasus::tStatsData::eIndexBuffer16Size]
        + stats[pegasus::tStatsData::eIndexBuffer32Size]
        + stats[pegasus::tStatsData::eInstanceSize]
        + stats[pegasus::tStatsData::eRModelSize]
        + stats[pegasus::tStatsData::eRMeshSize]
        + stats[pegasus::tStatsData::eBlendShapeSize]
        + stats[pegasus::tStatsData::eBlendShapeVertexSize]
        + stats[pegasus::tStatsData::eBlendShapeZeroDeltaSize]
        + stats[pegasus::tStatsData::eRenderMaterialSize];
    mDisplayCategoriesValues[group][kDC_Collision] = stats[pegasus::tStatsData::eCModelSize]
        + stats[pegasus::tStatsData::eClusteredMeshSize]
        + stats[pegasus::tStatsData::eCollisionBezierSize]
        + stats[pegasus::tStatsData::eBoxVolumeSize]
        + stats[pegasus::tStatsData::eSplineSize]
        + stats[pegasus::tStatsData::eCollisionMaterialSize];
    mDisplayCategoriesValues[group][kDC_Texture] = stats[pegasus::tStatsData::eDiffuseSize]
        + stats[pegasus::tStatsData::eNormalSize]
        + stats[pegasus::tStatsData::eSpecularSize];
    mDisplayCategoriesValues[group][kDC_LightMap] = stats[pegasus::tStatsData::eAmbientSize];
    mDisplayCategoriesValues[group][kDC_Other] = stats[pegasus::tStatsData::eAIPathSize]
        + stats[pegasus::tStatsData::eRAINSize]
        + stats[pegasus::tStatsData::eLIONSize]
        + stats[pegasus::tStatsData::eNavMeshSize]
        + stats[pegasus::tStatsData::eWorldPainterLayerSize]
        + stats[pegasus::tStatsData::eWorldPainterQuadTreeSize]
        + stats[pegasus::tStatsData::eWorldPainterDictionarySize]
        + stats[pegasus::tStatsData::eStatsSize]
        + stats[pegasus::tStatsData::eWayPointSize]
        + stats[pegasus::tStatsData::eDictionarySize]
        + stats[pegasus::tStatsData::eMassiveSize]
        + stats[pegasus::tStatsData::eLocationSize]
        + stats[pegasus::tStatsData::eTableOfContentSize];
    // Whatever the category holds beyond the tracked data.
    mDisplayCategoriesValues[group][kDC_Untracked] = totalSize
        - mDisplayCategoriesValues[group][kDC_Texture]
        - mDisplayCategoriesValues[group][kDC_Other]
        - mDisplayCategoriesValues[group][kDC_LightMap]
        - mDisplayCategoriesValues[group][kDC_Collision]
        - mDisplayCategoriesValues[group][kDC_RenderGeo];

    // Verbose rows: counts and sizes of the individual object types.
    unsigned int *verbose = mDisplayCategoriesVerboseValues[group];
    verbose[kDCVerbose_RenderGeo_NumInstances] = stats[pegasus::tStatsData::eInstanceCount];
    verbose[kDCVerbose_RenderGeo_NumTris] = stats[pegasus::tStatsData::eRenderMeshTriangleCount];
    verbose[kDCVerbose_RenderGeo_NumVerts] = stats[pegasus::tStatsData::eVertexCount];
    verbose[kDCVerbose_RenderGeo_NumIndices] = stats[pegasus::tStatsData::eIndex16Count] + stats[pegasus::tStatsData::eIndex32Count];

    verbose[kDCVerbose_Collision_NumCMesh] = stats[pegasus::tStatsData::eClusteredMeshCount];
    verbose[kDCVerbose_Collision_NumCVerts] = stats[pegasus::tStatsData::eClusteredMeshVertexCount];

    verbose[kDCVerbose_Texture_NumDiffuse] = stats[pegasus::tStatsData::eDiffuseCount];
    verbose[kDCVerbose_Texture_Diffuse] = stats[pegasus::tStatsData::eDiffuseSize];
    verbose[kDCVerbose_Texture_NumNormal] = stats[pegasus::tStatsData::eNormalCount];
    verbose[kDCVerbose_Texture_Normal] = stats[pegasus::tStatsData::eNormalSize];
    verbose[kDCVerbose_Texture_NumSpec] = stats[pegasus::tStatsData::eSpecularCount];
    verbose[kDCVerbose_Texture_Spec] = stats[pegasus::tStatsData::eSpecularSize];

    verbose[kDCVerbose_LightMap_NumPages] = stats[pegasus::tStatsData::eAmbientCount];

    verbose[kDCVerbose_Other_NumAIPath] = stats[pegasus::tStatsData::eAIPathCount];
    verbose[kDCVerbose_Other_AIPath] = stats[pegasus::tStatsData::eAIPathSize];
    verbose[kDCVerbose_Other_NumRAIN] = stats[pegasus::tStatsData::eRAINCount];
    verbose[kDCVerbose_Other_RAIN] = stats[pegasus::tStatsData::eRAINSize];
    verbose[kDCVerbose_Other_NumLION] = stats[pegasus::tStatsData::eLIONCount];
    verbose[kDCVerbose_Other_LION] = stats[pegasus::tStatsData::eLIONSize];
    verbose[kDCVerbose_Other_NumNavMesh] = stats[pegasus::tStatsData::eNavMeshCount];
    verbose[kDCVerbose_Other_NavMesh] = stats[pegasus::tStatsData::eNavMeshSize];
    verbose[kDCVerbose_Other_NumWPTile] = stats[pegasus::tStatsData::eWorldPainterLayerCount];
    verbose[kDCVerbose_Other_WPTile] = stats[pegasus::tStatsData::eWorldPainterLayerSize]
        + stats[pegasus::tStatsData::eWorldPainterQuadTreeSize]
        + stats[pegasus::tStatsData::eWorldPainterDictionarySize];
    verbose[kDCVerbose_Other_BookKeeping] = stats[pegasus::tStatsData::eStatsSize]
        + stats[pegasus::tStatsData::eDictionarySize]
        + stats[pegasus::tStatsData::eTableOfContentSize];
}

// The blank lines below keep the assert in Render on the line the binary passes (483).




































/**
  \brief Draws the overlay of the stats group kArenaStatsDisplayMode names with the debug font: the title, the
         memory totals (red when over the limit), the display categories and, with kArenaStatsVerbose, the verbose rows.
  \param fStartX  Left edge, in screen space.
  \param fStartY  Top edge, in screen space.
*/
// 0x830BF3B8
void ArenaStatsMan::Render(float fStartX, float fStartY)
{
    if (kArenaStatsDisplayMode == kArenaStatsDisplayMode_Off)
        return;
    using namespace Render;
    // The overlay is drawn in screen space.
    XCORE_ASSERT(GfxMan->GetCurrentCameraIndex()==CAMERAIDX_ORTHO_SCREENSPACE);

    Render::cFont *font = GfxMan->fontMan->GetDebugFont();
    font->SetColor(xcore::tRGBA::kYellow);
    font->SetDrawShadow(true);
    const float lineHeight = font->GetMaxCharHeight();
    const float valueX = fStartX + ARENASTATS_VALUE_COLUMN;

    const eStatsGroup group = mArenaStatsNames[kArenaStatsDisplayMode].mStatsGroup;
    if (group == kStatsGroup_World && GameAssetManagerSingleton::Get().GetLimitMemory())
        font->Textf(fStartX, fStartY, "%s STATS (Limited)", mArenaStatsNames[kArenaStatsDisplayMode].mStatsName);
    else
        font->Textf(fStartX, fStartY, "%s STATS", mArenaStatsNames[kArenaStatsDisplayMode].mStatsName);

    float y = fStartY + lineHeight * 2.0f;
    UpdateDisplayCategories(group);

    for (unsigned int total = 0; total < kDT_NUM; ++total)
    {
        font->SetColor(xcore::tRGBA::kYellow);
        switch (total)
        {
            case kDT_Total:
                if (mDisplayTotalsValues[group][kDT_Total] > mDisplayTotalsValues[group][kDT_Limit])
                    font->SetColor(xcore::tRGBA::kRed);
                break;
            case kDT_HighWater:
                if (mDisplayTotalsValues[group][kDT_HighWater] > mDisplayTotalsValues[group][kDT_Limit])
                    font->SetColor(xcore::tRGBA::kRed);
                break;
            default:
                break;
        }

        font->Text(fStartX, y, mDisplayTotalsNames[total]);
        font->Textf(valueX, y, "= %-6.2fMB", (float)mDisplayTotalsValues[group][total] / ARENASTATS_BYTES_PER_MB);
        y += lineHeight;
    }

    y += lineHeight * 2.0f;
    font->SetColor(xcore::tRGBA::kYellow);
    for (unsigned int category = 0; category < kDC_NUM; ++category)
    {
        font->Text(fStartX, y, mDisplayCategoriesNames[category]);
        font->Textf(valueX, y, "= %-6.2fMB", (float)mDisplayCategoriesValues[group][category] / ARENASTATS_BYTES_PER_MB);
        y += lineHeight;
    }

    if (kArenaStatsVerbose)
    {
        y += lineHeight;
        for (unsigned int row = 0; row < kDCVerbose_NUM; ++row)
        {
            font->Text(fStartX, y, mDisplayCategoriesVerboseNames[row]);
            switch (mDisplayCategoriesVerboseTypes[row])
            {
                case kDCVerboseType_Size:
                    font->Textf(valueX, y, "= %-6.2fMB", (float)mDisplayCategoriesVerboseValues[group][row] / ARENASTATS_BYTES_PER_MB);
                    break;
                case kDCVerboseType_Count:
                    font->Textf(valueX, y, "= %d", mDisplayCategoriesVerboseValues[group][row]);
                    break;
                default:
                    break;
            }
            y += lineHeight;
        }
    }
}

} // namespace Sk8

// No PDB source line; formerly in the generator's copy of the unit file (utility_lib.cpp).
namespace Sk8 {

/// Names of the Pegasus (world data) statistics. No code or data in the binary refers to it (0x844731C8).
const char *PegasusStatsNames[77] = {
    "Type",
    "Version",
    "DiffuseCount",
    "AmbientCount",
    "NormalCount",
    "SpecularCount",
    "VertexCount",
    "Index16Count",
    "Index32Count",
    "IndexBuffer16Count",
    "IndexBuffer32Count",
    "InstanceCount",
    "RModelCount",
    "RMeshCount",
    "CModelCount",
    "ClusteredMeshCount",
    "ClusteredMeshClusterCount",
    "ClusteredMeshVertexCount",
    "CollisionBezierCount",
    "BoxVolumeCount",
    "ClusteredMeshTriangleCount",
    "RenderMeshTriangleCount",
    "AIPathCount",
    "RAINCount",
    "LIONCount",
    "NavMeshCount",
    "WorldPainterLayerCount",
    "WorldPainterQuadTreeCount",
    "WorldPainterDictionaryCount",
    "BlendShapeCount",
    "BlendShapeVertexCount",
    "BlendShapeZeroDeltaCount",
    "SplineCount",
    "SplineHeaderCount",
    "SplineSegmentCount",
    "StatsCount",
    "WayPointCount",
    "DictionaryCount",
    "MassiveCount",
    "LocationCount",
    "TableOfContentCount",
    "CollisionMaterialCount",
    "RenderMaterialCount",
    "DiffuseSize",
    "AmbientSize",
    "NormalSize",
    "SpecularSize",
    "VertexBufferSize",
    "IndexBuffer16Size",
    "IndexBuffer32Size",
    "InstanceSize",
    "RModelSize",
    "RMeshSize",
    "CModelSize",
    "ClusteredMeshSize",
    "CollisionBezierSize",
    "BoxVolumeSize",
    "AIPathSize",
    "RAINSize",
    "LIONSize",
    "NavMeshSize",
    "WorldPainterLayerSize",
    "WorldPainterQuadTreeSize",
    "WorldPainterDictionarySize",
    "BlendShapeSize",
    "BlendShapeVertexSize",
    "BlendShapeZeroDeltaSize",
    "SplineSize",
    "StatsSize",
    "WayPointSize",
    "DictionarySize",
    "MassiveSize",
    "LocationSize",
    "TableOfContentSize",
    "CollisionMaterialSize",
    "RenderMaterialSize",
    "Junk"
};

} // namespace Sk8
