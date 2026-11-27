// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLocationTeleportDebugMenu: debug menu that teleports the player to a streamer location.

#ifndef CHALLENGE_DEBUGMENU_LOCATIONTELEPORTDEBUGMENU_H
#define CHALLENGE_DEBUGMENU_LOCATIONTELEPORTDEBUGMENU_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/fixed_vector.h"
#include "util/menu/menu.h"
#include "util/menu/menuitem/dynamicenum.h"
#include "util/menu/menuitem/enum.h"
#include "util/menu/menuitem/null.h"
#include "util/menu/menuitem/space.h"

class cMenuItem;
class cMenuSys;

namespace Sk8 {

struct tLocationParseInfo;

namespace Challenge {

/// Debug menu ("Teleport to Streamer Location Menu"): a name filter enum picks which streamer
/// locations go into mStreamerVector, and the dynamic enum item lists them (its text comes from
/// FilteredStreamerLocationCallback); choosing one teleports the player there. MenuCommand ids the
/// two items.
class cLocationTeleportDebugMenu : public cMenu
{
public:
    enum MenuCommand
    {
        MC_CurrentNameFilter = 0,
        MC_StreamerLocation = 1,
    };

private:
    cNullMenuItem mTitleItem;
    cSpaceMenuItem mSpaceItem;
    cEnumMenuItem mCurrentNameFilter;
    cDynamicEnumMenuItem mFilteredStreamerLocation;
    int mCurrentFilterIndex;
    int mCurrentStreamerLocationIndex;
    eastl::fixed_vector<Sk8::tLocationParseInfo const *,512,1,eastl::allocator> mStreamerVector;

public:
    cLocationTeleportDebugMenu();

    virtual ~cLocationTeleportDebugMenu();

    virtual void onGainFocus(cMenuSys *parent);

    virtual tMIR onCommand(cMenuItem *item, int arg);

    virtual void onChange(cMenuItem *item);

    void Setup();

private:
    void ResetStreamerVector();

    void UpdateStreamerLocationEnumMax();

    // 0x829F3C58
    /**
      \brief Text callback of the streamer location item: writes the name of the selected location.
      \param context          The menu (cLocationTeleportDebugMenu) that registered the callback.
      \param stringOut        Buffer receiving the text.
      \param stringOutLength  Size of stringOut in bytes.
    */
    static void FilteredStreamerLocationCallback(void *context, char *stringOut, unsigned int stringOutLength)
    {
        static_cast<cLocationTeleportDebugMenu *>(context)->FilteredStreamerLocationUpdate(stringOut, stringOutLength);
    }

    void FilteredStreamerLocationUpdate(char *stringOut, unsigned int stringOutLength);
};

} // namespace Challenge
} // namespace Sk8

#endif // CHALLENGE_DEBUGMENU_LOCATIONTELEPORTDEBUGMENU_H
