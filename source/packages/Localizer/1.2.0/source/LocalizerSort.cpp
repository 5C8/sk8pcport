// (c) Electronic Arts. All Rights Reserved.

/// \file
/// LocalizerManager string sorting in the language's sort order (the Sort*Strings functions, their
/// qsort compare functions, SetupSortingOrder).

#include "Localizer/localizer.hpp"
#include <stdlib.h>

namespace EA {
namespace Localizer {

/// Sorts an array of pointers to 8-bit strings with qsort, character by character in the
/// language's packed sort order (mSortOrderStringPacked).
// 0x830FAE50
void LocalizerManager::SortAsciiStrings(char **strings, int count)
{
    qsort(strings, count, sizeof(*(strings)), LocalizerManager::SortAsciiStringCompare);
}

/// Sorts packed strings: each is converted to UCS-2 once, the copies sorted, the strings reordered.
// 0x830FAE90
void LocalizerManager::SortPackedStrings(char **strings, int count)
{
    // We need to get the packed string before we sort, we should do it only once here and not for every compare
    StringPair *pairs = (StringPair *)USER_LOCALIZER_ALLOC(sizeof(StringPair) * count, "Localizer");
    unsigned short **UCS2String = (unsigned short **)USER_LOCALIZER_ALLOC(sizeof(unsigned short *) * count, "Localizer");
    for (int i = 0; i < count; i++)
    {
        pairs[i].mPackedString = strings[i];
        PackedToUCS2(pairs[i].mUCS2String, 2 * SORT_ORDER_STRING_SIZE, pairs[i].mPackedString);
        UCS2String[i] = pairs[i].mUCS2String;
    }

    // Sort
    SortUCS2Strings(UCS2String, count);

    // Update the sort order
    for (int i = 0; i < count; i++)
    {
        for (int j = 0; j < count; j++)
        {
            if (UCS2String[i] == pairs[j].mUCS2String)
            {
                strings[i] = pairs[j].mPackedString;
                break;
            }
        }
    }

    USER_LOCALIZER_FREE(pairs);
    USER_LOCALIZER_FREE(UCS2String);
}

// 0x830FB048
void LocalizerManager::SortUTF8Strings(char **strings, int count)
{
    // As SortPackedStrings: each UTF-8 string is converted to UCS-2 once (kept in mPackedString)
    StringPair *pairs = (StringPair *)USER_LOCALIZER_ALLOC(sizeof(StringPair) * count, "Localizer");
    unsigned short **UCS2String = (unsigned short **)USER_LOCALIZER_ALLOC(sizeof(unsigned short *) * count, "Localizer");
    for (int i = 0; i < count; i++)
    {
        pairs[i].mPackedString = strings[i];
        UTF8ToUCS2(pairs[i].mUCS2String, 2 * SORT_ORDER_STRING_SIZE, pairs[i].mPackedString);
        UCS2String[i] = pairs[i].mUCS2String;
    }

    // Sort
    SortUCS2Strings(UCS2String, count);

    // Update the sort order
    for (int i = 0; i < count; i++)
    {
        for (int j = 0; j < count; j++)
        {
            if (UCS2String[i] == pairs[j].mUCS2String)
            {
                strings[i] = pairs[j].mPackedString;
                break;
            }
        }
    }

    USER_LOCALIZER_FREE(pairs);
    USER_LOCALIZER_FREE(UCS2String);
}

/// Sorts an array of pointers to UCS-2 strings with qsort, in the UCS-2 sort order.
// 0x830FB200
void LocalizerManager::SortUCS2Strings(unsigned short **strings, int count)
{
    qsort(strings, count, sizeof(*(strings)), LocalizerManager::SortUCS2StringCompare);
}

/// Sorts strings in the Localizer's own character format.
// 0x830FB240
void LocalizerManager::SortLocalizerStrings(char **strings, int count)
{
    // Localizer strings are 8-bit strings in this build: they are sorted as ASCII strings,
    // character by character in the packed sort order (mSortOrderStringPacked, see
    // SetupSortingOrder).
    SortAsciiStrings(strings, count);
    // (a double-byte build has UCS-2 Localizer strings and sorts them with SortUCS2Strings)
}

/// qsort compare of two 8-bit strings (objectA and objectB point at the string pointers) by the
/// sort order position of each character: < 0, 0 or > 0 as objectA sorts before, with or after
/// objectB. Only the common length is compared: a prefix compares equal to the longer string.
// 0x830FB270
int LocalizerManager::SortAsciiStringCompare(const void *objectA, const void *objectB)
{
    char *stringA = *(char **)objectA;
    char *stringB = *(char **)objectB;

    // For each character, we need to look them up in the sort order list and compare the location in the list.
    // We can't just compare the character value
    while ((*stringA != '\0') && (*stringB != '\0'))
    {
        int indexA = GetPackedCharSortIndex(*stringA);
        int indexB = GetPackedCharSortIndex(*stringB);
        if (indexA < indexB)
        {
            return -1;
        }
        else if (indexA > indexB)
        {
            return 1;
        }
        else
        {
            stringA++;
            stringB++;
        }
    }

    return 0;
}

/// qsort compare of two UCS-2 strings (objectA and objectB point at the string pointers), as
/// SortAsciiStringCompare with the UCS-2 sort order (mSortOrderStringUCS2); also the compare
/// of SortPackedStrings and SortUTF8Strings, which sort UCS-2 copies.
// 0x830FB348
int LocalizerManager::SortUCS2StringCompare(const void *objectA, const void *objectB)
{
    unsigned short *stringA = *(unsigned short **)objectA;
    unsigned short *stringB = *(unsigned short **)objectB;

    // For each character, we need to look them up in the sort order list and compare the location in the list.
    // We can't just compare the character value
    while ((*stringA != '\0') && (*stringB != '\0'))
    {
        int indexA = GetUCS2CharSortIndex(*stringA);
        int indexB = GetUCS2CharSortIndex(*stringB);
        if (indexA < indexB)
        {
            return -1;
        }
        else if (indexA > indexB)
        {
            return 1;
        }
        else
        {
            stringA++;
            stringB++;
        }
    }

    return 0;
}

// 0x830FB420
int LocalizerManager::GetPackedCharSortIndex(char c)
{
    char *parser = mSortOrderStringPacked;
    while (*parser != '\0')
    {
        if (*parser == c)
            break;

        parser++;
    }
    // A character missing from the sort order gets its length: it sorts after every listed one
    return static_cast<int>(parser - mSortOrderStringPacked);
}

// 0x830FB480
int LocalizerManager::GetUCS2CharSortIndex(unsigned short c)
{
    unsigned short *parser = (unsigned short *)mSortOrderStringUCS2;
    while (*parser != '\0')
    {
        if (*parser == c)
            break;

        parser++;
    }
    // A character missing from the sort order gets its length: it sorts after every listed one
    return static_cast<int>(parser - mSortOrderStringUCS2);
}

// 0x830FB4E0
void LocalizerManager::SetupSortingOrder()
{
    int language = GetCurrentLanguage();
    USER_LOCALIZER_ASSERT(language > eLANGUAGE_TYPE_NONE, "Localizer: Language not set");

    // Default sort order, for a language without a sort order string: punctuation, digits,
    // lower case letters, upper case letters
    const char defaultOrder[] =
    {   '_', '-', '!', '@', '#', '$', '%', '^', '&', '*', '(', ')',
        '0', '1', '2', '3', '4', '5', '6', '7', '8', '9',
        'a', 'b', 'c', 'd', 'e', 'f', 'g', 'h', 'i', 'j',
        'k', 'l', 'm', 'n', 'o', 'p', 'q', 'r', 's', 't',
        'u', 'v', 'w', 'x', 'y', 'z',
        'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J',
        'K', 'L', 'M', 'N', 'O', 'P', 'Q', 'R', 'S', 'T',
        'U', 'V', 'W', 'X', 'Y', 'Z', 0
    };

    // Get the format string
    if (*mSortOrderStringFormat.mString != '\0')
    {
        UCS2ToPacked(mSortOrderStringPacked, SORT_ORDER_STRING_SIZE, mSortOrderStringUCS2);
        // (sic) The packed order is converted from the UCS-2 order before the registered
        // literal replaces that, so it keeps the previous order; only the UCS-2 order (packed,
        // UTF-8 and UCS-2 sorting) gets the literal.
        PackedToUCS2(mSortOrderStringUCS2, SORT_ORDER_STRING_SIZE, mSortOrderStringFormat.mString);
        // (a double-byte build copies the literal into mSortOrderStringUCS2 unconverted)
    }
    else
    {
        char *sortingOrder = (char *)SearchForString(mSortOrderStringFormat.mStringHash);
        if ((sortingOrder == NULL) || (StringLength(sortingOrder) == 0) || (mLanguageType == eLANGUAGE_TYPE_LABELS))
        {
            USER_LOCALIZER_PRINTF("%", "Localizer: Invalide sorting order string");    // sic: the message is the argument of "%"
            sortingOrder = const_cast<char *>(defaultOrder);
        }

        // Both sort orders come from the one string: mSortOrderStringPacked, used by
        // GetPackedCharSortIndex for 8-bit strings, is a copy of it, and mSortOrderStringUCS2,
        // used by GetUCS2CharSortIndex for UCS-2 strings (and so for packed and UTF-8 strings,
        // which are sorted as UCS-2), its conversion.
        CopyPackedString(mSortOrderStringPacked, sortingOrder);
        PackedToUCS2(mSortOrderStringUCS2, SORT_ORDER_STRING_SIZE, sortingOrder);
        // (a double-byte build copies the UCS-2 string as packed and converts that copy)
    }
}

} // namespace Localizer
} // namespace EA
