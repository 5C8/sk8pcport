// (c) Electronic Arts. All Rights Reserved.

/// \file
/// LocalizerManager time formatting (FormatTime, SetupTimeFormat).

#include "Localizer/localizer.hpp"

namespace EA {
namespace Localizer {

/// Formats a time in the language's time format (the template SetupTimeFormat built in
/// mTimeFormatBuffer), starting at the first non-zero unit: h:mm:ss, m:ss.ff, s.ff or 0.ff.
/// flags are eTIME_FORMAT_FLAGS (sign, unused digits, hundredths). Returns the length of the
/// result.
// 0x830FC5A0
unsigned int LocalizerManager::FormatTime(char *string, int hours, int minutes, int seconds, int hundredths, bool addPrefix, int flags)
{
    USER_LOCALIZER_ASSERT(GetCurrentLanguage() > eLANGUAGE_TYPE_NONE, "Localizer: Language not set");

    bool keepLastDigit = (flags & eTIMER_FORMAT_FLAG_KEEP_LAST_DIGIT) > 0;
    bool shiftString = false;
    bool removeFirstSpace = false;
    char localBuffer[MAX_TIME_FORMAT_LENGTH];

    // Set the default digits: the template with its digit places ('-') as '0' or kept
    if (flags & eTIMER_FORMAT_FLAG_SHOW_UNUSED_DIGITS)
    {
        char *buffer = localBuffer;
        char *parser = mTimeFormatBuffer;
        while (*parser != '\0')
        {
            if (*parser == '-') *buffer = '0';
            else *buffer = *parser;
            parser++;
            buffer++;
        }
        *buffer = '\0';
    }
    else
    {
        StringCopy(localBuffer, mTimeFormatBuffer);
    }

    if (addPrefix)
    {
        StringCopy(string, mFormatPrefix, mFormatPrefixLength);
        string += mFormatPrefixLength;
    }

    if (hours != 0)
    {
        // Hours, minutes and seconds: the template without its fraction
        StringCopy(string, localBuffer);
        string[mLanguageDetails.mTimeFormatting.mFractionIndex - 1] = '\0';

        // Replace the separators
        int hoursOffset = 0;
        int minutesOffset = mLanguageDetails.mTimeFormatting.mMinuteIndex;
        int secondsOffset = mLanguageDetails.mTimeFormatting.mSecondIndex;
        string[minutesOffset - 1] = mLanguageDetails.mTimeFormatting.mHourSeparator;
        string[secondsOffset - 1] = mLanguageDetails.mTimeFormatting.mMinuteSeparator;

        // Set the times (a one-digit leading unit is printed with a leading space)
        IntToString(&string[hoursOffset], hours, mLanguageDetails.mTimeFormatting.mHourSize, false);
        IntToString(&string[minutesOffset], minutes, mLanguageDetails.mTimeFormatting.mMinuteSize, true);
        IntToString(&string[secondsOffset], seconds, mLanguageDetails.mTimeFormatting.mSecondSize, true);

        if (hours < 10)
        {
            removeFirstSpace = true;
        }
        if (((flags & eTIMER_FORMAT_FLAG_NEGATIVE) || (flags & eTIMER_FORMAT_FLAG_SHOW_PLUS_SIGN)) && (hours > 9))
        {
            shiftString = true;
        }
    }
    else if (minutes != 0)
    {
        // Minutes, seconds and hundredths: the template from the minutes on
        StringCopy(string, &localBuffer[mLanguageDetails.mTimeFormatting.mMinuteIndex]);

        // Replace the separators
        int minutesOffset = 0;
        int secondsOffset = mLanguageDetails.mTimeFormatting.mSecondIndex - mLanguageDetails.mTimeFormatting.mMinuteIndex;
        int hundred_offset = mLanguageDetails.mTimeFormatting.mFractionIndex - mLanguageDetails.mTimeFormatting.mMinuteIndex;
        string[secondsOffset - 1] = mLanguageDetails.mTimeFormatting.mMinuteSeparator;
        string[hundred_offset - 1] = mLanguageDetails.mTimeFormatting.mSecondSeparator;

        // Set the times
        IntToString(&string[minutesOffset], minutes, mLanguageDetails.mTimeFormatting.mMinuteSize, false);
        IntToString(&string[secondsOffset], seconds, mLanguageDetails.mTimeFormatting.mSecondSize, true);
        DecimalToString(&string[hundred_offset], hundredths, mLanguageDetails.mTimeFormatting.mFractionSize);

        if (minutes < 10)
        {
            removeFirstSpace = true;
        }
        if (((flags & eTIMER_FORMAT_FLAG_NEGATIVE) || (flags & eTIMER_FORMAT_FLAG_SHOW_PLUS_SIGN)) && (minutes > 9))
        {
            shiftString = true;
        }
    }
    else if (seconds != 0)
    {
        // Seconds and hundredths
        StringCopy(string, &localBuffer[mLanguageDetails.mTimeFormatting.mSecondIndex]);

        // Replace the separator
        int secondsOffset = 0;
        int hundred_offset = mLanguageDetails.mTimeFormatting.mFractionIndex - mLanguageDetails.mTimeFormatting.mSecondIndex;
        string[hundred_offset - 1] = mLanguageDetails.mTimeFormatting.mSecondSeparator;

        // Set the times
        IntToString(&string[secondsOffset], seconds, mLanguageDetails.mTimeFormatting.mSecondSize, false);
        DecimalToString(&string[hundred_offset], hundredths, mLanguageDetails.mTimeFormatting.mFractionSize);

        if (seconds < 10)
        {
            removeFirstSpace = true;
        }
        if (((flags & eTIMER_FORMAT_FLAG_NEGATIVE) || (flags & eTIMER_FORMAT_FLAG_SHOW_PLUS_SIGN)) && (seconds > 9))
        {
            shiftString = true;
        }
    }
    else
    {
        // Hundredths only, after a zero: the template from the last seconds digit on
        StringCopy(string, localBuffer + mLanguageDetails.mTimeFormatting.mFractionIndex - 2);

        // Replace the separator
        int hundred_offset = 2;
        string[hundred_offset - 1] = mLanguageDetails.mTimeFormatting.mSecondSeparator;

        // Set the times
        string[0] = '0';
        DecimalToString(&string[hundred_offset], hundredths, mLanguageDetails.mTimeFormatting.mFractionSize);

        if ((flags & eTIMER_FORMAT_FLAG_NEGATIVE) || (flags & eTIMER_FORMAT_FLAG_SHOW_PLUS_SIGN))
        {
            shiftString = true;
        }
    }
    // A two-digit leading unit leaves no room for the sign: shift the string right by one
    if (shiftString)
    {
        char temp[32];
        unsigned int numCharacters = StringLength(string);
        StringCopy(temp, string);
        if (!keepLastDigit)
            temp[numCharacters - 1] = '\0';
        StringCopy(string + 1, temp);
    }

    if ((hours == 0) && (flags & eTIMER_FORMAT_FLAG_DONT_SHOW_MS))
    {
        // Drop the hundredths: cut the string at its decimal separator, 3 characters from the
        // end for a 2-digit fraction, 4 for a 3-digit one
        int stringlength = StringLength(string);

        if ((string[stringlength - 3] == '.') || (string[stringlength - 3] == ','))
        {
            string[stringlength - 3] = '\0';
        }
        else
        {
            if ((string[stringlength - 4] == '.') || (string[stringlength - 4] == ','))
            {
                string[stringlength - 4] = '\0';
            }
        }
    }

    if (flags & eTIMER_FORMAT_FLAG_NEGATIVE)
    {
        string[0] = '-';
    }
    else if (flags & eTIMER_FORMAT_FLAG_SHOW_PLUS_SIGN)
    {
        string[0] = '+';
    }
    // (sic) A sign written over the leading space of a one-digit unit is removed with it below.
    if (removeFirstSpace)
    {
        // Remove the first space
        char *parser = string;
        while (*parser != '\0')
        {
            *parser = *(parser + 1);
            parser++;
        }
        *parser = '\0';
    }

    return StringLength(string);
}

// 0x830FCD60
void LocalizerManager::SetupTimeFormat()
{
    int language = GetCurrentLanguage();
    USER_LOCALIZER_ASSERT(language > eLANGUAGE_TYPE_NONE, "Localizer: Language not set");

    // Default format. Each unit has as many digits as its letter is repeated (hours at most 2),
    // the separators between them are kept.
    const char defaultFormat[] = {'h', 'h', ':', 'm', 'm', ':', 's', 's', '.', 'f', 'f', 0};

    // Get the format string
    char *timeFormat = (char *)mTimeStringFormat.mString;
    if (*timeFormat == '\0')
    {
        // No literal was registered: the format is the string registered by hash, from the
        // loaded string tables
        timeFormat = (char *)SearchForString(mTimeStringFormat.mStringHash);
    }
    // A missing or empty format, and the format of a labels pack, get the default format
    if ((timeFormat == NULL) || (StringLength(timeFormat) == 0) || (mLanguageType == eLANGUAGE_TYPE_LABELS))
    {
        USER_LOCALIZER_PRINTF("%", "Localizer: Invalide time format string");    // sic: the message is the argument of "%"
        timeFormat = const_cast<char *>(defaultFormat);
    }

    mLanguageDetails.mTimeFormatting.mHourIndex = -1;
    mLanguageDetails.mTimeFormatting.mMinuteIndex = -1;
    mLanguageDetails.mTimeFormatting.mSecondIndex = -1;
    mLanguageDetails.mTimeFormatting.mFractionIndex = -1;
    mLanguageDetails.mTimeFormatting.mHourSize = 0;
    mLanguageDetails.mTimeFormatting.mMinuteSize = 0;
    mLanguageDetails.mTimeFormatting.mSecondSize = 0;
    mLanguageDetails.mTimeFormatting.mFractionSize = 0;

    // Parse the time format string and build the template: '-' for each digit, the separators
    int index = 0;
    char *parser = timeFormat;
    while (*parser != '\0')
    {
        if ((*parser == 'h') && (mLanguageDetails.mTimeFormatting.mHourSize < 2))
        {
            if (mLanguageDetails.mTimeFormatting.mHourIndex < 0)
            {
                mLanguageDetails.mTimeFormatting.mHourIndex = index;
            }
            mLanguageDetails.mTimeFormatting.mHourSize++;
            mTimeFormatBuffer[index] = '-';
        }
        else if (*parser == 'm')
        {
            if (mLanguageDetails.mTimeFormatting.mMinuteIndex < 0)
            {
                mLanguageDetails.mTimeFormatting.mMinuteIndex = index;
            }
            mLanguageDetails.mTimeFormatting.mMinuteSize++;
            mTimeFormatBuffer[index] = '-';
        }
        else if (*parser == 's')
        {
            if (mLanguageDetails.mTimeFormatting.mSecondIndex < 0)
            {
                mLanguageDetails.mTimeFormatting.mSecondIndex = index;
            }
            mLanguageDetails.mTimeFormatting.mSecondSize++;
            mTimeFormatBuffer[index] = '-';
        }
        else if (*parser == 'f')
        {
            if (mLanguageDetails.mTimeFormatting.mFractionIndex < 0)
            {
                mLanguageDetails.mTimeFormatting.mFractionIndex = index;
            }
            mLanguageDetails.mTimeFormatting.mFractionSize++;
            mTimeFormatBuffer[index] = '-';
        }
        else if ((*parser != ':') && (*parser != '.') && (*parser != ',') && (*parser != 'h') && (*parser != '\'') && (*parser != '\"'))
        {
            USER_LOCALIZER_ASSERT(false, "Localizer: invalid char in time format");
        }
        else
        {
            mTimeFormatBuffer[index] = *parser;     // a separator, or a third 'h'
        }
        parser++;
        index++;
    }
    mTimeFormatBuffer[index] = '\0';
    int separatorIndex = mLanguageDetails.mTimeFormatting.mHourIndex + mLanguageDetails.mTimeFormatting.mHourSize;
    mLanguageDetails.mTimeFormatting.mHourSeparator = timeFormat[separatorIndex];
    separatorIndex = mLanguageDetails.mTimeFormatting.mMinuteIndex + mLanguageDetails.mTimeFormatting.mMinuteSize;
    mLanguageDetails.mTimeFormatting.mMinuteSeparator = timeFormat[separatorIndex];
    separatorIndex = mLanguageDetails.mTimeFormatting.mSecondIndex + mLanguageDetails.mTimeFormatting.mSecondSize;
    mLanguageDetails.mTimeFormatting.mSecondSeparator = timeFormat[separatorIndex];
}

} // namespace Localizer
} // namespace EA
