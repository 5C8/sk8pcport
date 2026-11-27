// (c) Electronic Arts. All Rights Reserved.

/// \file
/// pegasus::tRMaterialData: the render materials of the pegasus asset.

#ifndef PEGASUS_RMATERIALDATA_H
#define PEGASUS_RMATERIALDATA_H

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

/// Render material: its channels (shader inputs bound to textures or streams) and flags.
struct tRMaterial
{
    /// Render material flags: CPU skinning.
    enum tFlags
    {
        kNone = 0,
        kCPUSkinning = 1,
    };

    /// Pointer stored in the data file as an offset; it is fixed up to an address when the file is loaded.
    union tRasterNamePtr
    {
        unsigned int Offset;
        void *Pointer;
    };

    /// One shader input of a render material and the stream or image channel that feeds it.
    struct tChannel
    {
        tStringPtr m_ShaderInput;
        tRMaterial::tRasterNamePtr m_StreamName;
        unsigned __int64 m_uiGuid;
        void *m_pStream;
        unsigned short m_uiFlags;
        unsigned short m_uiImageChannel;
    };

    unsigned int m_uiNumChannels;
    unsigned int m_uiFlags;
    tRMaterial::tChannel *m_pChannels;
};

/// Pegasus arena object (type 15400965): the render materials (m_pMaterials, m_uiNumMaterials) with their channels
/// (m_pChannels, m_uiNumChannels) and the string list (m_StringList) their names are in.
struct tRMaterialData
{
    /// The sizes of a tRMaterialData to allocate: the number of channels and of materials and the size of the string list.
    struct Parameters
    {
        unsigned int m_uiNumChannels;
        unsigned int m_uiNumMaterials;
        unsigned int m_uiStringSize;

        Parameters();
    };

    unsigned int m_uiNumMaterials;
    unsigned int m_uiNumChannels;
    tRMaterial *m_pMaterials;
    tRMaterial::tChannel *m_pChannels;
    tStringPtr m_StringList;

    static rw::ResourceDescriptor GetResourceDescriptor();

    void Release();

    tRMaterialData();

    static tRMaterialData *Initialize(const rw::Resource &resource, const tRMaterialData::Parameters &Params);

    static tRMaterialData *Initialize(const rw::Resource &resource);

    static RwObjectType GetRwType();

    static unsigned int GetAlignment(unsigned int numValues);

    static unsigned int GetSize(const tRMaterialData::Parameters &Params);

    static unsigned int GetSize(unsigned int numValues);

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *base, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();
};

} // namespace pegasus

#include "pegasus/rblendshapedata.h"

#endif // PEGASUS_RMATERIALDATA_H
