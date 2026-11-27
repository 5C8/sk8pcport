// (c) Electronic Arts. All Rights Reserved.

/// \file
/// IActionGraph, the UCOM interface of an entity's action graph (its state graph controller and intents).

#ifndef ENTITY_IACTIONGRAPH_H
#define ENTITY_IACTIONGRAPH_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scaffold/util/UCOM.h"

#include <xobjbase.h>
#include "physics/skeleton/physicsskeleton.h"
#include "livingworld/entity/vehicle/vehicle.h"
namespace Sk8 {

class Intents;

} // namespace Sk8

namespace StateGraph {

class HierarchicalController;

} // namespace StateGraph

namespace Sk8 {

/// UCOM interface of an entity's action graph: the hierarchical state graph controller that runs it, a reset, and
/// the intents the action graph produces.
struct IActionGraph : public UCOM::IUnknown
{
    // 0x82A39E08
    static const char *_IName()
    {
        return "IActionGraph";
    }

    // 0x82A39E18
    static const char *(*_IHandle())()
    {
        return _IName;
    }

    // 0x82A3EEA8
    // UCOM::IUnknown's destructor removes the interface from its object.
    virtual ~IActionGraph()
    {
    }

protected:
    // 0x82A3EEC8
    // Registers the interface with owner under _IName.
    IActionGraph(UCOM::Object *owner)
        : UCOM::IUnknown(owner, _IName)
    {
    }

public:
    // Overloads in source order: the compiler puts the last-declared one first in the vtable (the PDB order).
    virtual StateGraph::HierarchicalController *GetController() = 0;

    virtual const StateGraph::HierarchicalController *GetController() const = 0;

    virtual void Reset() = 0;

    virtual const Intents &GetActionGraphIntents() const = 0;

    virtual Intents &GetActionGraphIntents() = 0;
};

} // namespace Sk8

#endif // ENTITY_IACTIONGRAPH_H
