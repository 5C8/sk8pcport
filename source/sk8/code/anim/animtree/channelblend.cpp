// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ChannelBlend: blending a channel animation in and out over its base animation.

#include "channelblend.h"

#include "animproperty.h"
#include "blendposebuffer.h"
#include "rw/math/fpu/scalar.h"

namespace Anim {
namespace AnimTree {

/**
  \brief Starts the blend-out now, unless it has already started.
*/
// 0x8283F818
void ChannelBlend::BlendOutNow()
{
    if (mBlendOutTime == 0.0f)
    {
        mBlendOutEarly = true;
        mBlendOut = true;
    }
}

/**
  \brief Starts a blend-out of the given length now, unless one has already started.
  \param blendOutLength         Blend-out time in seconds.
  \param blendOutFromLastFrame  Hold the channel animation on its last frame while it blends out.
*/
// 0x8283F848
void ChannelBlend::BlendOutNow(float blendOutLength, bool blendOutFromLastFrame)
{
    if (mBlendOutTime == 0.0f)
    {
        mBlendOutLength = blendOutLength;
        mBlendOutFromLastFrame = blendOutFromLastFrame;
        mBlendOutEarly = true;
        mBlendOut = true;
    }
}

/**
  \brief Whether the channel is over.
  \return With a blend-out: whether it has finished. Without one: whether the channel animation, unless it
          cycles, has expired.
*/
// 0x8283F888
bool ChannelBlend::ChannelExpired() const
{
    if (mBlendOut)
        return mBlendOutTime >= mBlendOutLength;
    return !mCycle && mChannelExpired;
}

/**
  \brief Advances the base and channel animations and updates the blend coefficient.
  \param dt        Time step in seconds.
  \param AnimProp  Receives the base animation's playback state.
*/
// 0x82847608
void ChannelBlend::AddTime(float dt, AnimProperty *AnimProp)
{
#line 33
    XCORE_ASSERT_MSG(dt >= 0.0f, "ChannelBlend::AddTime - dt is negative");
    mBaseAnim->AddTime(dt, AnimProp);

    // The weights come from the blend times before this step.
    float blendInWeight = 1.0f;
    if (mBlendInLength > 0.0f && mBlendInTime < mBlendInLength)
    {
        float blendInRatio = mBlendInTime / mBlendInLength;
        mBlendInTime += dt;
        blendInWeight = rw::math::fpu::Clamp(blendInRatio, 0.0f, 1.0f);
    }

    // The blend-out starts early on request; otherwise, for a channel that does not cycle, once the channel
    // animation has expired (blending out from its last frame) or once less of it is left than the blend-out
    // takes.
    float blendOutWeight = 1.0f;
    float timeLeft = rw::math::fpu::Max(mChannelAnim->GetLength() - mChannelAnim->GetTime(), 0.0f);
    bool expiredOnLastFrame = mBlendOutFromLastFrame && mChannelExpired;
    bool endingSoon = !mBlendOutFromLastFrame && timeLeft < mBlendOutLength;
    if (mBlendOutLength > 0.0f && (mBlendOutEarly || (!mCycle && (expiredOnLastFrame || endingSoon))))
    {
        float blendOutRatio = mBlendOutTime / mBlendOutLength;
        mBlendOutTime += dt;
        blendOutWeight = rw::math::fpu::Clamp(1.0f - blendOutRatio, 0.0f, 1.0f);
    }

    mBlendCoef = rw::math::fpu::Clamp(rw::math::fpu::Min(blendInWeight, blendOutWeight) * mInfluence, 0.0f, 1.0f);

    // The channel animation holds its first frame while it blends in, and its last while it blends out, when the
    // channel asks for it.
    if ((!mBlendInToFirstFrame || mBlendInTime >= mBlendInLength) && (!mBlendOutFromLastFrame || mBlendOutTime <= 0.0f))
    {
        AnimProperty c2AnimProp;
        mChannelAnim->AddTime(dt, &c2AnimProp);
        mChannelExpired = c2AnimProp.mHasExpiredOrLooped;
    }
}

/**
  \brief Writes the base animation's pose tokens into buffer, then, while the channel has weight, the channel
         animation's blended over them.
  \param buffer  The buffer being built.
*/
// 0x828669A8
void ChannelBlend::EvalBlendPose(BlendPoseBuffer &buffer)
{
    mBaseAnim->EvalBlendPose(buffer);
    if (mBlendCoef > 0.0f)
    {
        // Recorded but never used in the shipped code.
        int nbTokens[MAX_BLENDPOSE_PARTS];
        for (int streamindex = 0; streamindex < MAX_BLENDPOSE_PARTS; streamindex++)
            nbTokens[streamindex] = buffer.GetNbTokens(streamindex);

        // The channel animation evaluates into a buffer of the other type, then gets blended into buffer.
        BlendPoseBuffer channelBuffer(buffer.GetAlternateBufferType());
        mChannelAnim->EvalBlendPose(channelBuffer);
        SK8_MOD_offboard(if (!::Mods::OffBoard::GestureBlendPose(this, buffer, channelBuffer, mBlendCoef)))  // MOD(offboard) H57: guards the next line: a carried board keeps its grip through a gesture
        buffer.Blend(channelBuffer, mBlendCoef);
    }
}

} // namespace AnimTree
} // namespace Anim
