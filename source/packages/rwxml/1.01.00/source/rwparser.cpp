// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RenderWare XML: the parser (Parser, its StateParser state machine and the character entities).

#include "eaassert/eaassert.h"
#include "rw/core/stdc/string.h"
#include "rw/core/xml/parser.h"
#include "rw/core/xml/xml.h"

/// The white space characters (the 0 that ends the data counts as white space too).
static const char gWhiteSpace[5] = " \t\n\r";
/// The characters of element and attribute names (the 0 that ends the data counts as one too).
static const char gAlphaNumeric[76] = "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_.,%[]:\\-'&+;";
/// Opens a CDATA section (after its '<').
static const char gCdataOpen[9] = "![CDATA[";
/// Closes a CDATA section.
static const char gCdataClose[4] = "]]>";

namespace rw {
namespace core {
namespace xml {
namespace detail {

const Entity::Map Entity::mMap[5] =
{
    { '>', "gt;", 3 },
    { '<', "lt;", 3 },
    { '&', "amp;", 4 },
    { '\'', "apos;", 5 },
    { '"', "quot;", 5 }
};

// 0x833D13B0
/**
  \brief Finds the entity name of a character.
  \param c  The character.
  \return   Its entity name without the '&' ("gt;" for '>'), or NULL when it has none.
*/
const char *Entity::Find(char c)
{
    for (unsigned int i = 0; i < ENTITY_COUNT; ++i)
    {
        if (c == mMap[i].ch)
            return mMap[i].str;
    }

    return NULL;
}

// 0x833D1410
/**
  \brief Finds the character of the entity reference at \a str.
  \param str  The text after an '&'.
  \param len  Receives the length of the entity name including its ';' (0 when none matches).
  \return     The character, or 0 when \a str starts with none of the entity names.
*/
char Entity::Find(const char *str, unsigned int &len)
{
    for (unsigned int i = 0; i < ENTITY_COUNT; ++i)
    {
        if (rw::core::stdc::StringnCompare(mMap[i].str, str, mMap[i].strsize) == 0)
        {
            len = mMap[i].strsize;
            return mMap[i].ch;
        }
    }

    len = 0;
    return 0;
}

} // namespace detail

// 0x833D14A0
/**
  \brief Skips white space.
*/
inline void StateParser::SkipWhite()
{
    while (mIsWhiteSpace[(unsigned char)*mData] && *mData != 0)
        ++mData;
}

// 0x833D14F0
/**
  \brief Skips past the next '>'.
  \return  Whether there was one (otherwise the data is left at its end).
*/
bool StateParser::FindCloseTag()
{
    while (*mData != '>' && *mData != 0)
        ++mData;

    if (*mData == 0)
        return false;

    ++mData;
    return true;
}

// 0x833D1558
/**
  \brief Skips white space and <!-- --> comments.
*/
inline void StateParser::SkipWhiteAndComments()
{
    bool skipping = true;
    do
    {
        SkipWhite();

        if (mData[0] == '<' && mData[1] == '!' && mData[2] == '-' && mData[3] == '-')
        {
            // A comment ends at the first '>' preceded by "--". Note that a comment left open at
            // the end of the data never ends this loop: FindCloseTag keeps failing there.
            bool inComment = true;
            do
            {
                if (FindCloseTag())
                {
                    if (mData[-2] == '-' && mData[-3] == '-')
                        inComment = false;
                }
                else
                {
                    skipping = false;
                }
            }
            while (inComment);
        }
        else
        {
            skipping = false;
        }
    }
    while (skipping);
}

// 0x833D1690
/**
  \brief Opens an element: pushes it on the element stack; the first one starts the document.
  \param element  The element.
  \return         False when the stack is full (MAX_ELEMENTS open elements).
*/
bool StateParser::PushElement(const detail::Element *element)
{
    if (mStackTop == detail::MAX_ELEMENTS)
        return false;

    mStack[mStackTop] = *element;
    ++mStackTop;

    if (mStackTop == 1)
        mCallback->StartDocument();
    return true;
}

// 0x833D1718
/**
  \brief Closes the innermost open element.
  \return  The element (valid until the next push), or NULL when none is open.
*/
const detail::Element *StateParser::PopElement()
{
    if (mStackTop != 0)
    {
        --mStackTop;
        return &mStack[mStackTop];
    }

    return NULL;
}

// 0x833D1748
/**
  \brief Adds an attribute to the current element's attributes.
  \param attrib  The attribute.
  \return        False when the element already has MAX_ATTRIBUTES.
*/
bool StateParser::AddAttribute(const Attribute *attrib)
{
    if (mAttribCount == detail::MAX_ATTRIBUTES)
        return false;

    mAttributes[mAttribCount] = *attrib;
    ++mAttribCount;
    return true;
}

// 0x833D25F0
/**
  \brief Prepares to parse \a data and builds the character class tables.
  \param data      The document, 0-terminated.
  \param callback  What receives the document's contents.
*/
StateParser::StateParser(const char *data, ICallback *callback)
: mData(data),
  mState(BEGIN),
  mCallback(callback),
  mStackTop(0),
  mAttribCount(0)
{
    rw::core::stdc::MemClear(mStack, sizeof(mStack));
    rw::core::stdc::MemClear(mAttributes, sizeof(mAttributes));
    rw::core::stdc::MemClear(mIsWhiteSpace, sizeof(mIsWhiteSpace));
    rw::core::stdc::MemClear(mIsAlphaNumeric, sizeof(mIsAlphaNumeric));

    // Each table also marks the terminating 0.
    for (const char *c = gWhiteSpace; *c != 0; ++c)
        mIsWhiteSpace[(unsigned char)*c] = true;
    mIsWhiteSpace[0] = true;

    for (const char *c = gAlphaNumeric; *c != 0; ++c)
        mIsAlphaNumeric[(unsigned char)*c] = true;
    mIsAlphaNumeric[0] = true;
}

// 0x833D17A0
/**
  \brief The BEGIN state: skips the XML declaration (<?xml ... ?>) if the document has one.
  \return  False when the declaration is not closed.
*/
bool StateParser::ParseBegin()
{
    if (rw::core::stdc::StringnCompare(mData, "<?xml", 5) == 0)
    {
        // The declaration ends at the first '>' preceded by '?'.
        bool done = false;
        do
        {
            if (!FindCloseTag())
                return false;
            if (mData[-2] == '?')
                done = true;
        }
        while (!done);
    }

    mState = ELEMENT;
    return true;
}

// 0x833D1898
/**
  \brief Reads a CDATA section (<![CDATA[ ... ]]>) if one starts at the data (after its '<') and
         reports its contents to the callback; a section that is not closed is skipped unreported.
  \return  Whether a CDATA section started there.
*/
bool StateParser::CheckCdata()
{
    bool isCdata = false;

    if (*mData == '!' && rw::core::stdc::StringnCompare(mData, gCdataOpen, sizeof(gCdataOpen) - 1) == 0)
    {
        mData += sizeof(gCdataOpen) - 1;
        const char *cdata = mData;
        const unsigned int closeLen = rw::core::stdc::StringLength(gCdataClose);

        for (unsigned int remaining = rw::core::stdc::StringLength(mData); remaining >= closeLen; --remaining)
        {
            if (rw::core::stdc::StringnCompare(mData, gCdataClose, sizeof(gCdataClose) - 1) == 0)
            {
                mCallback->Cdata(cdata, mData - cdata);
                mData += sizeof(gCdataClose) - 1;
                break;
            }

            ++mData;
        }

        isCdata = true;
    }

    return isCdata;
}

// 0x833D1980
/**
  \brief Reads the attributes of an element (name="value" or name='value', separated by white
         space) into the attribute array, up to the '>' or '/' that ends the tag.
  \return  Whether an attribute was read; false when the first one is malformed or does not fit.
*/
bool StateParser::ParseAttributes()
{
    bool result = false;
    bool more;

    do
    {
        more = false;

        Attribute attrib;
        attrib.name = mData;
        while (*mData != 0 && mIsAlphaNumeric[(unsigned char)*mData])
            ++mData;
        attrib.nameLen = mData - attrib.name;

        SkipWhite();
        if (*mData == '=')
        {
            ++mData;
            SkipWhite();

            if (*mData == '"' || *mData == '\'')
            {
                const char quote = *mData;
                ++mData;
                attrib.value = mData;
                while (*mData != quote && *mData != 0)
                    ++mData;

                if (*mData == quote)
                {
                    attrib.valueLen = mData - attrib.value;
                    ++mData;

                    if (AddAttribute(&attrib))
                    {
                        SkipWhite();
                        if (*mData == '>' || *mData == '/')
                            more = false;
                        else
                            more = true;
                        result = true;
                    }
                }
            }
        }
    }
    while (more);

    return result;
}

// 0x833D1BD0
/**
  \brief Ends a tag at its '>': an opening tag pushes its element and reports its start, a closing
         tag pops the innermost element, which must have its name, and reports its end; closing the
         root element ends the document.
  \param type     Whether the tag opens or closes the element.
  \param element  The tag's element name.
  \return         False when the element stack is full, or a closing tag does not match.
*/
bool StateParser::HandleCloseTag(StateParser::ElementType type, const detail::Element &element)
{
    bool result = true;

    ++mData;

    if (type == OPEN)
    {
        if (PushElement(&element))
            mCallback->StartElement(element.name, element.len, mAttributes, mAttribCount);
        else
            result = false;
    }
    else
    {
        // The innermost open element must be the one this tag closes.
        const detail::Element *openElement = PopElement();
        if (openElement != NULL && rw::core::stdc::StringnCompare(element.name, openElement->name, element.len) == 0)
        {
            mCallback->EndElement(element.name, element.len);
            if (mStackTop == 0)
            {
                mCallback->EndDocument();
                mState = END;
            }
        }
        else
        {
            result = false;
        }
    }

    return result;
}

// 0x833D1CE0
/**
  \brief Reports the character data up to the next tag.
  \return  False when the text runs into a stray '>'.
*/
bool StateParser::HandlePCData()
{
    bool result = true;

    const char *characters = mData;
    while (*mData != 0 && *mData != '<' && *mData != '>')
        ++mData;

    if (*mData == '>')
        result = false;
    else
        mCallback->Characters(characters, mData - characters);

    return result;
}

// 0x833D1D98
/**
  \brief The ELEMENT state: reads the next item of the document: character data, a CDATA section,
         or a tag (opening with its attributes, closing, or empty) up to its end.
  \return  False on malformed data.
*/
bool StateParser::ParseElement()
{
    bool result = true;

    SkipWhiteAndComments();
    if (*mData == '<')
    {
        ElementType type = OPEN;
        ++mData;
        if (!CheckCdata())
        {
            if (*mData == '/')
            {
                type = CLOSE;
                ++mData;
            }

            // The name runs to the first white space or other character that is not a name
            // character.
            detail::Element element;
            element.name = mData;
            bool inName = true;
            while (*mData != 0 && inName)
            {
                if (mIsWhiteSpace[(unsigned char)*mData] || !mIsAlphaNumeric[(unsigned char)*mData])
                    inName = false;
                else
                    ++mData;
            }
            element.len = mData - element.name;

            SkipWhite();
            mAttribCount = 0;
            if (mIsAlphaNumeric[(unsigned char)*mData])
            {
                // Only an opening tag may have attributes.
                result = false;
                if (type == OPEN)
                    result = ParseAttributes();
            }

            if (*mData == '/' && mData[1] == '>')
            {
                // An empty element: <name ... /> starts and ends it.
                mData += 2;
                if (type == OPEN)
                {
                    mCallback->StartElement(element.name, element.len, mAttributes, mAttribCount);
                    mCallback->EndElement(element.name, element.len);
                }
                else
                {
                    result = false;
                }
            }
            else if (*mData == '>')
            {
                result = HandleCloseTag(type, element);
            }
            else
            {
                result = false;
            }
        }
    }
    else
    {
        result = HandlePCData();
    }

    return result;
}

// 0x833D1F68
/**
  \brief Runs one step of the state machine.
  \return  False on malformed data, or in the END state.
*/
bool StateParser::ParseState()
{
    switch (mState)
    {
        case BEGIN:
            return ParseBegin();

        case ELEMENT:
            return ParseElement();

        default:
            return false;
    }
}

// 0x833D1F88
/**
  \brief Parses the document: runs the state machine until the root element closes, the data ends
         or a step fails.
  \return  False when a step failed.
*/
bool StateParser::Parse()
{
    bool result = true;
    while (result && mState != END && *mData != 0)
        result = ParseState();
    return result;
}

// 0x833D2008
/**
  \brief Creates a parser that reports to \a callback.
  \param callback  What receives the contents of the parsed documents.
*/
Parser::Parser(ICallback *callback)
: mCallback(callback)
{
}

// 0x833D26C0
/**
  \brief Parses a document.
  \param data  The document, 0-terminated.
  \return      False when the document is malformed.
*/
bool Parser::Parse(const char *data)
{
    StateParser state(data, mCallback);
    return state.Parse();
}

// 0x833D2010
/**
  \brief Copies text out of a document, converting line ends (CR LF and a single CR become LF) and
         the predefined entity references (&gt; &lt; &amp; &apos; &quot;) to their characters.
  \param dest       The buffer; always 0-terminated.
  \param source     The text.
  \param destLen    The size of the buffer, terminating 0 included.
  \param sourceLen  The length of the text.
  \return           The number of characters written, terminating 0 excluded.
*/
unsigned int Parser::CopyChars(char *dest, const char *source, unsigned int destLen, unsigned int sourceLen)
#line 572
{
    unsigned int count = 0;

    while (sourceLen-- != 0 && count < destLen - 1)
    {
        char c = *source++;

        if (c == '\r')
        {
            if (*source == '\n')
            {
                ++source;
                --sourceLen;
            }
            c = '\n';
        }
        else if (c == '&')
        {
            unsigned int len;
            c = detail::Entity::Find(source, len);
            EA_ASSERT(c != 0);
            sourceLen -= len;
            source += len;
        }

        *dest++ = c;
        ++count;
    }

    *dest = 0;
    return count;
}

} // namespace xml
} // namespace core
} // namespace rw
