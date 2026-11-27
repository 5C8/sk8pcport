// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::PresUnlockableManager: presentation of the unlockables; records and restores the lock status
/// of the unlockable world locations.
#include "presunlockablemanager.h"

#include "dataman/dataprovider.h"
#include "sim/unlockable/simunlockablemanager.h"
#include "util/ptrutil.h"

namespace Sk8 {

/// Constructs the location presentation.
// 0x82DF2A50
#line 9
PresUnlockableManager::PresUnlockableManager()
{
}

// 0x82DF2AA0
#line 13
PresUnlockableManager::~PresUnlockableManager()
{
}

/// Initialises the location presentation.
// 0x82DF2AB8
#line 17
void PresUnlockableManager::Init()
{
    // Through the accessor's reference, so the call is virtual as in the binary.
    GetUnlockableLocationMan().Init();
}

/// Shuts the location presentation down.
// 0x82DF2AD0
#line 22
void PresUnlockableManager::DeInit()
{
    mUnlockableLocationMan.DeInit();
}

/// Flushes the location presentation.
// 0x82DF2AD8
#line 27
void PresUnlockableManager::Flush()
{
    mUnlockableLocationMan.Flush();
}

/**
  \brief Records the simulation's location lock status for the frame.
  \param provider  The data provider of the frame.
  \param obj_      The simulation's unlockable manager.
*/
// 0x82E023A0
#line 32
void PresUnlockableManager::DoSubmit(DataSystem::DataProvider *provider, const SimUnlockableManager *obj_) const
{
    XCORE_ASSERT(obj_);



    const eastl::bitset<16> lockStatus = obj_->GetUnlockableLocationMan().GetLocationsLockStatus();
    provider->SubmitValue(lockStatus);
}

/**
  \brief Restores a frame's location lock status; the world instances are relocked only when it changed.
  \param restoredata  The restored frame data.
  \param percent      Interpolation position within the frame (unused).
*/
// 0x82E02430
#line 42
void PresUnlockableManager::DoRestore(const DataSystem::IRestoreable::RestoreData &restoredata, float percent)
{
    const void *data = restoredata.mRestoreDataContainer[0].pdata;





    const eastl::bitset<16> &lockStatus = *PtrUtil::GetPtr<eastl::bitset<16> >(data, 1);
    if (lockStatus != mUnlockableLocationMan.GetLocationsLockStatus())
    {
        mUnlockableLocationMan.GetLocationsLockStatus() = lockStatus;
        mUnlockableLocationMan.UpdateEnviroInstanceLocks();
    }
}

} // namespace Sk8
