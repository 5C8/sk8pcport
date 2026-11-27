// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::graphics::imageoperate::DefaultReaderFactory: the built-in image reader modules.
///
/// Module ids are the template arguments of the reader functions: 1 TGA, 2 RAW, 3 DDS, 4 PPM,
/// 5 BMP, 9 PSD, 10 BIF; ids 6 to 8 have no reader.

#include "rw/graphics/imageoperate/defaultreaderfactory.h"
#include "rw/graphics/imageoperate/iabout.h"
#include "rw/graphics/imageoperate/psdmeta.h"
#include "rw/graphics/imageoperate/imagereader.h"

/// The reader function table of each module, indexed by module id - 1 (ids without a reader are empty).
static rw::graphics::imageoperate::ImageReaderVTable gReaderVTables[11] = {
    { rw::graphics::imageoperate::ReadOpen<1>, rw::graphics::imageoperate::ReadFrameCount<1>, rw::graphics::imageoperate::ReadMeta<1>, rw::graphics::imageoperate::Read<1>, rw::graphics::imageoperate::ReadClose<1>, rw::graphics::imageoperate::About<1>, rw::graphics::imageoperate::ReadMatch<1> },
    { rw::graphics::imageoperate::ReadOpen<2>, rw::graphics::imageoperate::ReadFrameCount<2>, rw::graphics::imageoperate::ReadMeta<2>, rw::graphics::imageoperate::Read<2>, rw::graphics::imageoperate::ReadClose<2>, rw::graphics::imageoperate::About<2>, rw::graphics::imageoperate::ReadMatch<2> },
    { rw::graphics::imageoperate::ReadOpen<3>, rw::graphics::imageoperate::ReadFrameCount<3>, rw::graphics::imageoperate::ReadMeta<3>, rw::graphics::imageoperate::Read<3>, rw::graphics::imageoperate::ReadClose<3>, rw::graphics::imageoperate::About<3>, rw::graphics::imageoperate::ReadMatch<3> },
    { rw::graphics::imageoperate::ReadOpen<4>, rw::graphics::imageoperate::ReadFrameCount<4>, rw::graphics::imageoperate::ReadMeta<4>, rw::graphics::imageoperate::Read<4>, rw::graphics::imageoperate::ReadClose<4>, rw::graphics::imageoperate::About<4>, rw::graphics::imageoperate::ReadMatch<4> },
    { rw::graphics::imageoperate::ReadOpen<5>, rw::graphics::imageoperate::ReadFrameCount<5>, rw::graphics::imageoperate::ReadMeta<5>, rw::graphics::imageoperate::Read<5>, rw::graphics::imageoperate::ReadClose<5>, rw::graphics::imageoperate::About<5>, rw::graphics::imageoperate::ReadMatch<5> },
    { NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    { rw::graphics::imageoperate::ReadOpen<9>, rw::graphics::imageoperate::ReadFrameCount<9>, rw::graphics::imageoperate::ReadMeta<9>, rw::graphics::imageoperate::Read<9>, rw::graphics::imageoperate::ReadClose<9>, rw::graphics::imageoperate::About<9>, rw::graphics::imageoperate::ReadMatch<9> },
    { rw::graphics::imageoperate::ReadOpen<10>, rw::graphics::imageoperate::ReadFrameCount<10>, rw::graphics::imageoperate::ReadMeta<10>, rw::graphics::imageoperate::Read<10>, rw::graphics::imageoperate::ReadClose<10>, rw::graphics::imageoperate::About<10>, rw::graphics::imageoperate::ReadMatch<10> },
    { NULL, NULL, NULL, NULL, NULL, NULL, NULL }
};

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Constructs the factory (sets the vtable only).
*/
// 0x8345C730
DefaultReaderFactory::DefaultReaderFactory()
{
}

/**
  \brief Returns the number of module ids (the ids run from 1 to 10, with gaps).
  \return 10.
*/
// 0x834475E8
int DefaultReaderFactory::GetNumModules() const
{
    return 10;
}

/**
  \brief Returns the module id at an index: the index itself.
  \param index  Module index.
  \return       The index, or 0 when it is out of range (above 10, or negative).
*/
// 0x834475F0
unsigned int DefaultReaderFactory::GetModuleIDAt(int index) const
{
    unsigned int id = 0;
    if ((unsigned int)index <= 10)
        id = index;
    return id;
}

/**
  \brief Returns the function that tests whether a file stream holds a module's format.
  \param id  Module id.
  \return    The module's match function, or NULL when the id has no reader.
*/
// 0x8345C798
int (*DefaultReaderFactory::GetModuleMatchFunction(unsigned int id))(rw::core::filesys::IFileStream *)
{
    // The cases are in the order of the binary's case blocks (the compiler lays them out in source order).
    switch (id)
    {
        case 1:
            return ReadMatch<1>;
        case 3:
            return ReadMatch<3>;
        case 5:
            return ReadMatch<5>;
        case 9:
            return ReadMatch<9>;
        case 4:
            return ReadMatch<4>;
        case 10:
            return ReadMatch<10>;
        case 2:
            return ReadMatch<2>;
        default:
            return NULL;
    }
}

/**
  \brief Returns the function that describes a module.
  \param id  Module id.
  \return    The module's About function, or NULL when the id has no reader.
*/
// 0x8345C840
const IAbout *(*DefaultReaderFactory::GetModuleAboutFunction(unsigned int id))()
{
    // The cases are in the order of the binary's case blocks (the compiler lays them out in source order).
    switch (id)
    {
        case 1:
            return About<1>;
        case 3:
            return About<3>;
        case 5:
            return About<5>;
        case 9:
            return About<9>;
        case 4:
            return About<4>;
        case 10:
            return About<10>;
        case 2:
            return About<2>;
        default:
            return NULL;
    }
}

/**
  \brief Returns a module's reader function table.
  \param id  Module id.
  \return    The table (all NULL for ids 6 to 8), or NULL when the id is not 1 to 10.
*/
// 0x83447608
ImageReaderVTable *DefaultReaderFactory::GetReaderVTable(unsigned int id)
{
    if (id >= 1 && id <= 10)
        return &gReaderVTables[id - 1];
    return NULL;
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
