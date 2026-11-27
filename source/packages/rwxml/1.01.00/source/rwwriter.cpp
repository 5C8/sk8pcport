// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RenderWare XML: the writer (Writer), which formats a document element by element into a
/// buffer and passes it on to an output function or interface; and Attribute::Set.

#include "eaassert/eaassert.h"
#include "rw/core/stdc/string.h"
#include "rw/core/xml/parser.h"
#include "rw/core/xml/writer.h"

namespace rw {
namespace core {
namespace xml {

// 0x833D2110
/**
  \brief Creates a writer that passes its text to a function.
  \param outputFunc  Receives each full buffer (and the rest at the end of the document).
  \param indent      Spaces per nesting level before each element.
*/
Writer::Writer(void (*outputFunc)(const char *, unsigned int), unsigned int indent)
: mOutputHandler(outputFunc),
  mIOutput(NULL),
  mDocStarted(false),
  mStackTop(0),
  mIndent(indent),
  mBufIx(0),
  mNewLine(false),
  mCloseTag(false)
{
    rw::core::stdc::MemClear(mElements, sizeof(mElements));
    rw::core::stdc::MemClear(mBuffer, sizeof(mBuffer));
}

// 0x833D2188
/**
  \brief Creates a writer that passes its text to an output interface.
  \param outputInterface  Receives each full buffer (and the rest at the end of the document).
  \param indent           Spaces per nesting level before each element.
*/
Writer::Writer(Writer::IOutput *outputInterface, unsigned int indent)
: mOutputHandler(NULL),
  mIOutput(outputInterface),
  mDocStarted(false),
  mStackTop(0),
  mIndent(indent),
  mBufIx(0),
  mNewLine(false),
  mCloseTag(false)
{
    rw::core::stdc::MemClear(mElements, sizeof(mElements));
    rw::core::stdc::MemClear(mBuffer, sizeof(mBuffer));
}

// 0x833D2A88
/**
  \brief Starts the document: writes the XML declaration.
*/
void Writer::StartDocument()
#line 73
{
    // A writer writes one document at a time.
    EA_ASSERT_MSG(!mDocStarted, "document already started");
    PrintString("<?xml version='1.0'?>");
    mDocStarted = true;
    mNewLine = true;
    mCloseTag = false;
}

// 0x833D26F0
/**
  \brief Ends the document (all elements must be closed) and flushes the buffer.
*/
void Writer::EndDocument()
#line 90
{
    EA_ASSERT_MSG(mDocStarted, "document not started yet");
    EA_ASSERT_MSG(mStackTop == 0, "not all tags closed");
    mDocStarted = false;
    PrintChar('\n');
    PrintBuffer();
}

// 0x833D2200
/**
  \brief Starts an element whose name is 0-terminated.
  \param name            The element name.
  \param attributes      Its attributes.
  \param attributeCount  The number of attributes.
*/
void Writer::StartElement(const char *name, const Attribute *attributes, unsigned int attributeCount)
{
    StartElement(name, rw::core::stdc::StringLength(name), attributes, attributeCount);
}

// 0x833D27D8
/**
  \brief Starts an element: writes its start tag with the attributes on a new, indented line
         and leaves the tag open (see CloseTag).
  \param name            The element name.
  \param nameLen         The length of the name.
  \param attributes      Its attributes; each value is quoted with " unless it contains one.
  \param attributeCount  The number of attributes.
*/
void Writer::StartElement(const char *name, unsigned int nameLen, const Attribute *attributes, unsigned int attributeCount)
#line 120
{
    EA_ASSERT_MSG(mDocStarted, "document not started yet");

    CloseTag();

    // Open the element on the stack: EndElement checks its name against it.
    detail::Element element(name, nameLen);
    bool result = PushElement(&element);

    EA_ASSERT_MSG(result, "element stack full");
    Indent(mStackTop - 1);
    PrintChar('<');
    PrintString(name, nameLen);

    for (unsigned int i = 0; i < attributeCount; ++i)
    {
        // The value is quoted with " unless it contains one.
        bool hasQuote = false;
        const char *value = attributes[i].value;
        for (unsigned int j = 0; !hasQuote && j < attributes[i].valueLen; ++j)
        {
            if (*value == '"')
                hasQuote = true;
            ++value;
        }
        const char quote = hasQuote ? '\'' : '"';

        PrintChar(' ');
        PrintString(attributes[i].name, attributes[i].nameLen);
        PrintChar('=');
        PrintChar(quote);
        PrintString(attributes[i].value, attributes[i].valueLen);
        PrintChar(quote);
    }

    // The '>' is written by whatever follows: content closes the tag, EndElement makes it "/>".
    mCloseTag = true;
    mNewLine = true;
}

// 0x833D2250
/**
  \brief Ends the innermost element; its name is 0-terminated.
  \param name  The element name (must match the open element's).
*/
void Writer::EndElement(const char *name)
{
    EndElement(name, rw::core::stdc::StringLength(name));
}

// 0x833D2B28
/**
  \brief Ends the innermost element: an element without content becomes an empty element tag,
         otherwise the end tag is written on a new, indented line.
  \param name     The element name (must match the open element's).
  \param nameLen  The length of the name.
*/
void Writer::EndElement(const char *name, unsigned int nameLen)
#line 175
{
    EA_ASSERT_MSG(mDocStarted, "document not started yet");

    // Close the innermost open element; it must be the one named (otherwise the elements are
    // not nested properly).

    const detail::Element *element = PopElement();
    EA_ASSERT_MSG(element != NULL, "element stack empty");

    EA_ASSERT_FORMATTED(rw::core::stdc::StringnCompare(element->name, name, nameLen) == 0, ("Xml writer error: end element %s does not match open element %s", name, element->name));

    if (mCloseTag)
    {
        PrintString("/>");
        mCloseTag = false;
        mNewLine = true;
    }
    else
    {
        Indent(mStackTop);
        PrintString("</");
        PrintString(name, nameLen);
        PrintChar('>');
        mNewLine = true;
    }
}

// 0x833D2290
/**
  \brief Writes 0-terminated character data.
  \param characters  The text.
*/
void Writer::Characters(const char *characters)
{
    Characters(characters, rw::core::stdc::StringLength(characters));
}

// 0x833D2CE0
/**
  \brief Writes character data, replacing the characters that have an entity (> < & ' ") by
         their entity references.
  \param characters  The text.
  \param charLen     The length of the text.
*/
void Writer::Characters(const char *characters, unsigned int charLen)
#line 226
{
    EA_ASSERT_MSG(mDocStarted, "document not started yet");
    CloseTag();

    while (charLen != 0)
    {
        const char c = *characters;
        --charLen;
        ++characters;

        const char *entity = detail::Entity::Find(c);
        if (entity == NULL)
        {
            PrintChar(c);
        }
        else
        {
            PrintChar('&');
            PrintString(entity, rw::core::stdc::StringLength(entity));
        }
    }

    mNewLine = false;
}

// 0x833D22D0
/**
  \brief Writes a 0-terminated CDATA section.
  \param data  The section's contents.
*/
void Writer::Cdata(const char *data)
{
    Cdata(data, rw::core::stdc::StringLength(data));
}

// 0x833D2E38
/**
  \brief Writes a CDATA section (<![CDATA[ ... ]]>).
  \param data     The section's contents, written as they are.
  \param dataLen  The length of the contents.
*/
void Writer::Cdata(const char *data, unsigned int dataLen)
#line 269
{
    EA_ASSERT_MSG(mDocStarted, "document not started yet");
    CloseTag();

    PrintString("<![CDATA[");
    for (; dataLen != 0; --dataLen, ++data)
        PrintChar(*data);

    const char *cdataClose = "]]>";
    PrintString(cdataClose, rw::core::stdc::StringLength(cdataClose));

    mNewLine = false;
}

// 0x833D2310
/**
  \brief Pushes an element on the open element stack.
  \param element  The element.
  \return         False when the stack is full (MAX_ELEMENTS open elements).
*/
bool Writer::PushElement(const detail::Element *element)
{
    if (mStackTop == detail::MAX_ELEMENTS)
        return false;

    mElements[mStackTop] = *element;
    ++mStackTop;
    return true;
}

// 0x833D2358
/**
  \brief Pops the innermost open element.
  \return  The element (valid until the next push), or NULL when none is open.
*/
const detail::Element *Writer::PopElement()
{
    if (mStackTop != 0)
    {
        --mStackTop;
        return &mElements[mStackTop];
    }

    return NULL;
}

// 0x833D2388
/**
  \brief Passes the buffered text to the output and empties the buffer.
*/
void Writer::PrintBuffer()
{
    if (mBufIx != 0)
    {
        if (mIOutput != NULL)
            mIOutput->Output(mBuffer, mBufIx);
        else
            mOutputHandler(mBuffer, mBufIx);

        mBufIx = 0;
    }
}

// 0x833D2400
/**
  \brief Buffers one character, passing the buffer on when it is full.
  \param c  The character.
*/
void Writer::PrintChar(char c)
#line 355
{
    // A full buffer is passed on at once, so there is always room here.
    EA_ASSERT_MSG(mBufIx < BUFSIZE, "Error mBufIx is out of bounds");
    mBuffer[mBufIx] = c;
    ++mBufIx;

    if (mBufIx == BUFSIZE)
        PrintBuffer();
}

// 0x833D2A38
/**
  \brief Writes a 0-terminated string.
  \param s  The string.
*/
void Writer::PrintString(const char *s)
{
    PrintString(s, rw::core::stdc::StringLength(s));
}

// 0x833D24A8
/**
  \brief Writes a string.
  \param s    The string.
  \param len  Its length.
*/
void Writer::PrintString(const char *s, unsigned int len)
{
    while (len-- != 0)
        PrintChar(*s++);
}

// 0x833D24F0
/**
  \brief Starts a new line indented for a nesting level, if a new line is due.
  \param count  The nesting level.
*/
void Writer::Indent(unsigned int count)
{
    if (mNewLine)
    {
        PrintChar('\n');
        for (unsigned int i = 0; i < mIndent * count; ++i)
            PrintChar(' ');
    }
}

// 0x833D2550
/**
  \brief Closes the start tag left open by StartElement.
*/
void Writer::CloseTag()
{
    if (mCloseTag)
    {
        PrintChar('>');
        mCloseTag = false;
    }
}

// 0x833D2598
/**
  \brief Sets the attribute to 0-terminated strings.
  \param nameToSet   The attribute name.
  \param valueToSet  Its value.
*/
void Attribute::Set(const char *nameToSet, const char *valueToSet)
{
    name = nameToSet;
    nameLen = rw::core::stdc::StringLength(nameToSet);
    value = valueToSet;
    valueLen = rw::core::stdc::StringLength(valueToSet);
}

} // namespace xml
} // namespace core
} // namespace rw
