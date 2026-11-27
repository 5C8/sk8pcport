// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cEnumTagParser: reads the tags of one category of an XML file into a vector of tag objects.

#ifndef UTIL_MENU_ENUMTAGPARSER_H
#define UTIL_MENU_ENUMTAGPARSER_H

#if defined _MSC_VER
    #pragma once
#endif

#include <string.h>
#include "menuutil.h"
#include "EASTL/string.h"
#include "EASTL/vector.h"
#include "rw/core/xml/xml.h"
#include "rw/core/xml/parser.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/fileloader.h"
#include "xcore/impl/xallocator.h"
#include "singletons/thegameassetmanager.h"
#include "util/menu/menuitem/vector.h"
#line 23

namespace Sk8 {
namespace MenuUtil {

/// XML callback that collects the <Tag> elements inside the <Category> element of a file: each one
/// becomes a new T (filled by FillTag from its child elements) appended to the caller's vector.
template <typename T>
class cEnumTagParser : public rw::core::xml::ICallback
{
    typedef eastl::vector<T *,eastl::allocator> tEnumTagVector;
    eastl::basic_string<char,eastl::allocator> Category;
    eastl::basic_string<char,eastl::allocator> Tag;
    eastl::vector<T *,eastl::allocator> &EnumTags;
    bool ParsingCategory;
    bool ParsingSubTag;
    eastl::basic_string<char,eastl::allocator> CurrentElement;
    T *CurrentTag;

public:
    cEnumTagParser(const char *filename, const char *category, const char *tag, eastl::vector<T *,eastl::allocator> &fillVector);

    virtual ~cEnumTagParser();

    virtual void StartDocument();

    virtual void EndDocument();

    virtual void StartElement(const char *name, unsigned int namelen, const rw::core::xml::Attribute *attributes, unsigned int attributeCount);

    virtual void EndElement(const char *name, unsigned int namelen);

    virtual void Characters(const char *characters, unsigned int charLen);

    // 0x829F95B8: cEnumTagParser<eastl::basic_string<char,eastl::allocator> >
    // 0x830BFDB8: cEnumTagParser<tCreateLocationEnumMenuData::tLocationTagData>
    virtual void Cdata(const char *data, unsigned int datalen) {}
    // 0x829F95C0: cEnumTagParser<eastl::basic_string<char,eastl::allocator> >
    // 0x830BFDC0: cEnumTagParser<tCreateLocationEnumMenuData::tLocationTagData>
    virtual unsigned int GetErrorCount() const { return 0; }

    void FillTag(T *tag, const char *elementName, const char *data, unsigned int datalen);
};

/**
  \brief Clears the vector, loads the file and parses it, collecting the category's tags.
  \param filename    The XML file to read.
  \param category    The name of the element whose tags are collected.
  \param tag         The name of the tag elements.
  \param fillVector  Receives one new object per tag (the caller owns them).
*/
// 0x82A00858: cEnumTagParser<eastl::basic_string<char,eastl::allocator> >
// 0x830BFBD0: cEnumTagParser<tCreateLocationEnumMenuData::tLocationTagData>
template <typename T>
inline cEnumTagParser<T>::cEnumTagParser(const char *filename, const char *category, const char *tag, eastl::vector<T *,eastl::allocator> &fillVector)
    : Category(category), Tag(tag), EnumTags(fillVector), ParsingCategory(false), ParsingSubTag(false), CurrentTag(NULL)
{
    CurrentElement.clear();
    EnumTags.clear();

    xcore::XAllocator &xallocator = SingletonHolder<xcore::XAllocator,StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get();
    xcore::FileLoader &fileLoader = SingletonHolder<xcore::FileLoader,DynamicMemorySingletonTypeTraits<xcore::FileLoader> >::Get();
    char *fileData = static_cast<char *>(fileLoader.SyncLoad(filename, NULL, 1, 16, &xallocator.GetCoreAllocator(kMemCategory_Debug)));
    if (fileData != NULL)
    {
        rw::core::xml::Parser parser(this);
        parser.Parse(fileData);
        delete[] fileData;
    }
}

/**
  \brief Destroys the tag still being parsed, if any (the collected tags belong to the caller).
*/
// 0x829F9498: cEnumTagParser<eastl::basic_string<char,eastl::allocator> >
// 0x830C33C8: cEnumTagParser<tCreateLocationEnumMenuData::tLocationTagData>
template <typename T>
inline cEnumTagParser<T>::~cEnumTagParser()
{
    if (CurrentTag != NULL)
    {
        delete CurrentTag;
        CurrentTag = NULL;
    }
}

// 0x829F95D0: cEnumTagParser<eastl::basic_string<char,eastl::allocator> >
// 0x830BFDD0: cEnumTagParser<tCreateLocationEnumMenuData::tLocationTagData>
template <typename T>
inline void cEnumTagParser<T>::StartDocument()
{
}

// 0x829F95D8: cEnumTagParser<eastl::basic_string<char,eastl::allocator> >
// 0x830BFDD8: cEnumTagParser<tCreateLocationEnumMenuData::tLocationTagData>
template <typename T>
inline void cEnumTagParser<T>::EndDocument()
{
}

/**
  \brief Opening element: finds the category, then starts a new tag at each tag element inside it;
         inside a tag, remembers the name of the child element whose text comes next.
  \param name            The element name (not terminated).
  \param namelen         Its length.
  \param attributes      Unused.
  \param attributeCount  Unused.
*/
// 0x829FCCA0: cEnumTagParser<eastl::basic_string<char,eastl::allocator> >
// 0x830C00D0: cEnumTagParser<tCreateLocationEnumMenuData::tLocationTagData>
template <typename T>
inline void cEnumTagParser<T>::StartElement(const char *name, unsigned int namelen, const rw::core::xml::Attribute *attributes, unsigned int attributeCount)
{
    if (!ParsingCategory)
    {
        if (Category.compare(0, Category.size(), name, namelen) == 0)
            ParsingCategory = true;
    }
    else if (!ParsingSubTag)
    {
        if (Tag.compare(0, Tag.size(), name, namelen) == 0)
        {
            ParsingSubTag = true;
#line 112
            XCORE_ASSERT(this->CurrentTag == 0);
            CurrentTag = new (kMemCategory_Debug, "cEnumTagParser::Tag", 1) T;
        }
    }
    else
    {
        CurrentElement.assign(name, name + namelen);
    }
}

/**
  \brief Closing element: the end of a tag element hands the finished tag to the vector, the end of
         any other element inside a tag forgets its name, the end of the category stops the parse.
  \param name     The element name (not terminated).
  \param namelen  Its length.
*/
// 0x82A0E0B8: cEnumTagParser<eastl::basic_string<char,eastl::allocator> >
// 0x830C7280: cEnumTagParser<tCreateLocationEnumMenuData::tLocationTagData>
template <typename T>
inline void cEnumTagParser<T>::EndElement(const char *name, unsigned int namelen)
{
    if (ParsingSubTag == true)
    {
        if (Tag.compare(0, Tag.size(), name, namelen) == 0)
        {
            ParsingSubTag = false;
#line 133
            XCORE_ASSERT(this->CurrentTag != 0);
            EnumTags.push_back(CurrentTag);
            CurrentTag = NULL;
        }
        else
        {
            CurrentElement.clear();
        }
    }
    else if (ParsingCategory == true && Category.compare(0, Category.size(), name, namelen) == 0)
    {
        ParsingCategory = false;
    }
}

/**
  \brief Text of a child element of the current tag: FillTag stores it in the tag.
  \param characters  The text (not terminated).
  \param charLen     Its length.
*/
// 0x829FCE38: cEnumTagParser<eastl::basic_string<char,eastl::allocator> >
// 0x830C34E8: cEnumTagParser<tCreateLocationEnumMenuData::tLocationTagData>
template <typename T>
inline void cEnumTagParser<T>::Characters(const char *characters, unsigned int charLen)
{
    if (CurrentElement.size() != 0)
    {
#line 157
        XCORE_ASSERT(this->CurrentTag != 0);
        FillTag(CurrentTag, CurrentElement.c_str(), characters, charLen);
    }
}

/**
  \brief Stores the text of a tag's child element in the tag: a string tag keeps its Name.
  \param tag          The tag being parsed.
  \param elementName  The child element the text belongs to.
  \param data         The text (not terminated).
  \param datalen      Its length.
*/
// 0x829FADA0: cEnumTagParser<eastl::basic_string<char,eastl::allocator> >
template <typename T>
inline void cEnumTagParser<T>::FillTag(T *tag, const char *elementName, const char *data, unsigned int datalen)
{
    if (strcmp(elementName, "Name") == 0)
        tag->assign(data, data + datalen);
}

// Location tags take more fields (menuutil.cpp, 0x830C1F50).
template <>
void cEnumTagParser<tCreateLocationEnumMenuData::tLocationTagData>::FillTag(tCreateLocationEnumMenuData::tLocationTagData *tag, const char *elementName, const char *data, unsigned int datalen);

} // namespace MenuUtil
} // namespace Sk8

#endif // UTIL_MENU_ENUMTAGPARSER_H
