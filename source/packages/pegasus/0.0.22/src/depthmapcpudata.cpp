// (c) Electronic Arts. All Rights Reserved.

/// \file
/// pegasus::tDepthMapCPUData: construction, sizes and arena callbacks (pointer fixup) of the world shadow
/// height map.

#include "pegasus/depthmapcpudata.h"

#include "pegasus/pegasus.h"
#include "rw/core/arena/typereg.h"

namespace pegasus {

// 0x8375F3D0
#line 15
tDepthMapCPUData::tDepthMapCPUData()
{
}

// 0x8375F3D8
#line 21
void tDepthMapCPUData::Release()
{
}

/**
  \brief Returns the arena object type of tDepthMapCPUData.
*/
// 0x8375F3E0
#line 27
RwObjectType tDepthMapCPUData::GetRwType()
{
    return static_cast<RwObjectType>(RWOBJECTTYPE_DEPTHMAPDATA);
}

/**
  \brief Memory of an empty tDepthMapCPUData: its size rounded up to the alignment.
*/
// 0x837696D0
#line 33
rw::ResourceDescriptor tDepthMapCPUData::GetResourceDescriptor()
{
    return rw::ResourceDescriptor(ALIGNSIZE32(sizeof(tDepthMapCPUData), GetAlignment(0)), GetAlignment(0));
}

/**
  \brief Alignment of a tDepthMapCPUData.
*/
// 0x8375F3F0
#line 42
unsigned int tDepthMapCPUData::GetAlignment(unsigned int numValues)
{
    return 16;
}

/**
  \brief Size of a tDepthMapCPUData with its data: the structure, the row offsets and the run-length
         encoded bytes.
  \param Params  The number of row offsets and of RLE bytes.
*/
// 0x8375F3F8
#line 52
unsigned int tDepthMapCPUData::GetSize(const tDepthMapCPUData::Parameters &Params)
{
    return sizeof(tDepthMapCPUData) + Params.m_NumOffsets * sizeof(unsigned int) + Params.m_NumRLEData;
}

/**
  \brief Not supported without Parameters.
  \return NULL.
*/
// 0x8375F410
#line 59
tDepthMapCPUData *tDepthMapCPUData::Initialize(const rw::Resource &resource)
{
    return NULL;
}

/**
  \brief Constructs a tDepthMapCPUData in a resource with its row offsets, then the RLE data, behind it.
  \param resource  Memory of GetSize(Params) bytes.
  \param Params    The number of row offsets and of RLE bytes.
  \return          The tDepthMapCPUData.
*/
// 0x83765960
#line 64
tDepthMapCPUData *tDepthMapCPUData::Initialize(const rw::Resource &resource, const tDepthMapCPUData::Parameters &Params)
{
    tDepthMapCPUData *pDepthMapCPUData = new (resource.GetMemoryResource()) tDepthMapCPUData;
    pDepthMapCPUData->m_NumOffsets = Params.m_NumOffsets;
    pDepthMapCPUData->m_NumRLEData = Params.m_NumRLEData;
    pDepthMapCPUData->m_pOffsetData = reinterpret_cast<unsigned int *>(pDepthMapCPUData + 1);
    pDepthMapCPUData->m_pRLEData = reinterpret_cast<unsigned char *>(pDepthMapCPUData->m_pOffsetData + Params.m_NumOffsets);
    return pDepthMapCPUData;
}

/**
  \brief Turns the data pointers of a height map into offsets from it, for saving.
  \param ptr     The tDepthMapCPUData.
  \param offset  Unfix context (not used).
  \return        offset.
*/
// 0x83765990
#line 77
rw::core::arena::SizeAndAlignment *tDepthMapCPUData::Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset)
{
    tDepthMapCPUData *pDepthMapCPUData = static_cast<tDepthMapCPUData *>(ptr);

    Addr2Offset(ptr, pDepthMapCPUData->m_pOffsetData);
    Addr2Offset(ptr, pDepthMapCPUData->m_pRLEData);
    return offset;
}

/**
  \brief Turns the offsets of an unfixed height map back into pointers (as Fixup).
*/
// 0x83769708
#line 116
void tDepthMapCPUData::Refix(void *ptr, void *base, rw::core::arena::ArenaIterator *iterator)
{
    Fixup(ptr, iterator);
}

/**
  \brief Turns the data offsets of a loaded height map into pointers.
  \param ptr       The tDepthMapCPUData.
  \param iterator  Arena iterator (not used).
  \return          1 (success).
*/
// 0x837659B8
#line 123
unsigned int tDepthMapCPUData::Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator)
{
    tDepthMapCPUData *pDepthMapCPUData = static_cast<tDepthMapCPUData *>(ptr);

    Offset2Addr(ptr, pDepthMapCPUData->m_pOffsetData);
    Offset2Addr(ptr, pDepthMapCPUData->m_pRLEData);
    return 1;
}

/**
  \brief Registers the callback that fixes up tDepthMapCPUData objects when an arena is read (no destructor).
*/
// 0x837659F8
#line 171
void tDepthMapCPUData::RegisterArenaReadCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(GetRwType());
    typeReg->fixupCB = Fixup;
    typeReg->destructCB = NULL;
}

/**
  \brief Registers the callbacks that unfix and refix tDepthMapCPUData objects when an arena is written.
*/
// 0x83769748
#line 180
void tDepthMapCPUData::RegisterArenaWriteCallbacks()
{
    rw::core::arena::ArenaTypeReg *typeReg = rw::core::arena::ArenaTypeRegGetType(GetRwType());
    typeReg->unfixCB = Unfix;
    typeReg->refixCB = Refix;
}

} // namespace pegasus
