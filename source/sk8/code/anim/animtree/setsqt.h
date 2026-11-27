// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SetSQT, the animation tree leaf that sets the pose from a block of SQTs.

#ifndef ANIM_ANIMTREE_SETSQT_H
#define ANIM_ANIMTREE_SETSQT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "animation.h"
#include "animationevalparams.h"
#include "animcmd/animcommandsystem.h"
#include "anim/animdebugdumper.h"
#include "xcore/impl/assert.h"
#include "anim/animtree/mirror.h"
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

/// Animation tree leaf that writes a fixed block of SQTs into the command system's pose
/// (AnimCommandSystem::SetSQT). It has no time, length or attributes; blending it is an error.
class SetSQT : public Animation
{
    const AnimCmdSys::SQTExt *mSqts;

public:
    SetSQT()
    {
    }

    virtual ~SetSQT()
    {
    }

    void Init(const AnimCmdSys::SQTExt *sqts)
    {
#line 53
        XCORE_ASSERT(sqts);
        mSqts = sqts;
    }

    virtual void AddTime(float dt, AnimProperty *AnimProp)
    {
    }

    virtual void Eval(const tAnimationEvalParams &params, bool doEval)
    {
#line 67
        XCORE_ASSERT_MSG(mSqts != NULL, "SetSQT::Eval - no handle");
        if (doEval)
            params.ACS->SetSQT(mSqts);
    }

    virtual void EvalBlendPose(BlendPoseBuffer &buffer)
    {
#line 74
        XCORE_ASSERT_MSG(false, "SetSQT::EvalBlendPose- invalid operation");
    }

    virtual float GetLength() const
    {
#line 80
        XCORE_ASSERT_MSG(false, "SetSQT::GetLength - Asking for length of pose");
        return 0.0f;
    }

    virtual float GetTime() const
    {
        return 0.0f;
    }

    virtual void SetTime(float time)
    {
    }

    virtual void SetSpeed(float speed)
    {
    }

    virtual void GetAttributes(Attributes &attributes, unsigned char f) const
    {
    }

    virtual bool GetAttribute(const Util::FastString<30> &attName, Attribute &attribute, unsigned char f) const
    {
        return false;
    }

    virtual bool SetAttributes(const SettableAtts &atts)
    {
        return true;
    }

    virtual void DebugDump(int indentLevel, Anim::cAnimDebugDumper &dumper) const
    {
        dumper.DrawText(indentLevel, "SetSQT");
    }
};

} // namespace AnimTree
} // namespace Anim

#endif // ANIM_ANIMTREE_SETSQT_H
