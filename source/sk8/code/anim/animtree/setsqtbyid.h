// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SetSQTById, the animation tree leaf that sets the pose from a stored SQT block by id.

#ifndef ANIM_ANIMTREE_SETSQTBYID_H
#define ANIM_ANIMTREE_SETSQTBYID_H

#if defined _MSC_VER
    #pragma once
#endif

#include "animation.h"
#include "animationevalparams.h"
#include "animcmd/animcommandsystem.h"
#include "anim/animdebugdumper.h"
#include "xcore/impl/assert.h"
#include "anim/animtree/phaseblend.h"
#include "anim/animtree/setsqt.h"
#line 19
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

/// Animation tree leaf that sets the command system's pose from an SQT block it holds by id
/// (AnimCommandSystem::SetSQTById). It has no time, length or attributes; blending it is an error.
class SetSQTById : public Animation
{
    unsigned int mSqtId;

public:
    SetSQTById()
    {
    }

    virtual ~SetSQTById()
    {
    }

    void Init(unsigned int sqtId)
    {
        mSqtId = sqtId;
    }

    virtual void AddTime(float dt, AnimProperty *AnimProp)
    {
    }

    virtual void Eval(const tAnimationEvalParams &params, bool doEval)
    {
        if (doEval)
            params.ACS->SetSQTById(mSqtId);
    }

    virtual void EvalBlendPose(BlendPoseBuffer &buffer)
    {
#line 73
        XCORE_ASSERT_MSG(false, "SetSQTById::EvalBlendPose- invalid operation");
    }

    virtual float GetLength() const
    {
#line 79
        XCORE_ASSERT_MSG(false, "SetSQTById::GetLength - Asking for length of pose");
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
        // SetSQTById dumps under the same name as SetSQT.
        dumper.DrawText(indentLevel, "SetSQT");
    }
};

} // namespace AnimTree
} // namespace Anim

#endif // ANIM_ANIMTREE_SETSQTBYID_H
