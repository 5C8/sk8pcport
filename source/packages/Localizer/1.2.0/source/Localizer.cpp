// (c) Electronic Arts. All Rights Reserved.

/// \file
/// LocalizerManager core: loading of language packs and histograms, string lookup by hash,
/// C#-style string formatting and conversion between packed, UCS-2, UTF-8 and ASCII strings.

#include "Localizer/localizer.hpp"
#include "Localizer/LocalizerChunk.hpp"
#include "Localizer/localizerhistogram.hpp"
#include "user/LocalizerUserInclude.h"

namespace EA {
namespace Localizer {

int LocalizerManager::mCategoryCount = -1;
int LocalizerManager::mMaxCategories = -1;
LocalizerManager::LanguageFileInfo *LocalizerManager::mCategories;
LocalizerHistogram *LocalizerManager::mWideCharHistogram;

LocalizerManager::StringFormatInfo LocalizerManager::mStringFormatInfo[MAX_FORMAT_ARGS];
bool LocalizerManager::mAllArgumentsStrings;
char LocalizerManager::mDateFormatBuffer[MAX_DATE_FORMAT_LENGTH];
char LocalizerManager::mTimeFormatBuffer[MAX_TIME_FORMAT_LENGTH];

// Handle prefixing the string for localization use or not
char LocalizerManager::mFormatPrefix[MAX_PREFIX_LENGTH];
unsigned int LocalizerManager::mFormatPrefixLength;
unsigned int (*LocalizerManager::mReplaceCallback)(unsigned int);
#if defined(SK8_PC)
const char *(*LocalizerManager::mPCOverrideCallback)(unsigned int);
#endif

// Format strings registered for each kind of formatting: a string hash or a literal
LocalizerManager::FormattingString LocalizerManager::mDefaultStringFormat;
LocalizerManager::FormattingString LocalizerManager::mNumberStringFormat;
LocalizerManager::FormattingString LocalizerManager::mCurrencyStringFormat;
LocalizerManager::FormattingString LocalizerManager::mDateStringFormat;
LocalizerManager::FormattingString LocalizerManager::mTimeStringFormat;
LocalizerManager::FormattingString LocalizerManager::mPercentStringFormat;
LocalizerManager::FormattingString LocalizerManager::mSortOrderStringFormat;

char LocalizerManager::mSortOrderStringPacked[SORT_ORDER_STRING_SIZE];
unsigned short LocalizerManager::mSortOrderStringUCS2[SORT_ORDER_STRING_SIZE];

// Formats of the default language (US English) until a language pack sets its own
LocalizerManager::LanguageDetails LocalizerManager::mLanguageDetails =
{
    {'.', ',', 3},                                  // NumberFormatInfo
    {0, 0, ':', 0, 0, ':', 0, 0, ':', 0, 0},        // TimeFormatInfo
    {0, 2, '/', 0, 2, '/', 0, 4, 0},                // DateFormatInfo
    {"$", ',', 3, '.', 0, 1},                       // CurrencyFormatInfo
    false                                           // mLocalizePercentage
};

// Start with an unset language
int LocalizerManager::mCurrentLanguage = eLANGUAGE_TYPE_NONE;
eLanguageType LocalizerManager::mLanguageType = eLANGUAGE_TYPE_NONE;

/// Precision of a float argument that gives none ("{0:f}").
enum { kDefaultFloatPrecision = 3 };

/**
  \brief Allocates and clears the table of language categories (the string tables of the loaded
         language packs).
  \param maxCategories  Most language packs loaded at once.
*/
// 0x830F7A68
void LocalizerManager::Initialize(unsigned int maxCategories)
{
    mCategoryCount = 0;
    mMaxCategories = maxCategories;
    mCategories = (LanguageFileInfo *)USER_LOCALIZER_ALLOC(sizeof(LanguageFileInfo) * mMaxCategories, "Localizer");
    USER_LOCALIZER_MEMSET(mCategories, 0, sizeof(LanguageFileInfo) * mMaxCategories);
}

/// Frees the category table.
// 0x830F7AF8
void LocalizerManager::Shutdown()
{
    mCategoryCount = 0;
    mMaxCategories = 0;
    USER_LOCALIZER_FREE(mCategories);
    mCategories = NULL;
}

/// Whether a loaded language pack has the string of hash label.
// 0x830F7B58
bool LocalizerManager::DoesStringExist(unsigned int label)
{
    if (SearchForString(label) == NULL)
        return false;
    else
        return true;
}

static const char gDefaultPercentString[1] = { '%' };   // percent sign when none is registered (no terminator)
// 0x830F7B98
const char *LocalizerManager::GetLocalizedPercentSign()
{
    USER_LOCALIZER_ASSERT(GetCurrentLanguage() > eLANGUAGE_TYPE_NONE, "Localizer: Language not set");

    if (*mPercentStringFormat.mString != '\0')
    {
        return mPercentStringFormat.mString;
    }
    else if (mPercentStringFormat.mStringHash == 0)
    {
        return gDefaultPercentString;
    }
    else
    {
        return GetPackedString(mPercentStringFormat.mStringHash, true);
    }
}

/**
  \brief Packed string of a label (its StringHash) or, in the next overload, of a string hash
         (passed through the replace callback first).
  \param showLocalizationError  When no loaded pack has the string, return the registered default
                                string instead of NULL.
*/
// 0x830F7C50
char *LocalizerManager::GetPackedString(char *stringLabel, bool showLocalizationError)
{
    return GetPackedString(StringHash(stringLabel), showLocalizationError);
}

// 0x830F7C90
char *LocalizerManager::GetPackedString(unsigned int stringHash, bool showLocalizationError)
{
    USER_LOCALIZER_ASSERT(GetCurrentLanguage() > eLANGUAGE_TYPE_NONE, "Localizer: Language not set");

    if (mReplaceCallback != NULL)
    {
        stringHash = mReplaceCallback(stringHash);
    }

#if defined(SK8_PC)
    if (mPCOverrideCallback != NULL)
    {
        if (const char *pcString = mPCOverrideCallback(stringHash))
            return const_cast<char *>(pcString);
    }
#endif

    const unsigned char *str = SearchForString(stringHash);

    // mString is an array, so the second test always passes (later versions test mString[0])
    if (showLocalizationError && (!str) && ((mDefaultStringFormat.mStringHash != 0) || (mDefaultStringFormat.mString != NULL)))
    {
        str = (const unsigned char *)mDefaultStringFormat.mString;
        if (*str == '\0')
            str = SearchForString(mDefaultStringFormat.mStringHash);
        // The default string better be in the DB!
        USER_LOCALIZER_ASSERT(str, "Localizer: Default String not found! Did you register the default string?");
    }
    return (char *)str;
}

// 0x830F7DD0
void LocalizerManager::GetPackedString(char *buffer, unsigned int bufferSize, unsigned int stringHash, bool showLocalizationError)
{
    char *str = GetPackedString(stringHash, showLocalizationError);
    CopyPackedString(buffer, str, bufferSize);
}

// 0x830F7E20
void LocalizerManager::RegisterFormatPrefix(const char *prefix)
{
    mFormatPrefixLength = StringLength(prefix);
    USER_LOCALIZER_ASSERT(mFormatPrefixLength < MAX_PREFIX_LENGTH, "Localizer: Prefix too long for internal buffer.");
    mFormatPrefixLength = mFormatPrefixLength < MAX_PREFIX_LENGTH ? mFormatPrefixLength : MAX_PREFIX_LENGTH - 1;
    StringCopy(mFormatPrefix, prefix, mFormatPrefixLength);
    mFormatPrefix[mFormatPrefixLength] = '\0';
}

// 0x830F7F10
void LocalizerManager::StringCopy(char *output, const char *input)
{
    unsigned int n = 0;
    while ((output[n] = input[n])) n++;
}

// 0x830F7F60
unsigned int LocalizerManager::StringCopy(char *output, const char *input, unsigned int inputLength)
{
    unsigned int n = 0;
    while (n < inputLength)
    {
        output[n] = input[n];
        n++;
    }
    return n;
}

// 0x830F7FB8
void LocalizerManager::CopyPackedString(char *output, const char *input)
{
    unsigned int n = 0;
    while ((output[n] = input[n])) n++;
}

// 0x830F8008
unsigned int LocalizerManager::CopyPackedString(char *output, const char *input, unsigned int inputLength)
{
    unsigned int n = 0;
    while (n < inputLength)
    {
        output[n] = input[n];
        n++;
    }
    return n;
}

// *** Don't change this algorithm or all sorts of things won't work anymore.
// 0x830F8060
unsigned int LocalizerManager::StringHash(const char *text)
{
    unsigned int hash = (unsigned int)~0;
    while (*text)
    {
        hash = (hash << 5) + hash;
        hash += *(unsigned char *)text++;
    }
    return hash;
}

// 0x830F80C0
unsigned int LocalizerManager::StringLength(const char *string)
{
    unsigned int length = 0;
    while (string[length] != '\0')
    {
        length++;
    }
    return length;
}

// 0x830F80F8
unsigned int LocalizerManager::StringLength(const unsigned short *string)
{
    unsigned int length = 0;
    while (string[length] != '\0')
    {
        length++;
    }
    return length;
}

// 0x830F8138
void LocalizerManager::SetCurrentLanguage(int language, eLanguageType type)
{
    mCurrentLanguage = language;
    mLanguageType = type;
    SetupLanguageFormats();
}

// 0x830F8180
void LocalizerManager::SetupLanguageFormats()
{
    SetupNumberFormat();
    SetupTimeFormat();
    SetupCurrencyFormat();
    SetupDateFormat();
    SetupSortingOrder();
}

// 0x830F81B0
int LocalizerManager::LoadLanguage(void *data)
{
    LocalizerChunk *chunk = (LocalizerChunk *)data;
    chunk->EndianSwap();
    if (chunk->GetID() == LOCALIZERCHUNK_LANGUAGE)
    {
        USER_LOCALIZER_ASSERT(mMaxCategories > 0, "Localizer: Initialized not called!");

        LanguageChunkHeader *header = (LanguageChunkHeader *)chunk->GetData();
        header->EndianSwap();

        // Find the index to use
        int index = 0;
        for (index = 0; index < mMaxCategories; index++)
        {
            if (mCategories[index].mNumberStringRecords == 0)
            {
                // Found an empty slot
                break;
            }
        }

        // It's not really packed, but it's a char so it works.
        CopyPackedString(mCategories[index].mStringCategory, header->mStringCategory, sizeof(mCategories[index].mStringCategory));

        mCategories[index].mNumberStringRecords = header->mNumStringRecords;
        mCategories[index].mRecordTables = (LanguageStringRecord *)((char *)header + header->mStringRecordTablePos);
        mCategories[index].mPackedStringTables = (unsigned char *)((char *)header + header->mStringTablePos);

        // Each record holds its hash and the offset of its string in the string table: swap
        // both and turn the offset into a pointer.
        for (unsigned int i = 0; i < mCategories[index].mNumberStringRecords; i++)
        {
            EndianSwap::SwapEndian(mCategories[index].mRecordTables[i].mHash);
            unsigned int offset = (unsigned int)mCategories[index].mRecordTables[i].mPackedString;
            EndianSwap::SwapEndian(offset);
            mCategories[index].mRecordTables[i].mPackedString = mCategories[index].mPackedStringTables + offset;
        }

        // Increment the count
        mCategoryCount++;

        // The pack may hold the format strings of the language
        SetupLanguageFormats();
        return 1;
    }
    return 0;
}

/// Loads the histogram chunk (LOCALIZERCHUNK_LANGUAGE_HISTOGRAM) of the wide characters packed
/// strings use: returns 1, or 0 if data is no such chunk. LoadLanguage loads a language pack
/// chunk (LOCALIZERCHUNK_LANGUAGE) into a free category the same way and returns 1 or 0.
// 0x830F8478
int LocalizerManager::LoadHistogram(void *data)
{
    LocalizerChunk *chunk = (LocalizerChunk *)data;
    chunk->EndianSwap();
    if (chunk->GetID() == LOCALIZERCHUNK_LANGUAGE_HISTOGRAM)
    {
        mWideCharHistogram = (LocalizerHistogram *)chunk->GetData();
        mWideCharHistogram->EndianSwap();
        return 1;
    }
    return 0;
}

/// Unloads the language pack of a chunk loaded by LoadLanguage (the category of the same name):
/// returns 1, or 0 if data is no language pack chunk or its category is not loaded. The chunk
/// is not swapped back: it was swapped in place when it was loaded.
// 0x830F84F0
int LocalizerManager::UnloadLanguage(void *data)
{
    LocalizerChunk *chunk = (LocalizerChunk *)data;
    if (chunk->GetID() == LOCALIZERCHUNK_LANGUAGE)
    {
        USER_LOCALIZER_ASSERT(mMaxCategories > 0, "Localizer: Initialized not called!");

        LanguageChunkHeader *header = (LanguageChunkHeader *)chunk->GetData();
        for (int i = 0; i < mMaxCategories; i++)
        {
            if (USER_LOCALIZER_STRCMP(mCategories[i].mStringCategory, header->mStringCategory) == 0)
            {
                mCategories[i].mNumberStringRecords = 0;
                mCategories[i].mPackedStringTables = NULL;
                mCategories[i].mRecordTables = NULL;
                mCategoryCount--;
                return 1;
            }
        }
    }
    return 0;
}

/**
  \brief Unloads the histogram loaded by LoadHistogram.
  \param data  The histogram chunk.
  \return      1, or 0 if data is no LOCALIZERCHUNK_LANGUAGE_HISTOGRAM chunk.
*/
// 0x830F8668
int LocalizerManager::UnloadHistogram(void *data)
{
    LocalizerChunk *chunk = (LocalizerChunk *)data;
    if (chunk->GetID() == LOCALIZERCHUNK_LANGUAGE_HISTOGRAM)
    {
        mWideCharHistogram = NULL;
        return 1;
    }
    return 0;
}

/// Formats string from a format string, or from the localized string of label, and the
/// arguments that follow (see FormatStringExplicit). Returns the length of the result.
// 0x830F86C8
unsigned int LocalizerManager::FormatString(char *string, const char *format, ...)
{
    va_list argList;
    va_start(argList, format);
    return FormatStringExplicit(string, format, argList);
}

// 0x830F8720
unsigned int LocalizerManager::FormatString(char *string, unsigned int label, ...)
{
    va_list argList;
    va_start(argList, label);
    return FormatStringExplicit(string, label, argList);
}

/// Formats string from format, C#-style: each "{index:type}" in the format is replaced by
/// argument number index of argList formatted by its type (d int, f float with an optional ".n"
/// precision, h string hash, ~ string label, $ currency, anything else a C string), after the
/// registered format prefix. Returns the length of the result.
// 0x830F8778
unsigned int LocalizerManager::FormatStringExplicit(char *string, const char *format, va_list argList)
{
    unsigned int argumentCount = 0;

    // Parse the format to know how many arguments we need
    LocalizerChar *parser = (LocalizerChar *)format;

    // Extract the information: for each argument reference "{index:type[.precision]}", where it
    // starts (mParamPtr), its argument index (one digit), its type and the length of the whole
    // reference. "{{" does not start a reference.
    argumentCount = 0;
    int uniqueArgCount = -1;
    bool typeFound = false;
    bool argumentFound = false;
    parser = (LocalizerChar *)format;
    while (*parser != '\0')
    {
        if ((*parser == '{') && (*(parser + 1) != '{'))
        {
            // Starting brace
            argumentFound = true;
            mStringFormatInfo[argumentCount].mParamPtr = parser;
        }

        if (argumentFound)
        {
            if (*parser == ':')
            {
                typeFound = true;

                // Get the param index
                // We only handle 1 digit and that's the first one before the ':'
                mStringFormatInfo[argumentCount].mIndex = *(parser - 1) - '0';
                if ((int)mStringFormatInfo[argumentCount].mIndex > uniqueArgCount)
                {
                    // The highest index defines the number of arguments we have
                    uniqueArgCount = mStringFormatInfo[argumentCount].mIndex;
                }

                // Get the type: the character after the ':'
                if (mAllArgumentsStrings)
                {
                    mStringFormatInfo[argumentCount].mType = eFORMAT_ARG_CHAR;
                }
                else
                {
                    switch (*(parser + 1))
                    {
                        case 'd':
                            mStringFormatInfo[argumentCount].mType = eFORMAT_ARG_INT;
                            break;

                        case 'f':
                            mStringFormatInfo[argumentCount].mPrecision = kDefaultFloatPrecision;
                            mStringFormatInfo[argumentCount].mType = eFORMAT_ARG_FLOAT;
                            break;

                        case 'h':
                            mStringFormatInfo[argumentCount].mType = eFORMAT_ARG_HASH;
                            break;

                        case '~':
                            mStringFormatInfo[argumentCount].mType = eFORMAT_ARG_STRING_ID;
                            break;

                        case '$':
                            mStringFormatInfo[argumentCount].mType = eFORMAT_ARG_CURRENCY;
                            break;

                        default:
                            mStringFormatInfo[argumentCount].mType = eFORMAT_ARG_CHAR;
                            break;
                    }
                }
            }

            if (*parser == '.')
            {
                // Precision: the digit after the '.'
                parser++;
                mStringFormatInfo[argumentCount].mPrecision = *parser - '0';
                parser++;
            }

            if (*parser == '}')
            {
                // Closing brace: the reference is complete. typeFound is never cleared, so
                // once one reference has had a type, later references without one pass this
                // check.
                USER_LOCALIZER_ASSERT(typeFound, "Localizer: No types specified for the formatting parameter!");
                mStringFormatInfo[argumentCount].mFormatLength = parser - mStringFormatInfo[argumentCount].mParamPtr + 1;
                argumentFound = false;
                argumentCount++;
            }
        }

        parser++;
    }

    // Increment for non 0-based index
    uniqueArgCount++;

    // Extract each argument value: the arguments are read in index order, each with the type of
    // the first reference to it, and every reference with that index and type gets the value.
    eFORMAT_ARG_TYPE type = eFORMAT_ARG_NONE;
    int int32Value = 0;
    double doubleValue = 0.0;
    char *charPtrValue = NULL;
    for (unsigned int arg = 0; arg < (unsigned int)uniqueArgCount; arg++)
    {
        for (unsigned int typeIndex = 0; typeIndex < argumentCount; typeIndex++)
        {
            if (mStringFormatInfo[typeIndex].mIndex == arg)
            {
                // Found the type
                type = mStringFormatInfo[typeIndex].mType;
                switch (type)
                {
                    case eFORMAT_ARG_HASH:
                    case eFORMAT_ARG_INT:
                    {
                        int32Value = va_arg(argList, int);
                        break;
                    }
                    case eFORMAT_ARG_CURRENCY:
                    case eFORMAT_ARG_FLOAT:
                    {
                        doubleValue = va_arg(argList, double);
                        break;
                    }
                    case eFORMAT_ARG_STRING_ID:
                    default:
                    {
                        charPtrValue = va_arg(argList, char *);
                        break;
                    }
                }

                // Found argument, get out
                break;
            }
        }

        for (unsigned int i = 0; i < argumentCount; i++)
        {
            if ((type == mStringFormatInfo[i].mType) && (arg == mStringFormatInfo[i].mIndex))
            {
                switch (mStringFormatInfo[i].mType)
                {
                    case eFORMAT_ARG_HASH:
                    case eFORMAT_ARG_INT:
                    {
                        mStringFormatInfo[i].mData.mInt32 = int32Value;
                        break;
                    }
                    case eFORMAT_ARG_CURRENCY:
                    case eFORMAT_ARG_FLOAT:
                    {
                        mStringFormatInfo[i].mData.mDouble = doubleValue;
                        break;
                    }
                    case eFORMAT_ARG_STRING_ID:
                    default:
                    {
                        mStringFormatInfo[i].mData.mCharPtr = charPtrValue;
                        break;
                    }
                }
            }
        }
    }

    // Now put the string together :)
    // Start with the prefix. mFormatPrefix is an array, so the test always passes; an empty
    // prefix copies nothing.
    unsigned int stringLength = 0;
    if (mFormatPrefix)
    {
        StringCopy(string, mFormatPrefix, mFormatPrefixLength);
        // Advance string
        string += mFormatPrefixLength;
        // Increment length
        stringLength += mFormatPrefixLength;
    }
    unsigned int argIndex = 0;
    unsigned int jumpLength = 0;

    while (*format != '\0')
    {
        // if we're at where a parameter is pointed to
        if (format == mStringFormatInfo[argIndex].mParamPtr)
        {
            switch (mStringFormatInfo[argIndex].mType)
            {
                case eFORMAT_ARG_HASH:
                {
                    // Get the string
                    mStringFormatInfo[argIndex].mData.mCharPtr = GetPackedString(mStringFormatInfo[argIndex].mData.mInt32, true);
                    jumpLength = StringLength(mStringFormatInfo[argIndex].mData.mCharPtr);
                    StringCopy(string, mStringFormatInfo[argIndex].mData.mCharPtr, jumpLength);
                    break;
                }

                case eFORMAT_ARG_STRING_ID:
                {
                    // Get the string of the label
                    mStringFormatInfo[argIndex].mData.mCharPtr = GetPackedString(mStringFormatInfo[argIndex].mData.mCharPtr, true);
                    jumpLength = StringLength(mStringFormatInfo[argIndex].mData.mCharPtr);
                    StringCopy(string, mStringFormatInfo[argIndex].mData.mCharPtr, jumpLength);
                    break;
                }

                case eFORMAT_ARG_INT:
                {
                    jumpLength = FormatNumber(string, (int)mStringFormatInfo[argIndex].mData.mInt32, false);
                    break;
                }

                case eFORMAT_ARG_FLOAT:
                {
                    jumpLength = FormatNumber(string, (float)mStringFormatInfo[argIndex].mData.mDouble, false, mStringFormatInfo[argIndex].mPrecision);
                    break;
                }

                case eFORMAT_ARG_CURRENCY:
                {
                    jumpLength = FormatCurrency(string, (float)mStringFormatInfo[argIndex].mData.mDouble, false);
                    break;
                }

                default:
                {
                    jumpLength = StringLength(mStringFormatInfo[argIndex].mData.mCharPtr);
                    StringCopy(string, mStringFormatInfo[argIndex].mData.mCharPtr, jumpLength);
                    break;
                }
            }

            // Skip the reference in the format
            format += mStringFormatInfo[argIndex].mFormatLength;
            // Advance string
            string += jumpLength;
            // Increment length
            stringLength += jumpLength;
            argIndex++;
        }
        else
        {
            // Plain character
            *string++ = *format++;
            stringLength++;
        }
    }

    *string = '\0';

    // TreatArgumentsAsStrings(true) applies to one call only
    TreatArgumentsAsStrings(false);

    return stringLength;
}

/// Formats string from the localized string of label (see the format overload).
// 0x830F92F8
unsigned int LocalizerManager::FormatStringExplicit(char *string, unsigned int label, va_list argList)
{
    unsigned int length = 0;
    char *format = GetPackedString(label, true);
    length = FormatStringExplicit(string, format, argList);
    return length;
}

/**
  \brief Converts a UCS-2 string to 8-bit characters (Latin-1): characters above 255 are
         skipped. Does nothing if dest or src is NULL.
  \param dest     Output buffer; the result is NUL-terminated.
  \param destlen  Size of dest in characters, terminator included (at most destlen - 1
                  characters are converted).
  \param src      NUL-terminated UCS-2 string.
*/
// 0x830F9350
void LocalizerManager::UCS2ToAscii(char *dest, unsigned int destlen, const unsigned short *src)
{
    if (dest == NULL || src == NULL)
    {
        return;
    }

    unsigned int bytes = 0;
    while (*src && (bytes < (destlen - 1)))
    {
        if ((*src) <= 255)
        {
            *dest++ = (char)*src++;
            bytes++;
        }
        else
        {
            src++;
        }
    }

    *dest = '\0';
}

/**
  \brief Converts a UTF-8 string (sequences of 1 to 3 bytes) to UCS-2.
  \param ucs2String  Output buffer; the result is NUL-terminated.
  \param ucs2Length  Most characters written before the terminator.
  \param utf8String  NUL-terminated UTF-8 string.
  \return            Whether the string was valid: a malformed sequence's first byte passes through.
*/
// 0x830F9410
bool LocalizerManager::UTF8ToUCS2(unsigned short *ucs2String, int ucs2Length, const char *utf8String)
{
    int ucs2StringPos = 0;
    int utf8StringPos = 0;
    bool error = false;

    int utf8StringLength = StringLength((const UTF8Char *)utf8String);

    while ((utf8StringPos < utf8StringLength) && (ucs2StringPos < ucs2Length))
    {
        UTF8Char data0 = utf8String[utf8StringPos++];
        if ((data0 & 0x80) == 0)
        {
            // 0x0000 -> 0x007f
            ucs2String[ucs2StringPos++] = data0;
        }
        else if ((data0 & 0xe0) == 0xc0)
        {
            // 0x0080 -> 0x07ff
            UTF8Char data1 = utf8String[utf8StringPos++];
            if ((data1 & 0xc0) != 0x80)
            {
                error = true;
                // Not a continuation byte: data0 goes through as a character
                utf8StringPos--;    // Unwind
                ucs2String[ucs2StringPos++] = data0;
            }
            else
            {
                UCS2Char wdata = (data1 & 0x3f) + ((data0 & 0x1f) << 6);
                ucs2String[ucs2StringPos++] = wdata;
            }
        }
        else if ((data0 & 0xf0) == 0xe0)
        {
            // 0x0800 -> 0xffff
            UTF8Char data1 = utf8String[utf8StringPos++];
            UTF8Char data2 = utf8String[utf8StringPos++];
            if (((data1 & 0xc0) != 0x80) || ((data2 & 0xc0) != 0x80))
            {
                error = true;
                // Not two continuation bytes: data0 goes through as a character
                utf8StringPos--;    // Unwind
                utf8StringPos--;    // Unwind
                ucs2String[ucs2StringPos++] = data0;
            }
            else
            {
                UCS2Char wdata = (data2 & 0x3f) + ((data1 & 0x3f) << 6) + ((data0 & 0x0f) << 12);

                // Characters 0x0080 -> 0x00ff sometimes appear as 0xff80 -> 0xffff
                if (wdata >= 0xff80)
                {
                    wdata = wdata & 0x00ff;
                }

                ucs2String[ucs2StringPos++] = wdata;
            }
        }
        // 4-byte sequences ((data0 & 0xf8) == 0xf0) are disabled: UCS-2 cannot hold them
        else if (0)
        {
            // 0x00010000 -> 0x001FFFFF
            UTF8Char data1 = utf8String[utf8StringPos++];
            UTF8Char data2 = utf8String[utf8StringPos++];
            UTF8Char data3 = utf8String[utf8StringPos++];
            if (((data1 & 0xc0) != 0x80) || ((data2 & 0xc0) != 0x80) || ((data3 & 0xc0) != 0x80))
            {
                error = true;
                // Not three continuation bytes: data0 goes through as a character
                utf8StringPos--;    // Unwind
                utf8StringPos--;    // Unwind
                utf8StringPos--;    // Unwind
                ucs2String[ucs2StringPos++] = data0;
            }
            else
            {
                unsigned int wdata = (data3 & 0x3f) + ((data2 & 0x3f) << 6) + ((data1 & 0x3f) << 12) + ((data0 & 0x07) << 18);

                // ! We can't handle > 16 bits with UCS2.
                // I think wdata is always going to be > 65536 here, right?
                if (wdata >= 65536)
                {
                    error = true;
                }
                else
                {
                    ucs2String[ucs2StringPos++] = (UCS2Char)wdata;
                }
            }
        }
        else
        {
            error = true;
            // Not a valid first byte: it goes through as a character
            ucs2String[ucs2StringPos++] = data0;
        }
    }

    ucs2String[ucs2StringPos] = 0;

    return !error;
}

// 0x830F98C0
const unsigned char *LocalizerManager::SearchForString(unsigned int stringLabel)
{
    const unsigned char *hash = NULL;

    for (int i = 0; i < mMaxCategories && hash == NULL; i++)
    {
        if (mCategories[i].mRecordTables != NULL)
        {
            hash = SearchForString(stringLabel, i);
        }
    }
    return hash;
}

// 0x830F9960
const unsigned char *LocalizerManager::SearchForString(unsigned int stringLabel, unsigned int categorieIndex)
{
    // we should always have one of these...
    USER_LOCALIZER_ASSERT(mCategories[categorieIndex].mRecordTables, "Localizer: Record table not present!");

    // Binary search of the category's records, which are sorted by hash
    int top = 0;
    int bot = mCategories[categorieIndex].mNumberStringRecords - 1;

    while (1)
    {
        int mid = (top + bot) / 2;

        if (mCategories[categorieIndex].mRecordTables[mid].mHash == stringLabel)
            return mCategories[categorieIndex].mRecordTables[mid].mPackedString;

        if (bot - top <= 2)
        {
            if (mCategories[categorieIndex].mRecordTables[top].mHash == stringLabel)
                return mCategories[categorieIndex].mRecordTables[top].mPackedString;
            if (mCategories[categorieIndex].mRecordTables[mid].mHash == stringLabel)
                return mCategories[categorieIndex].mRecordTables[mid].mPackedString;
            if (mCategories[categorieIndex].mRecordTables[bot].mHash == stringLabel)
                return mCategories[categorieIndex].mRecordTables[bot].mPackedString;
        }
        if (mid == top)
            break;
        if (mCategories[categorieIndex].mRecordTables[mid].mHash > stringLabel)
            bot = mid;
        if (mCategories[categorieIndex].mRecordTables[mid].mHash < stringLabel)
            top = mid;
    }

    // If we get to here, then the string was not found
    return NULL;
}

/// Expands an 8-bit string into UCS-2. The chars are signed, so bytes above 127 become
/// 0xFF80-0xFFFF.
// 0x830F9C50
void LocalizerManager::AsciiToUCS2(unsigned short *to, const char *from)
{
    int n = 0;
    while ((to[n] = from[n])) n++;
}

// 0x830F9CB0
void LocalizerManager::PackedToUCS2(unsigned short *usc2String, int usc2StringSize, const char *packedString)
{
    // Without a histogram (none loaded yet, e.g. after a disc error early in loading) the
    // packed string is plain 8-bit text
    if (mWideCharHistogram == NULL)
    {
        AsciiToUCS2(usc2String, packedString);
    }
    else if (!mWideCharHistogram->UnpackString(usc2String, usc2StringSize, packedString))
    {
        // The string has a character the histogram does not hold
        USER_LOCALIZER_PRINTF("Localizer:  PackedToUSC2() unable to unpack %s\n", packedString);
    }
}

// 0x830F9D68
void LocalizerManager::UCS2ToPacked(char *packedString, int packedStringSize, const unsigned short *usc2String)
{
    USER_LOCALIZER_ASSERT(mWideCharHistogram, "No histogram loaded");
    if (!mWideCharHistogram->PackString(packedString, packedStringSize, usc2String))
    {
        USER_LOCALIZER_PRINTF("Localizer:  USC2ToPacked() unable to pack %s\n", packedString);
    }
}

/// Writes value as numDigits right-aligned digits; unused leading digits are '0' or, without leadingZero, ' '.
// 0x830F9E38
void LocalizerManager::IntToString(char *dest, int value, int numDigits, bool leadingZero)
{
    for (int n = 0; n < numDigits; n++)
    {
        int digit = value % 10;
        if (leadingZero)
        {
            dest[numDigits - n - 1] = '0' + digit;
        }
        else
        {
            if (digit == 0 && value < 10)
                dest[numDigits - n - 1] = ' ';
            else
                dest[numDigits - n - 1] = '0' + digit;
        }
        value = value / 10;
    }
}

/// Prints the digits of value from left to right as numDigits digits and rounds up the last one.
// 0x830F9F30
void LocalizerManager::DecimalToString(char *dest, int value, int numDigits)
{
    // Assume max 30 digits for fraction
    char fraction[30];

    // How many digit do we have
    // Print them to fraction in reverse order
    int tempValue = value;
    int digitCount = 0;
    while (tempValue != 0)
    {
        fraction[digitCount] = '0' + (tempValue % 10);
        tempValue = tempValue / 10;
        digitCount++;
    }
    if (value < 10)
    {
        // Special case where we need to lead with one zero
        fraction[digitCount++] = '0';
    }

    int index = 0;
    char *parser = dest;
    while (index < numDigits)
    {
        if (index < digitCount)
        {
            *parser = fraction[digitCount - index - 1];
        }
        else
        {
            // We have less digitCount than we want to display
            *parser = '0';
        }
        parser++;
        index++;
    }

    // Round up the last digit
    if ((numDigits < digitCount) && (fraction[digitCount - numDigits - 1] >= '5'))
    {
        dest[numDigits - 1]++;
    }
}

} // namespace Localizer
} // namespace EA

/// Ordinal suffix of number ("st", "nd", ...): not implemented in this version, every number
/// gets the string of hash 0.
// 0x830FA0A0
char *GetLocalizedOrdinal(unsigned int number)
{
    int ordinal = 0;
    return EA::Localizer::LocalizerManager::GetPackedString(ordinal, true);
}
