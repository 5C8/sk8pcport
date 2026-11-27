// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Anim::AnimTree::Clip: time update, attributes, blend poses and debug dump of the animation tree
/// leaf that plays one animation.

#include "clip.h"

#include "animproperty.h"
#include "attribute.h"
#include "blendposebuffer.h"
#include "anim/animdebugdumper.h"
#include "scaffold/core/confman/consolevar.h"

#include <string.h>

static cVarBoolRef cv_PrintMissingPoses("Animation", "cv_PrintMissingPoses", "Debug print missing poses", false, NULL);

namespace Anim {
namespace AnimTree {

namespace {

/// The status of an animation attribute in the last update (GetAttributeStatus), matched against
/// the flags GetAttribute and GetAttributes are given: one bit of the timing (kAttrStatusTimed,
/// kAttrStatusUntimed) and one of the activity (the other three).
enum
{
    kAttrStatusTimed = 1,           ///< it has a begin and an end time
    kAttrStatusUntimed = 2,         ///< it spans the whole animation (kAttributeFlagNoTimeRange)
    kAttrStatusActive = 4,          ///< the current time is in its time range
    kAttrStatusCrossed = 8,         ///< its time range was crossed by the update, but is left
    kAttrStatusInactive = 16,       ///< the update did not reach its time range

    kAttrStatusTimingMask = kAttrStatusTimed | kAttrStatusUntimed,
    kAttrStatusActivityMask = kAttrStatusActive | kAttrStatusCrossed | kAttrStatusInactive
};

} // namespace

/**
  \brief Advances the play time; past the end a looping clip wraps around (counting the loops), a
         non-looping one expires.
  \param dt        Elapsed time in seconds (not negative).
  \param AnimProp  Receives whether the clip expired or looped, and when.
*/
// 0x828473E0
void Clip::AddTime(float dt, AnimProperty *AnimProp)
{ SK8_MOD_offboard(if (Mods::OffBoard::ClipAddTimeByPhase(*this)) return;)  // MOD(offboard): phase-driven clips (sk83 0x82FE9A70)
#line 21
    XCORE_ASSERT_MSG(dt >= 0.0f, "Clip::AddTime - dt is negative");
    XCORE_ASSERT_MSG(mClipHeader != NULL, "Clip::AddTime - no handle");
    mTime += dt;
    const float length = GetLength();

    // Written as !(mTime > length) so the asserts below still test it (and NaN times expire).
    if (mTime <= length)
    {
        AnimProp->mHasExpiredOrLooped = false;
        AnimProp->mTimeToExpireOrLoop = length - mTime;
    }
    else if (!mLoopingAnim)
    {
#line 35
        XCORE_ASSERT(mTime > length);
        AnimProp->mHasExpiredOrLooped = true;
        AnimProp->mHasExpiredOrLoopedByTime = mTime - length;
    }
    else
    {
#line 41
        XCORE_ASSERT(mTime > length && mLoopingAnim);
        while (mTime > length && mLoopingAnim)
        {
            AnimProp->mHasExpiredOrLooped = true;
            AnimProp->mHasExpiredOrLoopedByTime = mTime - length;
            mTime -= length;
            if (++mNumLoops > 1)
            {
#line 52
                XCORE_PRINT("Anim", "The animation has looped more than once over a single addtime!\n");
            }
        }
    }
}

/**
  \brief Finds an attribute of the animation by name, if its status in the last update matches.
  \param attName  The attribute name.
  \param outAttr  Receives the attribute (times scaled to the clip's length).
  \param f        Status flags: one of the timing bits and one of the activity bits must match.
  \return         Whether a matching attribute was found.
*/
// 0x828531A0
bool Clip::GetAttribute(const Util::FastString<30> &attName, Attribute &outAttr, unsigned char f) const
{
    const unsigned char activityFlags = f & kAttrStatusActivityMask;
    const unsigned char timingFlags = f & kAttrStatusTimingMask;
    const AnimationData *data = static_cast<const AnimationData *>(mClipHeader->GetData());
    const unsigned int nbAttributes = data->GetNbAttributes();
    const Anim::AttributeHeader_ *attr = data->GetAttributes();

    for (unsigned int i = 0; i < nbAttributes; ++i, attr = attr->GetNext())
    {
        if (attr->GetName() == attName)
        {
            unsigned char status = GetAttributeStatus(attr);
            if ((activityFlags & status) != 0 && (timingFlags & status) != 0)
            {
                outAttr.Init(attr, mTime, GetLength(), status);
                return true;
            }
        }
    }
    return false;
}

/**
  \brief Appends the animation's attributes: those without a time range always, the others when
         their status in the last update matches the flags.
  \param attributes  The list to append to.
  \param f           Status flags: one of the timing bits and one of the activity bits must match.
*/
// 0x82879288
void Clip::GetAttributes(Attributes &attributes, unsigned char f) const
{
    const unsigned char activityFlags = f & kAttrStatusActivityMask;
    const unsigned char timingFlags = f & kAttrStatusTimingMask;
    const AnimationData *data = static_cast<const AnimationData *>(mClipHeader->GetData());
    const Anim::AttributeHeader_ *attr = data->GetAttributes();

    for (unsigned int i = data->GetNbAttributes(); i != 0; --i, attr = attr->GetNext())
    {
        if (attr->GetBeginTime() == -1.0f)
        {
            attributes.push_back(Attribute(attr, mTime, GetLength(), kAttrStatusActive));
        }
        else
        {
            unsigned char status = GetAttributeStatus(attr);
            if ((activityFlags & status) != 0 && (timingFlags & status) != 0)
                attributes.push_back(Attribute(attr, mTime, GetLength(), status));
        }
    }
}

/**
  \brief Pushes the blend pose keys for the current time: per blend pose part, the first key at or
         after the time, blended with the key before it; a stream without a key gets pose 0.
  \param buffer  The blend pose buffer.
*/
// 0x82861048
void Clip::EvalBlendPose(BlendPoseBuffer &buffer)
{
    const float time = GetTime();
    const AnimationData *data = static_cast<const AnimationData *>(mClipHeader->GetData());

    // Per stream: 1 once a key was pushed, -1 otherwise.
    int streamKeyed[MAX_BLENDPOSE_PARTS];
    for (int stream = 0; stream < MAX_BLENDPOSE_PARTS; ++stream)
        streamKeyed[stream] = -1;

    const int nbParts = data->GetNbBlendPoseParts();
    for (int part = 0; part < nbParts; ++part)
    {
        const BlendPosePart *blendPosePart = data->GetBlendPosePart(part);
        int stream = buffer.CreateStream(blendPosePart->GetPartName(), blendPosePart->GetMirrorPartName());
        const int nbKeys = blendPosePart->GetNbKeys();
        if (nbKeys == 0)
            continue;

        const PoseKey *keys = blendPosePart->GetKeys();
        for (int key = 0; key < nbKeys; ++key)
        {
            const PoseKey &currKey = keys[key];
            if (GetLength() * currKey.GetTimeInCurrentAnimation() >= time)
            {
                if (key - 1 >= 0)
                {
                    const PoseKey &prevKey = (&currKey)[-1];
                    buffer.PushPose(stream, prevKey.GetFrameInReferenceAnimation());
                    buffer.PushPose(stream, currKey.GetFrameInReferenceAnimation());
                    const float prevKeyTime = GetLength() * prevKey.GetTimeInCurrentAnimation();
                    const float keyTime = GetLength() * currKey.GetTimeInCurrentAnimation();
                    buffer.PushBlendCoef(stream, 1.0f - (keyTime - time) / (keyTime - prevKeyTime));
                    buffer.PushBlendCommand(stream, 2);
                }
                else
                {
                    buffer.PushPose(stream, currKey.GetFrameInReferenceAnimation());
                }

                // Only the first key at or after the time.
                key = nbKeys;
                streamKeyed[stream] = 1;
            }
        }
    }

    for (int stream = 0; stream < MAX_BLENDPOSE_PARTS; ++stream)
    {
        if (streamKeyed[stream] == -1)
            buffer.PushPose(stream, 0);
    }
}

/**
  \brief The status of an attribute in the last update (from the old time to the current time,
         wrapping around when the clip looped).
  \param attr  An attribute of the animation.
  \return      kAttrStatus flags: untimed, or timed and active, crossed or inactive.
*/
// 0x8283F680
unsigned char Clip::GetAttributeStatus(const Anim::AttributeHeader_ *attr) const
{
    if (attr->GetBeginTime() == -1.0f)
        return kAttrStatusUntimed | kAttrStatusActive;

    const float beginTime = GetLength() * attr->GetBeginTime();
    const float endTime = GetLength() * attr->GetEndTime();

    // Did the time span of the update reach the attribute's range? After a loop that span is the
    // end of the animation from the old time plus its start up to the current time.
    bool reached;
    if (mNumLoops == 0)
    {
        if (endTime <= mOldTime || beginTime > mTime)
            reached = false;
        else
            reached = true;
    }
    else if (endTime <= mOldTime && beginTime > mTime)
    {
        reached = false;
    }
    else
    {
        reached = true;
    }

    if (reached)
    {
#line 210
        XCORE_ASSERT(mNumLoops == 0 || (mNumLoops == 1 && mTime < mOldTime));
        if (mTime < beginTime || mTime > endTime)
            return kAttrStatusTimed | kAttrStatusCrossed;
        return kAttrStatusTimed | kAttrStatusActive;
    }
    return kAttrStatusTimed | kAttrStatusInactive;
}

/**
  \brief Writes the clip's animation name, and at the full levels its times, frames and speed.
  \param indentLevel  Indentation of the lines.
  \param dumper       The dumper (its dump level selects the output).
*/
// 0x82861310
void Clip::DebugDump(int indentLevel, Anim::cAnimDebugDumper &dumper) const
{
    char clipName[37];
    mClipHeader->mName.ToUpperString(clipName);

    const float speed = mBaseSpeed * mSpeed;
    const float time = mTime * speed;
    const float oldTime = mDebugPrintOldTime * speed;
    const float length = (mNbFrames - 1.0f) / mFps;
    const int frame = (int)(mFps * time);
    const int oldFrame = (int)(mFps * oldTime);
    const int nbFrames = (int)mNbFrames;

    switch (dumper.GetDumpLevel())
    {
        case Anim::cAnimDebugDumper::eAnimDebugDumpLevel_Full:
            dumper.DrawText(indentLevel, "Clip: %s", clipName);
            dumper.DrawText(indentLevel + 1, "Time: %.3f ( %d )  Old Time: %.3f ( %d ) Length: %.3f ( %d )", time, frame, oldTime, oldFrame, length, nbFrames);
            dumper.DrawText(indentLevel + 1, "Looping: %s  NumLoops: %d  Speed: %.3f  FPS:%.3f", mLoopingAnim ? "True" : "False", mDebugPrintNumLoops, speed, mFps);
            break;

        case Anim::cAnimDebugDumper::eAnimDebugDumpLevel_Full_Compact:
            dumper.DrawText(0, "Clip:%s %.2f(%d)/%.2f(%d)/%.2f(%d) %s%d %.1f", clipName, time, frame, oldTime, oldFrame, length, nbFrames, mLoopingAnim ? "T" : "F", mDebugPrintNumLoops, speed);
            break;

        default:
            dumper.DrawText(indentLevel, "Clip: %s", clipName);
            break;
    }

    ++dumper.GetSummary().clips;
    ++dumper.GetSummary().total;
}

} // namespace AnimTree
} // namespace Anim
