// (c) Electronic Arts. All Rights Reserved.
/// \file
/// FEString and FEStringList: fixed-size front-end strings and string lists.

#include "fe_util.h"

#include "rw/core/stdc/string.h"

namespace Sk8 {
namespace FE {

/// Strings PushString accepts: one fewer than the list's 26 slots (as the binary compares).
enum { kMaxPushedStrings = 25 };

/// An empty string.
// 0x83828D10
FEString::FEString()
{
    mStringData[0] = '\0';
}

/// A copy of pFEString (Snprintf terminates it; this one does not set the last byte as the others do).
// 0x83828D28
FEString::FEString(const FEString &pFEString)
{
    rw::core::stdc::Snprintf(mStringData, sizeof(mStringData), "%s", pFEString.c_str());
}

/// A copy of pString, cut to 127 characters.
// 0x83828D70
FEString::FEString(const char *pString)
{
    rw::core::stdc::Snprintf(mStringData, sizeof(mStringData), "%s", pString);
    mStringData[sizeof(mStringData) - 1] = '\0';
}

// 0x83828DC0
FEString::~FEString()
{
}

// 0x83828DC8
FEString &FEString::operator=(const FEString &rhs)
{
    rw::core::stdc::Snprintf(mStringData, sizeof(mStringData), "%s", rhs.c_str());
    mStringData[sizeof(mStringData) - 1] = '\0';
    return *this;
}

// 0x83828E20
FEString &FEString::operator=(const char *rhs)
{
    rw::core::stdc::Snprintf(mStringData, sizeof(mStringData), "%s", rhs);
    mStringData[sizeof(mStringData) - 1] = '\0';
    return *this;
}

// 0x83828E70
const char *FEString::c_str() const
{
    return mStringData;
}

/// An empty list.
// 0x83828E80
FEStringList::FEStringList()
: mNumStrings(0)
{
}

/// A copy of rhs's strings.
// 0x83828ED0
FEStringList::FEStringList(const FEStringList &rhs)
{
    mNumStrings = rhs.Size();

    for (int i = 0; i < mNumStrings; i++)
    {
        rhs.GetString(mStrings[i], i);
    }
}

// 0x83828F78
bool FEStringList::PushString(FEString &pFEString)
{
    return PushString(pFEString.c_str());
}

/**
  \brief Appends a copy of pString.
  \param pString  The text.
  \return         False when the list already holds kMaxPushedStrings strings.
*/
// 0x83828FB0
bool FEStringList::PushString(const char *pString)
{
    if (mNumStrings < kMaxPushedStrings)
    {
        mStrings[mNumStrings] = pString;
        mNumStrings++;
        return true;
    }
    return false;
}

/**
  \brief Copies one string of the list.
  \param out    Receives the string.
  \param index  Index in the list.
  \return       False (out untouched) when index is out of range.
*/
// 0x83829028
bool FEStringList::GetString(FEString &out, int index) const
{
    if (index >= 0 && index < mNumStrings)
    {
        out = mStrings[index];
        return true;
    }
    return false;
}

// 0x83829098
FEStringList &FEStringList::operator=(const FEStringList &rhs)
{
    mNumStrings = rhs.Size();

    for (int i = 0; i < mNumStrings; i++)
    {
        rhs.GetString(mStrings[i], i);
    }
    return *this;
}

} // namespace FE
} // namespace Sk8
