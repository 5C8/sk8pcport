// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Fixed-size front-end strings (FEString) and string lists (FEStringList).

#ifndef FE_FE_UTIL_H
#define FE_FE_UTIL_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {
namespace FE {

/// A front-end string held in a fixed 128-byte buffer (no heap use).
class FEString
{
    char mStringData[128];

public:
    FEString(const char *pString);

    FEString(const FEString &pFEString);

    FEString();

    ~FEString();

    FEString &operator=(const char *rhs);

    FEString &operator=(const FEString &rhs);

    const char *c_str() const;
};

/// A list of FEStrings filled in order with PushString (26 slots, of which PushString uses 25).
class FEStringList
{
    int mNumStrings;
    FEString mStrings[26];

public:
    FEStringList(const FEStringList &rhs);

    FEStringList();

    // 0x827A79F0
    ~FEStringList()
    {
        // mStrings[] is destroyed implicitly, last element first.
    }

    bool PushString(const char *pString);

    bool PushString(FEString &pFEString);

    bool GetString(FEString &out, int index) const;

    int Size() const
    {
        return mNumStrings;
    }

    FEStringList &operator=(const FEStringList &rhs);
};

} // namespace FE
} // namespace Sk8

#endif // FE_FE_UTIL_H
