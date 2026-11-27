// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::AreaLock: a living world prop with its own prop collision, held in the living world collision store.
#include "arealock.h"

#include "livingworld/collision/lwpropcollision.h"
#include "livingworld/entity/pedestrian/anim/pedestriananimdata.h"
#include "livingworld/livingworldmanager.h"
#include "sim/sim.h"
#include "util/memstore.h"

namespace Sk8 {

/**
  \brief Constructs the area lock and its prop collision (none when the collision store is full).
  \param entityKey  The prop's livingworld_entities collection key.
  \param modelKey   The living entity's model key.
*/
// 0x82B53468
AreaLock::AreaLock(unsigned __int64 entityKey, unsigned __int64 modelKey)
    : Prop(entityKey, modelKey)
    , IAreaLock(this)
{
    LivingWorld::Memory &memory = TheSimulation::Get().GetLivingWorldManager().GetLWMemory();
    mpLivingWorldCollision = new (memory.RequestBlock(LivingWorld::Memory::eMemStore_CollisionObjectData)) LivingWorld::cLWPropCollision();
}

/**
  \brief Destroys the prop collision and gives its block back to the collision store.
*/
// 0x82B52028
AreaLock::~AreaLock()
{
    // No NULL check: an area lock whose collision store was full crashes here (binary bug, kept).
    LivingWorld::cLivingWorldCollision *pCollision = mpLivingWorldCollision;
    pCollision->~cLivingWorldCollision();
    TheSimulation::Get().GetLivingWorldManager().GetLWMemory().FreeBlock(LivingWorld::Memory::eMemStore_CollisionObjectData, pCollision);
}

/**
  \brief Constructs an AreaLock in pBlock (the living world entity factory's callback).
  \param pBlock     The memory for the prop, or NULL.
  \param entityKey  The prop's entity key.
  \param modelKey   The prop's model key.
  \param info       Not used.
  \return           The prop, or NULL without memory.
*/
// 0x82B53620
ILivingEntity *AreaLock::Create(char *pBlock, unsigned __int64 entityKey, unsigned __int64 modelKey, const tPedestrianAnimConstructInfo *info)
{
    return new (pBlock) AreaLock(entityKey, modelKey);
}

/**
  \brief Creates the prop collision in a block of the collision store.
*/
// 0x82B35EC0
void AreaLock::CreateLivingWorldCollision()
{
    LivingWorld::Memory &memory = TheSimulation::Get().GetLivingWorldManager().GetLWMemory();
    LivingWorld::cLivingWorldCollision *pCollision = new (memory.RequestBlock(LivingWorld::Memory::eMemStore_CollisionObjectData)) LivingWorld::cLWPropCollision();
#line 38
    XCORE_ASSERT(pCollision != 0);
    mpLivingWorldCollision = pCollision;
}

/**
  \brief Passes a simulation rate change on to the prop collision.
  \param fromType  The old rate.
  \param toType    The new rate.
  \return          Always true.
*/
// 0x82B246A0
bool AreaLock::OnLOSimFrameRateSwitch(LivingWorld::eLOSimType fromType, LivingWorld::eLOSimType toType)
{
    if (mpLivingWorldCollision != NULL)
    {
        mpLivingWorldCollision->OnLOSimFrameRateSwitch(fromType, toType, GetPhysicsIsland(), this);
    }

    return true;
}

} // namespace Sk8
