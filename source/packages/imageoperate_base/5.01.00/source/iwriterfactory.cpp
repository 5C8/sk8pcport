// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The out-of-line virtual destructor of IWriterFactory, the interface of the image writer factories (module ids, writer function tables).

#include "rw/graphics/imageoperate/iwriterfactory.h"

// 0x83448A40: only stores the IWriterFactory vtable (on its PDB line, 10).
rw::graphics::imageoperate::IWriterFactory::~IWriterFactory()
{
}
