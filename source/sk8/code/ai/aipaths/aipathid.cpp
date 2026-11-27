// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AI path IDs: building, parsing ("he_a1_jam02_desc_3"), printing, hashing and filtering the 16-byte IDs.

#include "aipathid.h"

#include "aipath.h"
#include "aipathmanager.h"
#include "util/stringutils.h"

#include <string.h>

namespace Sk8 {
namespace AIPath {

#line 15
AIPathID AIPathID::mNullID;

/// Names of the challenge types as path IDs spell them (indexed by Challenge::ChallengeType).
const char *AIPathID::mChallengeTypeString[17] = {
    "besttrick",
    "deathrace",
    "demo",
    "film",
    "followleader",
    "jam",
    "photo",
    "pointcontest",
    "pointtopoint",
    "security",
    "prochallenge",
    "ownspot",
    "tutorial",
    "skate",
    "streetskating",
    "count",
    "?"
};

/// Bytes of an ambient path's ID after the progression path: the 6-byte MAC address of the console that
/// recorded it, then its 8-byte creation time.
enum
{
    kAmbientMACAddressLength = 6,
    kDataIndexAmbientCreationTime = 1 + kAmbientMACAddressLength
};

// FNV-1 hash constants (as eastl::hash<const char *>).
#define AIPATHID_FNV_OFFSET_BASIS 2166136261U
#define AIPATHID_FNV_PRIME 16777619U

/**
    \brief Makes the null ID (all bytes zero: an ambient path without a UID).
*/
// 0x827F2F60
#line 39
AIPathID::AIPathID()
{
    unsigned int *words = reinterpret_cast<unsigned int *>(mData);

    for (unsigned int i = 0; i < DATA_SIZE_IN_INT32S; ++i)
        words[i] = 0;
}

/**
    \brief Makes an ID from its raw bytes (as GetData returns them).
    \param idBytes        The 16 bytes of the ID.
    \param idBytesLength  The number of bytes; must be mDataSize.
*/
// 0x827F2F80
#line 52
AIPathID::AIPathID(const unsigned char *idBytes, unsigned int idBytesLength)
{
    XCORE_ASSERT(idBytesLength == mDataSize);

    for (unsigned int i = 0; i < mDataSize; ++i)
        mData[i] = idBytes[i];
}

/**
    \brief Makes an ID of a progression path; an ambient ID gets a new unique ID.
    \param progressionPath  The progression path.
*/
// 0x8281E738
#line 62
AIPathID::AIPathID(Sk8::Challenge::ProgressionPath progressionPath)
{
#if defined(SK8_PC)
    // SetProgressionPath tests the first byte before anything set it (the binary reads stack
    // garbage). In C++ that is a branch on an indeterminate value, which clang treats as
    // unreachable: it dropped the rest of PathManager's constructor (fell through into the next
    // function). PC: the bytes start as 0, the console's "cleared" outcome.
    memset(mData, 0, mDataSize);
#endif
    SetProgressionPath(progressionPath);
}

// 0x827F3020
#line 67
AIPathID::AIPathID(const AIPathID &rhs)
{
    rw::core::stdc::MemCopy(mData, rhs.mData, mDataSize);
}

/**
    \brief Makes a challenge path ID from its parts (only the progression path for an ambient path).
    \param progPath        The progression path.
    \param rank            The progression rank.
    \param step            The progression step (0: any).
    \param challengeType   The challenge type.
    \param challengeIndex  The challenge index (0: any).
    \param description     The description (at most mMaxDescriptionLength characters).
    \param suffix          The suffix (GetWildcardSuffix(): any).
*/
// 0x8281E778
#line 78
AIPathID::AIPathID(const Sk8::Challenge::ProgressionPath progPath, const Sk8::Challenge::ProgressionRank rank, const unsigned char step, const Sk8::Challenge::ChallengeType challengeType, const unsigned char challengeIndex, const char *description, const unsigned short suffix)
{
#if defined(SK8_PC)
    memset(mData, 0, mDataSize);    // as in AIPathID(ProgressionPath): no read of indeterminate bytes
#endif
    SetProgressionPath(progPath);

    if (progPath != Challenge::PP_AMBIENT)
    {
        SetProgressionRank(rank);
        SetProgressionStep(step);
        SetChallengeType(challengeType);
        SetChallengeIndex(challengeIndex);
        SetDescription(description);
        SetSuffix(suffix);
    }
}

/**
    \brief Parses an ID from its friendly string (see GetFriendlyString); ambient IDs cannot be parsed.
    \param name  The friendly string, e.g. "he_a1_jam02_desc_3" or "te_5_2".
*/
// 0x8281E900
#line 94
AIPathID::AIPathID(const char *name)
{
    const char *ptr = ParseProgressionPath(name);

    switch (GetProgressionPath())
    {
        case Challenge::PP_AMBIENT:
            // ParseUID was never written (it loops forever on a string); the binary calls it anyway.
#line 109
            XCORE_ASSERT_MSG(false, "AIPathID constructor - ambient paths not yet supported.  If you need this, we can put it in.");
            ParseUID(ptr);
            break;

        case Challenge::PP_TEST:
            ptr = ParseTestIndex(ptr);
            ptr = ParseSuffix(ptr);
            SetDescription("");
            break;

        default:
        {
            ptr = ParseProgressionRank(ptr);

            // Ranks without steps ("na_", "pe_") are followed directly by the challenge type.
            switch (GetProgressionRank())
            {
                case Challenge::PR_NONE:
                case Challenge::PR_PATHEND:
                    SetProgressionStep(0);
                    break;

                default:
                    ptr = ParseProgressionStep(ptr);
                    break;
            }

            ptr = ParseChallengeType(ptr);
            ptr = ParseChallengeIndex(ptr);
            ptr = ParseDescription(ptr);
            ParseSuffix(ptr);
            break;
        }
    }
}

/**
    \brief Gets the name a path ID uses for a challenge type.
    \param challengeType  The challenge type.
    \return               The name, or "Invalid" for an unknown type.
*/
// 0x827F3068
#line 139
const char *AIPathID::ChallengeTypeToString(Sk8::Challenge::ChallengeType challengeType)
{
    if (static_cast<unsigned int>(challengeType) <= Challenge::CT_WILDCARD)
        return mChallengeTypeString[challengeType];

#line 146
    XCORE_ASSERT(0);
    return "Invalid";
}

// 0x827F30F8
#line 152
Sk8::Challenge::ProgressionPath AIPathID::GetProgressionPath() const
{
    return static_cast<Challenge::ProgressionPath>(mData[mDataIndexProgressionPath]);
}

// 0x827F3108
#line 157
Sk8::Challenge::ProgressionRank AIPathID::GetProgressionRank() const
{
    XCORE_ASSERT_MSG(mData[mDataIndexProgressionPath] != Challenge::PP_AMBIENT, "Path is ambient\n");
    return static_cast<Challenge::ProgressionRank>(mData[mDataIndexProgressionRank]);
}

// 0x827F3180
#line 163
unsigned char AIPathID::GetProgressionStep() const
{
    XCORE_ASSERT_MSG(mData[mDataIndexProgressionPath] != Challenge::PP_AMBIENT, "Path is ambient\n");
    return mData[mDataIndexProgressionStep];
}

// 0x827F31F8
#line 169
Sk8::Challenge::ChallengeType AIPathID::GetChallengeType() const
{
    XCORE_ASSERT_MSG(mData[mDataIndexProgressionPath] != Challenge::PP_AMBIENT, "Path is ambient\n");
    return static_cast<Challenge::ChallengeType>(mData[mDataIndexChallengeType]);
}

// 0x827F3270
#line 175
unsigned char AIPathID::GetChallengeIndex() const
{
    XCORE_ASSERT_MSG(mData[mDataIndexProgressionPath] != Challenge::PP_AMBIENT, "Path is ambient\n");
    return mData[mDataIndexChallengeIndex];
}

// 0x827F32E8
#line 181
unsigned int AIPathID::GetTestIndex() const
{
    XCORE_ASSERT_MSG(mData[mDataIndexProgressionPath] == Challenge::PP_TEST, "Path is not a test path\n");
    return *reinterpret_cast<const unsigned int *>(&mData[mDataIndexTestIndex]);
}

// 0x827F3360
#line 188
const char *AIPathID::GetDescription() const
{
    XCORE_ASSERT_MSG(mData[mDataIndexProgressionPath] != Challenge::PP_AMBIENT, "Path is ambient\n");
    return reinterpret_cast<const char *>(&mData[mDataIndexDescription]);
}

// 0x827F33D8
#line 194
unsigned short AIPathID::GetSuffix() const
{
    XCORE_ASSERT_MSG(mData[mDataIndexProgressionPath] != Challenge::PP_AMBIENT, "Path is ambient\n");
    return *reinterpret_cast<const unsigned short *>(&mData[mDataIndexSuffix]);
}

/**
    \brief Sets the progression path. Making an ID ambient gives it a new unique ID (MAC address and
           creation time); making an ambient ID a challenge or test ID clears that unique ID.
    \param path  The progression path.
*/
// 0x828123A0
#line 201
void AIPathID::SetProgressionPath(const Sk8::Challenge::ProgressionPath path)
{
    if (path == Challenge::PP_AMBIENT)
    {
        ThePathManager::Get().Generate15byteUID(&mData[mDataIndexUID]);
    }
    else if (mData[mDataIndexProgressionPath] == Challenge::PP_AMBIENT)
    {
        memset(&mData[mDataIndexUID], 0, mDataSize - 1);
    }

    mData[mDataIndexProgressionPath] = static_cast<unsigned char>(path);
}

/**
    \brief Hashes the ID (FNV-1 over its four 32-bit words).
    \return  The hash.
*/
// 0x827F3450
#line 221
unsigned int AIPathID::GetHash() const
{
    const unsigned int *words = reinterpret_cast<const unsigned int *>(mData);
    unsigned int hash = AIPATHID_FNV_OFFSET_BASIS;

    for (unsigned int i = 0; i < DATA_SIZE_IN_INT32S; ++i)
        hash = (hash * AIPATHID_FNV_PRIME) ^ words[i];

    return hash;
}

// 0x827F34A0
#line 236
void AIPathID::SetProgressionRank(const Sk8::Challenge::ProgressionRank rank)
{
    XCORE_ASSERT_MSG(mData[mDataIndexProgressionPath] != Challenge::PP_AMBIENT, "Path is ambient\n");
    mData[mDataIndexProgressionRank] = static_cast<unsigned char>(rank);
}

// 0x827F3500
#line 242
void AIPathID::SetProgressionStep(const unsigned char step)
{
    XCORE_ASSERT_MSG(mData[mDataIndexProgressionPath] != Challenge::PP_AMBIENT, "Path is ambient\n");
    mData[mDataIndexProgressionStep] = step;
}

// 0x827F3560
#line 248
void AIPathID::SetChallengeType(const Sk8::Challenge::ChallengeType type)
{
    XCORE_ASSERT_MSG(mData[mDataIndexProgressionPath] != Challenge::PP_AMBIENT, "Path is ambient\n");
    mData[mDataIndexChallengeType] = static_cast<unsigned char>(type);
}

// 0x827F35C0
#line 254
void AIPathID::SetChallengeIndex(const unsigned char index)
{
    XCORE_ASSERT_MSG(mData[mDataIndexProgressionPath] != Challenge::PP_AMBIENT, "Path is ambient\n");
    mData[mDataIndexChallengeIndex] = index;
}

// 0x827F3620
#line 260
void AIPathID::SetTestIndex(const unsigned int index)
{
    XCORE_ASSERT_MSG(mData[mDataIndexProgressionPath] == Challenge::PP_TEST, "Path is not a test path\n");
    *reinterpret_cast<unsigned int *>(&mData[mDataIndexTestIndex]) = index;
}

// 0x827F3680
#line 266
void AIPathID::SetDescription(const char *desc)
{
    XCORE_ASSERT_MSG(mData[mDataIndexProgressionPath] != Challenge::PP_AMBIENT, "Path is ambient\n");
    XCORE_ASSERT(strlen( desc ) <= mMaxDescriptionLength);
    strcpy(reinterpret_cast<char *>(&mData[mDataIndexDescription]), desc);
}

// 0x827F3758
#line 273
void AIPathID::SetSuffix(const unsigned short suffix)
{
    XCORE_ASSERT_MSG(mData[mDataIndexProgressionPath] != Challenge::PP_AMBIENT, "Path is ambient\n");
    *reinterpret_cast<unsigned short *>(&mData[mDataIndexSuffix]) = suffix;
}

/**
    \brief Prints the ID's raw bytes in hex ("0x" and 32 digits).
    \param stringOut        The output buffer.
    \param stringOutLength  The size of the output buffer.
    \return                 The number of characters written.
*/
// 0x827F37B8
#line 279
unsigned int AIPathID::GetRawString(char *stringOut, unsigned int stringOutLength) const
{
    unsigned int remainingOutStringLength = stringOutLength;
    char *remainingOutString = stringOut;
    unsigned int written = Sk8::StringUtils::SequentialStringOutput(remainingOutString, remainingOutStringLength, "0x");

    for (unsigned int i = 0; i < mDataSize; ++i)
        written += Sk8::StringUtils::SequentialStringOutput(remainingOutString, remainingOutStringLength, "%02X", mData[i]);

    return written;
}

/**
    \brief Prints a path's ID as its friendly string, or "NULL" without a path.
    \param path             The path, or NULL.
    \param stringOut        The output buffer.
    \param stringOutLength  The size of the output buffer.
    \return                 The number of characters written.
*/
// 0x82802B40
#line 301
unsigned int AIPathID::GetFriendlyString(const Path *path, char *stringOut, unsigned int stringOutLength)
{
    if (path != NULL)
        return path->GetID().GetFriendlyString(stringOut, stringOutLength, false);

    char *remainingOutString = stringOut;
    unsigned int remainingOutStringLength = stringOutLength;
    return Sk8::StringUtils::SequentialStringOutput(remainingOutString, remainingOutStringLength, "NULL");
}

/**
    \brief Prints the ID as the string the constructor parses: progression path, then for a test path
           the test index, else the rank, step, challenge type and index; then the description and the
           suffix. Wildcards print as '*' or '?'; an ambient ID prints its unique ID in hex.
    \param stringOut        The output buffer.
    \param stringOutLength  The size of the output buffer.
    \param challengeIDOnly  Stop after the challenge part (no description or suffix).
    \return                 The number of characters written.
*/
// 0x827F3848
#line 316
unsigned int AIPathID::GetFriendlyString(char *stringOut, unsigned int stringOutLength, bool challengeIDOnly) const
{
    char *remainingOutString = stringOut;
    unsigned int remainingOutStringLength = stringOutLength;
    unsigned int written = 0;

    switch (GetProgressionPath())
    {
        case Challenge::PP_AMBIENT:
            written += Sk8::StringUtils::SequentialStringOutput(remainingOutString, remainingOutStringLength, "am_");
            for (unsigned int i = mDataIndexUID; i < mDataSize; ++i)
                written += Sk8::StringUtils::SequentialStringOutput(remainingOutString, remainingOutStringLength, "%02X", mData[i]);
            return written;

        case Challenge::PP_WILDCARD_AMBIENT_ONLY:
            return Sk8::StringUtils::SequentialStringOutput(remainingOutString, remainingOutStringLength, "am_*");

        case Challenge::PP_TEST:
            written += Sk8::StringUtils::SequentialStringOutput(remainingOutString, remainingOutStringLength, "te_");
            break;

        case Challenge::PP_HERO:
            written += Sk8::StringUtils::SequentialStringOutput(remainingOutString, remainingOutStringLength, "he_");
            break;

        case Challenge::PP_ANTIHERO:
            written += Sk8::StringUtils::SequentialStringOutput(remainingOutString, remainingOutStringLength, "ah_");
            break;

        case Challenge::PP_FREEPLAY:
            written += Sk8::StringUtils::SequentialStringOutput(remainingOutString, remainingOutStringLength, "fp_");
            break;

        case Challenge::PP_WILDCARD:
            written += Sk8::StringUtils::SequentialStringOutput(remainingOutString, remainingOutStringLength, "?_");
            break;

        default:
#line 349
            XCORE_ASSERT_MSG(false, "Unknown progression path.");
            break;
    }

    if (GetProgressionPath() == Challenge::PP_TEST)
    {
        written += Sk8::StringUtils::SequentialStringOutput(remainingOutString, remainingOutStringLength, "%d", GetTestIndex());
    }
    else
    {
        switch (GetProgressionRank())
        {
            case Challenge::PR_UNKNOWN: written += Sk8::StringUtils::SequentialStringOutput(remainingOutString, remainingOutStringLength, "u"); break;
            case Challenge::PR_AMATEUR: written += Sk8::StringUtils::SequentialStringOutput(remainingOutString, remainingOutStringLength, "a"); break;
            case Challenge::PR_PRO: written += Sk8::StringUtils::SequentialStringOutput(remainingOutString, remainingOutStringLength, "p"); break;
            case Challenge::PR_NONE: written += Sk8::StringUtils::SequentialStringOutput(remainingOutString, remainingOutStringLength, "na_"); break;
            case Challenge::PR_PATHEND: written += Sk8::StringUtils::SequentialStringOutput(remainingOutString, remainingOutStringLength, "pe_"); break;
            case Challenge::PR_WILDCARD: written += Sk8::StringUtils::SequentialStringOutput(remainingOutString, remainingOutStringLength, "?_"); break;
            default:
#line 366
                XCORE_ASSERT_MSG(false, "Unknown progression rank.");
                break;
        }

        // Ranks without steps print no step; step 0 is the wildcard.
        if (GetProgressionRank() != Challenge::PR_NONE && GetProgressionRank() != Challenge::PR_PATHEND)
        {
            if (GetProgressionStep() != 0)
                written += Sk8::StringUtils::SequentialStringOutput(remainingOutString, remainingOutStringLength, "%d_", GetProgressionStep());
            else
                written += Sk8::StringUtils::SequentialStringOutput(remainingOutString, remainingOutStringLength, "*_");
        }

        written += Sk8::StringUtils::SequentialStringOutput(remainingOutString, remainingOutStringLength, ChallengeTypeToString(GetChallengeType()));

        // Challenge index 0 is the wildcard.
        if (GetChallengeIndex() != 0)
            written += Sk8::StringUtils::SequentialStringOutput(remainingOutString, remainingOutStringLength, "%02d", GetChallengeIndex());
        else
            written += Sk8::StringUtils::SequentialStringOutput(remainingOutString, remainingOutStringLength, "*");
    }

    if (challengeIDOnly)
        return written;

    if (strlen(GetDescription()) != 0)
        written += Sk8::StringUtils::SequentialStringOutput(remainingOutString, remainingOutStringLength, "_%s", GetDescription());

    if (GetProgressionPath() != Challenge::PP_AMBIENT)
    {
        if (GetSuffix() != GetWildcardSuffix())
            written += Sk8::StringUtils::SequentialStringOutput(remainingOutString, remainingOutStringLength, "_%d", GetSuffix());
        else
            written += Sk8::StringUtils::SequentialStringOutput(remainingOutString, remainingOutStringLength, "_*");
    }

    return written;
}

/**
    \brief Tests the ID against a filter ID whose wildcard parts (PP_WILDCARD, PP_WILDCARD_AMBIENT_ONLY,
           PR_WILDCARD, step 0, CT_WILDCARD, index 0, description "*", the wildcard suffix) match anything.
    \param id  The filter.
    \return    True if the ID matches the filter.
*/
// 0x82802BB8
#line 419
bool AIPathID::CompareAgainstFilter(const AIPathID &id) const
{
    const Challenge::ProgressionPath filterPath = id.GetProgressionPath();
    const Challenge::ProgressionPath path = GetProgressionPath();

    if (filterPath == Challenge::PP_WILDCARD_AMBIENT_ONLY && path == Challenge::PP_AMBIENT)
        return true;
    if (filterPath != Challenge::PP_WILDCARD && filterPath != path)
        return false;

    if (path == Challenge::PP_TEST)
    {
        if (filterPath == Challenge::PP_WILDCARD)
            return true;
        if (filterPath != Challenge::PP_TEST)
            return false;

        const unsigned int testIndex = id.GetTestIndex();
        if (testIndex != 0 && testIndex != GetTestIndex())
            return false;
        if (!CompareDescription(id))
            return false;
    }
    else
    {
        const Challenge::ProgressionRank rank = id.GetProgressionRank();
        if (rank != Challenge::PR_WILDCARD && rank != GetProgressionRank())
            return false;

        if (rank != Challenge::PR_NONE && rank != Challenge::PR_PATHEND)
        {
            const unsigned char step = id.GetProgressionStep();
            if (step != 0 && step != GetProgressionStep())
                return false;
        }

        const Challenge::ChallengeType challengeType = id.GetChallengeType();
        if (challengeType != Challenge::CT_WILDCARD && challengeType != GetChallengeType())
            return false;

        const unsigned char challengeIndex = id.GetChallengeIndex();
        if (challengeIndex != 0 && challengeIndex != GetChallengeIndex())
            return false;

        if (!CompareDescription(id))
            return false;

        // Ambient IDs have no suffix.
        if (path == Challenge::PP_AMBIENT)
            return true;
    }

    const unsigned short suffix = id.GetSuffix();
    if (suffix != GetWildcardSuffix() && suffix != GetSuffix())
        return false;

    return true;
}

/**
    \brief Compares the description with a filter's; a filter description starting with '*' matches all.
    \param id  The filter.
    \return    True if the descriptions match.
*/
// 0x827F3DA8
#line 522
bool AIPathID::CompareDescription(const AIPathID &id) const
{
    return id.GetDescription()[0] == '*' || strcmp(id.GetDescription(), GetDescription()) == 0;
}

/**
    \brief Tests whether a challenge ID has a wildcard part (ambient and test IDs never do).
    \return  True if any part is a wildcard.
*/
// 0x827F3E70
#line 527
bool AIPathID::HasWildcard() const
{
    const Challenge::ProgressionPath path = GetProgressionPath();

    if (path == Challenge::PP_AMBIENT || path == Challenge::PP_TEST)
        return false;

    const Challenge::ProgressionRank rank = GetProgressionRank();

    return path == Challenge::PP_WILDCARD
        || path == Challenge::PP_WILDCARD_AMBIENT_ONLY
        || rank == Challenge::PR_WILDCARD
        || (GetProgressionStep() == 0 && rank != Challenge::PR_NONE && rank != Challenge::PR_PATHEND)
        || GetChallengeType() == Challenge::CT_WILDCARD
        || GetChallengeIndex() == 0
        || GetDescription()[0] == '*'
        || GetSuffix() == GetWildcardSuffix();
}

/**
    \brief Tests whether the ID is a challenge path's (hero, antihero or free play).
    \return  True for a challenge ID.
*/
// 0x827F3F80
#line 554
bool AIPathID::IsChallengeID() const
{
    const Challenge::ProgressionPath path = GetProgressionPath();

    return path == Challenge::PP_HERO || path == Challenge::PP_ANTIHERO || path == Challenge::PP_FREEPLAY;
}

// 0x827F3FB8
#line 565
bool AIPathID::IsTestID() const
{
    return GetProgressionPath() == Challenge::PP_TEST;
}

/**
    \brief Parses the progression path prefix ("am_", "he_", "ah_", "te_", "fp_") and sets it.
    \param ptr  The string.
    \return     The string after the prefix.
*/
// 0x82812450
#line 572
const char *AIPathID::ParseProgressionPath(const char *ptr)
{
    // Indexed by Challenge::ProgressionPath.
    static const char *tokens[Challenge::PP_COUNT] = { "am_", "he_", "ah_", "te_", "fp_" };
    unsigned int result;

    ptr = ParseToken(ptr, tokens, Challenge::PP_COUNT, result);
    SetProgressionPath(static_cast<Challenge::ProgressionPath>(result));
    return ptr;
}

/**
    \brief Parses the progression rank ("u", "a", "p", "na_", "pe_") and sets it.
    \param ptr  The string.
    \return     The string after the rank.
*/
// 0x82802DD0
#line 591
const char *AIPathID::ParseProgressionRank(const char *ptr)
{
    // Indexed by Challenge::ProgressionRank.
    static const char *tokens[Challenge::PR_COUNT] = { "u", "a", "p", "na_", "pe_" };
    unsigned int result;

    ptr = ParseToken(ptr, tokens, Challenge::PR_COUNT, result);
    SetProgressionRank(static_cast<Challenge::ProgressionRank>(result));
    return ptr;
}

/**
    \brief Parses the progression step (a number and an underscore) and sets it.
    \param ptr  The string.
    \return     The string after the underscore.
*/
// 0x82802E58
#line 610
const char *AIPathID::ParseProgressionStep(const char *ptr)
{
    unsigned int result;

    ptr = ParseNumber(ptr, result);
    XCORE_ASSERT_MSG(result < 256, "AIPathID constructor - Parser expected a number under 256 for progression step");
    SetProgressionStep(static_cast<unsigned char>(result));

#line 619
    XCORE_ASSERT_MSG(*ptr == '_', "AIPathID constructor - Parser expected an underscore, got \"%s\" instead", ptr);
    return ptr + 1;
}

/**
    \brief Parses the challenge type (one of mChallengeTypeString) and sets it.
    \param ptr  The string.
    \return     The string after the type.
*/
// 0x82802F40
#line 625
const char *AIPathID::ParseChallengeType(const char *ptr)
{
    unsigned int result;

    ptr = ParseToken(ptr, mChallengeTypeString, Challenge::CT_COUNT, result);
    SetChallengeType(static_cast<Challenge::ChallengeType>(result));
    return ptr;
}

/**
    \brief Parses the challenge index (a number and an underscore) and sets it.
    \param ptr  The string.
    \return     The string after the underscore.
*/
// 0x82802FC8
#line 636
const char *AIPathID::ParseChallengeIndex(const char *ptr)
{
    unsigned int result;

    ptr = ParseNumber(ptr, result);
    XCORE_ASSERT_MSG(result < 256, "AIPathID constructor - Parser expected a number under 256 for suffix");
    SetChallengeIndex(static_cast<unsigned char>(result));

#line 645
    XCORE_ASSERT_MSG(*ptr == '_', "AIPathID constructor - Parser expected an underscore, got \"%s\" instead", ptr);
    return ptr + 1;
}

/**
    \brief Parses the description (up to the next underscore, if anything follows it) and sets it.
    \param ptr  The string.
    \return     The string after the description and its underscore.
*/
// 0x828030B0
#line 651
const char *AIPathID::ParseDescription(const char *ptr)
{
    char result[32];

    if (ParseDescriptionPossible(ptr))
    {
        ptr = ParsePastNextUnderscore(ptr, result, sizeof(result));
        SetDescription(result);
    }
    else
    {
        SetDescription("");
    }

    return ptr;
}

/**
    \brief Parses the suffix (a number) and sets it.
    \param ptr  The string.
    \return     The string after the number.
*/
// 0x82803148
#line 670
const char *AIPathID::ParseSuffix(const char *ptr)
{
    unsigned int result;

    ptr = ParseNumber(ptr, result);
    XCORE_ASSERT_MSG(result < 256, "AIPathID constructor - Parser expected a number under 256 for suffix");
    // The binary keeps only the low byte of the 16-bit suffix (as the assert expects).
    SetSuffix(static_cast<unsigned char>(result));
    return ptr;
}

/**
    \brief Unique-ID parser of ambient IDs; never written: it loops forever on a string (binary behavior).
    \param ptr  The string.
    \return     NULL.
*/
// 0x827F3FD8
#line 682
const char *AIPathID::ParseUID(const char *ptr)
{
    while (ptr != NULL)
    {
    }

    return NULL;
}

/**
    \brief Parses a test path's index (a number and an underscore) and sets it.
    \param ptr  The string.
    \return     The string after the underscore.
*/
// 0x828031F8
#line 692
const char *AIPathID::ParseTestIndex(const char *ptr)
{
    unsigned int result;

    ptr = ParseNumber(ptr, result);
    XCORE_ASSERT_MSG(result < 256, "AIPathID constructor - Parser expected a number under 256 for test index");
    // The binary keeps only the low byte (as the assert expects).
    SetTestIndex(static_cast<unsigned char>(result));

#line 701
    XCORE_ASSERT_MSG(*ptr == '_', "AIPathID constructor - Parser expected an underscore, got \"%s\" instead", ptr);
    return ptr + 1;
}

/**
    \brief Matches the longest of a set of tokens (case-insensitive) at the start of a string.
    \param ptr         The string.
    \param tokens      The tokens.
    \param tokenCount  The number of tokens.
    \param result      Receives the index of the matched token (unchanged if none matches).
    \return            The string after the token (the string itself if none matches).
*/
// 0x827F3FF0
#line 707
const char *AIPathID::ParseToken(const char *ptr, const char **tokens, unsigned int tokenCount, unsigned int &result) const
{
    unsigned int matchLength = 0;

    for (unsigned int i = 0; i < tokenCount; ++i)
    {
        const unsigned int tokenLength = strlen(tokens[i]);

        if (xcore::strnicmp(ptr, tokens[i], tokenLength) == 0 && tokenLength > matchLength)
        {
            matchLength = tokenLength;
            result = i;
        }
    }

    if (matchLength != 0)
        return ptr + matchLength;

#line 730
    XCORE_ASSERT_MSG(false, "AIPathID constructor - Could not parse token, reading from \"%s\"", ptr);
    return ptr;
}

/**
    \brief Parses a decimal number at the start of a string.
    \param ptr     The string.
    \param result  Receives the number.
    \return        The string after the digits.
*/
// 0x827F40F0
#line 735
const char *AIPathID::ParseNumber(const char *ptr, unsigned int &result) const
{
    unsigned int digitCount = 0;

    result = 0;
    while (*ptr != '\0' && *ptr >= '0' && *ptr <= '9')
    {
        ++digitCount;
        result *= 10;
        result += *ptr++ - '0';
    }

#line 749
    XCORE_ASSERT_MSG(digitCount != 0, "AIPathID constructor - Parser expects a number, reading from \"%s\"", ptr);
    return ptr;
}

/**
    \brief Copies a string up to the next underscore (or its end) and skips past that underscore.
    \param ptr           The string.
    \param result        Receives the text before the underscore (truncated to fit), or NULL.
    \param resultLength  The size of result.
    \return              The string after the underscore.
*/
// 0x827F41F0
#line 754
const char *AIPathID::ParsePastNextUnderscore(const char *ptr, char *result, unsigned int resultLength) const
{
    unsigned int length = 0;

    XCORE_ASSERT(!result || (resultLength > 1));

    while (*ptr != '\0' && *ptr != '_')
    {
        if (result != NULL && length < resultLength - 1)
            result[length++] = *ptr;
        ++ptr;
    }

    if (*ptr == '_')
        ++ptr;

    if (result != NULL)
        result[length] = '\0';

    return ptr;
}

/**
    \brief Tests whether anything follows the next underscore (so the next token is a description).
    \param ptr  The string.
    \return     True if there is text after the next underscore.
*/
// 0x827F42D8
#line 784
bool AIPathID::ParseDescriptionPossible(const char *ptr) const
{
    while (*ptr != '\0' && *ptr != '_')
        ++ptr;

    if (*ptr == '_')
        ++ptr;

    return *ptr != '\0';
}

/**
    \brief Gets an ambient ID's creation time.
    \return  The creation time.
*/
// 0x827F4348
#line 792
__int64 AIPathID::GetAmbientCreationTime() const
{
    XCORE_ASSERT(GetProgressionPath() == Challenge::PP_AMBIENT);
    return *reinterpret_cast<const __int64 *>(&mData[kDataIndexAmbientCreationTime]);
}

/**
    \brief Gets the MAC address of the console that recorded an ambient ID.
    \return  The 6-byte MAC address.
*/
// 0x827F43B8
#line 801
const unsigned char *AIPathID::GetAmbientMACAddress() const
{
    XCORE_ASSERT(GetProgressionPath() == Challenge::PP_AMBIENT);
    return &mData[mDataIndexUID];
}

} // namespace AIPath
} // namespace Sk8
