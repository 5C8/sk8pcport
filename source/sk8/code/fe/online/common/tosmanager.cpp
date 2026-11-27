// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::TOSManager: a terms of service text split into words, handed to the front end a range at a time.

#include "tosmanager.h"

#include "Localizer/localizer.hpp"
#include "xcore/impl/print.h"

namespace Sk8 {
namespace FE {








// 0x8381D890
TOSManager::TOSManager(const char *headerString, const char *tos)
{
    mHeaderString = headerString;
    ParseTOS(tos);
}
// 0x8381D930
TOSManager::~TOSManager()
{

}
// 0x8381D970
const eastl::vector<eastl::basic_string<char,eastl::allocator>,eastl::allocator> TOSManager::GetWordRange(unsigned int startpos, unsigned int numWords) const
{
    eastl::vector<eastl::basic_string<char,eastl::allocator>,eastl::allocator> wordHolder;
    for (unsigned int i = 0; i < numWords; ++i)
    {
        // Past the last word: return what there is.
        if (startpos + i >= mWordMap.size())
        {
            return wordHolder;
        }
        int beginpos = mWordMap[startpos + i];
        int endpos;
        if (startpos + i + 1 == mWordMap.size())
        {
            endpos = mTOSstring.length();
        }
        else
        {
            endpos = mWordMap[startpos + i + 1];
        }

        // UTF-8 text to the packed encoding the front end draws.
        unsigned short ucsString[256];
        char packedString[256];
        EA::Localizer::LocalizerManager::UTF8ToUCS2(ucsString, 256, mTOSstring.substr(beginpos, endpos - beginpos).c_str());
        EA::Localizer::LocalizerManager::UCS2ToPacked(packedString, 256, ucsString);

        wordHolder.push_back(packedString);

        XCORE_PRINT("FE", "[TOSmanager]: %s\n", wordHolder[i].c_str());
    }
    return wordHolder;
}
// 0x8381DB88
void TOSManager::ParseTOS(const char *tos)
{
    // Words end at a space, newline or tab; mWordMap gets each word's start and end offsets.
    eastl::basic_string<char,eastl::allocator> delimiter(" \n\t");
    mTOSstring = eastl::basic_string<char,eastl::allocator>(tos);

    unsigned int lastpos = 0;
    unsigned int pos = mTOSstring.find_first_of(delimiter, lastpos);

    while (pos != eastl::basic_string<char,eastl::allocator>::npos && lastpos != eastl::basic_string<char,eastl::allocator>::npos)
    {
        mWordMap.push_back(lastpos);


        mWordMap.push_back(pos);


        lastpos = pos + 1;

        pos = mTOSstring.find_first_of(delimiter, lastpos);
    }


    mWordMap.push_back(lastpos);
}

} // namespace FE
} // namespace Sk8
