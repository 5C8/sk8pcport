// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EA Localizer: LocalizerManager (string tables loaded from language data, packed-string
/// conversion, locale formatting of numbers, currency, dates and times, sorting) and EndianSwap.

#ifndef LOCALIZER_LOCALIZER_HPP
#define LOCALIZER_LOCALIZER_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "user/LocalizerUserInclude.h"
#include "rw/core/base/endianswap.h"

namespace EA {
namespace Localizer {

/// Byte swapping of the little-endian values in language data loaded on this big-endian target. On a
/// little-endian host (PC) the values are already in host order and SwapEndian leaves them alone.
class EndianSwap
{
public:
    EndianSwap();

    ~EndianSwap();

    static void SwapEndian(unsigned int &value)
    {
#if defined(EA_PLATFORM_XENON)
        rw::ForcedEndianSwap32<unsigned int>(value);
#else
        (void)value;
#endif
    }

    static void SwapEndian(int &value)
    {
#if defined(EA_PLATFORM_XENON)
        rw::ForcedEndianSwap32<int>(value);
#else
        (void)value;
#endif
    }

    static void SwapEndian(unsigned short &value)
    {
#if defined(EA_PLATFORM_XENON)
        rw::ForcedEndianSwap16<unsigned short>(value);
#else
        (void)value;
#endif
    }
};

/// Kind of string table a language pack holds (SetCurrentLanguage).
enum eLanguageType
{
    eLANGUAGE_TYPE_NONE = -1,
    eLANGUAGE_TYPE_LANGUAGE = 0,
    eLANGUAGE_TYPE_LARGEST = 1,
    eLANGUAGE_TYPE_LABELS = 2,
};

/// FormatTime flags.
enum eTIME_FORMAT_FLAGS
{
    eTIMER_FORMAT_FLAG_NONE = 0,
    eTIMER_FORMAT_FLAG_NEGATIVE = 1,                // add a negative sign
    eTIMER_FORMAT_FLAG_SHOW_PLUS_SIGN = 2,          // display a '+' sign if the value is positive
    eTIMER_FORMAT_FLAG_SHOW_UNUSED_DIGITS = 4,      // show the digits even if they are zeroes
    eTIMER_FORMAT_FLAG_KEEP_LAST_DIGIT = 8,         // keep the last digit even when adding a +/- sign
    eTIMER_FORMAT_FLAG_DONT_SHOW_MS = 16,           // don't show the hundredths
};

class LocalizerHistogram;

/// Static localization manager: string tables of the loaded language packs (looked up by string
/// hash), conversion between packed, UCS-2, UTF-8 and ASCII strings, C#-style string formatting
/// with locale number/currency/date/time formats from the language data, and locale sorting.
class LocalizerManager
{
    typedef char LocalizerChar;
    typedef char PackedChar;
    typedef unsigned short UCS2Char;
    typedef char UTF8Char;
public:
    /// String table records and per-category table info of a loaded language pack.
    struct LanguageStringRecord
    {
        unsigned int mHash;
        unsigned char *mPackedString;
    };

    struct LanguageFileInfo
    {
        char mStringCategory[16];
        unsigned int mNumberStringRecords;
        unsigned char *mPackedStringTables;
        LocalizerManager::LanguageStringRecord *mRecordTables;
    };

    /// Type of a FormatString argument.
    enum eFORMAT_ARG_TYPE
    {
        eFORMAT_ARG_CHAR = 0,
        eFORMAT_ARG_INT = 1,
        eFORMAT_ARG_FLOAT = 2,
        eFORMAT_ARG_HASH = 3,
        eFORMAT_ARG_STRING_ID = 4,
        eFORMAT_ARG_CURRENCY = 5,
        eFORMAT_ARG_NONE = 6,
    };

    /// One parsed FormatString argument and its value.
    struct StringFormatInfo
    {
        LocalizerManager::eFORMAT_ARG_TYPE mType;
        unsigned int mIndex;
        unsigned int mFormatLength;
        unsigned int mPrecision;
        char *mParamPtr;
        union
        {
            unsigned int mInt32;
            double mDouble;
            char *mCharPtr;
        } mData;
    };

    /// Locale formats (number, time, currency, date) read from the language data, and their set.
    struct NumberFormatInfo
    {
        char mDecimalChar;
        char mGroupChar;
        signed char mGroupLength;
    };

    struct TimeFormatInfo
    {
        signed char mHourIndex;
        signed char mHourSize;
        char mHourSeparator;
        signed char mMinuteIndex;
        signed char mMinuteSize;
        char mMinuteSeparator;
        signed char mSecondIndex;
        signed char mSecondSize;
        char mSecondSeparator;
        signed char mFractionIndex;
        signed char mFractionSize;
    };

    struct CurrencyFormatInfo
    {
        char mDollarSymbol[10];
        char mGroupChar;
        signed char mGroupLength;
        char mDecimalChar;
        signed char mDecimalWanted;
        signed char mDollarSymbolBefore;
    };

    struct DateFormatInfo
    {
        signed char mMonthIndex;
        signed char mMonthSize;
        char mMonthSeparator;
        signed char mDayIndex;
        signed char mDaySize;
        char mDaySeparator;
        signed char mYearIndex;
        signed char mYearSize;
        char mYearSeparator;
    };

    struct LanguageDetails
    {
        LocalizerManager::NumberFormatInfo mNumberFormatting;
        LocalizerManager::TimeFormatInfo mTimeFormatting;
        LocalizerManager::DateFormatInfo mDateFormatting;
        LocalizerManager::CurrencyFormatInfo mCurrencyFormatting;
        bool mLocalizePercentage;
    };

    /// Packed string and its UCS-2 conversion, used while sorting.
    struct StringPair
    {
        char *mPackedString;
        unsigned short mUCS2String[512];
    };

    /// Format string registered for a format kind: a string hash or a literal.
    struct FormattingString
    {
        unsigned int mStringHash;
        char mString[256];

        FormattingString()
        : mStringHash(0)
        {
            mString[0] = 0;
        }
    };

private:
    static const unsigned int SORT_ORDER_STRING_SIZE = 512;
    static const unsigned int FORMATTING_STRING_SIZE = 256;
    static int mCategoryCount;
    static int mMaxCategories;
    static LocalizerManager::LanguageFileInfo *mCategories;
    static LocalizerHistogram *mWideCharHistogram;
    static LocalizerManager::FormattingString mDefaultStringFormat;
    static LocalizerManager::FormattingString mNumberStringFormat;
    static LocalizerManager::FormattingString mCurrencyStringFormat;
    static LocalizerManager::FormattingString mTimeStringFormat;
    static LocalizerManager::FormattingString mDateStringFormat;
    static LocalizerManager::FormattingString mPercentStringFormat;
    static LocalizerManager::FormattingString mSortOrderStringFormat;
    static unsigned int (*mReplaceCallback)(unsigned int);
    static const unsigned int MAX_PREFIX_LENGTH = 30;
    static char mFormatPrefix[MAX_PREFIX_LENGTH];
    static unsigned int mFormatPrefixLength;
    static bool mAllArgumentsStrings;
    static const unsigned int MAX_FORMAT_ARGS = 20;
    static LocalizerManager::StringFormatInfo mStringFormatInfo[MAX_FORMAT_ARGS];
    static const unsigned int MAX_TIME_FORMAT_LENGTH = 30;
    static char mTimeFormatBuffer[MAX_TIME_FORMAT_LENGTH];
    static const unsigned int MAX_DATE_FORMAT_LENGTH = 100;
    static char mDateFormatBuffer[MAX_DATE_FORMAT_LENGTH];
    static const unsigned int CONVERSION_BUFFER = 63;
    static char mConversionBuffer[CONVERSION_BUFFER + 1];
    static unsigned short mSortOrderStringUCS2[SORT_ORDER_STRING_SIZE];
    static char mSortOrderStringPacked[SORT_ORDER_STRING_SIZE];
    static LocalizerManager::LanguageDetails mLanguageDetails;
    static int mCurrentLanguage;
    static eLanguageType mLanguageType;

public:
#if defined(SK8_PC)
    /// PC port: a packed string that replaces the string table's for a label (NULL: the table's), asked by
    /// GetPackedString after the replace callback. The button prompts' PlayStation texts (sk8/code/fe/pc_prompts.cpp).
    static const char *(*mPCOverrideCallback)(unsigned int stringHash);
#endif

    static void Initialize(unsigned int maxCategories);

    static void Shutdown();

    static bool DoesStringExist(unsigned int label);

    static const char *GetLocalizedPercentSign();

    static void GetPackedString(char *buffer, unsigned int bufferSize, unsigned int stringHash, bool showLocalizationError);

    static char *GetPackedString(unsigned int stringHash, bool showLocalizationError);

    static char *GetPackedString(char *stringLabel, bool showLocalizationError);

    static int GetCurrentLanguage()
    {
        return LocalizerManager::mCurrentLanguage;
    }

    static void SetCurrentLanguage(int language, eLanguageType type);

    static int LoadLanguage(void *data);

    static int LoadHistogram(void *data);

    static int UnloadLanguage(void *data);

    static int UnloadHistogram(void *data);

    static unsigned int FormatString(char *string, unsigned int label, ...);

    static unsigned int FormatString(char *string, const char *format, ...);

    static void TreatArgumentsAsStrings(bool value)
    {
        LocalizerManager::mAllArgumentsStrings = value;
    }

    static unsigned int FormatTime(char *string, int hours, int minutes, int seconds, int hundredths, bool addPrefix, int flags);

    static unsigned int FormatTime(char *string, int minutes, int seconds, int hundredths, bool addPrefix, int flags)
    {
        return LocalizerManager::FormatTime(string, 0, minutes, seconds, hundredths, addPrefix, flags);
    }

    static unsigned int FormatTime(char *, int, int, bool, int);

    static unsigned int FormatTime(char *, int, bool, int);

    static unsigned int FormatNumber(char *string, float number, bool addPrefix, unsigned int precision);

    static unsigned int FormatNumber(char *string, int number, bool addPrefix);

    static unsigned int FormatDate(char *string, int day, int month, int year, bool addPrefix);

    static unsigned int FormatCurrency(char *string, float number, bool addPrefix);

    static void RegisterDefaultString(const char *label)
    {
        LocalizerManager::mDefaultStringFormat.mStringHash = LocalizerManager::StringHash(label);
    }

    static void RegisterDefaultStringLiteral(const char *);

    static void RegisterNumberString(const char *label)
    {
        LocalizerManager::mNumberStringFormat.mStringHash = LocalizerManager::StringHash(label);
    }

    static void RegisterNumberStringLiteral(const char *);

    static void RegisterCurrencyString(const char *label)
    {
        LocalizerManager::mCurrencyStringFormat.mStringHash = LocalizerManager::StringHash(label);
    }

    static void RegisterCurrencyStringLiteral(const char *);

    static void RegisterDateString(const char *label)
    {
        LocalizerManager::mDateStringFormat.mStringHash = LocalizerManager::StringHash(label);
    }

    static void RegisterDateStringLiteral(const char *);

    static void RegisterTimeString(const char *label)
    {
        LocalizerManager::mTimeStringFormat.mStringHash = LocalizerManager::StringHash(label);
    }

    static void RegisterTimeStringLiteral(const char *);

    static void RegisterSortOrderString(const char *label)
    {
        LocalizerManager::mSortOrderStringFormat.mStringHash = LocalizerManager::StringHash(label);
    }

    static void RegisterSortOrderStringLiteral(const char *);

    static void RegisterPercentSign(const char *);

    static void RegisterPercentSignLiteral(const char *);

    static void RegisterFormatPrefix(const char *prefix);

    static void RegisterReplaceHashCallback(unsigned int (*)(unsigned int));

    static void SortAsciiStrings(char **strings, int count);

    static void SortPackedStrings(char **strings, int count);

    static void SortUTF8Strings(char **strings, int count);

    static void SortUCS2Strings(unsigned short **strings, int count);

    static void SortLocalizerStrings(char **strings, int count);

    static int SortAsciiStringCompare(const void *objectA, const void *objectB);

    static int SortUCS2StringCompare(const void *objectA, const void *objectB);

    static unsigned int StringCopy(char *output, const char *input, unsigned int inputLength);

    static void StringCopy(char *output, const char *input);

    static unsigned int StringHash(const char *text);

    static unsigned int StringLength(const unsigned short *string);

    static unsigned int StringLength(const char *string);

    static void Test();

    static void AsciiToUCS2(unsigned short *to, const char *from);

    static void UCS2ToAscii(char *dest, unsigned int destlen, const unsigned short *src);

    static bool UTF8ToUCS2(unsigned short *ucs2String, int ucs2Length, const char *utf8String);

    static void PackedToUCS2(unsigned short *usc2String, int usc2StringSize, const char *packedString);

    static void UCS2ToPacked(char *packedString, int packedStringSize, const unsigned short *usc2String);

private:
    LocalizerManager();

    ~LocalizerManager();

    static void SetupLanguageFormats();

    static unsigned int FormatStringExplicit(char *string, unsigned int label, char *argList);

    static unsigned int FormatStringExplicit(char *string, const char *format, char *argList);

    static unsigned int CopyPackedString(char *output, const char *input, unsigned int inputLength);

    static void CopyPackedString(char *output, const char *input);

    static const unsigned char *SearchForString(unsigned int stringLabel, unsigned int categorieIndex);

    static const unsigned char *SearchForString(unsigned int stringLabel);

    static bool TestCompare(const char *, const char *);

    static void SetupNumberFormat();

    static unsigned int FormatNumberInternal(char *string, float number, bool addPrefix, char groupChar, char groupLength, char decimalChar, unsigned int precision);

    static void SetupTimeFormat();

    static void SetupCurrencyFormat();

    static void SetupDateFormat();

    static int GetPackedCharSortIndex(char c);

    static int GetUCS2CharSortIndex(unsigned short c);

    static void SetupSortingOrder();

    static void IntToString(char *dest, int value, int numDigits, bool leadingZero);

    static void DecimalToString(char *dest, int value, int numDigits);
};

} // namespace Localizer
} // namespace EA

char *GetLocalizedOrdinal(unsigned int number);

#endif // LOCALIZER_LOCALIZER_HPP
