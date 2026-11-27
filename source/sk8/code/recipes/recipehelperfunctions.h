// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Recipe helper functions: copies of the data of a tInstance (materials, strings, collision volumes) for Create-a-Character.

#ifndef RECIPES_RECIPEHELPERFUNCTIONS_H
#define RECIPES_RECIPEHELPERFUNCTIONS_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace collision {

class Volume;

} // namespace collision
} // namespace rw

namespace pegasus {

struct tInstance;

} // namespace pegasus

namespace Schema {

struct tInstanceCloneResources;

} // namespace Schema

namespace Schema {

// Copy of a tInstance with its own copies of the render model's mesh table and materials (allocated in the CharCAC memory
// category), so that the materials can differ from the source's.
pegasus::tInstance *CloneTInstanceMaterial(pegasus::tInstance *pInstanceSrc);

// Frees a copy made by CloneTInstanceMaterial.
void DestroyCloneTInstanceMaterial(pegasus::tInstance *pInstanceSrc);

} // namespace Schema

// Copy of a C string ("tInstanceClone" allocation in the CharCAC memory category); a null string stays null.
void *CloneString(void *src);

void DestroyCloneString(void *src);

// Copy of a collision volume; an aggregate volume is refused with the message "---- ERROR ----- tInstance collision volume
// is aggregate" and a null result.
rw::collision::Volume *CloneRWCollisionVolume(rw::collision::Volume *src);

void DestroyCloneRWCollisionVolume(rw::collision::Volume *src);

namespace Schema {

// Deep copy of a tInstance without its blend (morph) targets: the render model's vertex descriptors, index and vertex
// buffers, mesh helpers, remap tables and materials, and the collision model. The allocated resources are recorded in
// *p_instanceCloneResources for the matching destroy function.
pegasus::tInstance *CloneTInstanceEverythingButBlendTargets(pegasus::tInstance *pInstanceSrc, tInstanceCloneResources **p_instanceCloneResources);

void DestroyCloneTInstanceEverythingButBlendTargets(pegasus::tInstance *pInstanceSrc, tInstanceCloneResources **p_instanceCloneResources);

} // namespace Schema

#endif // RECIPES_RECIPEHELPERFUNCTIONS_H
