// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::MessengerCmdTranslator: the "messenger" Apt command translator, which lets the messenger (friends list)
/// screen read its list entries and menus from the MessengerManager and report selections and button presses.

#include "messengercmdtranslator.h"

#include "aptvaluefactory.h"
#include "AptValue/aptinteger.h"
#include "fe/fe.h"
#include "juice/juiceskatefemanager.h"
#include "rw/core/stdc/string.h"
#include "scaffold/util/singletonholder.h"
#include "singletons/thejuiceskatefemanager.h"

// The #line directives put each print on the line the binary passes as __LINE__.

namespace Sk8 {
namespace FE {

/// The front-end manager singleton (owner of the MessengerManager).
typedef SingletonHolder<FrontEndManager, DynamicMemorySingletonTypeTraits<FrontEndManager> > TheFrontEndManager;

AptNativeFunction *MessengerCmdTranslator::psMethod_NotifyMenuButtonPress;
AptNativeFunction *MessengerCmdTranslator::psMethod_NotifyListSelectChange;
AptNativeFunction *MessengerCmdTranslator::psMethod_NotifyMenuSelectChange;
AptNativeFunction *MessengerCmdTranslator::psMethod_GetNumListEntries;
AptNativeFunction *MessengerCmdTranslator::psMethod_GetBuddyInfo;
AptNativeFunction *MessengerCmdTranslator::psMethod_ToggleExpand;
AptNativeFunction *MessengerCmdTranslator::psMethod_NotifyScreenOpen;
AptNativeFunction *MessengerCmdTranslator::psMethod_NotifyScreenClosed;
AptNativeFunction *MessengerCmdTranslator::psMethod_GetMenuItems;
AptNativeFunction *MessengerCmdTranslator::psMethod_NotifyMenuOpenState;

// 0x837C7A60
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void MessengerCmdTranslator::Initialize()
{
    APT_REGISTER_METHOD(NotifyMenuButtonPress);
    APT_REGISTER_METHOD(NotifyListSelectChange);
    APT_REGISTER_METHOD(NotifyMenuSelectChange);
    APT_REGISTER_METHOD(GetNumListEntries);
    APT_REGISTER_METHOD(GetBuddyInfo);
    APT_REGISTER_METHOD(ToggleExpand);
    APT_REGISTER_METHOD(NotifyScreenOpen);
    APT_REGISTER_METHOD(NotifyScreenClosed);
    APT_REGISTER_METHOD(GetMenuItems);
    APT_REGISTER_METHOD(NotifyMenuOpenState);
}

// 0x837C7C88
/**
  \brief A menu button was pressed on a list entry's menu: the messenger carries out that menu item.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the list index, param 1 the menu index.
  \return         undefined.
*/
AptValue *MessengerCmdTranslator::sMethod_NotifyMenuButtonPress(AptValue *pThis, int nParams)
{
#line 65
    XCORE_PRINT("FE", "[ Messenger ]: NotifyMenuButtonPress\n");
    int listIndex = GetIntParam(0);
    int menuIndex = GetIntParam(1);
    FrontEndManager *fe = &TheFrontEndManager::Instance();
    MessengerManager *mm = &fe->GetMessengerManager();
    mm->HandleMenuButtons(listIndex, menuIndex);
    return AptValueFactory::CreateUndefined();
}

// 0x837C7D20
/**
  \brief The list selection moved: refreshes whether the new entry can be watched and tells Juice the selected
         index and name.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the list index, param 1 the entry's text.
  \return         undefined.
*/
AptValue *MessengerCmdTranslator::sMethod_NotifyListSelectChange(AptValue *pThis, int nParams)
{
    int listIndex = GetIntParam(0);
    FrontEndManager *fe = &TheFrontEndManager::Instance();
    MessengerManager *mm = &fe->GetMessengerManager();
    mm->RequestRefreshWatchable(listIndex);
    eastl::basic_string<char, eastl::allocator> listString = GetStringParam(1);
    TheJuiceSkateFEManager::Get().SetMenuIndex(listIndex);
    TheJuiceSkateFEManager::Get().SetMenuName(listString.c_str());
#line 96
    XCORE_PRINT("FE", "[ Messenger ]: NotifyListSelectChange: Now selecting index %d\n", listIndex);
    return AptValueFactory::CreateUndefined();
}

// 0x837C7E10
/**
  \brief The selection moved inside an entry's menu: tells Juice the selected menu index and name.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the menu index, param 1 the menu item's text.
  \return         undefined.
*/
AptValue *MessengerCmdTranslator::sMethod_NotifyMenuSelectChange(AptValue *pThis, int nParams)
{
    int menuIndex = GetIntParam(0);
    eastl::basic_string<char, eastl::allocator> menuString = GetStringParam(1);
    TheJuiceSkateFEManager::Get().SetMenuIndex(menuIndex);
    TheJuiceSkateFEManager::Get().SetMenuName(menuString.c_str());
#line 120
    XCORE_PRINT("FE", "[ Messenger ]: NotifyMenuSelectChange: Now selecting index %d: %s\n", menuIndex, menuString.c_str());
    return AptValueFactory::CreateUndefined();
}

// 0x837C7ED8
/**
  \brief Number of entries (group headers and buddies) in the messenger list.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an AptInteger.
*/
AptValue *MessengerCmdTranslator::sMethod_GetNumListEntries(AptValue *pThis, int nParams)
{
#line 133
    XCORE_PRINT("FE", "[ Messenger ]: GetNumListEntries\n");
    FrontEndManager *fe = &TheFrontEndManager::Instance();
    MessengerManager *mm = &fe->GetMessengerManager();
    unsigned int numEntries = mm->GetNumListEntries();
#line 140
    XCORE_PRINT("FE", "[ Messenger ]: %d entries\n", numEntries);
    return AptInteger::Create(numEntries);
}

// 0x837C7F98
/**
  \brief Describes one list entry: a buddy (type, name, group, race and trick levels, empty rich presence) or a
         group header (type, name, group, and the header's count text as richPresence). Messages get nothing.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the list index.
  \return         An object with those fields, or NULL for other entry types.
*/
AptValue *MessengerCmdTranslator::sMethod_GetBuddyInfo(AptValue *pThis, int nParams)
{
    unsigned int index = GetIntParam(0);
    FrontEndManager *fe = &TheFrontEndManager::Instance();
    MessengerManager *mm = &fe->GetMessengerManager();
    const sMessengerItem myItem = mm->GetMessengerItem(index);
    AptValue *pReturn = NULL;
    if (myItem.mType == eMESSENGER_PROFILE)
    {
        pReturn = AptExtObject::CreateNewAptObject(6);
        AddReturnParam(pReturn, "type", myItem.mType);
        AddReturnParam(pReturn, "name", myItem.mBuddy->name.c_str());
        AddReturnParam(pReturn, "group", myItem.mBuddy->group);
        AddReturnParam(pReturn, "racer", myItem.mBuddy->raceLevel);
        AddReturnParam(pReturn, "trick", myItem.mBuddy->trickLevel);
        AddReturnParam(pReturn, "richPresence", "");
    }
    else if (myItem.mType == eMESSENGER_GROUP)
    {
        pReturn = AptExtObject::CreateNewAptObject(4);
        AddReturnParam(pReturn, "type", myItem.mType);
        AddReturnParam(pReturn, "name", myItem.mHeader->name.c_str());
        AddReturnParam(pReturn, "group", myItem.mHeader->group);
        AddReturnParam(pReturn, "richPresence", myItem.mHeader->numberString.c_str());
    }
    return pReturn;
}

// 0x837C8130
/**
  \brief Expands or collapses a group of the list.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the group's list index.
  \return         undefined.
*/
AptValue *MessengerCmdTranslator::sMethod_ToggleExpand(AptValue *pThis, int nParams)
{
    int groupIndex = GetIntParam(0);
    FrontEndManager *fe = &TheFrontEndManager::Instance();
    MessengerManager *mm = &fe->GetMessengerManager();
    mm->ToggleExpand(groupIndex);
    return AptValueFactory::CreateUndefined();
}

// 0x837C8188
/**
  \brief The messenger screen opened.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         undefined.
*/
AptValue *MessengerCmdTranslator::sMethod_NotifyScreenOpen(AptValue *pThis, int nParams)
{
    FrontEndManager *fe = &TheFrontEndManager::Instance();
    MessengerManager *mm = &fe->GetMessengerManager();
    mm->SetMessengerOpen();
    return AptValueFactory::CreateUndefined();
}

// 0x837C81D0
/**
  \brief The messenger screen closed.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         undefined.
*/
AptValue *MessengerCmdTranslator::sMethod_NotifyScreenClosed(AptValue *pThis, int nParams)
{
    FrontEndManager *fe = &TheFrontEndManager::Instance();
    MessengerManager *mm = &fe->GetMessengerManager();
    mm->SetMessengerClosed();
    return AptValueFactory::CreateUndefined();
}

// 0x837C8218
/**
  \brief The menu of a list entry: its item count and each item's string id.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the list index.
  \return         An object with numItems and item0 .. item<n-1>.
*/
AptValue *MessengerCmdTranslator::sMethod_GetMenuItems(AptValue *pThis, int nParams)
{
    int listIndex = GetIntParam(0);
    FrontEndManager *fe = &TheFrontEndManager::Instance();
    MessengerManager *mm = &fe->GetMessengerManager();
    eastl::vector<sMenuItem, eastl::allocator> myMenuItems = mm->GetMenuItems(listIndex);
    int numItems = myMenuItems.size();
    AptValue *pReturn = NULL;
    pReturn = AptExtObject::CreateNewAptObject(numItems + 1);
    AddReturnParam(pReturn, "numItems", numItems);
    char buff[8];
    for (int i = 0; i < numItems; ++i)
    {
        rw::core::stdc::Snprintf(buff, sizeof(buff), "item%d", i);
        AddReturnParam(pReturn, buff, myMenuItems[i].stringId.c_str());
    }
    return pReturn;
}

// 0x837C8328
/**
  \brief An entry's menu opened or closed.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is true when the menu is open.
  \return         undefined.
*/
AptValue *MessengerCmdTranslator::sMethod_NotifyMenuOpenState(AptValue *pThis, int nParams)
{
    bool menuState = GetBoolParam(0);
    FrontEndManager *fe = &TheFrontEndManager::Instance();
    MessengerManager *mm = &fe->GetMessengerManager();
    mm->SetMenuOpenState(menuState);
    return AptValueFactory::CreateUndefined();
}

} // namespace FE
} // namespace Sk8
