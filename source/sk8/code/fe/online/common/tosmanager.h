// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::TOSManager: terms-of-service text split into words for paged display.

#ifndef FE_ONLINE_COMMON_TOSMANAGER_H
#define FE_ONLINE_COMMON_TOSMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/string.h"
#include "EASTL/vector.h"

namespace Sk8 {
namespace FE {

/// Terms-of-service header and body text; mWordMap holds the offset of each word in mTOSstring.
class TOSManager
{
    eastl::basic_string<char,eastl::allocator> mHeaderString;
    eastl::basic_string<char,eastl::allocator> mTOSstring;
    eastl::vector<unsigned int,eastl::allocator> mWordMap;

public:
    TOSManager(const char *headerString, const char *tos);

    ~TOSManager();

    const eastl::vector<eastl::basic_string<char,eastl::allocator>,eastl::allocator> GetWordRange(unsigned int startpos, unsigned int numWords) const;

    const int GetNumWords() const
    {
        return mWordMap.size();
    }

    const char *GetHeaderText()
    {
        return mHeaderString.c_str();
    }

private:
    void ParseTOS(const char *tos);
};

} // namespace FE
} // namespace Sk8

#endif // FE_ONLINE_COMMON_TOSMANAGER_H
