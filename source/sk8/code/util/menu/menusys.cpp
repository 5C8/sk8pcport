// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cMenuSys: the debug menu system (the open menu stack, its pads, and the pause it holds).

#include "menusys.h"

#include "menu.h"
#include "input/inputsk8.h"
#include "main/pauseman.h"
#include "render/renderman.h"
#include "scaffold/core/input/inputpad.h"

// 0x830B4E98
#if !defined(EA_PLATFORM_XENON)
int cMenuSys::getDisplayWidth()
{
    return Sk8::Render::GfxMan != NULL ? (int)Sk8::Render::GfxMan->GetScreenWidth() : (int)DisplayWidth;
}

int cMenuSys::getDisplayHeight()
{
    const int height = Sk8::Render::GfxMan != NULL ? (int)Sk8::Render::GfxMan->GetScreenHeight() : (int)DisplayHeight;
    return height - MenuYOffset;
}
#endif

cMenuSys::cMenuSys()
{
    init();
}

// 0x830A0CD8
cMenuSys::~cMenuSys()
{
}

/**
  \brief Resets the menu system: no menus, no pads, no font, inactive and enabled, a 1280x720
         display and the default font scale.
*/
// 0x830A65A8
void cMenuSys::init()
{
    Key = kMenuKeyNull;
    Font = NULL;
    Disable = 0;
    Active = 0;
    MenuDepth = 0;
    MenuYOffset = 0;
    VKey = -1;
    AsciiKey = -1;
    FontScale = rw::math::vpu::Vector2(0.85f, 0.85f);
    DisplayWidth = 1280;
    DisplayHeight = 720;
    mInputs[0] = NULL;
    mInputs[1] = NULL;
    mNumFramesActive = 0;
}

// 0x830A0CE0
bool cMenuSys::isActive()
{
    return MenuDepth != 0 && Active != 0;
}

// 0x830A0D18
bool cMenuSys::isDisabled()
{
    return Disable != 0;
}

/**
  \brief Disables (non-zero) or enables the menu system; disabling also deactivates it (without
         releasing its pause).
  \param iDisable  Non-zero to disable.
*/
// 0x830A0D38
void cMenuSys::disable(int iDisable)
{
    Disable = iDisable;
    if (iDisable != 0)
        Active = 0;
}

/**
  \brief Shows or hides the menus (unless disabled). Showing them restarts the input delay and
         pauses the game (kPAUSE_STATE_MENUSYS); hiding them releases that pause.
  \param active  Non-zero to show the menus.
*/
// 0x830B4F30
void cMenuSys::activate(int active)
{
    if (Disable == 0)
    {
        if (active != 0)
        {
            if (Active == 0)
            {
                mNumFramesActive = 0;
                if (Sk8::ThePauseMan::IsValid())
                    Sk8::ThePauseMan::Get().Push(Sk8::kPAUSE_STATE_MENUSYS);
            }
        }
        else if (Active != 0 && Sk8::ThePauseMan::IsValid())
        {
            Sk8::ThePauseMan::Get().Pull(Sk8::kPAUSE_STATE_MENUSYS);
        }

        Active = active;
    }
}

/**
  \brief Shows the menus again (unless disabled), as activate(1) does.
*/
// 0x830B5008
void cMenuSys::reactivateUnpoppedMenu()
{
    if (Disable == 0)
    {
        if (Active == 0)
        {
            mNumFramesActive = 0;
            if (Sk8::ThePauseMan::IsValid())
                Sk8::ThePauseMan::Get().Push(Sk8::kPAUSE_STATE_MENUSYS);
        }

        Active = 1;
    }
}

/**
  \brief Makes pinput the only pad the menus read.
  \param pinput  The pad's input.
*/
// 0x830A6640
void cMenuSys::setInput(Sk8::Input::InputSK8 *pinput)
{
    clearInputs();
    addInput(pinput);
}

// 0x830A0D58
void cMenuSys::clearInputs()
{
    mInputs[0] = NULL;
    mInputs[1] = NULL;
}

/**
  \brief Adds a pad the menus read, in the first free slot (ignored when all eMaxMenuInputs are
         used).
  \param pinput  The pad's input.
*/
// 0x830A0D70
void cMenuSys::addInput(Sk8::Input::InputSK8 *pinput)
{
    for (int i = 0; i < eMaxMenuInputs; ++i)
    {
        if (mInputs[i] == NULL)
        {
            mInputs[i] = pinput;
            return;
        }
    }
}

/**
  \brief Once the menus have been shown for 15 frames, reads the menu key of each connected pad
         and hands it to the top menu, until one result closes or leaves menus (pop one, pop all,
         or hide them without popping).
*/
// 0x830BD130
void cMenuSys::input()
{
    // Ignore the pads for the first frames, so the key that opened the menus does nothing.
    if (++mNumFramesActive < 15)
        return;

    bool handled = false;
    for (int i = 0; i < eMaxMenuInputs && !handled; ++i)
    {
        Sk8::Input::InputSK8 *pinput = mInputs[i];
        if (pinput != NULL && MenuDepth != 0 && pinput->IsActive())
        {
            Key = (tMenuKeys)(int)pinput->getMenuKeyValue();
            VKey = -1;
            AsciiKey = -1;

            switch (MenuStack[MenuDepth - 1]->input(i))
            {
                case MIR_PopMenu:
                    handled = true;
                    popMenu();
                    break;

                case MIR_ExitMenu:
                    handled = true;
                    popAll();
                    break;

                case MIR_ExitMenuNoPop:
                    handled = true;
                    exitMenuWithoutPopping();
                    break;
            }
        }
    }
}

// 0x830A0DB8
tMenuKeys cMenuSys::getKey(int inputIndex)
{
    return Key;
}

// 0x830A0DC8
int cMenuSys::getVKey(int inputIndex)
{
    return VKey;
}

// 0x830A0DD8
int cMenuSys::getAsciiKey(int inputIndex)
{
    return AsciiKey;
}

// 0x830A0DE8
float cMenuSys::getLeft(int inputIndex)
{
#line 231
    XCORE_ASSERT(mInputs[ inputIndex ] != 0);
    return mInputs[inputIndex]->getMenuLeftValue();
}

// 0x830A0E88
float cMenuSys::getRight(int inputIndex)
{
#line 237
    XCORE_ASSERT(mInputs[ inputIndex ] != 0);
    return mInputs[inputIndex]->getMenuRightValue();
}

// 0x830A0F28
float cMenuSys::getUp(int inputIndex)
{
#line 243
    XCORE_ASSERT(mInputs[ inputIndex ] != 0);
    return mInputs[inputIndex]->getMenuUpValue();
}

// 0x830A0FC8
float cMenuSys::getDown(int inputIndex)
{
#line 249
    XCORE_ASSERT(mInputs[ inputIndex ] != 0);
    return mInputs[inputIndex]->getMenuDownValue();
}

// 0x830A1068
bool cMenuSys::getLeftShift(int inputIndex)
{
#line 255
    XCORE_ASSERT(mInputs[ inputIndex ] != 0);
    return mInputs[inputIndex]->getMenuLeftShiftValue() != 0.0f;
}

// 0x830A1130
bool cMenuSys::getRightShift(int inputIndex)
{
#line 261
    XCORE_ASSERT(mInputs[ inputIndex ] != 0);
    return mInputs[inputIndex]->getMenuRightShiftValue() != 0.0f;
}

/**
  \brief Draws the top menu in screen space.
*/
// 0x830C0CD8
void cMenuSys::render()
{
    Sk8::Render::GfxMan->SetCurrentCameraIndex(Sk8::Render::CAMERAIDX_ORTHO_SCREENSPACE);
#line 269
    XCORE_ASSERT(MenuDepth);
    MenuStack[MenuDepth - 1]->render();
}

/**
  \brief Opens a menu on top of the stack (the one below loses the focus) and shows the menus.
  \param menu  The menu to open.
*/
// 0x830B5090
void cMenuSys::pushMenu(cMenu *menu)
{
    if (MenuDepth != 0)
        MenuStack[MenuDepth - 1]->onLoseFocus();
#line 277
    XCORE_ASSERT(MenuDepth < arraysize(MenuStack));
    MenuStack[MenuDepth++] = menu;
    MenuStack[MenuDepth - 1]->onGainFocus(this);
    reactivateUnpoppedMenu();
}

/**
  \brief Closes the top menu; the one below gets the focus, or with none left the menus are
         hidden.
*/
// 0x830B51D0
void cMenuSys::popMenu()
{
#line 286
    XCORE_ASSERT(MenuDepth);
    MenuStack[--MenuDepth]->onLoseFocus();
    if (MenuDepth != 0)
        MenuStack[MenuDepth - 1]->onGainFocus(this);
    if (MenuDepth == 0)
        exitMenuWithoutPopping();
}

/**
  \brief Hides the menus (unless disabled) and releases the pause, keeping the menu stack.
*/
// 0x830B5308
void cMenuSys::exitMenuWithoutPopping()
{
    if (Disable == 0)
    {
        if (Active != 0 && Sk8::ThePauseMan::IsValid())
            Sk8::ThePauseMan::Get().Pull(Sk8::kPAUSE_STATE_MENUSYS);

        Active = 0;
    }
}
