// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cCACDebugMenu: debug menu that opens the Create-a-Character front end on a chosen screen.

#include "cacdebugmenu.hpp"
#include "be/bestates/bestate_manager.h"

// The Create-a-Character screens of the "CaC Screen:" item (the value is the CaC state's sub-state).
static const tCFMEnumTag mCaCFEProgression[21] = {
    { "MenuCategory", 1 }, { "MenuSubcategory", 2 }, { "BodyDetailed_Shape", 3 },
    { "BodyDetailed_Colour", 4 }, { "HeadDetailed_Shape", 5 }, { "HeadDetailed_EyesBrows", 6 },
    { "HeadDetailed_CheekNose", 7 }, { "HeadDetailed_LipsChin", 8 }, { "HeadDetailed_HeadHair", 9 },
    { "HeadDetailed_FaceHair", 10 }, { "OutfitDetailed_Hat", 11 }, { "OutfitDetailed_TopOutside", 12 },
    { "OutfitDetailed_Bottom", 13 }, { "OutfitDetailed_Shoes", 14 }, { "AccessoryDetailed_Glass", 15 },
    { "AccessoryDetailed_Wrist", 16 }, { "AccessoryDetailed_Belt", 17 }, { "BoardDetailed_Deck", 18 },
    { "BoardDetailed_Truck", 19 }, { "BoardDetailed_Wheel", 20 }, { "BoardDetailed_Tune", 21 }
};

/// \brief Builds the menu: title, spacer, the screen picker (initially screen 1) and the player details command.
// 0x82BED048
cCACDebugMenu::cCACDebugMenu()
    : mTitleItem("Create a Character Test Menu"), mSpaceItem(40), mCaCScreenSelected(1),
      mCaCFEItem(OpenFE, &mCaCScreenSelected, "CaC Screen:", 21, mCaCFEProgression),
      mCaCDetails(OpenCaCDetails, "Player Details", 0)
{
    addItem(&mTitleItem, -1);  // -1: append
    addItem(&mSpaceItem, -1);
    addItem(&mCaCFEItem, -1);
    addItem(&mCaCDetails, -1);
}
// 0x82BED158
cCACDebugMenu::~cCACDebugMenu()
{
}
// 0x82C00BB8
tMIR cCACDebugMenu::onCommand(cMenuItem *item, int arg)
{
    Sk8::sBEStateInfo beInfo;
    Sk8::StateManagerBackEnd &stateManager = SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> >::Instance();

    switch (item->getID())
    {
    case OpenFE:
        // Open the Create-a-Character front end on the screen the "CaC Screen:" item picked: the
        // item is mCaCFEItem, whose value (mCaCScreenSelected) becomes the sub-state of the CaC
        // back end state.
        beInfo.mSubState = static_cast<cEnumMenuItem *>(item)->getEnum();
        stateManager.PushState(Sk8::FE::eSk8HUDState_CaC, beInfo);

        return MIR_ExitMenu;

    case OpenCaCDetails:
    {
        // Open the player details screen (sub-state 1); the state manager is looked up again
        // here, as the binary does.
        Sk8::StateManagerBackEnd &detailsStateManager = SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> >::Instance();
        beInfo.mSubState = 1;
        detailsStateManager.PushState(Sk8::FE::eSk8HUDState_CaCDetails, beInfo);

        return MIR_ExitMenu;
    }

    default:
        // Not a command of this menu.
        XCORE_ASSERT(0);
        break;
    }
    return MIR_Null;
}
