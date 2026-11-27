// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Juice skate presentation manager singleton: TheJuiceSkatePresManager, the SingletonHolder of
/// Juice::SkatePresManager::JuiceSkatePresManager in dynamic memory.
///
/// Recreated from the PDB module file lists (the generator did not write it; Singletons_lib,
/// main_lib, presentation_lib, render_lib list it): every module that lists it also lists
/// juice/juiceskatepresmanager.h and scaffold/util/singletonholder.h. The typedef name follows the
/// other singleton headers (TheXAllocator); the debug information does not keep it.

#ifndef SINGLETONS_THEJUICESKATEPRESMANAGER_H
#define SINGLETONS_THEJUICESKATEPRESMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scaffold/util/singletonholder.h"
#include "juice/juiceskatepresmanager.h"

/// The Juice skate presentation manager singleton (the debug lines and texts Juice scripts add,
/// drawn by the presentation code), created by Sk8AppMan through
/// DynamicMemorySingletonTypeTraits::Construct.
typedef SingletonHolder<Juice::SkatePresManager::JuiceSkatePresManager, DynamicMemorySingletonTypeTraits<Juice::SkatePresManager::JuiceSkatePresManager> >
    TheJuiceSkatePresManager;

#endif // SINGLETONS_THEJUICESKATEPRESMANAGER_H
