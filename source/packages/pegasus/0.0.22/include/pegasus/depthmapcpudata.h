// (c) Electronic Arts. All Rights Reserved.

/// \file
/// pegasus::tDepthMapCPUData: the world height maps the shadow manager reads on the CPU.

#ifndef PEGASUS_DEPTHMAPCPUDATA_H
#define PEGASUS_DEPTHMAPCPUDATA_H

#if defined _MSC_VER
    #pragma once
#endif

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

/// Pegasus arena object (type 15400983): a height map of the world for the shadow manager (cWorldShadowMan keeps a list of
/// them), read on the CPU: it covers m_MinX..m_MaxX by m_MinY..m_MaxY, with one run-length encoded row of 16 bit samples per Y
/// (m_pOffsetData holds each row's offset into m_pRLEData) that scale between the heights m_MinH and m_MaxH.
struct tDepthMapCPUData
{
    /// The sizes of a tDepthMapCPUData to allocate: the number of row offsets and of run-length encoded bytes.
    struct Parameters
    {
        unsigned int m_NumOffsets;
        unsigned int m_NumRLEData;

        Parameters();
    };

    float m_MinH;
    float m_MaxH;
    float m_MinX;
    float m_MaxX;
    float m_MinY;
    float m_MaxY;
    float m_Width;
    float m_Height;
    unsigned int m_NumOffsets;
    unsigned int *m_pOffsetData;
    unsigned int m_NumRLEData;
    unsigned char *m_pRLEData;

    static rw::ResourceDescriptor GetResourceDescriptor();

    void Release();

    tDepthMapCPUData();

    static tDepthMapCPUData *Initialize(const rw::Resource &resource, const tDepthMapCPUData::Parameters &Params);

    static tDepthMapCPUData *Initialize(const rw::Resource &resource);

    static RwObjectType GetRwType();

    static unsigned int GetAlignment(unsigned int numValues);

    static unsigned int GetSize(const tDepthMapCPUData::Parameters &Params);

    static unsigned int GetSize(unsigned int);

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *base, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();
};

} // namespace pegasus

#include "pegasus/collisiongrouptypes.h"

#endif // PEGASUS_DEPTHMAPCPUDATA_H
