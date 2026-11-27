// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::graphics::imageoperate::DefaultWriterFactory: the built-in image writer modules.
///
/// Module ids are the template arguments of the writer functions: 1 TGA, 2 RAW, 3 DDS, 4 PPM,
/// 5 BMP, 9 PSD, 10 BIF; ids 6 to 8 have no writer.

#include "rw/graphics/imageoperate/defaultwriterfactory.h"
#include "rw/graphics/imageoperate/iabout.h"
#include "rw/graphics/imageoperate/psdmeta.h"
#include "rw/graphics/imageoperate/imagereader.h"
#include "rw/graphics/imageoperate/imagewriter.h"

/// The writer function table of each module, indexed by module id - 1 (ids without a writer are empty).
static rw::graphics::imageoperate::ImageWriterVTable gWriterVTables[11] = {
    { rw::graphics::imageoperate::WriteOpen<1>, rw::graphics::imageoperate::Write<1>, rw::graphics::imageoperate::WriteClose<1>, rw::graphics::imageoperate::About<1> },
    { rw::graphics::imageoperate::WriteOpen<2>, rw::graphics::imageoperate::Write<2>, rw::graphics::imageoperate::WriteClose<2>, rw::graphics::imageoperate::About<2> },
    { rw::graphics::imageoperate::WriteOpen<3>, rw::graphics::imageoperate::Write<3>, rw::graphics::imageoperate::WriteClose<3>, rw::graphics::imageoperate::About<3> },
    { rw::graphics::imageoperate::WriteOpen<4>, rw::graphics::imageoperate::Write<4>, rw::graphics::imageoperate::WriteClose<4>, rw::graphics::imageoperate::About<4> },
    { rw::graphics::imageoperate::WriteOpen<5>, rw::graphics::imageoperate::Write<5>, rw::graphics::imageoperate::WriteClose<5>, rw::graphics::imageoperate::About<5> },
    { NULL, NULL, NULL, NULL },
    { NULL, NULL, NULL, NULL },
    { NULL, NULL, NULL, NULL },
    { rw::graphics::imageoperate::WriteOpen<9>, rw::graphics::imageoperate::Write<9>, rw::graphics::imageoperate::WriteClose<9>, rw::graphics::imageoperate::About<9> },
    { rw::graphics::imageoperate::WriteOpen<10>, rw::graphics::imageoperate::Write<10>, rw::graphics::imageoperate::WriteClose<10>, rw::graphics::imageoperate::About<10> },
    { NULL, NULL, NULL, NULL }
};

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Constructs the factory (sets the vtable only).
*/
// 0x8345C8E8
DefaultWriterFactory::DefaultWriterFactory()
{
}

/**
  \brief Returns the number of module ids (the ids run from 1 to 10, with gaps).
  \return 10.
*/
// 0x83447648
int DefaultWriterFactory::GetNumModules() const
{
    return 10;
}

/**
  \brief Returns the module id at an index: the index itself (unlike the reader factory, not range checked).
  \param index  Module index.
  \return       The index.
*/
// 0x83447650
unsigned int DefaultWriterFactory::GetModuleIDAt(int index) const
{
    return index;
}

/**
  \brief Returns the function that describes a module.
  \param id  Module id.
  \return    The module's About function, or NULL when the id has no writer.
*/
// 0x8345C950
const IAbout *(*DefaultWriterFactory::GetModuleAboutFunction(unsigned int id))()
{
    // The cases are in the order of the binary's case blocks (the compiler lays them out in source order).
    switch (id)
    {
        case 2:
            return About<2>;
        case 3:
            return About<3>;
        case 5:
            return About<5>;
        case 4:
            return About<4>;
        case 10:
            return About<10>;
        case 9:
            return About<9>;
        case 1:
            return About<1>;
        default:
            return NULL;
    }
}

/**
  \brief Returns a module's writer function table.
  \param id  Module id.
  \return    The table (all NULL for ids 6 to 8), or NULL when the id is not 1 to 10.
*/
// 0x83447658
ImageWriterVTable *DefaultWriterFactory::GetWriterVTable(unsigned int id)
{
    if (id >= 1 && id <= 10)
        return &gWriterVTables[id - 1];
    return NULL;
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
