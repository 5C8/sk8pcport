// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::XmlParser: loads an XML file whole and runs the rw XML parser over it.

#include "sk8xmlparser.h"

#include "rw/core/xml/parser.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/fileloader.h"
#include "xcore/impl/memory.h"

namespace Sk8 {

/**
  \brief Loads filename through the FileLoader and parses it, with this parser as the callback that
         receives the elements; the loaded buffer is freed afterwards.
  \param filename  The XML file.
  \return          false when the file could not be loaded, else true.
*/
// 0x830BB240
bool XmlParser::Parse(const char *filename)
{
    rw::core::xml::Parser parser(this);
    xcore::FileLoader &fileLoader = SingletonHolder<xcore::FileLoader,DynamicMemorySingletonTypeTraits<xcore::FileLoader> >::Get();
    char *data = (char *)fileLoader.SyncLoad(filename, NULL, 0, 16, NULL);

    if (data != NULL)
    {
        parser.Parse(data);
        delete data;
        return true;
    }
    return false;
}

} // namespace Sk8
