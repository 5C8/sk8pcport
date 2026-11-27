// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Transition, the base of the animation tree nodes that move from one animation to another (Sequence, TransitionBlend).

#ifndef ANIM_ANIMTREE_TRANSITION_H
#define ANIM_ANIMTREE_TRANSITION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "animation.h"
#include "anim/animdebugdumper.h"

namespace Anim {
namespace AnimTree {

class Attribute;
class Attributes;

} // namespace AnimTree

class cAnimDebugDumper;

namespace AnimTree {

/// Animation tree node that goes from mFromAnim to mToAnim; as an animation it reports the target's length,
/// time and attributes. Sequence plays one after the other, TransitionBlend blends between them.
class Transition : public Animation
{
protected:
    Animation *mToAnim;
    Animation *mFromAnim;

private:
    Transition(const Transition &);

public:
    // 0x82843020
    Transition()
    {
    }

    // 0x8283D2A8
    virtual ~Transition()
    {
    }

    // 0x828430A8
    virtual float GetLength() const
    {
        return mToAnim->GetLength();
    }

    // 0x828430C8
    virtual float GetTime() const
    {
        return mToAnim->GetTime();
    }

    // 0x828430E8
    virtual void SetTime(float time)
    {
        mToAnim->SetTime(time);
    }

    // 0x82843108
    virtual void SetSpeed(float speed)
    {
        mToAnim->SetSpeed(speed);
    }

    // 0x82843128
    virtual void GetAttributes(Attributes &attributes, unsigned char f) const
    {
        mToAnim->GetAttributes(attributes, f);
    }

    // 0x82843148
    virtual bool GetAttribute(const Util::FastString<30> &attName, Attribute &attribute, unsigned char f) const
    {
        return mToAnim->GetAttribute(attName, attribute, f);
    }

    // 0x82843168
    virtual bool SetAttributes(const SettableAtts &atts)
    {
        return mToAnim->SetAttributes(atts);
    }

    // 0x82843188
    virtual void DebugDump(int indentLevel, Anim::cAnimDebugDumper &dumper) const
    {
        dumper.DrawText(indentLevel, "Transition");
        mToAnim->DebugDump(indentLevel + 1, dumper);
    }

    virtual bool TransitionComplete() const = 0;

    virtual float GetTransitionLength() const = 0;

    virtual float GetTransitionTime() const = 0;

    // 0x8283D2C0
    void SetToAnim(Animation *toAnim)
    {
        mToAnim = toAnim;
    }

    // 0x8283D2D0
    void SetFromAnim(Animation *fromAnim)
    {
        mFromAnim = fromAnim;
    }

    const Animation *GetToAnim() const;

    // 0x8283D2E0
    Animation *GetToAnim()
    {
        return mToAnim;
    }

    const Animation *GetFromAnim() const;

    // 0x8283D2F0
    Animation *GetFromAnim()
    {
        return mFromAnim;
    }

private:
    virtual void ResetTransitionTime() = 0;

    Transition &operator=(const Transition &);
};

} // namespace AnimTree
} // namespace Anim

#endif // ANIM_ANIMTREE_TRANSITION_H
