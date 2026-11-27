// (c) Electronic Arts. All Rights Reserved.

/// \file
/// pegasus::tInstanceData: the instances placed in the world by the pegasus asset.

#ifndef PEGASUS_INSTANCEDATA_H
#define PEGASUS_INSTANCEDATA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "pegasus/pegasus.h"
#include "rw/core/objecttypes.h"
#include "rw/core/resource/resourcetarget.h"
#include "rw/math/vpu/matrix44affine.h"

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
struct tInstance;
struct tRModelData;

/// Pointer stored in the data file as an offset; it is fixed up to an address when the file is loaded.
union tInstancePtr
{
    tInstance *Pointer;
    unsigned int Offset;
};

/// Pegasus arena object (type 15400973): the instances of one type (m_TypeID) placed in the world, m_uiNumInstances entries
/// (m_Instances) and the string list (m_StringList, m_uiNumStrings strings) their names are in.
struct tInstanceData
{
    /// The sizes of a tInstanceData to allocate: the number of instances and of strings and the size of the string list.
    struct Parameters
    {
        unsigned int m_uiNumInstances;
        unsigned int m_uiNumStrings;
        unsigned int m_uiStringSize;

        Parameters();
    };

    unsigned int m_TypeID;
    unsigned int m_uiNumInstances;
    unsigned int m_uiNumStrings;
    tInstancePtr m_Instances;
    tStringPtr m_StringList;

    static rw::ResourceDescriptor GetResourceDescriptor();

    void Release();

    tInstanceData();

    static tInstanceData *Initialize(const rw::Resource &resource, const tInstanceData::Parameters &Params);

    static tInstanceData *Initialize(const rw::Resource &resource);

    static RwObjectType GetRwType();

    static unsigned int GetAlignment();

    static unsigned int GetAlignment(unsigned int numValues);

    static unsigned int GetSize(const tInstanceData::Parameters &Params);

    static unsigned int GetSize(unsigned int numValues);

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *base, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();
};

/// Pegasus world instance record: transform, bounding box, render and collision model data, guid and
/// local guid, attribute key, and name, description, component and category strings.
struct tInstance
{
    rw::math::vpu::Matrix44Affine m_TransformMatrix;
    tAABB m_BBox;
    tRModelData *m_pRModel;
    tCModelData *m_pCModel;
    unsigned __int64 m_uiGuid;
    unsigned __int64 m_uiGuidLocal;
    tAttribPair m_AttribKey;
    tStringPtr m_Name;
    tStringPtr m_Description;
    tStringPtr m_Component;
    tStringPtr m_Category;
};

} // namespace pegasus

#include "pegasus/depthmapcpudata.h"

#endif // PEGASUS_INSTANCEDATA_H
