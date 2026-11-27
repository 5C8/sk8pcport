// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cRGBAMenuItem: expandable menu item that edits an RGBA colour, one channel item per component.

#include "argb.h"

// The channel items are drawn indented by this many pixels below the title row.
enum { kChannelIndent = 20 };

/**
  \brief Builds the title row and the Alpha, Red, Green and Blue channel items of color.
*/
// 0x830B5728
cRGBAMenuItem::cRGBAMenuItem(int id, const char *caption, xcore::tRGBA *color)
    : cExpandMenuItem(id, &Title)
    , Color(color)
    , Alpha(color, cColorMenuItem::CMI_Alpha)
    , Red(color, cColorMenuItem::CMI_Red)
    , Green(color, cColorMenuItem::CMI_Green)
    , Blue(color, cColorMenuItem::CMI_Blue)
    , Title(caption, color)
{
    m_inEditMode = false;
    ExpandMenu.addItem(&Alpha, -1);
    ExpandMenu.addItem(&Red, -1);
    ExpandMenu.addItem(&Green, -1);
    ExpandMenu.addItem(&Blue, -1);
}

/**
  \brief Collapsed, select enters edit mode and the other keys go to the base item. In edit mode
         select, back and cancel leave it (cancel also exits the menu); the other keys go to the
         focused channel item, whose next/previous item results move the focus between channels.
  \param inputIndex  The pad input.
  \return            What the outer menu should do.
*/
// 0x830B5970
// (#line: the assert below passes line 48.)
#line 22
tMIR cRGBAMenuItem::input(int inputIndex)
{
    const tMenuKeys key = getKey(inputIndex);
    // Collapsed: select opens the channel items for editing, other keys go to the base item.
    if (!m_inEditMode)
    {
        if (key != kMenuKeySelect)
            return cMenuItem::input(inputIndex);

        m_inEditMode = true;
        return MIR_Null;
    }

    // Edit mode: select and back leave it, cancel also the menu; other keys go to the channel.
    switch (key)
    {
        case kMenuKeySelect:
            break;
        case kMenuKeyCancel:
            m_inEditMode = false;
            return MIR_ExitMenu;
        case kMenuKeyBack:
            break;

        default:
        {
            XCORE_ASSERT(ExpandMenu.NumItems > 0);
            ExpandMenu.checkFocus();
            const tMIR result = ExpandMenu.Items[ExpandMenu.FocusItem]->input(inputIndex);

            if (isLocked())
                return MIR_Null;

            // Moving past the first or last channel moves the focus within the channels.
            switch (result)
            {
                case MIR_NextItem:
                    ExpandMenu.nextFocus();
                    return MIR_Null;
                case MIR_PrevItem:
                    ExpandMenu.prevFocus();
                    return MIR_Null;
            }
            return result;
        }
    }

    m_inEditMode = false;
    return MIR_Null;
}

/**
  \brief Sizes every active item into ItemRect; the item's size is the title row, plus the channel
         rows in edit mode, as wide as the widest (indented) row.
  \return  The item's size.
*/
// 0x830A6750
// (#line: the assert below passes line 87.)
#line 85
xcore::tRect cRGBAMenuItem::preRender()
{
    XCORE_ASSERT(ExpandMenu.NumItems > 0);

    xcore::tRect size;
    size.X = size.Y = size.W = size.H = 0.0f;
    ExpandMenu.MenuSys = getMenu().getMenuSys();

    for (int i = 0; i < ExpandMenu.NumItems; ++i)
    {
        if (ExpandMenu.Items[i]->isActive())
        {
            ItemRect[i] = ExpandMenu.Items[i]->preRender();

            // Collapsed, only the title row counts in the height.
            if (m_inEditMode || ExpandMenu.Items[i] == &Title)
                size.H += ItemRect[i].H;

            const int indent = (ExpandMenu.Items[i] == &Title) ? 0 : kChannelIndent;
            const float width = ItemRect[i].W + indent;
            if (width > size.W)
                size.W = width;
        }
        else
        {
            ItemRect[i] = xcore::tRect(0.0f, 0.0f, 0.0f, 0.0f);
        }
    }

    return size;
}

/**
  \brief Draws the title row and, in edit mode, the channel rows below it, indented; all in the
         selected style while this item has the menu's focus.
  \param irect  Where to draw the item.
*/
// 0x830A6978
void cRGBAMenuItem::render(const xcore::tRect &irect)
{
    xcore::tRect rect = irect;

    for (int i = 0; i < ExpandMenu.NumItems; ++i)
    {
        // Collapsed, only the title row is drawn.
        if (ExpandMenu.Items[i]->isActive() && (m_inEditMode || ExpandMenu.Items[i] == &Title))
        {
            const int indent = (ExpandMenu.Items[i] == &Title) ? 0 : kChannelIndent;
            ItemRect[i].Y = rect.Y;
            ItemRect[i].X = rect.X + indent;
            ItemRect[i].W = rect.W - indent;
            ExpandMenu.Items[i]->renderForced(ItemRect[i], this == getMenu().getFocusItem());
            rect.Y += ItemRect[i].H;
        }
    }
}

// 0x830A6B48
void cRGBAMenuItem::gainFocus(tMIGainFocus whence)
{
    Title.gainFocus(whence);
}

// 0x830A6B68
void cRGBAMenuItem::loseFocus()
{
    Title.loseFocus();
    m_inEditMode = false;
}
