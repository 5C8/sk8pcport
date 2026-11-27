// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICollidable, the UCOM interface of an entity that reacts to collisions with other entities.

#ifndef PHYSICS_ICOLLIDABLE_H
#define PHYSICS_ICOLLIDABLE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scaffold/util/UCOM.h"

#include <xtl.h>
#include <xobjbase.h>

namespace Sk8 {
namespace Physics {

struct ContactInfo;

} // namespace Physics

/// UCOM interface of an entity that is told about its collisions with other entities.
struct ICollidable : public UCOM::IUnknown
{
    // 0x82A3A6B0
    static const char *_IName()
    {
        return "ICollidable";
    }

    // 0x82A3A6C0
    static const char *(*_IHandle())()
    {
        return _IName;
    }

    // 0x82A3F250
    // UCOM::IUnknown's destructor removes the interface from its object.
    virtual ~ICollidable()
    {
    }

protected:
    // 0x82A3F270
    // Registers the interface with owner under _IName.
    ICollidable(UCOM::Object *owner)
        : UCOM::IUnknown(owner, _IName)
    {
    }

public:
    virtual bool OnEntityCollision(const Physics::ContactInfo &) = 0;
};

} // namespace Sk8

#endif // PHYSICS_ICOLLIDABLE_H
