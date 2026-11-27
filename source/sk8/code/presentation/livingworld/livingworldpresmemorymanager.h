// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::cLivingWorldPresMemoryManager: the fixed-size block pools of the living world presentation entities.

#ifndef PRESENTATION_LIVINGWORLD_LIVINGWORLDPRESMEMORYMANAGER_H
#define PRESENTATION_LIVINGWORLD_LIVINGWORLDPRESMEMORYMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "util/memstore.h"
#include "scaffold/core/memory/memcategories.h"
#include "generated/attribsys/classes/livingworld_entity_animation_debuginfo.h"
#include "generated/attribsys/classes/livingworld_models_hash.h"
#line 15

namespace Sk8 {

/// The block pools (MemStore) of the living world presentation: entities, matrices and SQT buffers of
/// the pedestrians, the full hand/face pedestrians and the vehicles, and the props.
class cLivingWorldPresMemoryManager
{
public:
    enum eLivingWorldPresMemStore
    {
        eLivingWorldPresMemStore_Pedestrians = 0,
        eLivingWorldPresMemStore_PedestrianMatrices = 1,
        eLivingWorldPresMemStore_PedestrianPostAdjustSQTs = 2,
        eLivingWorldPresMemStore_FullHandFacePedestrians = 3,
        eLivingWorldPresMemStore_FullHandFaceMatrices = 4,
        eLivingWorldPresMemStore_FullHandFaceSQTs = 5,
        eLivingWorldPresMemStore_Vehicles = 6,
        eLivingWorldPresMemStore_VehicleMatrices = 7,
        eLivingWorldPresMemStore_VehicleProcSQTs = 8,
        eLivingWorldPresMemStore_Props = 9,
        eLivingWorldPresMemStore_Count = 10,
    };

private:
    MemStore MemoryStores[10];

public:
    // 0x82E8CA78
    void Init(cLivingWorldPresMemoryManager::eLivingWorldPresMemStore mem, unsigned int maxMemberSize, unsigned int maxMemberCount, const char *debug_name)
    {
        MemoryStores[mem].Init(maxMemberSize, maxMemberCount, kMemCategory_LivingWorld, debug_name);
    }

    // 0x82E90898
    void DeInit()
    {
        for (unsigned int mem = 0; mem < eLivingWorldPresMemStore_Count; ++mem)
            MemoryStores[mem].DeInit();
    }

    // 0x82E8CAB0
    void DeInit(cLivingWorldPresMemoryManager::eLivingWorldPresMemStore mem)
    {
        MemoryStores[mem].DeInit();
    }

    void Reset(cLivingWorldPresMemoryManager::eLivingWorldPresMemStore);

    // 0x82E8CAD0
    char *RequestBlock(cLivingWorldPresMemoryManager::eLivingWorldPresMemStore mem)
    {
        return MemoryStores[mem].RequestBlock();
    }

    // 0x82E8CAF0
    void FreeBlock(cLivingWorldPresMemoryManager::eLivingWorldPresMemStore mem, void *block)
    {
        MemoryStores[mem].FreeBlock(block);
    }

    // 0x82E8CB18
    MemStore &GetMemStore(cLivingWorldPresMemoryManager::eLivingWorldPresMemStore mem)
    {
        return MemoryStores[mem];
    }
};

} // namespace Sk8

#endif // PRESENTATION_LIVINGWORLD_LIVINGWORLDPRESMEMORYMANAGER_H
