// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cConsoleVarMenu: debug menu tree of the console variables (one sub-menu per section, one item per variable).

#include "consolevarmenu.h"

#include "scaffold/core/confman/consolevarman.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include "scaffold/util/singletonholder.h"
#include "util/menu/menuitem/bool.h"
#include "util/menu/menuitem/callback.h"
#include "util/menu/menuitem/enum.h"
#include "util/menu/menuitem/float.h"
#include "util/menu/menuitem/int.h"
#include "util/menu/menuitem/submenu.h"

// #line: every function sits on its PDB lines (onChange's asserts pass __LINE__ 30/31, CreateMenuItem's 120).

/// \brief Builds the menu of the root section of the console variables.
// 0x830C1FB0
#line 9
cConsoleVarMenu::cConsoleVarMenu()
{
    AddSection(SingletonHolder<cVarMan, DynamicMemorySingletonTypeTraits<cVarMan> >::Get().GetRootSection(), this);
}

/// \brief Builds the menu of a section (a sub-menu of AddSections).
// 0x830C20F0
#line 14
cConsoleVarMenu::cConsoleVarMenu(cVarSection *section)
{
    AddSection(section, this);
}

// 0x830A1FC8
#line 20
cConsoleVarMenu::~cConsoleVarMenu()
{
}

// 0x830A1FE0
#line 24
tMIR cConsoleVarMenu::onCommand(cMenuItem *item, int arg)
{
    return MIR_Null;
}

/// \brief A variable's item changed its value: runs the variable's update function, if it has one.
// 0x830A1FF0
#line 28
void cConsoleVarMenu::onChange(cMenuItem *item)
{
    XCORE_ASSERT(item->getID() == kItemTypeValue);
    XCORE_ASSERT(item->getArg() != 0);

    tVarLabel *label = static_cast<tVarLabel *>(item->getArg());

    if (label->mUpdateFn != NULL)
        label->mUpdateFn();

}

/// \brief Adds a section's sub-sections and variables to a menu.
// 0x830BEA08
#line 41
void cConsoleVarMenu::AddSection(cVarSection *section, cMenu *menu)
{
    if (section != NULL)
    {
        // Sub-sections first (one sub-menu item each), then the section's own variables.
        AddSections(section, menu);
        AddLabels(section, menu);
    }
}

/// \brief Adds a sub-menu item for every sub-section of a section that is not empty.
// 0x830C2188
#line 50
void cConsoleVarMenu::AddSections(cVarSection *section, cMenu *menu)
{
    cVarSection *subSection = section->GetFirstSection();
    while (subSection != NULL)
    {
        if (subSection->HasLabels() || subSection->HasSections())
        {
            cConsoleVarMenu *subMenu = new (kMemCategory_Debug, "cConsoleVarMenu", 1) cConsoleVarMenu(subSection);
            cSubMenuItem *subMenuItem = new (kMemCategory_Debug, "cSubMenuItem", 1) cSubMenuItem(subMenu, subSection->GetName());
            subMenuItem->setID(kItemTypeSubSection);
            menu->addItem(subMenuItem, -1);  // -1: append
        }
        subSection = section->GetNextSection(subSection);
    }
}

/// \brief Adds a menu item for every variable of a section.
// 0x830B9A40
#line 66
void cConsoleVarMenu::AddLabels(cVarSection *section, cMenu *menu)
{
    for (tVarLabel *label = section->GetFirstLabel(); label != NULL; label = section->GetNextLabel(label))
        CreateMenuItem(label, menu);
}

/**
  \brief Makes the menu item that edits a console variable and adds it to a menu.
  \param label  The variable.
  \param menu   The menu.
  \return       The item; NULL for a type without one (byte4, colour, vectors; a byte asserts).
*/
// 0x830A9088
#line 72
cMenuItem *cConsoleVarMenu::CreateMenuItem(tVarLabel *label, cMenu *menu)
{
    cMenuItem *item = NULL;
    switch (label->mType)
    {
    case kVarTypeBool:
    {
        tVarBool *boolVar = static_cast<tVarBool *>(label);
        item = new (kMemCategory_Debug, "cBoolMenuItem", 1) cBoolMenuItem(0, &boolVar->mValue, label->mTitle, "On", "Off");
        break;
    }

    case kVarTypeInt:
    {
        tVarInt *intVar = static_cast<tVarInt *>(label);
        item = new (kMemCategory_Debug, "cIntMenuItem", 1) cIntMenuItem(0, &intVar->mValue, intVar->mMinValue, intVar->mMaxValue, label->mTitle);
        break;
    }

    case kVarTypeFloat:
    {
        tVarFloat *floatVar = static_cast<tVarFloat *>(label);
        item = new (kMemCategory_Debug, "cFloatMenuItem", 1) cFloatMenuItem(0, &floatVar->mValue, floatVar->mMinValue, floatVar->mMaxValue, label->mTitle);
        break;
    }

    case kVarTypeEnum:
    {
        tVarEnum *enumVar = static_cast<tVarEnum *>(label);
        item = new (kMemCategory_Debug, "cEnumMenuItem", 1) cEnumMenuItem(0, &enumVar->mValue, label->mTitle, enumVar->GetNumEnumTags(), enumVar->GetEnumTags());
        break;
    }

    // No menu item edits these types.
    case kVarTypeByte4:
    case kVarTypeRgba:
    case kVarTypeVector2:
    case kVarTypeVector3:
    case kVarTypeVector4:
        break;

    case kVarTypeCallback:
    {
        item = new (kMemCategory_Debug, "cCallbackMenuItem", 1) cCallbackMenuItem(0, label->mTitle, static_cast<tVarCallback *>(label)->mValue);
        break;
    }

    default:
        XCORE_ASSERT(0);
        break;
    }
    // The item edits the variable: onChange finds the variable through the item's argument.
    if (item != NULL)
    {
        item->setID(kItemTypeValue);
        item->setArg(label);
        menu->addItem(item, -1);
    }

    return item;
}
