// (c) Electronic Arts. All Rights Reserved.

/// \file
/// TracerManager: the debug path and jump trajectory tracers of one entity (the skateboard).

#ifndef DEBUG_TRACERMANAGER_H
#define DEBUG_TRACERMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "jumptrajectorytracer.h"
#include "pathtracer.h"
#include "scaffold/util/UCOM.h"

#include <xobjbase.h>

namespace Sk8 {

class Entity;

namespace Debug {

/// UCOM interface of the tracer manager: told when its entity jumps.
struct ITracerManager : public UCOM::IUnknown
{
    // 0x82A19760
    static const char *_IName()
    {
        return "ITracerManager";
    }

    // 0x82A19770
    static const char *(*_IHandle())()
    {
        return _IName;
    }

    // 0x82A1F450
    // UCOM::IUnknown's destructor removes the interface from its object.
    virtual ~ITracerManager()
    {
    }

protected:
    // 0x82A1F470
    // Registers the interface with owner under _IName.
    ITracerManager(UCOM::Object *owner)
        : UCOM::IUnknown(owner, _IName)
    {
    }

public:
    virtual void OnJump() = 0;
};

/// Debug tracers of an entity: a path tracer fed every update and one jump trajectory tracer per
/// entry of the "jumptrajectories" debugmanager collection, all added to the scene graph.
class TracerManager : public ITracerManager
{
    typedef eastl::vector<JumpTrajectoryTracer,eastl::allocator> JumpTrajectoryTracerContainer_t;
    Sk8::Entity *mpEntity;
    PathTracer mPathTracer;
    eastl::vector<JumpTrajectoryTracer,eastl::allocator> mJumpTrajectoryTracers;
    unsigned int mNumJumpTrajectoryTracers;

public:
    TracerManager(Sk8::Entity *pEntity);

    virtual ~TracerManager();

    virtual void OnJump();

    virtual void Update();
};

} // namespace Debug
} // namespace Sk8

#endif // DEBUG_TRACERMANAGER_H
