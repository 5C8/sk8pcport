// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::PhysOut_PathRecording: the AI path nodes recorded from the skater's physics output.

#ifndef PHYSICS_OUTPUT_DATA_PHYSOUT_PATHRECORDING_H
#define PHYSICS_OUTPUT_DATA_PHYSOUT_PATHRECORDING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ai/aipaths/aipathnode.h"

namespace Sk8 {
namespace Physics {

/// One path recording event (44 bytes): a path node and whether it was set since the last reset.
class NodeEvent
{
    Sk8::AIPath::Node mNode;
    bool mbIsSet;

public:
    // 0x82D5A8B8
    NodeEvent()
    : mbIsSet(false)
    {
    }

    // 0x82D55D20
    ~NodeEvent()
    {
    }

    // 0x82D55D48
    bool IsSet() const
    {
        return mbIsSet;
    }

    // 0x82D55D58
    const Sk8::AIPath::Node *GetNode() const
    {
        return &mNode;
    }

    // 0x82D55D28
    void Set(const Sk8::AIPath::Node *node)
    {
        mbIsSet = true;
        mNode.Set(node);
    }

    // 0x82D55D38
    void Reset()
    {
        mbIsSet = false;
    }
};

/// Path recording part of the physics output (136 bytes): the new, updated and potential end nodes
/// of the AI path being recorded from the skater's motion, and whether a new trajectory started.
struct PhysOut_PathRecording
{
private:
    NodeEvent mNewNodeEvent;
    NodeEvent mUpdateNodeEvent;
    NodeEvent mPotentialEndNodeEvent;
    unsigned int mHasNewTrajectory : 1;
    friend class PhysOutConditioner_PathRecording; // sets the three events and the new trajectory flag
public:
    // 0x82D5A900
    PhysOut_PathRecording()
    {
        Reset();
    }

    /**
      \brief Forgets the three nodes and clears the new trajectory flag.
    */
    // 0x82D55D60
    void Reset()
    {
        mNewNodeEvent.Reset();
        mUpdateNodeEvent.Reset();
        mPotentialEndNodeEvent.Reset();
        mHasNewTrajectory = 0;
    }

    /**
      \brief Returns the node of the new node event, or NULL when none was set.
    */
    // 0x82D55D88
    const Sk8::AIPath::Node *GetNewNode() const
    {
        if (mNewNodeEvent.IsSet())
        {
            return mNewNodeEvent.GetNode();
        }

        return NULL;
    }

    /**
      \brief Returns the node of the update node event, or NULL when none was set.
    */
    // 0x82D55DA8
    const Sk8::AIPath::Node *GetUpdatedNode() const
    {
        if (mUpdateNodeEvent.IsSet())
        {
            return mUpdateNodeEvent.GetNode();
        }

        return NULL;
    }

    /**
      \brief Returns the node of the potential end node event, or NULL when none was set.
    */
    // 0x82D55DC8
    const Sk8::AIPath::Node *GetPotentialEndNode() const
    {
        if (mPotentialEndNodeEvent.IsSet())
        {
            return mPotentialEndNodeEvent.GetNode();
        }

        return NULL;
    }

    // 0x82D55DE8
    bool HasNewTrajectory() const
    {
        return mHasNewTrajectory;
    }
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_OUTPUT_DATA_PHYSOUT_PATHRECORDING_H
