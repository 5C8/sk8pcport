// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl general types: Guid, LookupByUserKey, FieldValidationError (the field errors a transaction reports) and
/// FeslLocale (the locale names the servers accept, and their check).

#include "fesl/debug.h"
#include "fesl/feslgeneral.h"
#include "fesl/transaction.h"
#include "fesl/internal/util.h"


#include <stdio.h>
#include <string.h>

namespace Fesl {





Guid::Guid()  // 0x8322CEB0
{
    mUuID[0] = 0;
}

void Guid::SetGuid(const char *guidStr)  // 0x8322CEE8
{
    Utilities::StringCopy(mUuID, sizeof(mUuID), guidStr);
}

const char *Guid::GetGuid() const  // 0x8322CF20
{
    return mUuID;
}

const Guid &Guid::operator=(const Guid &original)  // 0x8322CF50
{
    if (this != &original)
    {
        SetGuid(original.GetGuid());
    }
    return *this;
}

LookupByUserKey::LookupByUserKey()  // 0x8322CFA8
{
    mUserName[0] = 0;
    mUserId = 0;
    mXuid = 0;
}

LookupByUserKey::LookupByUserKey(const char *userName, __int64 userId, unsigned __int64 xuid)  // 0x8322CFF8
{
    if (userName != NULL)
        Utilities::StringCopy(mUserName, sizeof(mUserName), userName);
    else
        mUserName[0] = 0;
    mUserId = userId;
    mXuid = xuid;
}

LookupByUserKey::LookupByUserKey(const LookupByUserKey &other)  // 0x8322D078
{
    Utilities::StringCopy(mUserName, sizeof(mUserName), other.mUserName);
    mUserId = other.mUserId;
    mXuid = other.mXuid;
}

const LookupByUserKey &LookupByUserKey::operator=(const LookupByUserKey &other)  // 0x8322D0D8
{
    Utilities::StringCopy(mUserName, sizeof(mUserName), other.mUserName);
    mUserId = other.mUserId;
    mXuid = other.mXuid;

    return *this;
}

} // namespace Fesl

// The server's name of each field field validation reports errors for.
static Fesl::FieldNameEntry FIELD_NAME_TYPE_TABLE[Fesl::FIELD_TYPE_MAX] =
{
    { "Club.ClubName", Fesl::FIELD_TYPE_CLUB_NAME },
    { "Club.ClubDesc", Fesl::FIELD_TYPE_CLUB_DESCRIPTION },
    { "Club.ClubAttrib", Fesl::FIELD_TYPE_CLUB_ATTRIBUTE }
};

namespace Fesl {

// 0x8322D138
bool FieldValidationError::GetNextFieldValidationError(FieldValidationFieldCode &field, int &error, char *extraData, unsigned int extraDataSize)
{
    const unsigned int MAX_LOOKUP_NAME_LEN = 64;
    const int DEFAULT_VALUE = -1;
    char lookUpName[MAX_LOOKUP_NAME_LEN];
    char lookUpValue[MAX_LOOKUP_NAME_LEN];

    // The transaction lists the errors as errorContainer.<index>.fieldName/fieldError/value; mIndex is the next
    // one to read.
    sprintf(lookUpName, "errorContainer.%d.fieldName", mIndex);
    if (mTransaction->GetString(lookUpName, lookUpValue, MAX_LOOKUP_NAME_LEN))
    {
        // Field name to field code (FIELD_TYPE_INVALID when unknown).
        field = FIELD_TYPE_INVALID;
        for (int counter = 0; counter < FIELD_TYPE_MAX; ++counter)
        {
            if (strcmp(lookUpValue, FIELD_NAME_TYPE_TABLE[counter].mName) == 0)
            {
                field = FIELD_NAME_TYPE_TABLE[counter].mCode;
                break;
            }
        }

        // Error code (DEFAULT_VALUE when missing).
        sprintf(lookUpName, "errorContainer.%d.fieldError", mIndex);
        error = mTransaction->GetInt(lookUpName, DEFAULT_VALUE);

        // The value the field had.
        sprintf(lookUpName, "errorContainer.%d.value", mIndex);
        mTransaction->GetString(lookUpName, extraData, extraDataSize);

        ++mIndex;
        return true;
    }

    // No more errors: start over at the first one next time.

    mIndex = 0;
    return false;

}

// The locale names the servers accept.
const char *FeslLocale::ENGLISH_US = "en_US";
const char *FeslLocale::ENGLISH_UK = "en_UK";
const char *FeslLocale::CHINESE_SIMPLIFIED = "zh_CN";
const char *FeslLocale::CHINESE_TRADITIONAL = "zh_TW";
const char *FeslLocale::CZECH = "cs";
const char *FeslLocale::DANISH = "da";
const char *FeslLocale::DUTCH = "nl";
const char *FeslLocale::FINNISH = "fi";
const char *FeslLocale::FRENCH = "fr_FR";
const char *FeslLocale::GERMAN = "de";
const char *FeslLocale::GREEK = "el";
const char *FeslLocale::HUNGARIAN = "hu";
const char *FeslLocale::ITALIAN = "it";
const char *FeslLocale::JAPANESE = "jp";
const char *FeslLocale::KOREAN = "ko";
const char *FeslLocale::NORWEGIAN = "no";
const char *FeslLocale::POLISH = "pl";
const char *FeslLocale::PORTUGUESE = "pt_PT";
const char *FeslLocale::PORTUGESE_BRAZILIAN = "pt_BR";
const char *FeslLocale::RUSSIAN = "ru";
const char *FeslLocale::SPANISH = "es";
const char *FeslLocale::SWEDISH = "sv";
const char *FeslLocale::THAI = "th";

/**
  \brief Checks a locale name before it is sent to the servers.
  \param locale  The locale name.
  \return        False (with a verify failure) for NULL or a name of LOCALE_MAX_LENGTH or more characters; true
                 otherwise, with a warning logged when the name is not one of the locales above.
*/













// 0x8322D300
bool FeslLocale::Validate(const char *locale)
{
    // NULL and over-long names are errors; an unknown name is passed on with a warning (the server may fall back
    // to US English).
    if (locale == NULL)
    {
        FESL_VERIFY(false && "Error: NULL is an invalid Fesl Locale.");
        return false;
    }

    if (strlen(locale) >= LOCALE_MAX_LENGTH)
    {
        FESL_VERIFY(false && "Error: locale must be < TITLE_LOCALE_MAX characters long.");
        return false;
    }

    // Case-insensitive match against the known locales.
    if (stricmp(locale, ENGLISH_US) == 0)
        return true;
    else if (stricmp(locale, ENGLISH_UK) == 0)
        return true;
    else if (stricmp(locale, CHINESE_SIMPLIFIED) == 0)
        return true;
    else if (stricmp(locale, CHINESE_TRADITIONAL) == 0)
        return true;
    else if (stricmp(locale, CZECH) == 0)
        return true;
    else if (stricmp(locale, DANISH) == 0)
        return true;
    else if (stricmp(locale, DUTCH) == 0)
        return true;
    else if (stricmp(locale, FINNISH) == 0)
        return true;
    else if (stricmp(locale, FRENCH) == 0)
        return true;
    else if (stricmp(locale, GERMAN) == 0)
        return true;
    else if (stricmp(locale, GREEK) == 0)
        return true;
    else if (stricmp(locale, HUNGARIAN) == 0)
        return true;
    else if (stricmp(locale, ITALIAN) == 0)
        return true;
    else if (stricmp(locale, JAPANESE) == 0)
        return true;
    else if (stricmp(locale, KOREAN) == 0)
        return true;
    else if (stricmp(locale, NORWEGIAN) == 0)
        return true;
    else if (stricmp(locale, POLISH) == 0)
        return true;
    else if (stricmp(locale, PORTUGUESE) == 0)
        return true;
    else if (stricmp(locale, PORTUGESE_BRAZILIAN) == 0)
        return true;
    else if (stricmp(locale, RUSSIAN) == 0)
        return true;
    else if (stricmp(locale, SPANISH) == 0)
        return true;
    else if (stricmp(locale, SWEDISH) == 0)
        return true;
    else if (stricmp(locale, THAI) == 0)
        return true;

    // Unknown here; the server may still know it.
    Debug::Instance()->Logf(128, "Warning: \"%s\" is an unknown locale on the client.  Server may default to US English...\n", locale);

    // Accepted anyway.
    return true;
}

} // namespace Fesl
