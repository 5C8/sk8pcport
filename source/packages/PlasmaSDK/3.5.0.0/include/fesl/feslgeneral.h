// (c) Electronic Arts. All Rights Reserved.

/// \file
/// General Fesl types: the field validation errors of a transaction and the Guid (a uuid string).

#ifndef FESL_FESLGENERAL_H
#define FESL_FESLGENERAL_H

#if defined _MSC_VER
    #pragma once
#endif
namespace Fesl {
/// The error code of success (transaction results, listener callbacks); the SDK's asserts compare with it
/// ("errCode == ERR_OK"; the game's net.cpp: "== Fesl::ERR_OK"). Skate 1 PDB S_CONSTANT ERR_OK = 0.
const int ERR_OK = 0;

/// The error code of a cancelled transaction (the transactor's cancel); the name is the binary's, from the assert
/// "(err == ERR_OK) || (err == ERR_CANCELLED)" in PlasmaUserManagerImpl::SyncComplete.
const int ERR_CANCELLED = -104;

/// The error code of a transaction that got no answer in time (TransactorImpl's timeout; the communicator also reports
/// its own waits for notices with it); the name is the Skate 1 PDB's (S_CONSTANT ERR_TIMEOUT = -102).
const int ERR_TIMEOUT = -102;

/// The error code of a failed initialization (ConnectionImpl::Create when the platform's network startup fails, HubSingle::Init
/// when the connection cannot be created); the name is the Skate 1 PDB's (S_CONSTANT ERR_INIT_FAIL = -115).
const int ERR_INIT_FAIL = -115;

/// The error code of a transaction whose fields the server rejected (errorContainer names them; the connection states
/// read it after account creation and login; LookupUserInfo given more than one kind of user key). The Skate 1 PDB has
/// both ERR_INVALID_PARAMS and ERR_MISSING_PARAMS = 21 (S_CONSTANT, const int).
const int ERR_INVALID_PARAMS = 21;
const int ERR_MISSING_PARAMS = 21;
/// The error code of a server-side system error; the content service also takes it as the default reason code of an
/// entry (DecodeEntitlementState: CONTENT_ENTITLE_SYSTEM_ERROR). Skate 1 PDB S_CONSTANT ERR_SYSTEM_ERROR = 99.
const int ERR_SYSTEM_ERROR = 99;
/// Transactor error codes (Skate 1 PDB S_CONSTANTs, const int; the asserts of TransactorImpl name them).
const int ERR_BUFFER_TOO_SMALL = -100, ERR_REQUEST_IN_ERROR = -103, ERR_BAD_SERVICE_STATE = -105;
const int ERR_NO_BLOCK_FROM_COMPLETION = -109, ERR_INVALID_TRANSACTOR = -110, ERR_SEND_TRANSMISSION_FAILED = -111;
class Transaction;

/// Account fields checked by field validation, and the name of each (FieldNameEntry).
enum FieldValidationFieldCode
{
    FIELD_TYPE_INVALID = -1,
    FIELD_TYPE_CLUB_NAME = 0,
    FIELD_TYPE_CLUB_DESCRIPTION = 1,
    FIELD_TYPE_CLUB_ATTRIBUTE = 2,
    FIELD_TYPE_MAX = 3,
};

struct FieldNameEntry
{
    const char *mName;
    FieldValidationFieldCode mCode;
};

/// Iterates the field validation errors (field code, error code, text) a transaction returned.
class FieldValidationError
{
    Transaction *mTransaction;
    int mIndex;

public:
    // 0x83395DA8
    FieldValidationError(Transaction *ft)
    {
        // Assigned in this order (the binary stores mIndex first).
        mIndex = 0;
        mTransaction = ft;
    }

    void Reset();

    bool GetNextFieldValidationError(FieldValidationFieldCode &, int &, char *, unsigned int);
};

/// A globally unique id, kept as its uuid string.
class Guid
{
    char mUuID[64];

public:
    Guid();

    const Guid &operator=(const Guid &original);

    void SetGuid(const char *guidStr);

    const char *GetGuid() const;

    // 0x83331888
    bool IsEmpty() const
    {
        return mUuID[0] == 0;
    }
};

/// Locale names the online services (Fesl) accept: en_US, en_UK, zh_CN, zh_TW, cs, da, nl, fi, fr_FR, de, el, hu, it, jp,
/// ko, no, pl, pt_PT, pt_BR, ru, es, sv, th (strings read from the binary), the longest allowed length
/// (LOCALE_MAX_LENGTH, 16) and Validate, which asserts a locale is not NULL and shorter than that and warns about an
/// unknown one. Never instantiated (private constructor).
class FeslLocale
{
public:
    static const unsigned int LOCALE_MAX_LENGTH = 16;
    static const char *ENGLISH_US;
    static const char *ENGLISH_UK;
    static const char *CHINESE_SIMPLIFIED;
    static const char *CHINESE_TRADITIONAL;
    static const char *CZECH;
    static const char *DANISH;
    static const char *DUTCH;
    static const char *FINNISH;
    static const char *FRENCH;
    static const char *GERMAN;
    static const char *GREEK;
    static const char *HUNGARIAN;
    static const char *ITALIAN;
    static const char *JAPANESE;
    static const char *KOREAN;
    static const char *NORWEGIAN;
    static const char *POLISH;
    static const char *PORTUGUESE;
    static const char *PORTUGESE_BRAZILIAN;
    static const char *RUSSIAN;
    static const char *SPANISH;
    static const char *SWEDISH;
    static const char *THAI;

    static bool Validate(const char *locale);

private:
    FeslLocale();
};

/// Key of a user lookup: the user name (up to 16 characters), the user id and the Xbox user id (xuid).
class LookupByUserKey
{
    char mUserName[16];
    __int64 mUserId;
    unsigned __int64 mXuid;

public:
    LookupByUserKey(const LookupByUserKey &other);

    LookupByUserKey(const char *userName, __int64 userId, unsigned __int64 xuid);

    LookupByUserKey();

    const LookupByUserKey &operator=(const LookupByUserKey &other);

    const char *GetUserName() const;

    __int64 GetUserId() const;

    unsigned __int64 GetXuid() const;
};



/// The error code of HubSingle::Init given title parameters other than the TitleParametersImpl instance (or none); the
/// name is the Skate 1 PDB's (S_CONSTANT ERR_INVALID_TITLE_PARAMS = -114). Kept after the inline functions above so their
/// lines stay where they were.
const int ERR_INVALID_TITLE_PARAMS = -114;
} // namespace Fesl
#endif // FESL_FESLGENERAL_H
