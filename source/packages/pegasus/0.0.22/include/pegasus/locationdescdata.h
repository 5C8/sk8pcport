// (c) Electronic Arts. All Rights Reserved.

/// \file
/// pegasus::tLocationDescData: the location descriptions of the pegasus asset.

#ifndef PEGASUS_LOCATIONDESCDATA_H
#define PEGASUS_LOCATIONDESCDATA_H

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

struct tLocationDesc;

/// Pointer stored in the data file as an offset; it is fixed up to an address when the file is loaded.
union tLocationDescPtr
{
    tLocationDesc *Pointer;
    unsigned int Offset;
};

/// Description of a sub-location: transform, bounds, name and description.
struct tSubLocationDesc
{
    rw::math::vpu::Matrix44Affine m_TransformMatrix;
    tAABB m_BBox;
    tStringPtr m_Name;
    tStringPtr m_Description;
    unsigned char m_PadBuffer[8];

    tSubLocationDesc();
};

/// Pointer stored in the data file as an offset; it is fixed up to an address when the file is loaded.
union tSubLocationDescPtr
{
    tSubLocationDesc *Pointer;
    unsigned int Offset;
};

/// A location of the pegasus RAIN data (128 bytes): its transform and bounding box, its sub-locations,
/// name, description and GUID.
struct tLocationDesc
{
    rw::math::vpu::Matrix44Affine m_TransformMatrix;
    tAABB m_BBox;
    unsigned int m_iNumSubLocations;
    tSubLocationDescPtr m_SubLocations;
    tStringPtr m_Name;
    tStringPtr m_Description;
    unsigned __int64 m_uiGuid;
    unsigned char m_PadBuffer[8];
};

/// Pegasus arena object (type 15400969): the location descriptions (m_LocationDescs) and sub-location descriptions
/// (m_SubLocationDescs) of the world and the string list (m_StringList) their names are in.
struct tLocationDescData
{
    /// The sizes of a tLocationDescData to allocate: the description counts and the size of the string list.
    struct Parameters
    {
        unsigned int m_uiNumLocationDescs;
        unsigned int m_uiNumSubLocationDescs;
        unsigned int m_uiNumStrings;
        unsigned int m_uiStringSize;

        Parameters();
    };

    unsigned int m_uiNumLocationDescs;
    unsigned int m_uiNumSubLocationDescs;
    unsigned int m_uiNumStrings;
    tLocationDescPtr m_LocationDescs;
    tSubLocationDescPtr m_SubLocationDescs;
    tStringPtr m_StringList;

    static rw::ResourceDescriptor GetResourceDescriptor();

    void Release();

    tLocationDescData();

    static tLocationDescData *Initialize(const rw::Resource &resource, const tLocationDescData::Parameters &Params);

    static tLocationDescData *Initialize(const rw::Resource &resource);

    static RwObjectType GetRwType();

    static unsigned int GetAlignment(unsigned int numValues);

    static unsigned int GetSize(const tLocationDescData::Parameters &Params);

    static unsigned int GetSize(unsigned int numValues);

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *base, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();
};

} // namespace pegasus

#include "pegasus/liondata.h"

#endif // PEGASUS_LOCATIONDESCDATA_H
