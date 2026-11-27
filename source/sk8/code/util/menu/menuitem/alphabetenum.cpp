// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cAlphabetEnumMenuItem: an enum menu item whose shift keys jump to the next or previous initial letter.

#include "alphabetenum.h"

#include "scaffold/core/confman/consolevar.h"
#include "util/menu/menu.h"

#include <ctype.h>

// 0x830B5390
cAlphabetEnumMenuItem::cAlphabetEnumMenuItem()
    : cEnumMenuItem()
{
}

// 0x830B5450
cAlphabetEnumMenuItem::cAlphabetEnumMenuItem(int id)
    : cEnumMenuItem(id)
{
}

// 0x830B5490
cAlphabetEnumMenuItem::cAlphabetEnumMenuItem(int id, int *flag, const char *cap, int num, const tCFMEnumTag *tags)
    : cEnumMenuItem(id, flag, cap, num, tags)
{
}

/**
  \brief Handles the enum item's keys, then the shift keys: left shift moves *Enum back to the
         nearest tag (wrapping around) whose text starts with another letter than the current
         one, right shift forward; when *Enum is none of the tags they pick the first or last tag.
  \param inputIndex  The pad input.
  \return            What cEnumMenuItem::input returned.
*/
// 0x830BD2D0
tMIR cAlphabetEnumMenuItem::input(int inputIndex)
{
    const tMIR result = cEnumMenuItem::input(inputIndex);

    if (!isLocked() && result == MIR_Null)
    {
        const tMenuKeys key = getKey(inputIndex);

        if (NumTags != 0)
        {
            int current = 0;
            while (current != NumTags && *Enum != Tags[current].Value)
                ++current;

            if (current == NumTags)
            {
                if (key == kMenuKeyLeftShift)
                {
                    *Enum = Tags[0].Value;
                    getMenu().onChange(this);
                }
                else if (key == kMenuKeyRightShift)
                {
                    *Enum = Tags[NumTags - 1].Value;
                    getMenu().onChange(this);
                }
                return result;
            }

            const char letter = (char)tolower(Tags[current].Text[0]);

            if (key == kMenuKeyLeftShift)
            {
                for (int step = 1; step < NumTags; ++step)
                {
                    const int index = (NumTags - step + current) % NumTags;
                    if ((char)tolower(Tags[index].Text[0]) != letter)
                    {
                        *Enum = Tags[index].Value;
                        getMenu().onChange(this);
                        return result;
                    }
                }
            }
            else if (key == kMenuKeyRightShift)
            {
                for (int step = 1; step < NumTags; ++step)
                {
                    const int index = (step + current) % NumTags;
                    if ((char)tolower(Tags[index].Text[0]) != letter)
                    {
                        *Enum = Tags[index].Value;
                        getMenu().onChange(this);
                        return result;
                    }
                }
            }
        }
    }

    return result;
}
