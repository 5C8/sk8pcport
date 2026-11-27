// (c) Electronic Arts. All Rights Reserved.

/// \file
/// LocalizerManager number formatting (FormatNumber, FormatNumberInternal, SetupNumberFormat).

#include "Localizer/localizer.hpp"

namespace EA {
namespace Localizer {

char LocalizerManager::mConversionBuffer[CONVERSION_BUFFER + 1];

/// Formats an integer with the language's digit grouping into string, after the format prefix
/// when addPrefix is set; returns the length of the result. The digits are built backwards at
/// the end of mConversionBuffer.
// 0x830FA2F8
unsigned int LocalizerManager::FormatNumber(char *string, int number, bool addPrefix)
{
    USER_LOCALIZER_ASSERT(string != NULL, "Localizer: String buffer NULL!");
    USER_LOCALIZER_ASSERT(GetCurrentLanguage() > eLANGUAGE_TYPE_NONE, "Localizer: Language not set");

    // There is no sign handling: the digits of a negative number come out below '0'.

    mConversionBuffer[CONVERSION_BUFFER] = '\0';
    // p will walk backwards in conversionBuffer as we convert stuff
    char *p = &mConversionBuffer[CONVERSION_BUFFER - 1];

    // Extract formatting details.
    char groupChar = mLanguageDetails.mNumberFormatting.mGroupChar;
    int groupLength = mLanguageDetails.mNumberFormatting.mGroupLength;
    // (an integer needs no decimal character)

    char digit;
    int digitCount = 0;
    int radix = 10;
    bool groupFlag = (groupLength > 0);
    if (number != 0)
    {
        while (number)
        {
            if (groupFlag)
            {
                ++digitCount;
                if (digitCount > groupLength)
                {
                    *p-- = groupChar;
                    digitCount = 1;
                }
            }
            digit = (number % radix) + '0';
            number /= radix;
            *p-- = digit;
        }
    }
    else
    {
        *p-- = '0';
    }

    unsigned int stringLength = (unsigned int)((mConversionBuffer + CONVERSION_BUFFER) - p - 1);

    // The string is formated from the end
    if (addPrefix)
    {
        StringCopy(string, mFormatPrefix, mFormatPrefixLength);
        StringCopy(&string[mFormatPrefixLength], mConversionBuffer + CONVERSION_BUFFER - stringLength, stringLength);
        stringLength += mFormatPrefixLength;
    }
    else
    {
        StringCopy(string, mConversionBuffer + CONVERSION_BUFFER - stringLength, stringLength);
    }
    string[stringLength] = '\0';

    return stringLength;
}

// 0x830FA5C0
unsigned int LocalizerManager::FormatNumber(char *string, float number, bool addPrefix, unsigned int precision)
{
    // Extract formatting details.
    char groupChar = mLanguageDetails.mNumberFormatting.mGroupChar;
    char groupLength = mLanguageDetails.mNumberFormatting.mGroupLength;
    char decimalChar = mLanguageDetails.mNumberFormatting.mDecimalChar;
    return FormatNumberInternal(string, number, addPrefix, groupChar, groupLength, decimalChar, precision);
}

// 0x830FA640
unsigned int LocalizerManager::FormatNumberInternal(char *string, float number, bool addPrefix, char groupChar, char groupLength, char decimalChar, unsigned int precision)
{
    USER_LOCALIZER_ASSERT(string != NULL, "Localizer: String buffer NULL!");
    USER_LOCALIZER_ASSERT(GetCurrentLanguage() > eLANGUAGE_TYPE_NONE, "Localizer: Language not set");

    mConversionBuffer[CONVERSION_BUFFER] = '\0';

    double doubleNumber = number;
    double mathHelper;      // math helper variable
    int count;              // exponent count
    char digit;             // digit in human form for buffer
    char *p = NULL;         // pointer to where digits go in the buffer
    char *stringOut = NULL; // pointer to character data to print

    if (!stringOut)
    {
        // leave space for a possible round up of say 9.9 to 10.
        mConversionBuffer[0] = '0';
        stringOut = mConversionBuffer + 1;
        p = stringOut;

        mathHelper = 1.0;

        // for exponent style, count the doubleNumber of times we shift
        count = 0;
        {
            // figure out how many digits in the mantissa
            while (mathHelper < doubleNumber)
            {
                mathHelper *= 10.0;
                count++;
            }

            if (mathHelper > doubleNumber)
            {
                mathHelper /= 10.0;
                count--;
            }
        }

        // get ready to localise if necessary
        int digit_pos = count + 1;
        bool groupFlag = (groupLength > 0);

        // put the mantissa into the buffer
        while (mathHelper >= 1)
        {
            if (groupFlag)
            {
                if (digit_pos % groupLength == 0 && digit_pos != count + 1)
                    *p++ = groupChar;
                --digit_pos;
            }
            digit = (char)(doubleNumber / mathHelper);
            doubleNumber -= digit * mathHelper;
            *p++ = digit + '0';
            mathHelper /= 10.0;
        }

        // If nothing has been put out yet, put a leading zero
        if (p == stringOut)
            *p++ = '0';

        // Add the decimal point
        if (precision)
            *p++ = decimalChar;

        // now add the precision part
        while (precision--)
        {
            digit = (char)(doubleNumber *= 10.0);
            doubleNumber -= digit;
            mathHelper += digit;
            *p++ = digit + '0';
        }

        // If we ran out of precision, and the doubleNumber remaining is >= 5, round up
        if ((doubleNumber * 10.0) >= 5)
        {
            char *q = p - 1;

            // walk backwards
            while (1)
            {
                // turn '9's into '0's (we add 1)
                if (*q == '9')
                    *q = '0';
                // Skip the decimal character
                else if (*q == decimalChar)
                    ;
                // Skip the group character
                else if (groupFlag && (*q == groupChar))
                    ;
                // it was something else ie. !9 !decimal !group -> 0-8
                else
                    break;
                q--;
            }
            // Update the doubleNumber
            (*q)++;

            // We might have gone to conversionBuffer[0], so adjust stringOut if we did
            if (q < stringOut)
                stringOut -= 1;
        }
    }

    unsigned int stringLength = (unsigned int)(p - stringOut);

    // The string is formated from the beginning
    if (addPrefix)
    {
        StringCopy(string, mFormatPrefix, mFormatPrefixLength);
        StringCopy(&string[mFormatPrefixLength], stringOut, stringLength);
        stringLength += mFormatPrefixLength;
    }
    else
    {
        StringCopy(string, stringOut, stringLength);
    }
    string[stringLength] = '\0';

    return stringLength;
}

// 0x830FAB80
void LocalizerManager::SetupNumberFormat()
{
    int language = GetCurrentLanguage();
    USER_LOCALIZER_ASSERT(language > eLANGUAGE_TYPE_NONE, "Localizer: Language not set");

    // Get the format string
    const char defaultFormat[] = {'X', 'X', 'X', ',', 'X', 'X', 'X', '.', 'X', 'X', 0};
    char *numberFormat = (char *)mNumberStringFormat.mString;
    if (*numberFormat == '\0')
    {
        // No literal was registered: the format is the string registered by hash, from the
        // loaded string tables
        numberFormat = (char *)SearchForString(mNumberStringFormat.mStringHash);
    }
    // A missing or empty format, and the format of a labels pack, get the default format
    if ((numberFormat == NULL) || (StringLength(numberFormat) == 0) || (mLanguageType == eLANGUAGE_TYPE_LABELS))
    {
        USER_LOCALIZER_PRINTF("%", "Localizer: Invalide number format string");    // sic: the message is the argument of "%"
        numberFormat = const_cast<char *>(defaultFormat);
    }

    mLanguageDetails.mNumberFormatting.mDecimalChar = '-';
    mLanguageDetails.mNumberFormatting.mGroupChar = '-';
    mLanguageDetails.mNumberFormatting.mGroupLength = -1;

    // Parse the format: the first separator gives the group character and length, the next the decimal character
    int index = 0;
    char *parser = numberFormat;
    while (*parser != '\0')
    {
        unsigned char value = static_cast<unsigned char>(*parser);
        if ((*parser != '.') && (*parser != ',') && (*parser != ' ') && (value != 0xA0 /*HS*/) && (*parser != 'X'))
        {
            USER_LOCALIZER_ASSERT(false, "Localizer: invalid char in number format");
        }
        else if (*parser == 'X')
        {
            // Do Nothing
        }
        else
        {
            if (mLanguageDetails.mNumberFormatting.mGroupLength < 0)
            {
                mLanguageDetails.mNumberFormatting.mGroupLength = (signed char)(parser - numberFormat);
            }
            if (mLanguageDetails.mNumberFormatting.mGroupChar == '-')
            {
                mLanguageDetails.mNumberFormatting.mGroupChar = *parser;
            }
            else
            {
                mLanguageDetails.mNumberFormatting.mDecimalChar = *parser;
            }
        }
        parser++;
        index++;
    }
}

} // namespace Localizer
} // namespace EA
