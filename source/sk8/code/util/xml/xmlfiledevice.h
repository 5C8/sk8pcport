// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Xml::WriterOutputFile: the rw XML writer output that writes to a stdio file.

#ifndef UTIL_XML_XMLFILEDEVICE_H
#define UTIL_XML_XMLFILEDEVICE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/xml/writer.h"

#include <stdio.h>

namespace Sk8 {
namespace Xml {

/// rw::core::xml::Writer output that writes the generated XML text to a stdio file (mFile, NULL while closed).
class WriterOutputFile : public rw::core::xml::Writer::IOutput
{
    _iobuf *mFile;

public:
    WriterOutputFile(const char *filename);

    WriterOutputFile();

    virtual ~WriterOutputFile();

    virtual void Output(const char *string, unsigned int length);

    // 0x82BEDD48
    bool IsOpen()
    {
        return mFile != 0;
    }

    bool Open(const char *filename);

    void Close();
};

} // namespace Xml
} // namespace Sk8

#endif // UTIL_XML_XMLFILEDEVICE_H
