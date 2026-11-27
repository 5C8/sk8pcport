// (c) Electronic Arts. All Rights Reserved.

/// \file
/// pegasus::tRollerDescData: the roller descriptions of the pegasus asset.

#ifndef PEGASUS_ROLLERDESCDATA_H
#define PEGASUS_ROLLERDESCDATA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "pegasus/raindata.h"
#include "rw/core/objecttypes.h"
#include "rw/core/resource/resourcetarget.h"

namespace rw {
namespace core {
namespace arena {

class ArenaIterator;
struct SizeAndAlignment;

} // namespace arena
} // namespace core
} // namespace rw

namespace pegasus {

struct tCModelData;
struct tRModelData;

/// Description of a roller: transform, bounds, name and description.
struct tRollerDesc
{
    rw::math::vpu::Matrix44 m_TransformMatrix;
    tAABB m_BBox;
    tRModelData *m_pRModel;
    tCModelData *m_pCModel;
    tStringPtr m_Name;
    tStringPtr m_Description;

    tRollerDesc();
};

/// Pointer stored in the data file as an offset; it is fixed up to an address when the file is loaded.
union tRollerDescPtr
{
    tRollerDesc *Pointer;
    unsigned int Offset;
};

/// Pegasus arena object (type 15400967): the roller descriptions (m_RollerDescs) of the world and the string list
/// (m_StringList) their names are in.
struct tRollerDescData
{
    struct Parameters
    {
        unsigned int m_uiNumRollerDescs;
        unsigned int m_uiNumStrings;
        unsigned int m_uiStringSize;

        Parameters();
    };

    unsigned int m_uiNumRollerDescs;
    unsigned int m_uiNumStrings;
    tRollerDescPtr m_RollerDescs;
    tStringPtr m_StringList;

    static rw::ResourceDescriptor GetResourceDescriptor();

    void Release();

    tRollerDescData();

    static tRollerDescData *Initialize(const rw::Resource &resource, const tRollerDescData::Parameters &Params);

    static tRollerDescData *Initialize(const rw::Resource &resource);

    static RwObjectType GetRwType();

    static unsigned int GetAlignment(unsigned int numValues);

    static unsigned int GetSize(const tRollerDescData::Parameters &Params);

    static unsigned int GetSize(unsigned int numValues);

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *base, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();
};

} // namespace pegasus

#include "pegasus/rmaterialdata.h"

#endif // PEGASUS_ROLLERDESCDATA_H
