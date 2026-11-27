// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AI path IDs: the 16-byte identifiers of AI paths (ambient, challenge and test paths).

#ifndef AI_AIPATHS_AIPATHID_H
#define AI_AIPATHS_AIPATHID_H

#if defined _MSC_VER
    #pragma once
#endif

#include "challenge/challengestatus.h"
#include "rw/core/stdc/string.h"

namespace Sk8 {
namespace AIPath {

class Path;

/// The ID of an AI path: 16 bytes holding either an ambient path's creation time and MAC address,
/// or a challenge path's progression path, rank, step, challenge type and index, description and
/// suffix, or a test path's index. Parsed from and printed as strings ("am_", "he_" ...).
class AIPathID
{
    static const unsigned int mDataSize = 16;
    static const unsigned int DATA_SIZE_IN_INT32S = 4;
    static const unsigned int DATA_SIZE_IN_SIZE_TS = 4;
    static const unsigned int mDataIndexProgressionPath = 0;
    static const unsigned int mDataIndexProgressionRank = 1;
    static const unsigned int mDataIndexProgressionStep = 2;
    static const unsigned int mDataIndexChallengeType = 3;
    static const unsigned int mDataIndexChallengeIndex = 4;
    static const unsigned int mDataIndexDescription = 5;
    static const unsigned int mDataIndexSuffix = 14;
    static const unsigned int mDataIndexUID = 1;
    static const unsigned int mMaxDescriptionLength = 8;
    static const unsigned int mDataIndexTestIndex = 1;
    static const unsigned int mWildcardSuffix = 0xFFFF;
    unsigned char mData[mDataSize];
    static AIPathID mNullID;
    static const char *mChallengeTypeString[17];

public:
    AIPathID(const char *name);

    AIPathID(const Sk8::Challenge::ProgressionPath progPath, const Sk8::Challenge::ProgressionRank rank, const unsigned char step, const Sk8::Challenge::ChallengeType challengeType, const unsigned char challengeIndex, const char *description, const unsigned short suffix);

    AIPathID(const AIPathID &rhs);

    AIPathID(const unsigned char *idBytes, unsigned int idBytesLength);

    AIPathID(Sk8::Challenge::ProgressionPath progressionPath);

    AIPathID();

    Sk8::Challenge::ProgressionPath GetProgressionPath() const;

    Sk8::Challenge::ProgressionRank GetProgressionRank() const;

    unsigned char GetProgressionStep() const;

    Sk8::Challenge::ChallengeType GetChallengeType() const;

    unsigned char GetChallengeIndex() const;

    unsigned int GetTestIndex() const;

    const char *GetDescription() const;

    unsigned short GetSuffix() const;

    void SetProgressionPath(const Sk8::Challenge::ProgressionPath path);

    void SetProgressionRank(const Sk8::Challenge::ProgressionRank rank);

    void SetProgressionStep(const unsigned char step);

    void SetChallengeType(const Sk8::Challenge::ChallengeType type);

    void SetChallengeIndex(const unsigned char index);

    void SetTestIndex(const unsigned int index);

    void SetDescription(const char *desc);

    void SetSuffix(const unsigned short suffix);

    bool CompareDescription(const AIPathID &id) const;

    bool CompareWithoutSuffix(const AIPathID &id) const;

    bool CompareAgainstFilter(const AIPathID &id) const;

    // 0x827ECA48
    AIPathID &operator=(const AIPathID &rhs)
    {
        rw::core::stdc::MemCopy(mData, rhs.mData, mDataSize);
        return *this;
    }

    // 0x827ECA90 (compares the ID as four 32-bit words)
    bool operator==(const AIPathID &rhs) const
    {
        const int32_t *words = reinterpret_cast<const int32_t *>(mData);
        const int32_t *rhsWords = reinterpret_cast<const int32_t *>(rhs.mData);

        for (unsigned int i = 0; i < DATA_SIZE_IN_INT32S; ++i)
        {
            if (*words++ != *rhsWords++)
                return false;
        }

        return true;
    }

    // 0x827ECAE0 (operator== inlined)
    bool operator!=(const AIPathID &rhs) const
    {
        return !(*this == rhs);
    }

    bool operator<(const AIPathID &) const;

    unsigned int GetRawString(char *stringOut, unsigned int stringOutLength) const;

    static unsigned int GetFriendlyString(const Path *path, char *stringOut, unsigned int stringOutLength);

    unsigned int GetFriendlyString(char *stringOut, unsigned int stringOutLength, bool challengeIDOnly) const;

    // 0x827ECA20
    static const AIPathID &GetNullID()
    {
        return mNullID;
    }

    // 0x827ECA30
    const unsigned char *GetData() const
    {
        return mData;
    }

    // 0x827ECA38
    unsigned int GetDataLength() const
    {
        return mDataSize;
    }

    bool HasWildcard() const;

    bool IsChallengeID() const;

    bool IsTestID() const;

    // 0x827ECA10
    static const unsigned int GetWildcardSuffix()
    {
        return mWildcardSuffix;
    }

    unsigned int GetHash() const;

    __int64 GetAmbientCreationTime() const;

    const unsigned char *GetAmbientMACAddress() const;

private:
    static const char *ChallengeTypeToString(Sk8::Challenge::ChallengeType challengeType);

    const char *ParseProgressionPath(const char *ptr);

    const char *ParseProgressionRank(const char *ptr);

    const char *ParseProgressionStep(const char *ptr);

    const char *ParseChallengeType(const char *ptr);

    const char *ParseChallengeIndex(const char *ptr);

    const char *ParseDescription(const char *ptr);

    const char *ParseSuffix(const char *ptr);

    const char *ParseUID(const char *ptr);

    const char *ParseTestIndex(const char *ptr);

    const char *ParseToken(const char *ptr, const char **tokens, unsigned int tokenCount, unsigned int &result) const;

    const char *ParseNumber(const char *ptr, unsigned int &result) const;

    const char *ParsePastNextUnderscore(const char *ptr, char *result, unsigned int resultLength) const;

    bool ParseDescriptionPossible(const char *ptr) const;
};

/// Hash functor for AIPathID keys (the AI path alias hash maps).
struct AIPathID_hash
{
    // 0x827FE270 (AIPathID::GetHash inlined: ai_lib.obj compiled aipathid.cpp in the same unit)
    unsigned int operator()(AIPathID val) const
    {
        return val.GetHash();
    }
};

} // namespace AIPath
} // namespace Sk8

#endif // AI_AIPATHS_AIPATHID_H
