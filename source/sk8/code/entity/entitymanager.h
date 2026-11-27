// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::EntityManager: the simulation's collection of Entity objects.

#ifndef ENTITY_ENTITYMANAGER_H
#define ENTITY_ENTITYMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "util/collector.h"

namespace Sk8 {

/// The collection of Entity objects (44 bytes: a Collector of Entity pointers, a fixed vector for 7). Its constructor and
/// destructor are compiler-generated (PDB attr 0x100).
class EntityManager : public Collector<Entity,7>
{
};

} // namespace Sk8

#endif // ENTITY_ENTITYMANAGER_H
