// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Pegasus (the game's arena data formats) common helpers: the bounding box type, size and pointer
/// alignment, conversion of the pointers in loaded data between offsets and addresses, and the
/// endian swaps of the common types.

#ifndef PEGASUS_PEGASUS_H
#define PEGASUS_PEGASUS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/base/endianswap.h"
#include "rw/core/debug/debug.h"
#include "rw/core/objecttypes.h"
#include "rw/math/vpu/vector4.h"

namespace pegasus {

struct tAttribPair;

/// An axis-aligned bounding box: its minimum and maximum corners.
struct tAABB
{
    rw::math::vpu::Vector4 m_Min;
    rw::math::vpu::Vector4 m_Max;

    // Nothing to swap: the data is big-endian, as the Xbox 360.
    void EndianSwap()
    {
    }
};

/// Arena object types of the pegasus objects: component 0xEB, objects 0x00-0x1A (0x02 unused) and sub-references
/// 0x64-0x6B. No PDB enum survives; the names are those of TypeToString's table ("PEGASUS::RWOBJECTTYPE_...").
enum
{
    RWOBJECTTYPE_RENDERMESHDATA = 0x00EB0000,
    RWOBJECTTYPE_RENDERMODELDATA = 0x00EB0001,
    RWOBJECTTYPE_SIMPLETRIMESHDATA = 0x00EB0003,
    RWOBJECTTYPE_SPLINEDATA = 0x00EB0004,
    RWOBJECTTYPE_RENDERMATERIALDATA = 0x00EB0005,
    RWOBJECTTYPE_COLLISIONMATERIALDATA = 0x00EB0006,
    RWOBJECTTYPE_ROLLERDESCDATA = 0x00EB0007,
    RWOBJECTTYPE_VERSIONDATA = 0x00EB0008,
    RWOBJECTTYPE_LOCATIONDESCDATA = 0x00EB0009,
    RWOBJECTTYPE_COLLISIONMODELDATA = 0x00EB000A,
    RWOBJECTTYPE_TABLEOFCONTENTS = 0x00EB000B,
    RWOBJECTTYPE_COLLISIONBEZIERDATA = 0x00EB000C,
    RWOBJECTTYPE_INSTANCEDATA = 0x00EB000D,
    RWOBJECTTYPE_RENDERBLENDSHAPEDATA = 0x00EB000E,
    RWOBJECTTYPE_WORLDPAINTERLAYERDATA = 0x00EB000F,
    RWOBJECTTYPE_WORLDPAINTERQUADTREEDATA = 0x00EB0010,
    RWOBJECTTYPE_WORLDPAINTERDICTIONARYDATA = 0x00EB0011,
    RWOBJECTTYPE_NAVMESHDATA = 0x00EB0012,
    RWOBJECTTYPE_RAINDATA = 0x00EB0013,
    RWOBJECTTYPE_AIPATHDATA = 0x00EB0014,
    RWOBJECTTYPE_STATSDATA = 0x00EB0015,
    RWOBJECTTYPE_MASSIVEDATA = 0x00EB0016,
    RWOBJECTTYPE_DEPTHMAPDATA = 0x00EB0017,
    RWOBJECTTYPE_LIONDATA = 0x00EB0018,
    RWOBJECTTYPE_TRIGGERINSTANCEDATA = 0x00EB0019,
    RWOBJECTTYPE_WAYPOINTDATA = 0x00EB001A,
    RWOBJECTTYPE_SPLINESUBREF = 0x00EB0064,
    RWOBJECTTYPE_ROLLERDESCSUBREF = 0x00EB0065,
    RWOBJECTTYPE_RENDERMATERIALSUBREF = 0x00EB0066,
    RWOBJECTTYPE_COLLISIONMATERIALSUBREF = 0x00EB0067,
    RWOBJECTTYPE_LOCATIONDESCSUBREF = 0x00EB0068,
    RWOBJECTTYPE_INSTANCESUBREF = 0x00EB0069,
    RWOBJECTTYPE_WAYPOINTSUBREF = 0x00EB006A,
    RWOBJECTTYPE_TRIGGERINSTANCESUBREF = 0x00EB006B,
};

const char *TypeToString(const unsigned int iType);

void RegisterArenaTypes();

/**
  \brief Rounds size up to a multiple of align (a power of two).
*/
// 0x8375E650
inline unsigned int ALIGNSIZE32(unsigned int size, unsigned int align)
{
    return (size + align - 1) & ~(align - 1);
}

/**
  \brief Rounds pSrc up to a multiple of align (a power of two).
  \return The aligned address as a T pointer.
*/
// 0x83760640: ALIGNPTR<tLocationDesc>
template <typename T>
inline T *ALIGNPTR(void *pSrc, unsigned int align)
{
    return (T *)(((unsigned int)pSrc + align - 1) & ~(align - 1));
}

/**
  \brief Turns the pointer pAddr into its offset from pBase (data about to be saved).
*/
// 0x837601A0: Addr2Offset<tAudioMaterial>
template <typename T>
inline void Addr2Offset(void *pBase, T *&pAddr)
{
    pAddr = (T *)((unsigned int)pAddr - (unsigned int)pBase);
}

/**
  \brief Turns the offset pAddr from pBase back into a pointer (data just loaded); the offset may
         not be 0.
*/
// 0x83760200: Offset2Addr<tAudioMaterial>
// (Placed on the original lines: the assert passes __LINE__.)
#line 46
template <typename T>
inline void Offset2Addr(void *pBase, T *&pAddr)
{
    rwASSERT(NULL != pAddr);
    pAddr = (T *)((unsigned int)pAddr + (unsigned int)pBase);
}

/**
  \brief Addr2Offset for a pointer that may be NULL (it stays NULL).
*/
// 0x83766150: UnfixAddress<tRAINRoad>
template <typename T>
inline void UnfixAddress(T *&pAddress, void *pBase)
{
    if (pAddress != NULL)
        Addr2Offset(pBase, pAddress);
}

/**
  \brief Offset2Addr for an offset that may be 0 (NULL stays NULL).
*/
// 0x83766198: FixupAddress<tRAINSuperRoad>
template <typename T>
inline void FixupAddress(T *&pAddress, void *pBase)
{
    if (pAddress != NULL)
        Offset2Addr(pBase, pAddress);
}

} // namespace pegasus

namespace rw {

// The endian swaps of the common types: nothing to do on the big-endian Xbox 360.

// 0x83762590
inline void EndianSwap(pegasus::tAABB &BBox)
{
}

// 0x8375E668
inline void EndianSwap(pegasus::tAttribPair &Pair)
{
}

// 0x8375E670
inline void EndianSwap(RwObjectType &type)
{
}

} // namespace rw

namespace pegasus {

/// Class key and instance key that name an attribute collection.
struct tAttribPair
{
    static const unsigned __int64 kInvalidKey;
    unsigned __int64 m_ClassKey;
    unsigned __int64 m_InstanceKey;

    void EndianSwap();
};

/// String reference stored in the data file as an offset; it is fixed up to an address on load.
union tStringPtr
{
    unsigned int Offset;
    unsigned char *Pointer;
};

/// Pairs a type id with its name.
struct tTypeToString
{
    unsigned int m_iType;
    const char *m_pszString;
};

} // namespace pegasus

#endif // PEGASUS_PEGASUS_H
