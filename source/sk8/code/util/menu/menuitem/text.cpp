// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cTextMenuItem: menu item that edits a short text string character by character.

#include "text.h"

#include "render/font/font.h"
#include "render/simpledraw.h"
#include "util/menu/menu.h"
#include "util/menu/menusys.h"
#include "xcore/impl/rect.h"

#include <string.h>

// 0x830A1C38
cTextMenuItem::cTextMenuItem(const char *caption, const char *init)
    : cMenuItem(-1)
    , Caption(caption)
    , CursorPos(0)
    , mInputTick(0)
{
    strncpy(Text, init, sizeof(Text) - 1);
    Text[sizeof(Text) - 1] = '\0';
}

/**
  \brief Whether a character may be typed in a text item: a letter, '_' or '!'.
  \param c  The character.
  \return   true if it is allowed.
*/
// 0x830A1CD8
bool okchar(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' || c == '!';
}

/**
  \brief Steps a character forward to the next allowed one (okchar).
  \param c  The character to change.
*/
// 0x830A1D30
void nextchar(char &c)
{
    do
    {
        ++c;
    }
    while (!okchar(c));
}

/**
  \brief Steps a character back to the previous allowed one (okchar).
  \param c  The character to change.
*/
// 0x830A1DA8
void prevchar(char &c)
{
    do
    {
        --c;
    }
    while (!okchar(c));
}

/**
  \brief Edits the text: left/right move the cursor (wrapping; it may also sit just after the
         text), the shift keys step the character under the cursor, Opt1 inserts a '_' at the
         cursor, Opt2 deletes the character under it, select moves to the next item.
  \param inputIndex  The pad input.
  \return            MIR_NextItem on select, else what cMenuItem::input returned.
*/
// 0x830A8930
tMIR cTextMenuItem::input(int inputIndex)
{
    ++mInputTick;
    tMIR result = cMenuItem::input(inputIndex);
    if (result != MIR_Null)
        return result;

    const int length = (int)strlen(Text);
    // The cursor positions: each character and the one after the text, at most 15.
    int positions = length + 1;
    if (positions > (int)sizeof(Text) - 1)
        positions = (int)sizeof(Text) - 1;

    const tMenuKeys key = getKey(inputIndex);
    if (key == kMenuKeyLeft)
    {
        CursorPos = (CursorPos + positions - 1) % positions;
    }
    else if (key == kMenuKeyRight)
    {
        CursorPos = (CursorPos + 1) % positions;
    }
    else if (key == kMenuKeyLeftShift)
    {
        prevchar(Text[CursorPos]);
        getMenu().onChange(this);
    }
    else if (key == kMenuKeyRightShift)
    {
        nextchar(Text[CursorPos]);
        getMenu().onChange(this);
    }
    else if (key == kMenuKeyOpt1)
    {
        if (length < (int)sizeof(Text) - 2)
        {
            // Meant to shift the rest of the text right, but the loop copies forwards onto
            // itself (binary bug, kept): by C rules it repeats Text[CursorPos]; the compiler made
            // it a forward _blkmov, whose word copies do shift some characters, so the result
            // depends on alignment. The copy overwrites the terminator; the zero tail strncpy and
            // deletions leave after the text terminates it again.
            for (int i = CursorPos; i < length; ++i)
                Text[i + 1] = Text[i];
            Text[CursorPos] = '_';
        }
    }
    else if (key == kMenuKeyOpt2)
    {
        if (length != 0 && CursorPos < length)
        {
            for (int i = CursorPos; i < length - 1; ++i)
                Text[i] = Text[i + 1];
            Text[length - 1] = '\0';
        }
    }
    else if (key == kMenuKeySelect)
    {
        result = MIR_NextItem;
    }

    return result;
}

/**
  \brief Sizes the item: Caption on the left, the text on the right (with a '_' added while the
         focused item's cursor sits after the text).
  \return  The item's size.
*/
// 0x830B8BF8
xcore::tRect cTextMenuItem::preRender()
{
    char buf[16];

    const bool focused = this == getMenu().getFocusItem();
    strcpy(buf, Text);
    const int length = (int)strlen(Text);
    if (focused && CursorPos == length && length < (int)sizeof(Text) - 1)
        strcat(buf, "_");

    xcore::tRect size;
    size = textPreRender(Caption, NULL, buf);
    return size;
}

/**
  \brief Draws the item box, Caption on the left and the text right aligned; the focused item
         underlines the character under the cursor.
  \param rect  Where to draw the item.
*/
// 0x830C1878
void cTextMenuItem::render(const xcore::tRect &rect)
{
    char buf[16];

    const bool focused = this == getMenu().getFocusItem();
    strcpy(buf, Text);
    const int length = (int)strlen(Text);
    if (focused && CursorPos == length && length < (int)sizeof(Text) - 1)
        strcat(buf, "_");

    xcore::tRect boxRect = rect;
    boxRect.X -= 2.5f;
    boxRect.H -= 5.0f;
    getMenu().drawBox(boxRect, focused ? cMenuItem::kBoxSelectedColor : cMenuItem::kBoxUnselectedColor);

    const xcore::tRGBA textClr = (this == getMenu().getFocusItem()) ? kTextSelectedColor : kTextUnselectedColor;
    getFont().SetColor(textClr);

    if (Caption != NULL)
        getFont().Text(rect.X + kMenuWidthPad, rect.Y + 5.0f - 1.0f, Caption);

    const float textWidth = getFont().TextExtent(buf);
    getFont().Text(rect.W - textWidth + rect.X - kMenuWidthPad, rect.Y + 5.0f - 1.0f, buf);

    if (focused)
    {
        // The text is right aligned, so the cursor character spans from the width of the text
        // from it to the end to the width from the next one; the underline is 3 high.
        const float cursorWidth = getFont().TextExtent(&buf[CursorPos]);
        const float nextWidth = getFont().TextExtent(&buf[CursorPos + 1]);
        const float bottom = rect.Y + rect.H - 5.0f;
        const float left = rect.W - cursorWidth + rect.X - kMenuWidthPad;
        const float right = rect.W - nextWidth + rect.X - kMenuWidthPad;
        const rw::math::vpu::Vector4 verts[4] =
        {
            rw::math::vpu::Vector4(left, bottom - 4.0f, 0.0f, 1.0f),
            rw::math::vpu::Vector4(left, bottom - 1.0f, 0.0f, 1.0f),
            rw::math::vpu::Vector4(right, bottom - 4.0f, 0.0f, 1.0f),
            rw::math::vpu::Vector4(right, bottom - 1.0f, 0.0f, 1.0f),
        };
        Sk8::Render::SimpleDraw::TriStrip drawMe(4, verts, textClr);
        drawMe.Draw();
    }
}
