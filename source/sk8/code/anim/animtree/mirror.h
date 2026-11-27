// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Mirror, the animation tree node that plays its child animation mirrored (left and right swapped).

#ifndef ANIM_ANIMTREE_MIRROR_H
#define ANIM_ANIMTREE_MIRROR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "animation.h"
#include "animationevalparams.h"
#include "attribute.h"
#include "blendposebuffer.h"
#include "animcmd/animcommandsystem.h"
#include "anim/animdebugdumper.h"
#include "xcore/impl/assert.h"
#include "anim/animtree/addsqt.h"
namespace Anim {
namespace AnimTree {

class AnimProperty;
class BlendPoseBuffer;
struct tAnimationEvalParams;

} // namespace AnimTree

struct HierarchyData;
class cAnimDebugDumper;

namespace AnimTree {

/// Animation tree node that mirrors its child: the command system mirrors the evaluated pose (with the
/// trajectory as mUseTraj says), a blend pose buffer swaps to its mirror stream names, and attributes that
/// name bones get the mirror bones of mHierarchy; time and length are the child's.
class Mirror : public Animation
{
    const Anim::HierarchyData *mHierarchy;
    Animation *mChild;
    AnimCmdSys::TrajectoryUse mUseTraj;

    Mirror(const Mirror &);

public:
    // 0x82845F18
    Mirror()
    {
    }

    // 0x82846018
    virtual ~Mirror()
    {
    }

    // 0x8283E440
    void Init(Animation *child, const Anim::HierarchyData *hir, AnimCmdSys::TrajectoryUse trajUse)
    {
        mChild = child;
        mHierarchy = hir;
        mUseTraj = trajUse;
    }

    // 0x828460A0 (#line: the assert reports line 75, as in the binary)
    virtual void AddTime(float dt, AnimProperty *AnimProp)
    {
#line 75
        XCORE_ASSERT_MSG(dt >= 0.0f, "Mirror::AddTime - dt is negative");
        mChild->AddTime(dt, AnimProp);
    }

    // 0x82846138
    virtual void Eval(const tAnimationEvalParams &params, bool doEval)
    {
        mChild->Eval(params, doEval);
        if (doEval)
            params.ACS->Mirror(mUseTraj);
    }

    // 0x82846198
    virtual void EvalBlendPose(BlendPoseBuffer &buffer)
    {
        mChild->EvalBlendPose(buffer);
        buffer.Mirror();
    }

    // 0x828461F8
    virtual float GetLength() const
    {
        return mChild->GetLength();
    }

    // 0x82846218
    virtual float GetTime() const
    {
        return mChild->GetTime();
    }

    // 0x82846238
    virtual void SetTime(float time)
    {
        mChild->SetTime(time);
    }

    // 0x82846258
    virtual void SetSpeed(float speed)
    {
        mChild->SetSpeed(speed);
    }

    // 0x82851D80
    virtual void GetAttributes(Attributes &attributes, unsigned char f) const
    {
        mChild->GetAttributes(attributes, f);

        const int attributeCount = attributes.size();
        for (int i = 0; i < attributeCount; ++i)
            attributes[i].Mirror(mHierarchy);
    }

    // 0x82851E40
    virtual bool GetAttribute(const Util::FastString<30> &attName, Attribute &attribute, unsigned char f) const
    {
        if (mChild->GetAttribute(attName, attribute, f))
        {
            attribute.Mirror(mHierarchy);
            return true;
        }

        return false;
    }

    // 0x82846278
    virtual bool SetAttributes(const SettableAtts &atts)
    {
        return mChild->SetAttributes(atts);
    }

    // 0x82846298
    virtual void DebugDump(int indentLevel, Anim::cAnimDebugDumper &dumper) const
    {
        dumper.DrawText(indentLevel, "Mirror");
        mChild->DebugDump(indentLevel + 1, dumper);

        ++dumper.GetSummary().mirrors;
        ++dumper.GetSummary().total;
    }

private:
    Mirror &operator=(const Mirror &);
};

} // namespace AnimTree
} // namespace Anim

#endif // ANIM_ANIMTREE_MIRROR_H
