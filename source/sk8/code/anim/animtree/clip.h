// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Anim::AnimTree::Clip: the animation tree leaf that plays one animation of the database.

#ifndef ANIM_ANIMTREE_CLIP_H
#define ANIM_ANIMTREE_CLIP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "animation.h"
#include "animationevalparams.h"
#include "anim/shared/animformats.h"
#include "animcmd/animcommandsystem.h"
#include "rw/math/fpu/scalar.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/print.h"

namespace Anim {
namespace AnimTree {

class AnimProperty;
class Attribute;
class Attributes;
class BlendPoseBuffer;
struct tAnimationEvalParams;

} // namespace AnimTree

struct AttributeHeader_;
struct DataHeaderSt;
class cAnimDebugDumper;

namespace AnimTree {

/// Plays one animation (an HT_ANIMATION item of the database, mClipHeader): keeps the play time
/// in seconds at the clip's speed (mSpeed times the animation's base speed), counts the loops of
/// looping animations, and on Eval asks the anim command system to fetch the frames between the
/// previous and the current time.
class Clip : public Animation
{
    float mDebugPrintOldTime;
    int mDebugPrintNumLoops;
    const Anim::DataHeaderSt *mClipHeader;
    float mSpeed;
    float mLength;
    float mTime;
    float mOldTime;
    int mNumLoops;
    float mNbFrames;
    bool mLoopingAnim;
    float mFps;
    float mBaseSpeed;

public:
    Clip();

    // 0x828448E8
    virtual ~Clip()
    {
    }

    void Init(const Anim::DataHeaderSt *hdr, float speed, float time);

    virtual void AddTime(float dt, AnimProperty *AnimProp);

    virtual void Eval(const tAnimationEvalParams &params, bool doEval);

    virtual void EvalBlendPose(BlendPoseBuffer &buffer);

    virtual float GetLength() const;

    virtual float GetTime() const;

    virtual void SetTime(float time);

    virtual void SetSpeed(float speed);

    virtual void GetAttributes(Attributes &attributes, unsigned char f) const;

    virtual bool GetAttribute(const Util::FastString<30> &attName, Attribute &outAttr, unsigned char f) const;

    // 0x82844900
    virtual bool SetAttributes(const SettableAtts &atts)
    {
        return false;
    }

    // 0x8283D7A0
    /// Sets the time to ratio (0..1) of the length.
    void SetTimeRatio(float ratio)
    {
        SetTime(GetLength() * ratio);
    }

    // 0x8283D818
    /// \return  The time as a ratio (0..1) of the length.
    float GetTimeRatio() const
    {
        return GetTime() / GetLength();
    }

    float FrameToTime(float frame) const;

    // 0x82E8CBB8
    /// Sets the time to the one of frame (0 .. number of frames - 1). Its assert reports line 51.
#line 49
    void SetFrame(unsigned int frame)
    {
        XCORE_ASSERT(frame < (unsigned int)mNbFrames);
        SetTimeRatio((float)frame / (mNbFrames - 1.0f));
    }

    // 0x82E8CCB0
    unsigned int GetNbFrames()
    {
        return (unsigned int)mNbFrames;
    }

    virtual void DebugDump(int indentLevel, Anim::cAnimDebugDumper &dumper) const;

private: SK8_MOD_offboard(friend struct ::Mods::OffBoard::Access;)  // MOD(offboard): private access for the mod (no members added)
    unsigned char GetAttributeStatus(const Anim::AttributeHeader_ *attr) const;
};

// The members below are defined after the class as in the original header: they sit on its lines
// (PDB lines 104-205), where the asserts report them.

// 0x82844870
#line 103
inline Clip::Clip()
: mDebugPrintOldTime(0.0f),
  mDebugPrintNumLoops(0),
  mClipHeader(NULL),
  mSpeed(0.0f),
  mLength(0.0f),
  mTime(0.0f),
  mOldTime(0.0f),
  mNumLoops(0),
  mNbFrames(0.0f),
  mLoopingAnim(false),
  mFps(30.0f),
  mBaseSpeed(1.0f)
{
}

/**
  \brief Starts playing an animation.
  \param hdr    The animation's database item (HT_ANIMATION).
  \param speed  Play speed, relative to the animation's base speed (> 0).
  \param time   Start time in seconds (0 .. GetLength()).
*/
// 0x82844AC8
#line 108
inline void Clip::Init(const Anim::DataHeaderSt *hdr, float speed, float time)
{
    XCORE_ASSERT_MSG(hdr != NULL, "Clip::Clip - no handle");
    XCORE_ASSERT_MSG(speed > 0.0f, "Clip::Clip - speeds must be positive");

    const AnimationData *data = static_cast<const AnimationData *>(hdr->GetData());

    mClipHeader = hdr;
    mNbFrames = data->GetNbFrames();
    mLoopingAnim = data->IsLooping();
    mFps = data->GetFPS();
    mBaseSpeed = data->GetBaseSpeed();
    mNumLoops = 0;
    mOldTime = time;

    SetSpeed(speed);
    SetTime(time);

    mLength = FrameToTime(mNbFrames - 1.0f);    // the time of the last frame

    XCORE_ASSERT_MSG(time >= 0.0f && time <= GetLength(), "Clip::Clip - time is not valid");
}

/**
  \brief Fetches the frames played since the last update (from the old time to the current time,
         both clamped to the animation and at the clip's speed) through the anim command system.
  \param params  The evaluation's command system and fetch mode; UpdateOldTime starts the next
                 update at the current time.
  \param doEval  false skips the fetch (the times are still updated).
*/
// 0x82844C80
#line 132
inline void Clip::Eval(const tAnimationEvalParams &params, bool doEval)
{
    XCORE_ASSERT_MSG(mClipHeader != NULL, "Clip::Eval - no handle");

    const float speed = mBaseSpeed * mSpeed;
    const float length = (mNbFrames - 1.0f) / mFps;
    float startTime = rw::math::fpu::Clamp(mOldTime * speed, 0.0f, length);
    float endTime = rw::math::fpu::Clamp(GetTime() * speed, 0.0f, length);

    // Without a loop since the last update, time only moves forward.
    if (mNumLoops == 0 && startTime > endTime)
        startTime = endTime;

    if (doEval)
        params.ACS->Fetch(mClipHeader->mPadding, startTime, endTime, mNumLoops, params.BlendFrames);

    mDebugPrintOldTime = mOldTime;
    mDebugPrintNumLoops = mNumLoops;

    if (params.UpdateOldTime)
    {
        mOldTime = mTime;
        mNumLoops = 0;
    }
}

// 0x82844980
#line 168
inline float Clip::GetLength() const
{
    return mLength;
}

/**
  \brief Converts a frame number to the time it plays at (at the clip's speed).
  \param frame  Frame number.
  \return       Its time in seconds.
*/
// 0x8283D890
#line 175
inline float Clip::FrameToTime(float frame) const
{
    XCORE_ASSERT_MSG(mSpeed != 0.0f && mBaseSpeed != 0.0f, "Clip::GetLength - Division by 0");
    return frame / (mBaseSpeed * mFps * mSpeed);
}

/// \return  The play time, at most the length.
// 0x82844E08
#line 183
inline float Clip::GetTime() const
{
    return rw::math::fpu::Min(GetLength(), mTime);
}

/**
  \brief Changes the play speed, keeping the current and old times on the same frames.
  \param speed  Play speed, relative to the animation's base speed (> 0).
*/
// 0x82844990
#line 189
inline void Clip::SetSpeed(float speed)
{
    XCORE_ASSERT_MSG(speed > 0.0f, "Clip::SetSpeed - speeds must be positive");
    const float oldSpeed = mSpeed * mBaseSpeed;
    const float frameTime = oldSpeed * mTime;
    const float frameOldTime = oldSpeed * mOldTime;
    mSpeed = speed;
    XCORE_ASSERT_MSG(mSpeed != 0.0f, "Clip::SetSpeed - Division by 0");

    const float timeScale = 1.0f / (mSpeed * mBaseSpeed);
    mTime = timeScale * frameTime;
    mOldTime = timeScale * frameOldTime;
    mLength = FrameToTime(mNbFrames - 1.0f);
}

/**
  \brief Moves the play time (the old time too: no frames are fetched in between).
  \param time  Time in seconds (>= 0; past the length only warns).
*/
// 0x82844E60
#line 204
inline void Clip::SetTime(float time)
{
    XCORE_ASSERT_MSG(time >= 0.0f, "Clip::SetTime - times must be positive");

    // A time past the end is kept (GetTime clamps it), with a warning.
    if (time > GetLength())
    {
#line 214
        XCORE_PRINT("Anim", "Warning: Setting time on an animation that has expired");
    }

    mTime = time;
    mOldTime = time;
    mNumLoops = 0;
}

} // namespace AnimTree
} // namespace Anim

#endif // ANIM_ANIMTREE_CLIP_H
