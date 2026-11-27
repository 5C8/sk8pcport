// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::cLocationParser: reads a location table XML file into a vector of named transforms.

#ifndef CHALLENGE_LOCATIONPARSER_H
#define CHALLENGE_LOCATIONPARSER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "pegasus/raindata.h"   // Sk8::tLocationParseInfo
#include "EASTL/fixed_vector.h"
#include "EASTL/string.h"
#include "rw/core/xml/parser.h"
#include "rw/core/xml/xml.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/fileloader.h"
#include "xcore/impl/memory.h"
#include "xcore/impl/xallocator.h"

#include <stdlib.h>
#include <string.h>

namespace Sk8 {

/// A named location read by LocationParser (192 bytes): its name and transform; LocationManager
/// keeps the streamer locations in its StreamerMapping map.
struct tLocationParseInfo
{
    enum
    {
        kMaxNameLocationParseInfo = 128,
    };

    char Name[128];
    rw::math::vpu::Matrix44Affine Transform;
};

} // namespace Sk8
#include "challenge/locationmanager.h"  // after tLocationParseInfo: the two headers include each other
namespace rw {
namespace core {
namespace xml {

struct Attribute;

} // namespace xml
} // namespace core
} // namespace rw

namespace Sk8 {

/// SAX callback that loads a location table: each <Location> element inside <LocationTable> gives a <Name> and a
/// <Transform> (16 numbers, a 4x4 matrix row by row) and is appended to the caller's vector. The whole file is
/// parsed by the constructor.
template <int N>
class cLocationParser : public rw::core::xml::ICallback
{
    typedef eastl::fixed_vector<tLocationParseInfo,N,1,eastl::allocator> tLocationParseVector;
    eastl::fixed_vector<tLocationParseInfo,N,1,eastl::allocator> &InfoVector;
    bool ParsingCategory;
    bool ParsingSubTag;
    eastl::basic_string<char,eastl::allocator> CurrentElement;
    tLocationParseInfo CurrentTag;

public:
    cLocationParser(const char *fileName, eastl::fixed_vector<tLocationParseInfo,N,1,eastl::allocator> &fillVector);

    virtual ~cLocationParser();

    virtual void StartDocument();

    virtual void EndDocument();

    virtual void StartElement(const char *name, unsigned int namelen, const rw::core::xml::Attribute *attributes, unsigned int attributeCount);

    virtual void EndElement(const char *name, unsigned int namelen);

    virtual void Characters(const char *characters, unsigned int charLen);

    // 0x829C3088: <256>
    virtual void Cdata(const char *data, unsigned int datalen) {}

    // 0x829C3090: <256>
    virtual unsigned int GetErrorCount() const { return 0; }
};

/**
  \brief Clears fillVector, then loads fileName and parses it, appending one entry per location.
  \param fileName    The location table XML file.
  \param fillVector  Receives the locations; kept by reference while parsing.
*/
// 0x829C2DF0: <256>
template <int N>
inline cLocationParser<N>::cLocationParser(const char *fileName, eastl::fixed_vector<tLocationParseInfo,N,1,eastl::allocator> &fillVector)
    : InfoVector(fillVector)
    , ParsingCategory(false)
    , ParsingSubTag(false)
{
    fillVector.clear();

    xcore::XAllocator &xallocator = SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get();
    xcore::FileLoader &fileLoader = SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> >::Get();
    char *fileData = static_cast<char *>(fileLoader.SyncLoad(fileName, NULL, EA::Allocator::MEM_PERM, 16, &xallocator.GetCoreAllocator(kMemCategory_Challenge)));

    if (fileData != NULL)
    {
        rw::core::xml::Parser parser(this);
        parser.Parse(fileData);
        delete[] fileData;
    }
}

// 0x829C34C0: <256>
template <int N>
inline cLocationParser<N>::~cLocationParser()
{
}

// 0x829C30A0: <256>
template <int N>
inline void cLocationParser<N>::StartDocument()
{
}

// 0x829C30A8: <256>
template <int N>
inline void cLocationParser<N>::EndDocument()
{
}

/**
  \brief Enters the <LocationTable> element, then each <Location> in it (starting a cleared CurrentTag); inside a
         location, remembers the name of the current child element for Characters.
*/
// 0x829C8750: <256>
template <int N>
inline void cLocationParser<N>::StartElement(const char *name, unsigned int namelen, const rw::core::xml::Attribute *attributes, unsigned int attributeCount)
{
    if (!ParsingCategory)
    {
        if (strncmp("LocationTable", name, namelen) == 0)
            ParsingCategory = true;
    }
    else if (!ParsingSubTag)
    {
        if (strncmp("Location", name, namelen) == 0)
        {
            ParsingSubTag = true;
            memset(&CurrentTag, 0, sizeof(CurrentTag));
        }
    }
    else
    {
        CurrentElement.assign(name, name + namelen);
    }
}

/**
  \brief Closing </Location> appends CurrentTag to the vector and clears it; any other closing tag inside a
         location forgets the current element name. Closing </LocationTable> ends the table.
*/
// 0x829D2E20: <256>
template <int N>
inline void cLocationParser<N>::EndElement(const char *name, unsigned int namelen)
{
    if (ParsingSubTag == true)
    {
        if (strncmp("Location", name, namelen) == 0)
        {
            ParsingSubTag = false;
            InfoVector.push_back(CurrentTag);
            memset(&CurrentTag, 0, sizeof(CurrentTag));
        }
        else
        {
            CurrentElement.clear();
        }
    }
    else if (ParsingCategory == true)
    {
        if (strncmp("LocationTable", name, namelen) == 0)
            ParsingCategory = false;
    }
}

/**
  \brief Text of the current element: <Name> is copied into CurrentTag.Name, <Transform> is split into numbers.
  \param characters  The text (not terminated; the character after it is read as the end of the last number).
  \param charLen     Its length.
*/
// 0x829C3538: <256>
template <int N>
inline void cLocationParser<N>::Characters(const char *characters, unsigned int charLen)
{
    if (CurrentElement.compare("Name") == 0)
    {
        strncpy(CurrentTag.Name, characters, (charLen < tLocationParseInfo::kMaxNameLocationParseInfo) ? charLen : tLocationParseInfo::kMaxNameLocationParseInfo);
    }
    else if (CurrentElement.compare("Transform") == 0)
    {
        // 16 numbers separated by commas (spaces are skipped), a 4x4 matrix row by row. The fourth number of
        // each row (the last column) is dropped; the other 12 fill the affine matrix's x, y, z and w axes.
        const int kMaxValueLength = 128;
        char value[kMaxValueLength];
        int xmlIndex = 0;
        int elementIndex = 0;
        const char *wordStart = characters;

        for (const char *pos = characters; static_cast<unsigned int>(pos - characters) <= charLen; ++pos)
        {
            if (*pos == ',' || *pos == '<')
            {
                const int wordLength = pos - wordStart;
#line 172
                XCORE_ASSERT(wordLength < kMaxValueLength);
                strncpy(value, wordStart, wordLength);
                value[wordLength] = '\0';

                XCORE_ASSERT(xmlIndex < 16);
                if (xmlIndex % 4 != 3)
                {
                    CurrentTag.Transform.SetElem(elementIndex, rw::math::vpu::VecFloat(static_cast<float>(atof(value))));
                    ++elementIndex;
                }
                ++xmlIndex;

                wordStart = pos + 1;
            }
            else if (*pos == ' ')
            {
                wordStart = pos + 1;
            }
        }
    }
}

} // namespace Sk8

#endif // CHALLENGE_LOCATIONPARSER_H
