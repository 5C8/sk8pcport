// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Resource: base class of the simulation's entities.

#ifndef ENTITY_RESOURCE_H
#define ENTITY_RESOURCE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scaffold/util/UCOM.h"

namespace Sk8 {

/// Base class of the simulation's entities (Entity derives from it), 20 bytes: a UCOM::Object whose constructor
/// initialises the interface list and whose destructor asserts that the list is empty (_mInterfaces.size()==0).
class Resource : public UCOM::Object
{
public:
    Resource();

    virtual ~Resource();
};

} // namespace Sk8

#endif // ENTITY_RESOURCE_H
