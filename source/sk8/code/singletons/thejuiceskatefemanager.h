// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Juice skate FE manager singleton: TheJuiceSkateFEManager, the SingletonHolder of
/// Juice::SkateFEManager::JuiceSkateFEManager in dynamic memory.
///
/// Recreated from the PDB module file lists (the generator did not write it; Singletons_lib,
/// be_lib, challenge_lib, fe_lib, juice_lib, main_lib list it): every module that lists it also
/// lists juice/juiceskatefemanager.h and scaffold/util/singletonholder.h. The typedef name follows
/// the other singleton headers (TheXAllocator); the debug information does not keep it.

#ifndef SINGLETONS_THEJUICESKATEFEMANAGER_H
#define SINGLETONS_THEJUICESKATEFEMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scaffold/util/singletonholder.h"
#include "juice/juiceskatefemanager.h"
#include "singletons/theaiskatermanager.h"

/// The Juice skate FE manager singleton (the front-end state shared with the Juice tool), created
/// by Sk8AppMan through DynamicMemorySingletonTypeTraits::Construct.
typedef SingletonHolder<Juice::SkateFEManager::JuiceSkateFEManager, DynamicMemorySingletonTypeTraits<Juice::SkateFEManager::JuiceSkateFEManager> >
    TheJuiceSkateFEManager;

#endif // SINGLETONS_THEJUICESKATEFEMANAGER_H
