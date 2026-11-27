// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The out-of-line virtual destructor of IReaderFactory, the interface of the image reader factories (module ids, reader function tables).

#include "rw/graphics/imageoperate/ireaderfactory.h"

// 0x83448A20: only stores the IReaderFactory vtable (on its PDB line, 10).
rw::graphics::imageoperate::IReaderFactory::~IReaderFactory()
{
}
