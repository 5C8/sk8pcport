// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cParticleTriggerManager: the pool the named Lion particle triggers are allocated from.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters and locals are reconstructions).

#include "particletriggermanager.h"
#include "lionblockalloc.h"

cParticleTriggerManager cParticleTriggerManager::mSingleton;

/**
  \brief Allocates the trigger pool.
  \param apAllocator    The allocator.
  \param aTriggerCount  Triggers the pool holds.
*/
// 0x831D43E8
void cParticleTriggerManager::AppInit(EA::Allocator::ITaggedAllocator *apAllocator, const unsigned int aTriggerCount)
{
    mAllocator.Init(apAllocator, sizeof(cParticleTrigger), aTriggerCount);
}

// 0x831D43F8
void cParticleTriggerManager::AppDeInit()
{
    mAllocator.DeInit();
}

// 0x831D4400
void cParticleTriggerManager::GameInit()
{
}

// 0x831D4408
void cParticleTriggerManager::GameDeInit()
{
}

/**
  \brief Takes a trigger from the pool and clears it.
  \param apName  The trigger's name (not kept).
  \return        The trigger, or NULL when the pool is exhausted.
*/
// 0x831D4410
cParticleTrigger *cParticleTriggerManager::RegisterTrigger(const char *apName)
{
    cParticleTrigger *pTrigger = static_cast<cParticleTrigger *>(mAllocator.Alloc());
    if (pTrigger != NULL)
    {
        pTrigger->Init();
    }
    return pTrigger;
}

// 0x831D4450
void cParticleTriggerManager::UnRegisterTrigger(cParticleTrigger *apTrigger)
{
    if (apTrigger != NULL)
    {
        mAllocator.DeAlloc(apTrigger);
    }
}

// 0x831D4460
int cParticleTriggerManager::GetTriggerLimit() const
{
    return mAllocator.GetItemCount();
}

// 0x831D4468
int cParticleTriggerManager::GetTriggerCount() const
{
    return mAllocator.GetAllocCount();
}
