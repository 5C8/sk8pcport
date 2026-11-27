// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AIPathTestMenu: the AI path debug menu that test-runs one path ("AI Paths | Browse | Test Path").

#ifndef AI_AIPATHS_DEBUGMENUS_AIPATHTESTMENU_H
#define AI_AIPATHS_DEBUGMENUS_AIPATHTESTMENU_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ai/aipaths/aipathid.h"
#include "util/menu/menu.h"
#include "util/menu/menuitem/bool.h"
#include "util/menu/menuitem/command.h"
#include "util/menu/menuitem/int.h"
#include "util/menu/menuitem/null.h"
#include "util/menu/menuitem/space.h"

class cMenuItem;
class cMenuSys;

namespace Sk8 {
namespace AIPath {

/// Debug menu ("AI Paths | Browse | Test Path") that tests the AI path mAIPathID: sets how many NPC
/// skaters to spawn, whether they or the player follow the path, and spawns or unspawns test
/// obstacles on it; MenuCommand ids its items.
class AIPathTestMenu : public cMenu
{
public:
    enum MenuCommand
    {
        MC_Resume = 0,
        MC_NPCSkaterCount = 1,
        MC_NPCSkatersFollowPathItem = 2,
        MC_PlayerFollowsPathItem = 3,
        MC_SpawnTestObstacles = 4,
        MC_UnspawnTestObstacles = 5,
    };

private:
    cNullMenuItem mTitleItem;
    cSpaceMenuItem mSpaceItem;
    cIntMenuItem mNPCSkaterCountItem;
    cBoolMenuItem mNPCSkatersFollowPathItem;
    cBoolMenuItem mPlayerFollowsPathItem;
    cCommandMenuItem mSpawnTestObstaclesItem;
    cCommandMenuItem mUnspawnTestObstaclesItem;
    int mNPCSkaterCount;
    bool mNPCSkatersFollowPath;
    bool mPlayerFollowsPath;
    AIPathID mAIPathID;

public:
    AIPathTestMenu();

    virtual ~AIPathTestMenu();

    virtual void onGainFocus(cMenuSys *parent);

    virtual tMIR onCommand(cMenuItem *item, int arg);

    virtual void onChange(cMenuItem *item);

    void SetAIPathID(const AIPathID &id);

    void Setup();

private:
    void UpdateState();
};

} // namespace AIPath
} // namespace Sk8

#endif // AI_AIPATHS_DEBUGMENUS_AIPATHTESTMENU_H
