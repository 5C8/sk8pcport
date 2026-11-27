// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RenderWare XML writer: writes a document element by element to an output function or interface.

#ifndef RW_CORE_XML_WRITER_H
#define RW_CORE_XML_WRITER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xml.h"

namespace rw {
namespace core {
namespace xml {

/// Writes an XML document: elements with their attributes, character data and CDATA, indented,
/// through a buffer to an output function or an IOutput.
class Writer
{
public:
    /// Where a Writer sends its text.
    class IOutput
    {
    public:
        virtual ~IOutput()
        {
        }

        virtual void Output(const char *, unsigned int) = 0;
    };

    enum
    {
        BUFSIZE = 1024,
    };

private:
    void (*mOutputHandler)(const char *, unsigned int);
    Writer::IOutput *mIOutput;
    bool mDocStarted;
    unsigned int mStackTop;
    detail::Element mElements[64];
    unsigned int mIndent;
    unsigned int mBufIx;
    char mBuffer[1024];
    bool mNewLine;
    bool mCloseTag;

public:
    Writer(Writer::IOutput *outputInterface, unsigned int indent);

    Writer(void (*outputFunc)(const char *, unsigned int), unsigned int indent);

    Writer();

    virtual ~Writer()
    {
    }

    virtual void StartDocument();

    virtual void EndDocument();

    virtual void StartElement(const char *name, unsigned int nameLen, const Attribute *attributes, unsigned int attributeCount);

    virtual void StartElement(const char *name, const Attribute *attributes, unsigned int attributeCount);

    virtual void EndElement(const char *name, unsigned int nameLen);

    virtual void EndElement(const char *name);

    virtual void Characters(const char *characters, unsigned int charLen);

    virtual void Characters(const char *characters);

    virtual void Cdata(const char *data, unsigned int dataLen);

    virtual void Cdata(const char *data);

private:
    void PrintBuffer();

    void PrintChar(char c);

    void PrintString(const char *s, unsigned int len);

    void PrintString(const char *s);

    void Indent(unsigned int count);

    void CloseTag();

    bool PushElement(const detail::Element *element);

    const detail::Element *PopElement();
};

} // namespace xml
} // namespace core
} // namespace rw

#endif // RW_CORE_XML_WRITER_H
