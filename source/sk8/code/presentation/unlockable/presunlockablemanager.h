// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::PresUnlockableManager: the presentation side of the unlockables (their world locations).
#ifndef PRESENTATION_UNLOCKABLE_PRESUNLOCKABLEMANAGER_H
#define PRESENTATION_UNLOCKABLE_PRESUNLOCKABLEMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "presunlockablelocationman.h"
#include "dataman/irestoreable.h"

namespace DataSystem {

class DataProvider;

} // namespace DataSystem

namespace Sk8 {

class SimUnlockableManager;
template <typename T>
class PresentationObj;

/// Presentation of the unlockables: owns the presentation of their world locations
/// (PresUnlockableLocationMan); its submitted data is 8 bytes.
class PresUnlockableManager
{
    friend class PresentationObj<PresUnlockableManager>;
    typedef SimUnlockableManager SourceObject;
    PresUnlockableLocationMan mUnlockableLocationMan;

    // 0x82E47BC0
    unsigned int GetMaxBufferSize() const
    {
        return 8;
    }

    void DoSubmit(DataSystem::DataProvider *provider, const SimUnlockableManager *obj_) const;

    void DoRestore(const DataSystem::IRestoreable::RestoreData &restoredata, float percent);

public:
    PresUnlockableManager();

    ~PresUnlockableManager();

    void Init();

    void DeInit();

    void Flush();

    const PresUnlockableLocationMan &GetUnlockableLocationMan() const;

    // 0x82DF0BC0
    PresUnlockableLocationMan &GetUnlockableLocationMan()
    {
        return mUnlockableLocationMan;
    }
};

} // namespace Sk8

#endif // PRESENTATION_UNLOCKABLE_PRESUNLOCKABLEMANAGER_H
