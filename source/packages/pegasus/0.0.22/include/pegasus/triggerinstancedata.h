// (c) Electronic Arts. All Rights Reserved.

/// \file
/// pegasus::tTriggerInstanceData: the trigger instances of the pegasus asset.

#ifndef PEGASUS_TRIGGERINSTANCEDATA_H
#define PEGASUS_TRIGGERINSTANCEDATA_H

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

/// Kinds of trigger instance placed in the world: challenge, stairs or camera.
enum eTriggerInstanceType
{
    eTriggerInstanceType_Challenge = 0,
    eTriggerInstanceType_Stairs = 1,
    eTriggerInstanceType_Camera = 2,
};

/// A trigger placed in the world (challenge, stairs or camera): transform, bounds, attribute key, trigger data and name.
struct tTriggerInstance
{
    rw::math::vpu::Matrix44Affine m_TransformMatrix;
    tAABB m_BBox;
    rw::math::vpu::Vector3 m_BasePlaneNormal;
    rw::math::vpu::Vector3 m_BasePlaneLeadingEdge[2];
    rw::math::vpu::Vector3 m_BasePlaneTrailingEdge[2];
    unsigned __int64 m_uiGuid;
    unsigned __int64 m_uiGuidLocal;
    tAttribPair m_AttribKey;
    unsigned __int64 m_TriggerData;
    unsigned int m_TriggerType;
    tCModelData *m_pCModel;
    tStringPtr m_Name;
    unsigned char m_PadBuffer[12];

    tTriggerInstance();
};

/// Pointer stored in the data file as an offset; it is fixed up to an address when the file is loaded.
union tTriggerInstancePtr
{
    tTriggerInstance *Pointer;
    unsigned int Offset;
};

/// Pegasus arena object (type 15400985): the trigger instances (m_Instances) of one trigger type (m_TypeID) and the string
/// list (m_StringList) their names are in.
struct tTriggerInstanceData
{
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
    tTriggerInstancePtr m_Instances;
    tStringPtr m_StringList;

    static rw::ResourceDescriptor GetResourceDescriptor();

    void Release();

    tTriggerInstanceData();

    static tTriggerInstanceData *Initialize(const rw::Resource &resource, const tTriggerInstanceData::Parameters &Params);

    static tTriggerInstanceData *Initialize(const rw::Resource &resource);

    static RwObjectType GetRwType();

    static unsigned int GetAlignment();

    static unsigned int GetAlignment(unsigned int numValues);

    static unsigned int GetSize(const tTriggerInstanceData::Parameters &Params);

    static unsigned int GetSize(unsigned int numValues);

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *base, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();
};

} // namespace pegasus

#include "pegasus/splinedata.h"

#endif // PEGASUS_TRIGGERINSTANCEDATA_H
