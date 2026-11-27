// (c) Electronic Arts. All Rights Reserved.

/// \file
/// LocalizerManager date formatting (FormatDate, SetupDateFormat).

#include "Localizer/localizer.hpp"
#include "user/LocalizerUserInclude.h"

namespace EA {
namespace Localizer {

/// Formats day, month and year in the language's date format (the template SetupDateFormat
/// built in mDateFormatBuffer); returns the length of the result.
// 0x830FB890
unsigned int LocalizerManager::FormatDate(char *string, int day, int month, int year, bool addPrefix)
{
    int language = GetCurrentLanguage();
    USER_LOCALIZER_ASSERT(language > eLANGUAGE_TYPE_NONE, "Localizer: Language not set");

    // Set the default digits
    if (addPrefix)
    {
        StringCopy(string, mFormatPrefix, mFormatPrefixLength);
        string += mFormatPrefixLength;
    }
    StringCopy(string, mDateFormatBuffer);

    // Replace the separators
    int dayOffset = mLanguageDetails.mDateFormatting.mDayIndex;
    int monthOffset = mLanguageDetails.mDateFormatting.mMonthIndex;
    int yearOffset = mLanguageDetails.mDateFormatting.mYearIndex;
    if (mLanguageDetails.mDateFormatting.mDaySeparator != 0)
        string[dayOffset + mLanguageDetails.mDateFormatting.mDaySize] = mLanguageDetails.mDateFormatting.mDaySeparator;
    if (mLanguageDetails.mDateFormatting.mMonthSeparator != 0)
        string[monthOffset + mLanguageDetails.mDateFormatting.mMonthSize] = mLanguageDetails.mDateFormatting.mMonthSeparator;
    if (mLanguageDetails.mDateFormatting.mYearSeparator != 0)
        string[yearOffset + mLanguageDetails.mDateFormatting.mYearSize] = mLanguageDetails.mDateFormatting.mYearSeparator;

    // Set the times
    IntToString(&string[dayOffset], day, mLanguageDetails.mDateFormatting.mDaySize, true);
    IntToString(&string[monthOffset], month, mLanguageDetails.mDateFormatting.mMonthSize, true);
    IntToString(&string[yearOffset], year, mLanguageDetails.mDateFormatting.mYearSize, true);

    return StringLength(string);
}

// 0x830FBAD0
void LocalizerManager::SetupDateFormat()
{
    int language = GetCurrentLanguage();
    USER_LOCALIZER_ASSERT(language > eLANGUAGE_TYPE_NONE, "Localizer: Language not set");

    // The order is important here for parsing, obviously it is too for time display
    // It's probably 2 for all of them but fractions could be 3
    const char defaultFormat[] = {'d', 'd', '/', 'M', 'M', '/', 'y', 'y', 'y', 'y', 0};

    // Get the format string: the registered literal, else the string registered by hash
    char *dateFormat = (char *)mDateStringFormat.mString;
    if (*dateFormat == '\0')
    {
        dateFormat = (char *)SearchForString(mDateStringFormat.mStringHash);
    }
    // The default format replaces a missing or empty format, and the format of an
    // eLANGUAGE_TYPE_LABELS pack
    if ((dateFormat == NULL) || (StringLength(dateFormat) == 0) || (mLanguageType == eLANGUAGE_TYPE_LABELS))
    {
        // The message is the argument of the format "%", not the format, so it is not printed
        USER_LOCALIZER_PRINTF("%", "Localizer: Invalide date format string");
        dateFormat = const_cast<char *>(defaultFormat);
    }

    mLanguageDetails.mDateFormatting.mDayIndex = -1;
    mLanguageDetails.mDateFormatting.mMonthIndex = -1;
    mLanguageDetails.mDateFormatting.mYearIndex = -1;
    mLanguageDetails.mDateFormatting.mDaySize = 0;
    mLanguageDetails.mDateFormatting.mMonthSize = 0;
    mLanguageDetails.mDateFormatting.mYearSize = 0;
    mLanguageDetails.mDateFormatting.mDaySeparator = 0;
    mLanguageDetails.mDateFormatting.mMonthSeparator = 0;
    mLanguageDetails.mDateFormatting.mYearSeparator = 0;

    // Parse the date format string and build the template: '0' for each digit, the separators
    int index = 0;
    char *parser = dateFormat;
    while (*parser != '\0')
    {
        if (*parser == 'd')
        {
            if (mLanguageDetails.mDateFormatting.mDayIndex < 0)
            {
                mLanguageDetails.mDateFormatting.mDayIndex = index;
            }
            mLanguageDetails.mDateFormatting.mDaySize++;
            mDateFormatBuffer[index] = (char)'0';
        }
        else if (*parser == 'M')
        {
            if (mLanguageDetails.mDateFormatting.mMonthIndex < 0)
            {
                mLanguageDetails.mDateFormatting.mMonthIndex = index;
            }
            mLanguageDetails.mDateFormatting.mMonthSize++;
            mDateFormatBuffer[index] = (char)'0';
        }
        else if (*parser == 'y')
        {
            if (mLanguageDetails.mDateFormatting.mYearIndex < 0)
            {
                mLanguageDetails.mDateFormatting.mYearIndex = index;
            }
            mLanguageDetails.mDateFormatting.mYearSize++;
            mDateFormatBuffer[index] = (char)'0';
        }
        else if ((*parser != '/') && (*parser != '.') && (*parser != '-'))
        {
            USER_LOCALIZER_ASSERT(false, "Localizer: invalid char in date format");
        }
        else
        {
            mDateFormatBuffer[index] = (char)*parser;
        }
        parser++;
        index++;
    }
    mDateFormatBuffer[index] = (char)'\0';
    int separatorIndex = mLanguageDetails.mDateFormatting.mDayIndex + mLanguageDetails.mDateFormatting.mDaySize;
    mLanguageDetails.mDateFormatting.mDaySeparator = dateFormat[separatorIndex];
    separatorIndex = mLanguageDetails.mDateFormatting.mMonthIndex + mLanguageDetails.mDateFormatting.mMonthSize;
    mLanguageDetails.mDateFormatting.mMonthSeparator = dateFormat[separatorIndex];
    separatorIndex = mLanguageDetails.mDateFormatting.mYearIndex + mLanguageDetails.mDateFormatting.mYearSize;
    mLanguageDetails.mDateFormatting.mYearSeparator = dateFormat[separatorIndex];
}

} // namespace Localizer
} // namespace EA
