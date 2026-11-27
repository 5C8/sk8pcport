// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::AIGraph: the AI state graph of an entity.

#ifndef ENTITY_AIGRAPH_H
#define ENTITY_AIGRAPH_H

#if defined _MSC_VER
    #pragma once
#endif

#include "iaigraph.h"
#include "audio/pedestrianaudio.hpp"

namespace Sk8 {

class Entity;

} // namespace Sk8

namespace StateGraph {

class HierarchicalController;

} // namespace StateGraph

namespace Sk8 {

/// AI state graph of an entity (12 bytes): the constructor creates the StateGraph::HierarchicalController (0x25C
/// bytes) for the entity and GetHierarchicalController returns it.
class AIGraph : public IAIGraph
{
    StateGraph::HierarchicalController *mpHierarchicalController;

public:
    AIGraph(Entity *pEntity);

    virtual ~AIGraph();

    virtual StateGraph::HierarchicalController *GetHierarchicalController();
};

} // namespace Sk8

#endif // ENTITY_AIGRAPH_H
