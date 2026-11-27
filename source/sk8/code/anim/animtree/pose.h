// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Pose, the animation tree leaf that holds a single pose (no time, no attributes).

#ifndef ANIM_ANIMTREE_POSE_H
#define ANIM_ANIMTREE_POSE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "animation.h"
#include "animationevalparams.h"
#include "animcmd/animcommandsystem.h"
#include "anim/animdebugdumper.h"
#include "anim/shared/animformats.h"
#include "xcore/impl/assert.h"

namespace Anim {
namespace AnimTree {

class AnimProperty;
class Attribute;
class Attributes;
class BlendPoseBuffer;
struct tAnimationEvalParams;

} // namespace AnimTree

struct DataHeaderSt;
class cAnimDebugDumper;

namespace AnimTree {

/// Animation tree leaf for a static pose (the bind pose, pose data from the database): evaluating it fetches
/// the pose by its id (the header's mPadding word); it has no length, time or attributes.
class Pose : public Animation
{
    const Anim::DataHeaderSt *mPoseHeader;

    Pose(const Pose &);

public:
    // 0x82843E90
    Pose()
    : mPoseHeader(NULL)
    {
    }

    // 0x8283D4C8
    virtual ~Pose()
    {
    }

    // 0x8283D4E0 (#line: the assert reports line 57, as in the binary)
    void Init(const Anim::DataHeaderSt *hdr)
    {
#line 57
        XCORE_ASSERT(hdr);
        mPoseHeader = hdr;
    }

    // 0x82843F30
    virtual void AddTime(float dt, AnimProperty *AnimProp)
    {
    }

    // 0x82844020 (#line: the assert reports line 71, as in the binary)
    virtual void Eval(const tAnimationEvalParams &params, bool doEval)
    {
#line 71
        XCORE_ASSERT_MSG(mPoseHeader != NULL, "Pose::Eval - no handle");
        if (doEval)
            params.ACS->FetchPose(mPoseHeader->mPadding);
    }

    // 0x82843F38 (#line: the assert reports line 80, as in the binary)
    virtual void EvalBlendPose(BlendPoseBuffer &buffer)
    {
#line 80
        XCORE_ASSERT(0);
    }

    // 0x82843F80 (#line: the assert reports line 86, as in the binary)
    virtual float GetLength() const
    {
#line 86
        XCORE_ASSERT_MSG(false, "Pose::GetLength - Asking for length of pose");
        return 0.0f;
    }

    // 0x82843FE8
    virtual float GetTime() const
    {
        return 0.0f;
    }

    // 0x82843FF8
    virtual void SetTime(float time)
    {
    }

    // 0x82844000
    virtual void SetSpeed(float speed)
    {
    }

    // 0x82844008
    virtual void GetAttributes(Attributes &attributes, unsigned char f) const
    {
    }

    // 0x82844010
    virtual bool GetAttribute(const Util::FastString<30> &attName, Attribute &attribute, unsigned char f) const
    {
        return false;
    }

    // 0x82843EB0
    virtual bool SetAttributes(const SettableAtts &atts)
    {
        return false;
    }

    // 0x82859890
    virtual void DebugDump(int indentLevel, Anim::cAnimDebugDumper &dumper) const
    {
        char buffer[37];
        mPoseHeader->mName.ToUpperString(buffer);
        dumper.DrawText(indentLevel, "Pose: %s", buffer);

        ++dumper.GetSummary().poses;
        ++dumper.GetSummary().total;
    }

private:
    Pose &operator=(const Pose &);
};

} // namespace AnimTree
} // namespace Anim

#endif // ANIM_ANIMTREE_POSE_H
