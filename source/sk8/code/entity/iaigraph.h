// (c) Electronic Arts. All Rights Reserved.

/// \file
/// IAIGraph, the UCOM interface of an entity's AI state graph.

#ifndef ENTITY_IAIGRAPH_H
#define ENTITY_IAIGRAPH_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scaffold/util/UCOM.h"

#include <xobjbase.h>

namespace StateGraph {

class HierarchicalController;

} // namespace StateGraph

namespace Sk8 {

/// UCOM interface of an entity's AI graph (AIGraph): gives access to its hierarchical state controller.
struct IAIGraph : public UCOM::IUnknown
{
    // 0x82A3BB10
    static const char *_IName()
    {
        return "IAIGraph";
    }

    // 0x82A3BB20
    static const char *(*_IHandle())()
    {
        return IAIGraph::_IName;
    }

    // 0x82A3BB30
    // UCOM::IUnknown's destructor removes the interface from its object.
    virtual ~IAIGraph()
    {
    }

private:
    IAIGraph(const IAIGraph &);

protected:
    // 0x82A3BB50
    // Registers the interface with owner under _IName.
    IAIGraph(UCOM::Object *owner)
        : UCOM::IUnknown(owner, IAIGraph::_IName)
    {
    }

private:
    const IAIGraph &operator=(const IAIGraph &);

public:
    virtual StateGraph::HierarchicalController *GetHierarchicalController() = 0;
};

} // namespace Sk8

#endif // ENTITY_IAIGRAPH_H
