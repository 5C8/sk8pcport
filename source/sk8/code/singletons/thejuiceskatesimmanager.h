// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Juice skate Sim manager singleton: TheJuiceSkateSimManager, the SingletonHolder of
/// Juice::SkateSimManager::JuiceSkateSimManager in dynamic memory.
///
/// Recreated from the PDB module file lists (the generator did not write it; Singletons_lib,
/// juice_lib, main_lib, score_lib, sim_lib, state_lib list it): every module that lists it also
/// lists juice/juiceskatesimmanager.h and scaffold/util/singletonholder.h. The typedef name follows
/// the other singleton headers (TheXAllocator); the debug information does not keep it.

#ifndef SINGLETONS_THEJUICESKATESIMMANAGER_H
#define SINGLETONS_THEJUICESKATESIMMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scaffold/util/singletonholder.h"
#include "juice/juiceskatesimmanager.h"

/// The Juice skate Sim manager singleton (the simulation switches and object lists shared with the
/// Juice tool), created by Sk8AppMan through DynamicMemorySingletonTypeTraits::Construct.
typedef SingletonHolder<Juice::SkateSimManager::JuiceSkateSimManager, DynamicMemorySingletonTypeTraits<Juice::SkateSimManager::JuiceSkateSimManager> >
    TheJuiceSkateSimManager;

#endif // SINGLETONS_THEJUICESKATESIMMANAGER_H
