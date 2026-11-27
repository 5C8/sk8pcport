// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SwitchNode, the animation tree node that plays one of its children, chosen by a settable attribute.

#ifndef ANIM_ANIMTREE_SWITCHNODE_H
#define ANIM_ANIMTREE_SWITCHNODE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "animation.h"
#include "EASTL/fixed_vector.h"

namespace Anim {
namespace AnimTree {

class AnimProperty;
class Attribute;
class Attributes;
class BlendPoseBuffer;
struct tAnimationEvalParams;

} // namespace AnimTree

class cAnimDebugDumper;

namespace AnimTree {

/// Animation tree node with one case child per value of a settable attribute: the first SetAttributes
/// call that carries one of the case names (AddCase) selects that case's child, which then plays and
/// is dumped; attributes are passed on to every child.
class SwitchNode : public Animation
{
    typedef eastl::fixed_vector<Animation *,10,1,eastl::allocator> Children;
    typedef eastl::fixed_vector<Util::FastString<30>,10,1,eastl::allocator> AttrNames;
    unsigned int mNbChildren;
    eastl::fixed_vector<Animation *,10,1,eastl::allocator> mChildren;
    eastl::fixed_vector<Util::FastString<30>,10,1,eastl::allocator> mAttrNames;
    float mSpeed;
    Animation *mSelected;
    bool mHasBeenSet;

    SwitchNode(const SwitchNode &);

public:
    SwitchNode();

    virtual ~SwitchNode();

    void Init();

    void AddCase(Animation *, Util::FastString<30>);

    void AddCase(Animation *, float);

    virtual void AddTime(float, AnimProperty *);

    virtual void Eval(const tAnimationEvalParams &, bool);

    virtual void EvalBlendPose(BlendPoseBuffer &);

    virtual float GetLength() const;

    virtual float GetTime() const;

    virtual void SetTime(float);

    virtual void SetSpeed(float);

    virtual void GetAttributes(Attributes &, unsigned char) const;

    virtual bool GetAttribute(const Util::FastString<30> &, Attribute &, unsigned char) const;

    virtual bool SetAttributes(const SettableAtts &atts);

    virtual void DebugDump(int indentLevel, Anim::cAnimDebugDumper &dumper) const;

private:
    SwitchNode &operator=(const SwitchNode &);
};

} // namespace AnimTree
} // namespace Anim

#endif // ANIM_ANIMTREE_SWITCHNODE_H
