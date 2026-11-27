// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::AIPath::AIPathOptionsMenu: debug menu with the AI path display and streaming options.

#ifndef AI_AIPATHS_DEBUGMENUS_AIPATHOPTIONSMENU_H
#define AI_AIPATHS_DEBUGMENUS_AIPATHOPTIONSMENU_H

#if defined _MSC_VER
    #pragma once
#endif

#include "util/menu/menu.h"
#include "util/menu/menuitem/bool.h"
#include "util/menu/menuitem/int.h"
#include "util/menu/menuitem/null.h"
#include "util/menu/menuitem/space.h"

class cMenuItem;

namespace Sk8 {
namespace AIPath {

/// Debug menu "AI Paths | Options": switches for the debug info (also the full info and the info of all actors, with
/// the debug player ID), for drawing paths (as curves) and spawn zones, and for ambient path streaming and static
/// path binary loading, each ON or OFF in its item text. Setup builds the items, onChange applies a changed item,
/// SetDebugInfoStateText refreshes the debug info text; MenuCommand ids the items.
class AIPathOptionsMenu : public cMenu
{
public:
    enum MenuCommand
    {
        MC_Resume = 0,
        MC_ShowDebugInfo = 1,
        MC_ShowFullDebugInfo = 2,
        MC_DrawPaths = 3,
        MC_DrawPathsAsCurves = 4,
        MC_DrawSpawnZones = 5,
        MC_ShowDebugInfoForAllActors = 6,
        MC_SelectedDebugPlayerID = 7,
        MC_AmbientPathStreaming = 8,
        MC_StaticPathBinaryLoading = 9,
    };

private:
    cNullMenuItem mTitleItem;
    cSpaceMenuItem mSpaceItem;
    cBoolMenuItem mShowDebugInfoItem;
    cBoolMenuItem mShowFullDebugInfoItem;
    cBoolMenuItem mDrawPathsItem;
    cBoolMenuItem mDrawPathsAsCurvesItem;
    cBoolMenuItem mDrawSpawnZonesItem;
    cBoolMenuItem mShowDebugInfoForAllActorsItem;
    cIntMenuItem mSelectedDebugPlayerIDItem;
    cBoolMenuItem mAmbientPathStreamingItem;
    cBoolMenuItem mStaticPathBinaryLoadingItem;
    bool mShowDebugInfo;
    bool mShowFullDebugInfo;
    bool mDrawPaths;
    bool mDrawPathsAsCurves;
    bool mDrawSpawnZones;
    bool mShowDebugInfoForAllActors;
    int mSelectedDebugPlayerID;
    bool mAmbientPathStreaming;
    bool mStaticPathBinaryLoading;

public:
    AIPathOptionsMenu();

    virtual ~AIPathOptionsMenu();

    virtual tMIR onCommand(cMenuItem *item, int arg);

    virtual void onChange(cMenuItem *item);

    void Setup();

private:
    void SetDebugInfoStateText();
};

} // namespace AIPath
} // namespace Sk8

#endif // AI_AIPATHS_DEBUGMENUS_AIPATHOPTIONSMENU_H
