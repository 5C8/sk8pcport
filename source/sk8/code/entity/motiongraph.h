// (c) Electronic Arts. All Rights Reserved.

/// \file
/// MotionGraph, the IMotionGraph implementation shared by the game's entities (skater, pedestrians, guards).

#ifndef ENTITY_MOTIONGRAPH_H
#define ENTITY_MOTIONGRAPH_H

#if defined _MSC_VER
    #pragma once
#endif

#include "imotiongraph.h"
#include "intents.h"
#include "interfaces/ianimatable.h"
#include "state/StateCommon.h"

namespace Sk8 {

class Entity;

} // namespace Sk8

namespace StateGraph {

class HierarchicalController;

} // namespace StateGraph

namespace Sk8 {

/// An entity's motion graph: owns the hierarchical state graph controller that runs it, the intents it
/// produces each frame and a one-shot override of the next animation transition.
class MotionGraph : public IMotionGraph
{
    StateGraph::HierarchicalController *mController;
    Intents mMotionGraphIntents;
    Anim::TransitionParams mNextTrans;

public:
    MotionGraph(Entity *pEntity, StateGraph::eDebugLevel dbgLevel, StateGraph::eDebugFlushWhen dbgFlushWhen);

    virtual ~MotionGraph();

    // Overloads in source order: the compiler puts the last-declared one first in the vtable (the PDB order).
    // 0x82A505C0
    virtual StateGraph::HierarchicalController *GetController()
    {
        return mController;
    }

    // 0x82A505D0
    virtual const StateGraph::HierarchicalController *GetController() const
    {
        return mController;
    }

    /**
      \brief Clears the intents and the transition override.
    */
    // 0x82A478D0
    virtual void Reset()
    {
        mMotionGraphIntents.clear();
        ClearNextAnimTransOveride();
    }

    // 0x82A505E0
    virtual const Intents &GetMotionGraphIntents() const
    {
        return mMotionGraphIntents;
    }

    // 0x82A505F0
    virtual Intents &GetMotionGraphIntents()
    {
        return mMotionGraphIntents;
    }

    // 0x82A50600
    virtual void NextAnimTransOveride(const Anim::TransitionParams &params)
    {
        mNextTrans = params;
    }

    // 0x82A50638
    virtual const Anim::TransitionParams &GetNextAnimTransOveride() const
    {
        return mNextTrans;
    }

    /**
      \brief Resets the transition override to the default transition (a 0.2 s default blend over the current
             animation).
    */
    // 0x82A50648
    virtual void ClearNextAnimTransOveride()
    {
        // The binary builds a temporary with these values (TransitionParams' default arguments) and copies it.
        mNextTrans = Anim::TransitionParams(Anim::TRANS_TYPE_DEFAULT, 0.2f, false, Anim::OVER, false);
    }
};

} // namespace Sk8

#endif // ENTITY_MOTIONGRAPH_H
