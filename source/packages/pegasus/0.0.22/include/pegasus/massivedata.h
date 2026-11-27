// (c) Electronic Arts. All Rights Reserved.

/// \file
/// pegasus::tMassiveData: the Massive (in-game advertising) placement quads of a pegasus arena.

#ifndef PEGASUS_MASSIVEDATA_H
#define PEGASUS_MASSIVEDATA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/objecttypes.h"
#include "rw/core/resource/resourcetarget.h"
#include "rw/math/vpu/vector4.h"

namespace rw {
namespace core {
namespace arena {

class ArenaIterator;
struct SizeAndAlignment;

} // namespace arena
} // namespace core
} // namespace rw

namespace pegasus {

/// Pegasus arena object: the Massive ad placements of the world, an array of m_iNumEntities entities (offset pointer
/// fixed up on load).
struct tMassiveData
{
    /// Construction parameters: the number of entities.
    struct Parameters
    {
        unsigned int m_iNumEntities;

        Parameters();
    };

    /// One ad placement: its quad (4 corners), centre and normal, the Massive object GUID and how the ad may be rotated
    /// (tRotationType).
    struct tEntity
    {
        /// How the ad shown on the entity may be rotated.
        enum tRotationType
        {
            Rotation_Undefined = -1,
            Rotation_None = 0,
            Rotation_Any = 1,
            Rotation_LineOfSight = 2,
        };

        enum
        {
            eNumCoords = 4,
        };

        rw::math::vpu::Vector4 m_Coords[4];
        rw::math::vpu::Vector4 m_Centroid;
        rw::math::vpu::Vector4 m_Normal;
        unsigned __int64 m_uiGuid;
        unsigned int m_uiRotationType;
        unsigned int m_Pad[1];

        // 0x83762598
        static unsigned int GetSize()
        {
            return sizeof(tEntity);
        }

        // 0x8375E680
        static unsigned int GetAlignment()
        {
            return 16;
        }

        tEntity();
    };

private:
    int m_iNumEntities;
    tMassiveData::tEntity *m_pEntities;

public:
    static rw::ResourceDescriptor GetResourceDescriptor();

    void Release();

    tMassiveData();

    static tMassiveData *Initialize(const rw::Resource &resource, const tMassiveData::Parameters &Params);

    static tMassiveData *Initialize(const rw::Resource &);

    static RwObjectType GetRwType();

    // 0x8375E688
    static unsigned int GetAlignment()
    {
        return 16;
    }

    static unsigned int GetAlignment(unsigned int numValues);

    static unsigned int GetSize(const tMassiveData::Parameters &Params);

    static unsigned int GetSize(unsigned int noneed);

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *formal, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();

    // 0x82CBD040
    const int GetNumEntities() const
    {
        return m_iNumEntities;
    }

    tMassiveData::tEntity *GetEntity(const int iNum) const;
};

} // namespace pegasus

#endif // PEGASUS_MASSIVEDATA_H
