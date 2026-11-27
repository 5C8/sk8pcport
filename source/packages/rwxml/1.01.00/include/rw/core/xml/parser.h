// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RenderWare XML: the non-validating XML parser (Parser, its StateParser state machine and the
/// predefined character entities).

#ifndef RW_CORE_XML_PARSER_H
#define RW_CORE_XML_PARSER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/xml/xml.h"

namespace rw {
namespace core {
namespace xml {

class ICallback;

/// Parses an XML document held in memory, reporting what it reads to an ICallback (SAX style);
/// each Parse runs a StateParser over the text.
class Parser
{
    ICallback *mCallback;

public:
    static unsigned int CopyChars(char *dest, const char *source, unsigned int destLen, unsigned int sourceLen);

    Parser(ICallback *callback);

    bool Parse(const char *data);
};

/// The parser's state machine (2068 bytes, built on the stack by Parser::Parse): reads the XML
/// declaration (BEGIN), then elements, attributes, comments, character data and CDATA sections
/// (ELEMENT) until the root element closes (END). It keeps the open elements and the current
/// element's attributes (64 of each) and two character class tables (white space, name characters).
class StateParser
{
public:
    enum State
    {
        BEGIN = 0,
        ELEMENT = 1,
        END = 2,
    };

    enum ElementType
    {
        OPEN = 0,
        CLOSE = 1,
    };

private:
    const char *mData;
    StateParser::State mState;
    ICallback *mCallback;
    unsigned int mStackTop;
    detail::Element mStack[64];
    unsigned int mAttribCount;
    Attribute mAttributes[64];
    bool mIsWhiteSpace[256];
    bool mIsAlphaNumeric[256];

public:
    void SkipWhite();

    bool FindCloseTag();

    void SkipWhiteAndComments();

    bool PushElement(const detail::Element *element);

    const detail::Element *PopElement();

    bool AddAttribute(const Attribute *attrib);

    StateParser(const char *data, ICallback *callback);

    bool ParseBegin();

    bool CheckCdata();

    bool ParseAttributes();

    bool HandleCloseTag(StateParser::ElementType type, const detail::Element &element);

    bool HandlePCData();

    bool ParseElement();

    bool ParseState();

    bool Parse();
};

namespace detail {

/// The XML character entities (&gt; &lt; &amp; &apos; &quot;) and their characters.
class Entity
{
public:
    struct Map
    {
        char ch;
        const char *str;
        unsigned int strsize;
    };

private:
    static const Entity::Map mMap[5];

public:
    static char Find(const char *str, unsigned int &len);

    static const char *Find(char c);
};

} // namespace detail

} // namespace xml
} // namespace core
} // namespace rw

#endif // RW_CORE_XML_PARSER_H
