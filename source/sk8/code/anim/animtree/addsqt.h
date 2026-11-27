// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AddSQT, the animation tree node that adds one animation's pose on top of another's.

#ifndef ANIM_ANIMTREE_ADDSQT_H
#define ANIM_ANIMTREE_ADDSQT_H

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

/// Animation tree node that adds operand B's pose to operand A's (the command system's AddSQT). One
/// operand, the motion operand, drives time, length, attributes and the blend pose; time and speed
/// are set on both.
class AddSQT : public Animation
{
public:
    enum MotionOperand
    {
        OperandA = 0,
        OperandB = 1,
    };

private:
    Animation *mOperandA;
    Animation *mOperandB;
    Animation *mMotionOperand;

public:
    // 0x828440F8
    AddSQT()
    {
    }

    // 0x82844110
    virtual ~AddSQT()
    {
    }

    /**
      \brief Sets the two operands and which of them drives the motion.
    */
    // 0x8283D578 (#line: the asserts report lines 57 and 58, as in the binary)
    void Init(Animation *operandA, Animation *operandB, AddSQT::MotionOperand motionOperand)
    {
#line 57
        XCORE_ASSERT_MSG(operandA != NULL, "Anim::Error: trying to initialisation an AddSQT node with a null animation");
        XCORE_ASSERT_MSG(operandB != NULL, "Anim::Error: trying to initialisation an AddSQT node with a null animation");
        mOperandA = operandA;
        mOperandB = operandB;

        if (motionOperand == OperandA)
            mMotionOperand = operandA;
        else
            mMotionOperand = operandB;
    }

    Animation *GetMotionOperand();

    /// The operand that is not the motion operand.
    // 0x82DF2BE8
    Animation *GetPoseOperand()
    {
        if (mMotionOperand == mOperandA)
            return mOperandB;
        return mOperandA;
    }

    // 0x82844250 (#line: the assert reports line 84)
    virtual void AddTime(float dt, AnimProperty *AnimProp)
    {
#line 84
        XCORE_ASSERT_MSG(dt >= 0.0f, "AddSQT::AddTime - dt is negative");
        mMotionOperand->AddTime(dt, AnimProp);
    }

    /// Evaluates both operands, then adds B to A; the command system takes the trajectory from A
    /// when A is the motion operand.
    // 0x82844198
    virtual void Eval(const tAnimationEvalParams &params, bool doEval)
    {
        mOperandA->Eval(params, doEval);
        mOperandB->Eval(params, doEval);

        if (doEval)
            params.ACS->AddSQT(mMotionOperand == mOperandA);
    }

    // 0x82844230
    virtual void EvalBlendPose(BlendPoseBuffer &buffer)
    {
        mMotionOperand->EvalBlendPose(buffer);
    }

    // 0x828442E8
    virtual float GetLength() const
    {
        return mMotionOperand->GetLength();
    }

    // 0x82844308
    virtual float GetTime() const
    {
        return mMotionOperand->GetTime();
    }

    // 0x82844328
    virtual void SetTime(float time)
    {
        mOperandA->SetTime(time);
        mOperandB->SetTime(time);
    }

    // 0x828443A0
    virtual void SetSpeed(float speed)
    {
        mOperandA->SetSpeed(speed);
        mOperandB->SetSpeed(speed);
    }

    // 0x82844418
    virtual void GetAttributes(Attributes &attributes, unsigned char f) const
    {
        mMotionOperand->GetAttributes(attributes, f);
    }

    // 0x82844438
    virtual bool GetAttribute(const Util::FastString<30> &attName, Attribute &attribute, unsigned char f) const
    {
        return mMotionOperand->GetAttribute(attName, attribute, f);
    }

    // 0x82844458
    virtual bool SetAttributes(const SettableAtts &atts)
    {
        return mMotionOperand->SetAttributes(atts);
    }

    // 0x82844478
    virtual void DebugDump(int indentLevel, Anim::cAnimDebugDumper &dumper) const
    {
        dumper.DrawText(indentLevel, "Add SQT");
        mOperandA->DebugDump(indentLevel + 1, dumper);
        mOperandB->DebugDump(indentLevel + 1, dumper);

        ++dumper.GetSummary().adds;
        ++dumper.GetSummary().total;
    }
};

} // namespace AnimTree
} // namespace Anim

#endif // ANIM_ANIMTREE_ADDSQT_H
