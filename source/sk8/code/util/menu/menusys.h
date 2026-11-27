// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMenuSys: the debug menu system, the stack of open menus (cMenu) with the input and font they use.

#ifndef UTIL_MENU_MENUSYS_H
#define UTIL_MENU_MENUSYS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/vector2.h"          // FontScale
#include "util/menu/menuitem/menuitem.h"  // tMenuKeys
#include "xcore/impl/assert.h"

class cMenu;

namespace Sk8 {
namespace Input {

class InputSK8;

} // namespace Input

namespace Render {

class cFont;

} // namespace Render
} // namespace Sk8

/// The debug menu system: a stack of up to 16 open menus (cMenu), the pads it reads the menu keys
/// from (up to eMaxMenuInputs InputSK8) and the font, box texture and display size the menus are
/// drawn with.
class cMenuSys
{
public:
    enum
    {
        eMaxMenuInputs = 2,
    };

private:
    int MenuDepth;
    cMenu *MenuStack[16];
    int Owner;
    tMenuKeys Key;
    int VKey;
    int AsciiKey;
    int Active;
    int Disable;
    Sk8::Render::cFont *Font;
    Sk8::Input::InputSK8 *mInputs[2];
    int BoxTexture;
    int MenuYOffset;
    rw::math::vpu::Vector2 FontScale;
    unsigned int DisplayWidth;
    unsigned int DisplayHeight;
    unsigned int mNumFramesActive;

public:
    cMenuSys();

    ~cMenuSys();

    void init();

    int getMenuDepth();

    bool isActive();

    bool isDisabled();

    void disable(int iDisable);

    void activate(int active);

    void reactivateUnpoppedMenu();

    void input();

    void render();

    tMenuKeys getKey(int inputIndex);

    int getVKey(int inputIndex);

    int getAsciiKey(int inputIndex);

    float getLeft(int inputIndex);

    float getRight(int inputIndex);

    float getUp(int inputIndex);

    float getDown(int inputIndex);

    bool getLeftShift(int inputIndex);

    bool getRightShift(int inputIndex);

    // #line: the inline members below sit on their PDB lines (getFont's assert on 68).
#line 49
    void setFont(Sk8::Render::cFont *font) { Font = font; }  // 0x82BEB4C0
    void setFontScale(const rw::math::vpu::Vector2 &);

    void setInput(Sk8::Input::InputSK8 *pinput);
    void clearInputs();
    void addInput(Sk8::Input::InputSK8 *pinput);

    void SetDisplayWidthHeight(unsigned int w, unsigned int h) { DisplayWidth = w; DisplayHeight = h; }  // 0x82BEB4D0

    void setBoxTexture(int id) { BoxTexture = id; }  // 0x82BEB4E0
    void setMenuYOffset(int);
    int getMenuYOffset() { return MenuYOffset; }  // 0x830A0708

    void pushMenu(cMenu *menu);
    void popMenu();
    void popAll() { while (MenuDepth != 0) popMenu(); }  // 0x82BEB4F0
    void exitMenuWithoutPopping();

    // The font the menus are drawn with; one must have been set (setFont).
    Sk8::Render::cFont &getFont() { XCORE_ASSERT(Font); return *Font; }  // 0x82BEB550
    int getBoxTexture();
    cMenu *getActiveMenu() { return MenuDepth >= 1 ? MenuStack[MenuDepth - 1] : NULL; }  // 0x82BEB5C0
#if !defined(EA_PLATFORM_XENON)
    // PC: the screen's current size (it changes while running: render/pc_resize.cpp); the size given to
    // SetDisplayWidthHeight at the module's start went stale (menusys.cpp).
    int getDisplayWidth();
    int getDisplayHeight();
#else
    int getDisplayWidth() { return DisplayWidth; }  // 0x830A0718
    int getDisplayHeight() { return DisplayHeight - MenuYOffset; }  // 0x830A0728
#endif
};

// cMenu comes after cMenuSys: menu.h's inline cMenuItem::getFont calls cMenuSys::getFont, and
// cMenu::getFont below needs the complete cMenu.
#include "menu.h"

/**
  \brief The font of the menu system that runs this menu.
  \return  The font (cMenuSys::getFont asserts that one is set).
*/
// 0x82BEB5E8
inline Sk8::Render::cFont &cMenu::getFont()
{
    return MenuSys->getFont();
}

#endif // UTIL_MENU_MENUSYS_H
