// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Anim::AnimTree::Animation: the interface of every node of an animation tree.

#ifndef ANIM_ANIMTREE_ANIMATION_H
#define ANIM_ANIMTREE_ANIMATION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scaffold/core/memory/poolstack.h"
#include "scaffold/util/FastString.h"

namespace Anim {
namespace AnimTree {

class AnimProperty;
class Attribute;
class Attributes;
class BlendPoseBuffer;
class SettableAtts;
struct tAnimationEvalParams;

} // namespace AnimTree

class cAnimDebugDumper;

namespace AnimTree {

/// A node of an animation tree (clip, blend, mirror, transition, ...): advanced in time, evaluated
/// into a pose or blend pose buffer, with named attributes. Allocated from a PoolStack; not copyable.
class Animation : public PoolStackElement
{
public:
    Animation()
    {
    }

    virtual ~Animation()
    {
    }

    virtual void AddTime(float, AnimProperty *) = 0;

    virtual void Eval(const tAnimationEvalParams &, bool) = 0;

    virtual void EvalBlendPose(BlendPoseBuffer &) = 0;

    virtual float GetLength() const = 0;

    virtual float GetTime() const = 0;

    virtual void SetTime(float) = 0;

    virtual void SetSpeed(float) = 0;

    virtual void GetAttributes(Attributes &, unsigned char) const = 0;

    virtual bool GetAttribute(const Util::FastString<30> &, Attribute &, unsigned char = 15) const = 0;

    virtual bool SetAttributes(const SettableAtts &) = 0;

    virtual void DebugDump(int, Anim::cAnimDebugDumper &) const = 0;

private:
    // Declared only (PDB: user-declared, private): animation nodes are not copied.
    Animation(const Animation &);
    Animation &operator=(const Animation &);
};

} // namespace AnimTree
} // namespace Anim

#endif // ANIM_ANIMTREE_ANIMATION_H
