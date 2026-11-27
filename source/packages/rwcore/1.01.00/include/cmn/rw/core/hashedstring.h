// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Declaration of the rw::RwHashedString class: a string stored with its hash, for fast comparisons.
///
/// The PDB has the type (36 bytes: the hash, then the string), but the binary has no code of it:
/// nothing in the game uses it. The generator had put it in xbox2 rw/core/resource/resourcetarget.h.

#ifndef RW_CORE_HASHEDSTRING_H
#define RW_CORE_HASHEDSTRING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/base/ostypes.h"
#include "rw/core/stltypes.h"

#include <string>

namespace rw
{

/**
Class for storing a string, and a hash of that string, which allows for fast string comparisons.
Because the hash is not unique, comparison between two instances with a matching hash results
in a normal string comparison. Comparison between two instances with non-matching hashes is however
much faster, being the result of a single integer comparison.
*/
class RwHashedString
{
public:
    // Construction & Destruction
    RwHashedString();
    explicit RwHashedString(const char *str);
    explicit RwHashedString(const std::basic_string<char, std::char_traits<char>, RwAllocator<char> > &str);

    // Methods
    unsigned int GetHash() const;
    const std::basic_string<char, std::char_traits<char>, RwAllocator<char> > &GetString() const;

    void SetString(const char *str);
    void SetString(const std::basic_string<char, std::char_traits<char>, RwAllocator<char> > &str);

    bool operator==(const RwHashedString &other) const;
    bool operator!=(const RwHashedString &other) const;

    bool operator<(const RwHashedString &other) const;
    bool operator<=(const RwHashedString &other) const;
    bool operator>(const RwHashedString &other) const;
    bool operator>=(const RwHashedString &other) const;

    RwHashedString &operator=(const char *str);
    RwHashedString &operator=(const std::basic_string<char, std::char_traits<char>, RwAllocator<char> > &str);

    // Methods used for comparison against externally stored strings
    static unsigned int Hash(const char *str);
    static unsigned int Hash(const char *str, unsigned int len);

    bool Equals(unsigned int hash, const char *str) const;

private:
    unsigned int mHash;                                                                 ///< Hash of mString.
    std::basic_string<char, std::char_traits<char>, RwAllocator<char> > mString;      ///< The string.
};

} // namespace rw

#endif // RW_CORE_HASHEDSTRING_H
