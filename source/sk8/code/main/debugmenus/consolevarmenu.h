// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cConsoleVarMenu: debug menu of the console variables.

#ifndef MAIN_DEBUGMENUS_CONSOLEVARMENU_H
#define MAIN_DEBUGMENUS_CONSOLEVARMENU_H

#if defined _MSC_VER
    #pragma once
#endif

#include "util/menu/menu.h"
#include "util/menu/enumtagparser.h"

class cMenuItem;
class cVarSection;
struct tVarLabel;

/// Debug menu of the console variables: a sub-menu for every cVarSection (AddSections, AddSection) and a menu item
/// for every variable label (AddLabels, CreateMenuItem makes the item for the type of the variable: bool, float, ...);
/// onCommand and onChange apply the edits.
class cConsoleVarMenu : public cMenu
{
public:
    /// Kind of a menu entry: a sub-section or a variable value.
    enum eItemTypes
    {
        kItemTypeSubSection = 0,
        kItemTypeValue = 1,
    };

private:
    cConsoleVarMenu(cVarSection *section);

public:
    cConsoleVarMenu();

    virtual ~cConsoleVarMenu();

    virtual tMIR onCommand(cMenuItem *item, int arg);

    virtual void onChange(cMenuItem *item);

private:
    void AddSections(cVarSection *section, cMenu *menu);

    void AddSection(cVarSection *section, cMenu *menu);

    void AddLabels(cVarSection *section, cMenu *menu);

public:
    static cMenuItem *CreateMenuItem(tVarLabel *label, cMenu *menu);
};

#endif // MAIN_DEBUGMENUS_CONSOLEVARMENU_H
