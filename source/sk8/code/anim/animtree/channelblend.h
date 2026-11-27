// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ChannelBlend, the animation tree node that blends a channel animation in and out over a base animation.

#ifndef ANIM_ANIMTREE_CHANNELBLEND_H
#define ANIM_ANIMTREE_CHANNELBLEND_H

#if defined _MSC_VER
    #pragma once
#endif

#include "animation.h"
#include "animationevalparams.h"
#include "animcmd/animcommandsystem.h"
#include "anim/animdebugdumper.h"
#include "xcore/impl/assert.h"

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

/// Animation tree node of a ChannelAnimatable channel: plays mBaseAnim and lays mChannelAnim over it with the
/// command system's ChannelBlend, weighted by mBlendCoef (ramped up over mBlendInLength, down over
/// mBlendOutLength, scaled by mInfluence); time, length and attributes are the base animation's.
class ChannelBlend : public Animation
{
    Animation *mBaseAnim;
    Animation *mChannelAnim;
    float mBlendCoef;
    float mInfluence;
    float mBlendInTime;
    float mBlendInLength;
    float mBlendOutTime;
    float mBlendOutLength;
    unsigned int mBlendInToFirstFrame : 1;
    unsigned int mBlendOutFromLastFrame : 1;
    unsigned int mBlendOutEarly : 1;
    unsigned int mCycle : 1;
    unsigned int mBlendOut : 1;
    unsigned int mChannelExpired : 1;
    // The PDB's ChannelBlend is 48 bytes but its named members end at 44: an unnamed bit-field (the PDB
    // omits those) takes the next word. Not an 8-byte alignment: new Channel[] (channelanimatable.cpp) uses
    // a 4-byte array cookie, where an 8-aligned Channel gets an 8-byte one.
    unsigned int : 32;

    ChannelBlend(const ChannelBlend &);

public:
    // 0x82845740
    ChannelBlend()
    {
    }

    // 0x8283E200
    virtual ~ChannelBlend()
    {
    }

    /**
      \brief Starts blending channelAnim over baseAnim.
      \param baseAnim               The animation the channel is laid over.
      \param channelAnim            The channel's animation.
      \param cycle                  Loop the channel animation instead of ending the channel with it.
      \param blendInLength          Blend-in time in seconds.
      \param blendInToFirstFrame    Hold the channel animation on its first frame while it blends in.
      \param blendOutLength         Blend-out time in seconds (0: no blend-out).
      \param blendOutFromLastFrame  Hold the channel animation on its last frame while it blends out.
    */
    // 0x8283E218
    void Init(Animation *baseAnim, Animation *channelAnim, bool cycle, float blendInLength, bool blendInToFirstFrame, float blendOutLength, bool blendOutFromLastFrame)
    {
        mBaseAnim = baseAnim;
        mChannelAnim = channelAnim;
        mCycle = cycle;
        mBlendCoef = 0.0f;
        mInfluence = 1.0f;
        mBlendInTime = 0.0f;
        mBlendInLength = blendInLength;
        mBlendInToFirstFrame = blendInToFirstFrame;
        mBlendOutTime = 0.0f;
        mBlendOutLength = blendOutLength;
        mBlendOutFromLastFrame = blendOutFromLastFrame;
        mBlendOut = blendOutLength > 0.0f;
        mChannelExpired = false;
        mBlendOutEarly = false; SK8_MOD_offboard(::Mods::OffBoard::ChannelBlendInit(this);)  // MOD(offboard) H21: forget the sk83 channel-attributes flag
    }

    Animation *GetBaseAnim();

    // 0x8283E2A8
    Animation *GetChannelAnim()
    {
        return mChannelAnim;
    }

    // 0x8283E2B8
    void SetBaseAnim(Animation *baseAnim)
    {
        mBaseAnim = baseAnim;
    }

    // 0x8283E2C8
    void SetChannelAnim(Animation *channelAnim)
    {
        mChannelAnim = channelAnim;
    }

    bool ChannelExpired() const;

    void BlendOutNow();

    void BlendOutNow(float blendOutLength, bool blendOutFromLastFrame);

    // 0x8283E2D8
    float GetInfluence() const
    {
        return mInfluence;
    }

    // 0x8283E2F8
    float GetBlendCoef() const
    {
        return mBlendCoef;
    }

    // 0x8283E2E8
    void SetInfluence(float influence)
    {
        mInfluence = influence;
    }

    virtual void AddTime(float dt, AnimProperty *AnimProp);

    // 0x828457C8 (#line: the assert reports line 132, as in the binary)
    virtual void Eval(const tAnimationEvalParams &params, bool doEval)
    {
#line 132
        XCORE_ASSERT_MSG(mBlendCoef <= 1.0f && mBlendCoef >= 0.0f, "Invalid Channel Blend Coef, %f", mBlendCoef);
        mBaseAnim->Eval(params, doEval);

        // The channel only needs evaluating while it has weight; its pose is then blended over the base pose.
        mChannelAnim->Eval(params, doEval && mBlendCoef > 0.0f);
        if (doEval && mBlendCoef > 0.0f)
            params.ACS->ChannelBlend(mBlendCoef, false);
    }

    virtual void EvalBlendPose(BlendPoseBuffer &buffer);

    // 0x828458F0
    virtual float GetLength() const
    {
        return mBaseAnim->GetLength();
    }

    // 0x82845910
    virtual float GetTime() const
    {
        return mBaseAnim->GetTime();
    }

    // 0x82845930
    virtual void SetTime(float time)
    {
        mBaseAnim->SetTime(time);
    }

    // 0x82845950
    virtual void SetSpeed(float speed)
    {
        mBaseAnim->SetSpeed(speed);
        mChannelAnim->SetSpeed(speed);
    }

    // 0x828459C8
    virtual void GetAttributes(Attributes &attributes, unsigned char f) const
    {
        SK8_MOD_offboard(if (::Mods::OffBoard::ChannelBlendAttributes(this, mBaseAnim, mChannelAnim, attributes, f)) return;) mBaseAnim->GetAttributes(attributes, f);  // MOD(offboard) H22: sk83 merges the channel's attributes
    }

    // 0x828459E8
    // The channel's attribute wins over the base animation's.
    virtual bool GetAttribute(const Util::FastString<30> &attName, Attribute &attribute, unsigned char f) const
    {
        if (mChannelAnim->GetAttribute(attName, attribute, f))
            return true;
        return mBaseAnim->GetAttribute(attName, attribute, f);
    }

    // 0x82845A78
    virtual bool SetAttributes(const SettableAtts &atts)
    {
        mBaseAnim->SetAttributes(atts);
        mChannelAnim->SetAttributes(atts);
        return true;
    }

    // 0x82845AF8
    virtual void DebugDump(int indentLevel, Anim::cAnimDebugDumper &dumper) const
    {
        dumper.DrawText(indentLevel, "ChannelBlend Base");
        mBaseAnim->DebugDump(indentLevel + 1, dumper);
        dumper.DrawText(indentLevel, "ChannelBlend Channel: Influence: %.4f Coeff: %.4f", mInfluence, mBlendCoef);
        mChannelAnim->DebugDump(indentLevel + 1, dumper);

        ++dumper.GetSummary().channels;
        ++dumper.GetSummary().total;
    }

private:
    ChannelBlend &operator=(const ChannelBlend &);
};

} // namespace AnimTree
} // namespace Anim

#endif // ANIM_ANIMTREE_CHANNELBLEND_H
