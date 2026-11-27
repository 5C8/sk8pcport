// (c) Electronic Arts. All Rights Reserved.

/// \file
/// pegasus::tCMaterialData: the material tables of the collision data of the pegasus asset.

#ifndef PEGASUS_CMATERIALDATA_H
#define PEGASUS_CMATERIALDATA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "pegasus/pegasus.h"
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

struct tAudioMaterial;
struct tCMaterial;
struct tPhysicsMaterial;

/// Pegasus arena object (type 15400966) with the material tables of the collision data: the audio materials, the physics
/// materials and the collision materials (tCMaterial), each as a count and an array, and the string list their names are in.
struct tCMaterialData
{
    /// The sizes of a tCMaterialData to allocate: the material counts and the size of the string list.
    struct Parameters
    {
        unsigned int m_uiNumAudioMaterials;
        unsigned int m_uiNumPhysicsMaterials;
        unsigned int m_uiNumCMaterials;
        unsigned int m_uiStringSize;

        Parameters();
    };

    unsigned int m_uiNumAudioMaterials;
    unsigned int m_uiNumPhysicsMaterials;
    unsigned int m_uiNumCMaterials;
    tAudioMaterial *m_pAudioMaterials;
    tPhysicsMaterial *m_pPhysicsMaterials;
    tCMaterial *m_pCMaterials;
    unsigned char *m_pStringList;

    static rw::ResourceDescriptor GetResourceDescriptor();

    void Release();

    tCMaterialData();

    static tCMaterialData *Initialize(const rw::Resource &resource, const tCMaterialData::Parameters &Params);

    static tCMaterialData *Initialize(const rw::Resource &resource);

    static RwObjectType GetRwType();

    static unsigned int GetAlignment(unsigned int numValues);

    static unsigned int GetSize(const tCMaterialData::Parameters &Params);

    static unsigned int GetSize(unsigned int numValues);

    static rw::core::arena::SizeAndAlignment *Unfix(void *ptr, rw::core::arena::SizeAndAlignment *offset);

    static void Refix(void *ptr, void *base, rw::core::arena::ArenaIterator *iterator);

    static unsigned int Fixup(void *ptr, rw::core::arena::ArenaIterator *iterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();
};

/// Audio part of a material: the surface its sounds are chosen by, and the name.
struct tAudioMaterial
{
    /// Surface types of the audio materials (asphalt, sidewalk, marble, concrete, tiles, ...).
    enum eSurface
    {
        eSurface_Undefined = -1,
        eSurface_NewAsphalt = 0,
        eSurface_OldAsphalt = 1,
        eSurface_SideWalk = 2,
        eSurface_Marble = 3,
        eSurface_Concrete_Park = 4,
        eSurface_Concrete_Pavers = 5,
        eSurface_Large_Tiles_Exterior = 6,
        eSurface_Brick = 7,
        eSurface_CobbleStone = 8,
        eSurface_Tile = 9,
        eSurface_Wood_Contest_Ramp = 10,
        eSurface_Wood_Plywood_DIY_Ramp = 11,
        eSurface_Dirt = 12,
        eSurface_Metal = 13,
        eSurface_Grass = 14,
        eSurface_Glass = 15,
        eSurface_Wood_Board_Walk = 16,
        eSurface_Materal_Grate = 17,
        eSurface_Deep_Snow = 18,
        eSurface_Packed_Snow = 19,
        eSurface_Ice = 20,
        eSurface_Count = 21,
    };

    tAudioMaterial::eSurface m_eSurface;
    tStringPtr m_Name;
};

/// Collision material: its audio and physics materials and its name.
struct tCMaterial
{
    tAudioMaterial *m_pAudioMaterial;
    tPhysicsMaterial *m_pPhysicsMaterial;
    tStringPtr m_Name;
};

/// Physics part of a material (placeholder in this version) and its name.
struct tPhysicsMaterial
{
    int m_iDummyForNow;
    tStringPtr m_Name;
};

} // namespace pegasus

#include "pegasus/assetsinterface.h"

#endif // PEGASUS_CMATERIALDATA_H
