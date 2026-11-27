// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLocationTeleportDebugMenu: debug menu that teleports the player to a streamer location, the
/// locations filtered by their first letter.

#include "locationteleportdebugmenu.h"

#include "challenge/locationmanager.h"
#include "generated/eventsys/messages/cmsgteleport.h"
#include "rw/core/stdc/string.h"
#include "scaffold/core/confman/consolevar.h"
#include "sim/sim.h"

/// The letters of the location name filter (its enum value is the letter's index).
static const tCFMEnumTag kAlphabetTags[26] = {
    { "a", 0 },
    { "b", 1 },
    { "c", 2 },
    { "d", 3 },
    { "e", 4 },
    { "f", 5 },
    { "g", 6 },
    { "h", 7 },
    { "i", 8 },
    { "j", 9 },
    { "k", 10 },
    { "l", 11 },
    { "m", 12 },
    { "n", 13 },
    { "o", 14 },
    { "p", 15 },
    { "q", 16 },
    { "r", 17 },
    { "s", 18 },
    { "t", 19 },
    { "u", 20 },
    { "v", 21 },
    { "w", 22 },
    { "x", 23 },
    { "y", 24 },
    { "z", 25 }
};

namespace Sk8 {
namespace Challenge {

typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > SimulationSingleton;

/**
  \brief Creates the menu items (the filter on "a") and fills the menu.
*/
// 0x82A12618
cLocationTeleportDebugMenu::cLocationTeleportDebugMenu()
: mTitleItem("Teleport to Streamer Location Menu")
, mSpaceItem(15)
, mCurrentNameFilter(MC_CurrentNameFilter, &mCurrentFilterIndex, "Location Name Filter:", 26, kAlphabetTags)
, mFilteredStreamerLocation(MC_StreamerLocation, FilteredStreamerLocationCallback, this, &mCurrentStreamerLocationIndex, "Location:", 0)
, mCurrentFilterIndex(0)
, mCurrentStreamerLocationIndex(0)
{
    Setup();
}

// 0x829F8F70
cLocationTeleportDebugMenu::~cLocationTeleportDebugMenu()
{
}

/**
  \brief Puts the items in the menu and lists the locations of the current filter.
*/
// 0x82A11850
void cLocationTeleportDebugMenu::Setup()
{
    remAllItems();

    addItem(&mTitleItem, -1);
    addItem(&mSpaceItem, -1);
    addItem(&mCurrentNameFilter, -1);
    addItem(&mFilteredStreamerLocation, -1);

    UpdateStreamerLocationEnumMax();
}

/**
  \brief The menu is shown again: the location list is rebuilt (the locations may have changed).
  \param parent  The menu system.
*/
// 0x82A118E8
void cLocationTeleportDebugMenu::onGainFocus(cMenuSys *parent)
{
    cMenu::onGainFocus(parent);

    UpdateStreamerLocationEnumMax();
}

/**
  \brief Choosing a location teleports the player there (cMsgTeleport) and closes the menu.
  \param item  The chosen item.
  \param arg   Unused.
  \return      MIR_ExitMenu after a teleport, MIR_Null otherwise.
*/
// 0x829F9008
tMIR cLocationTeleportDebugMenu::onCommand(cMenuItem *item, int arg)
{
    tMIR rVal = MIR_Null;

    if (item->getID() == MC_StreamerLocation && mStreamerVector.size() != 0)
    {
        Sk8::cLocationManager &locationManager = SimulationSingleton::Get().GetLocationManager();

        char locationName[64];
        rw::core::stdc::Snprintf(locationName, sizeof(locationName), "%s", mStreamerVector[mCurrentStreamerLocationIndex]->Name);
        const rw::math::vpu::Matrix44Affine transform = locationManager.GetStreamerLocation(locationName);

        cMsgTeleport msg(transform);
        SimulationSingleton::Get().GetBroadcaster().SendMsg(msg);
        return MIR_ExitMenu;
    }

    return rVal;
}

/**
  \brief A new name filter: the location list is rebuilt.
  \param item  The changed item.
*/
// 0x82A11930
void cLocationTeleportDebugMenu::onChange(cMenuItem *item)
{
    if (item->getID() == MC_CurrentNameFilter)
        UpdateStreamerLocationEnumMax();
}

/**
  \brief Rebuilds mStreamerVector from the streamer locations whose name starts with the filter's
         letter (either case) and resets the location item to the first of them.
*/
// 0x82A0CB88
void cLocationTeleportDebugMenu::UpdateStreamerLocationEnumMax()
{
    const Sk8::cLocationManager &locationManager = SimulationSingleton::Get().GetLocationManager();
    eastl::fixed_vector<Sk8::tLocationParseInfo const *,512,1,eastl::allocator> allStreamerLocations;
    locationManager.GetAllStreamerLocations(allStreamerLocations);

    ResetStreamerVector();
    for (eastl::fixed_vector<Sk8::tLocationParseInfo const *,512,1,eastl::allocator>::iterator it = allStreamerLocations.begin(); it != allStreamerLocations.end(); ++it)
    {
        const char lowerCase = 'a' + mCurrentFilterIndex;
        const char upperCase = 'A' + mCurrentFilterIndex;
        if ((*it)->Name[0] == lowerCase || (*it)->Name[0] == upperCase)
        {
            mStreamerVector.push_back(*it);
        }
    }

    mCurrentStreamerLocationIndex = 0;
    mFilteredStreamerLocation.setEnumMax(mStreamerVector.size());
}

/**
  \brief Empties mStreamerVector.
*/
// 0x829ED498
void cLocationTeleportDebugMenu::ResetStreamerVector()
{
    const int count = mStreamerVector.size();
    for (int i = 0; i < count; ++i)
    {
        mStreamerVector.pop_back();
    }
}

/**
  \brief Writes the name of the selected location (the location item's text).
  \param stringOut        Buffer receiving the text.
  \param stringOutLength  Size of stringOut in bytes.
*/
// 0x829ED520
void cLocationTeleportDebugMenu::FilteredStreamerLocationUpdate(char *stringOut, unsigned int stringOutLength)
{
    rw::core::stdc::Snprintf(stringOut, stringOutLength, "%s", mStreamerVector[mCurrentStreamerLocationIndex]->Name);
}

} // namespace Challenge
} // namespace Sk8
