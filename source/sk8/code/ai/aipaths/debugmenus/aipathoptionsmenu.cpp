// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::AIPath::AIPathOptionsMenu: debug menu of the AI path drawing, debug info and loading switches.

#include "aipathoptionsmenu.h"

#include "ai/aipaths/aipathmanager.h"
#include "ai/skater/aiskatermanager.h"

namespace Sk8 {
namespace AIPath {

/**
    \brief Builds the items, then lays the menu out with the current settings.
*/
// 0x82829618
AIPathOptionsMenu::AIPathOptionsMenu()
    : mTitleItem("AI Paths | Options"),
      mSpaceItem(10),
      mShowDebugInfoItem(MC_ShowDebugInfo, &mShowDebugInfo, "Show debug info:", "ON", "OFF"),
      mShowFullDebugInfoItem(MC_ShowFullDebugInfo, &mShowFullDebugInfo, "Show full debug info:", "ON", "OFF"),
      mDrawPathsItem(MC_DrawPaths, &mDrawPaths, "Draw paths:", "ON", "OFF"),
      mDrawPathsAsCurvesItem(MC_DrawPathsAsCurves, &mDrawPathsAsCurves, "Draw paths as curves:", "ON", "OFF"),
      mDrawSpawnZonesItem(MC_DrawSpawnZones, &mDrawSpawnZones, "Draw spawn zones:", "ON", "OFF"),
      mShowDebugInfoForAllActorsItem(MC_ShowDebugInfoForAllActors, &mShowDebugInfoForAllActors, "Show debug for all actors:", "ON", "OFF"),
      mSelectedDebugPlayerIDItem(MC_SelectedDebugPlayerID, &mSelectedDebugPlayerID, -1, 7, "Debug Player ID"),
      mAmbientPathStreamingItem(MC_AmbientPathStreaming, &mAmbientPathStreaming, "Ambient path streaming enabled", "ON", "OFF"),
      mStaticPathBinaryLoadingItem(MC_StaticPathBinaryLoading, &mStaticPathBinaryLoading, "Static path binary loading enabled", "ON", "OFF")
{
    Setup();
}

// 0x827F7628
AIPathOptionsMenu::~AIPathOptionsMenu()
{
}

/**
    \brief Adds the items in display order and reads the current settings into them.
*/
// 0x82820460
void AIPathOptionsMenu::Setup()
{
    remAllItems();
    addItem(&mTitleItem, -1);
    addItem(&mSpaceItem, -1);
    addItem(&mDrawPathsItem, -1);
    addItem(&mShowDebugInfoItem, -1);
    addItem(&mShowFullDebugInfoItem, -1);
    addItem(&mDrawPathsAsCurvesItem, -1);
    addItem(&mDrawSpawnZonesItem, -1);
    addItem(&mShowDebugInfoForAllActorsItem, -1);
    addItem(&mSelectedDebugPlayerIDItem, -1);
    addItem(&mAmbientPathStreamingItem, -1);
    addItem(&mStaticPathBinaryLoadingItem, -1);
    SetDebugInfoStateText();
}

/// The menu has no command items.
// 0x827F76E8
tMIR AIPathOptionsMenu::onCommand(cMenuItem *item, int arg)
{
    return MIR_Null;
}

/**
    \brief Applies a changed switch to the path manager, the AI skater manager or the console variable
    behind it.
    \param item  The changed item.
*/
// 0x82814CA8
void AIPathOptionsMenu::onChange(cMenuItem *item)
{
    PathManager &pathManager = ThePathManager::Get();

    switch (item->getID())
    {
    case MC_ShowDebugInfo:
        pathManager.SetDebugInfoEnabled(mShowDebugInfo);
        break;

    case MC_ShowFullDebugInfo:
        pathManager.SetFullDebugInfo(mShowFullDebugInfo);
        break;

    case MC_DrawPaths:
        pathManager.SetPathDrawingEnabled(mDrawPaths);
        break;

    case MC_DrawPathsAsCurves:
        pathManager.SetCurvedPathDrawing(mDrawPathsAsCurves);
        break;

    // Binary bug, kept: the cases below have no break, so changing one of these items also applies every
    // item after it (spawn zones -> all actors -> debug player ID -> static binary loading -> ambient
    // streaming).
    case MC_DrawSpawnZones:
        AI::TheAISkaterManager::Get().SetDrawSpawnZones(mDrawSpawnZones);

    case MC_ShowDebugInfoForAllActors:
        pathManager.SetShowDebugInfoForAllActors(mShowDebugInfoForAllActors);

    case MC_SelectedDebugPlayerID:
        pathManager.SetSelectedDebugPlayerID(mSelectedDebugPlayerID);

    case MC_StaticPathBinaryLoading:
        pathManager.SetStaticPathBinaryLoadingEnabled(mStaticPathBinaryLoading);

    case MC_AmbientPathStreaming:
        pathManager.SetAmbientPathStreamingEnabled(mAmbientPathStreaming);
        break;
    }
}

/**
    \brief Reads the current settings into the switches' values.
*/
// 0x82814E48
void AIPathOptionsMenu::SetDebugInfoStateText()
{
    const PathManager &pathManager = ThePathManager::Get();

    mShowDebugInfo = pathManager.IsDebugInfoEnabled();
    mShowFullDebugInfo = pathManager.IsFullDebugInfoEnabled();
    mDrawPaths = pathManager.IsPathDrawingEnabled();
    mDrawPathsAsCurves = pathManager.UseCurvedPathDrawing();
    mShowDebugInfoForAllActors = pathManager.ShowDebugInfoForAllActors();
    mSelectedDebugPlayerID = pathManager.GetSelectedDebugPlayerID();
    mAmbientPathStreaming = pathManager.GetAmbientPathStreamingEnabled();
    mStaticPathBinaryLoading = pathManager.GetStaticPathBinaryLoadingEnabled();
}

} // namespace AIPath
} // namespace Sk8
