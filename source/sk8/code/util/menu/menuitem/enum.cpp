// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cEnumMenuItem: menu item stepping an int through the values of a table of enum tags.

#include "enum.h"

#include "scaffold/core/confman/consolevar.h"
#include "util/menu/menu.h"
#include "xcore/impl/rect.h"

/// The value text shown when *Enum holds none of the tag values.
static const char *const kBadEnumText = "-- Invalid --";

// 0x830A7020
cEnumMenuItem::cEnumMenuItem()
    : cMenuItem(-1)
{
    Caption = NULL;
    Enum = NULL;
    NumTags = 0;
}

// 0x830A70C8
cEnumMenuItem::cEnumMenuItem(int id)
    : cMenuItem(id)
{
    Caption = NULL;
    Enum = NULL;
    NumTags = 0;
}

// 0x830A7108
cEnumMenuItem::cEnumMenuItem(int id, int *flag, const char *cap, int num, const tCFMEnumTag *tags)
    : cMenuItem(id)
{
    Caption = cap;
    Enum = flag;
    NumTags = num;
    Tags = tags;
}

/**
  \brief Sets the tag table from an array ended by a tag whose Text is NULL.
  \param tags  The tags.
*/
// 0x830A1330
void cEnumMenuItem::setEnumTagsNullTerm(const tCFMEnumTag *tags)
{
    Tags = tags;
    NumTags = 0;

    while (tags[NumTags].Text != NULL)
        ++NumTags;
}

/**
  \brief Handles the base item's keys, then sends a command on select or steps *Enum to the
         previous (left/up) or next (right/down) tag value, wrapping around.
  \param inputIndex  The pad input.
  \return            The menu's onCommand result on select, else what cMenuItem::input returned.
*/
// 0x830B6930
tMIR cEnumMenuItem::input(int inputIndex)
{
    tMIR result = cMenuItem::input(inputIndex);

    if (!isLocked() && result == MIR_Null)
    {
        const tMenuKeys key = getKey(inputIndex);

        if (key == kMenuKeySelect)
        {
            result = getMenu().onCommand(this, 0);
        }
        else if (NumTags != 0)
        {
            for (int tagIndex = 0; tagIndex != NumTags; ++tagIndex)
            {
                if (*Enum == Tags[tagIndex].Value)
                {
                    if (key == kMenuKeyLeft || key == kMenuKeyUp)
                    {
                        *Enum = Tags[(NumTags + tagIndex - 1) % NumTags].Value;
                        getMenu().onChange(this);
                    }
                    else if (key == kMenuKeyRight || key == kMenuKeyDown)
                    {
                        *Enum = Tags[(tagIndex + 1) % NumTags].Value;
                        getMenu().onChange(this);
                    }
                    return result;
                }
            }

            // The value is none of the tags: back goes to the first tag, forward to the last.
            if (key == kMenuKeyLeft || key == kMenuKeyUp)
            {
                *Enum = Tags[0].Value;
                getMenu().onChange(this);
            }
            else if (key == kMenuKeyRight || key == kMenuKeyDown)
            {
                *Enum = Tags[NumTags - 1].Value;
                getMenu().onChange(this);
            }
        }
    }

    return result;
}

/**
  \brief Sizes the item for its caption and the widest of kBadEnumText and the tag texts.
  \return  The item's size.
*/
// 0x830BD9B8
xcore::tRect cEnumMenuItem::preRender()
{
    xcore::tRect size;

    size = textPreRender(Caption, NULL, kBadEnumText);

    for (int tagIndex = 0; tagIndex < NumTags; ++tagIndex)
    {
        const xcore::tRect tagSize = textPreRender(Caption, NULL, Tags[tagIndex].Text);

        if (tagSize.W > size.W)
            size = tagSize;
    }

    return size;
}

/**
  \brief Draws the caption and the text of the tag *Enum holds (kBadEnumText if none).
  \param rect  Where to draw the item.
*/
// 0x830C15C0
void cEnumMenuItem::render(const xcore::tRect &rect)
{
    for (int tagIndex = 0; tagIndex != NumTags; ++tagIndex)
    {
        if (*Enum == Tags[tagIndex].Value)
        {
            textRender(rect, Caption, NULL, Tags[tagIndex].Text, false);
            return;
        }
    }

    textRender(rect, Caption, NULL, kBadEnumText, false);
}
