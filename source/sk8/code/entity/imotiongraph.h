// (c) Electronic Arts. All Rights Reserved.

/// \file
/// IMotionGraph, the UCOM interface of an entity's motion graph (its state graph controller, intents and the
/// animation transition override).

#ifndef ENTITY_IMOTIONGRAPH_H
#define ENTITY_IMOTIONGRAPH_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scaffold/util/UCOM.h"

#include <xobjbase.h>
#include "livingworld/model/lwpedestrianmodel.h"
#include "debug/tracermanager.h"
namespace Anim {

struct TransitionParams;

} // namespace Anim

namespace Sk8 {

class Intents;

} // namespace Sk8

namespace StateGraph {

class HierarchicalController;

} // namespace StateGraph

namespace Sk8 {

/// UCOM interface of an entity's motion graph: the hierarchical state graph controller that runs it, a reset, the
/// intents it produces, and a one-shot override of the next animation transition.
struct IMotionGraph : public UCOM::IUnknown
{
    // 0x82A3A8A8
    static const char *_IName()
    {
        return "IMotionGraph";
    }

    // 0x82A3A8B8
    static const char *(*_IHandle())()
    {
        return _IName;
    }

    // 0x82A3F690
    // UCOM::IUnknown's destructor removes the interface from its object.
    virtual ~IMotionGraph()
    {
    }

protected:
    // 0x82A3F6B0
    // Registers the interface with owner under _IName.
    IMotionGraph(UCOM::Object *owner)
        : UCOM::IUnknown(owner, _IName)
    {
    }

public:
    // Overloads in source order: the compiler puts the last-declared one first in the vtable (the PDB order).
    virtual StateGraph::HierarchicalController *GetController() = 0;

    virtual const StateGraph::HierarchicalController *GetController() const = 0;

    virtual void Reset() = 0;

    virtual const Intents &GetMotionGraphIntents() const = 0;

    virtual Intents &GetMotionGraphIntents() = 0;

    virtual void NextAnimTransOveride(const Anim::TransitionParams &) = 0;

    virtual const Anim::TransitionParams &GetNextAnimTransOveride() const = 0;

    virtual void ClearNextAnimTransOveride() = 0;
};

} // namespace Sk8

#endif // ENTITY_IMOTIONGRAPH_H
