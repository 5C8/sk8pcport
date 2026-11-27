// (c) Electronic Arts. All Rights Reserved.

/// \file
/// LocalizerManager currency formatting (FormatCurrency, SetupCurrencyFormat).

#include "Localizer/localizer.hpp"
#include "user/LocalizerUserInclude.h"

namespace EA {
namespace Localizer {

/// Formats number as an amount of the language's currency; returns the length of the result.
// 0x830FBF88
unsigned int LocalizerManager::FormatCurrency(char *string, float number, bool addPrefix)
{
    unsigned int count = 0;
    if (addPrefix)
    {
        // Do the prefix
        StringCopy(string, mFormatPrefix, mFormatPrefixLength);
        string += mFormatPrefixLength;
        count += mFormatPrefixLength;
    }

    if (mLanguageDetails.mCurrencyFormatting.mDollarSymbolBefore)
    {
        int length = StringLength(mLanguageDetails.mCurrencyFormatting.mDollarSymbol);
        StringCopy(string, mLanguageDetails.mCurrencyFormatting.mDollarSymbol, length);
        string += length;
        count += length;
    }

    // Extract formatting details.
    char groupChar = mLanguageDetails.mCurrencyFormatting.mGroupChar;
    char groupLength = mLanguageDetails.mCurrencyFormatting.mGroupLength;
    char decimalChar = mLanguageDetails.mCurrencyFormatting.mDecimalChar;
    unsigned int precision = mLanguageDetails.mCurrencyFormatting.mDecimalWanted ? 2 : 0;
    unsigned int numberLength = FormatNumberInternal(string, number, false, groupChar, groupLength, decimalChar, precision);
    string += numberLength;
    count += numberLength;

    if (!mLanguageDetails.mCurrencyFormatting.mDollarSymbolBefore)
    {
        int length = StringLength(mLanguageDetails.mCurrencyFormatting.mDollarSymbol);
        StringCopy(string, mLanguageDetails.mCurrencyFormatting.mDollarSymbol, length);
        string[length] = (char)'\0';
        string += length;
        count += length;
    }
    // NULL terminate the string
    string[0] = '\0';

    return count;
}

// 0x830FC188
void LocalizerManager::SetupCurrencyFormat()
{
    int language = int(GetCurrentLanguage());
    USER_LOCALIZER_ASSERT(language > eLANGUAGE_TYPE_NONE, "Localizer: Language not set");

    // The order is important here for parsing, obviously it is too for time display
    // It's probably 2 for all of them but fractions could be 3
    const char defaultFormat[] = {'$', 'X', 'X', 'X', ',', 'X', 'X', 'X', '.', 'X', 'X', 0};
    // The symbol may also follow the number ("XXX,XXX.XX$") and the decimals may be left out
    // ("$XXX,XXX", "XXX,XXX$"): each X is a digit, the first separator after the third X
    // groups the digits, a second one marks the decimals.

    // Get the format string
    char *currencyFormat = (char *)mCurrencyStringFormat.mString;
    if (*currencyFormat == '\0')
    {
        // Not a literal: the string registered by hash
        currencyFormat = (char *)SearchForString(mCurrencyStringFormat.mStringHash);
    }
    if ((currencyFormat == NULL) || (StringLength(currencyFormat) == 0) || (mLanguageType == eLANGUAGE_TYPE_LABELS))
    {
        // The message is passed as the argument of the format "%", not as the format, so it
        // is not printed
        USER_LOCALIZER_PRINTF("%", "Localizer: Invalide currency format string");
        currencyFormat = const_cast<char *>(defaultFormat);
    }

    // '-' marks the group and decimal characters as not found yet
    mLanguageDetails.mCurrencyFormatting.mDollarSymbol[0] = '\0';
    mLanguageDetails.mCurrencyFormatting.mGroupChar = '-';
    mLanguageDetails.mCurrencyFormatting.mGroupLength = 3;
    mLanguageDetails.mCurrencyFormatting.mDecimalChar = '-';

    // Parse the currency format string and update the currency display
    int index = 0;
    char *parser = currencyFormat;
    int xCount = 0;
    while (*parser != '\0')
    {
        unsigned char value = static_cast<unsigned char>(*parser);
        if (value == 'X')
        {
            // Found the first X for the number
            if (xCount == 0)
            {
                // If we are not at the beginning, then we have dollar sign before the number
                mLanguageDetails.mCurrencyFormatting.mDollarSymbolBefore = (parser != currencyFormat);
                if ((mLanguageDetails.mCurrencyFormatting.mDollarSymbolBefore) && (mLanguageDetails.mCurrencyFormatting.mDollarSymbol[0] == '\0'))
                {
                    // Grab the dollar sign
                    int size = int(parser - currencyFormat);
                    StringCopy(mLanguageDetails.mCurrencyFormatting.mDollarSymbol, currencyFormat, size);
                    mLanguageDetails.mCurrencyFormatting.mDollarSymbol[size] = '\0';
                }
            }

            xCount++;
        }
        // 160 is the hard space code
        else if (((value == '.') || (value == ',') || (value == ' ') || (value == 0xA0)) && (xCount < 8))
        {
            if (mLanguageDetails.mCurrencyFormatting.mGroupChar == '-')
            {
                mLanguageDetails.mCurrencyFormatting.mGroupChar = value;
                mLanguageDetails.mCurrencyFormatting.mGroupLength = char((parser - currencyFormat) - StringLength(mLanguageDetails.mCurrencyFormatting.mDollarSymbol));
            }
            else if (mLanguageDetails.mCurrencyFormatting.mDecimalChar == '-')
            {
                mLanguageDetails.mCurrencyFormatting.mDecimalChar = value;
                mLanguageDetails.mCurrencyFormatting.mDecimalWanted = true;
            }
        }
        else
        {
            // In this scenario the dollar sign is after the number
            if ((((xCount == 6) && (mLanguageDetails.mCurrencyFormatting.mDecimalChar == '-')) ||
                ((xCount == 8) && (mLanguageDetails.mCurrencyFormatting.mDecimalChar != '-'))) &&
                (mLanguageDetails.mCurrencyFormatting.mDollarSymbol[0] == '\0'))
            {
                mLanguageDetails.mCurrencyFormatting.mDollarSymbolBefore = false;

                // Grab the dollar sign
                int size = StringLength(parser);
                StringCopy(mLanguageDetails.mCurrencyFormatting.mDollarSymbol, parser);
                mLanguageDetails.mCurrencyFormatting.mDollarSymbol[size] = '\0';
            }
        }
        parser++;
        index++;
    }
}

} // namespace Localizer
} // namespace EA
