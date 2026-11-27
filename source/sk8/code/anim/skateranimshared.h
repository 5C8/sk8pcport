// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Skater::SkaterAnimShared: skater animation data shared by all skaters (push timings, wipeout recovery graph).

#ifndef ANIM_SKATERANIMSHARED_H
#define ANIM_SKATERANIMSHARED_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/fixed_vector.h"
#include "scaffold/util/FastString.h"

namespace Anim {

class PlaybackData;

} // namespace Anim

namespace Sk8 {
namespace Skater {

/// Timing of the four push animations (low and high speed, LSP/HSP, each in its HSTR and LSTR variant): their
/// lengths and begin and end velocities, read from the animations' attributes, and the begin velocity and velocity
/// change ranges they cover.
struct PushAttributes
{
    float mLength_lsp_hst;
    float mVel_b_lsp_hst;
    float mVel_e_lsp_hst;
    float mLength_hsp_hst;
    float mVel_b_hsp_hst;
    float mVel_e_hsp_hst;
    float mLength_lsp_lst;
    float mVel_b_lsp_lst;
    float mVel_e_lsp_lst;
    float mLength_hsp_lst;
    float mVel_b_hsp_lst;
    float mVel_e_hsp_lst;
    float mVel_b_min;
    float mVel_b_max;
    float mDv_min;
    float mDv_max;

    /**
      \brief All lengths and velocities zero.
    */
    // 0x82A3AAD0
    PushAttributes()
    : mLength_lsp_hst(0.0f),
      mVel_b_lsp_hst(0.0f),
      mVel_e_lsp_hst(0.0f),
      mLength_hsp_hst(0.0f),
      mVel_b_hsp_hst(0.0f),
      mVel_e_hsp_hst(0.0f),
      mLength_lsp_lst(0.0f),
      mVel_b_lsp_lst(0.0f),
      mVel_e_lsp_lst(0.0f),
      mLength_hsp_lst(0.0f),
      mVel_b_hsp_lst(0.0f),
      mVel_e_hsp_lst(0.0f),
      mVel_b_min(0.0f),
      mVel_b_max(0.0f),
      mDv_min(0.0f),
      mDv_max(0.0f)
    {
    }
};

/// Skater animation data shared by every skater, read once from the animation playback data (Init): the push
/// timings of the regular and the mongo push animations and the wipeout recovery graph, from which
/// GetWipeoutRecoverAnim picks the recovery animation closest to a fallen skater's lean and twist.
class SkaterAnimShared
{
public:
    /// A point of the wipeout recovery graph: the lean and twist the recovery animation mAnim gets up from.
    struct WipeoutRecoverGraphPoint
    {
        float mLean;
        float mTwist;
        Util::FastString<36> mAnim;

        /**
          \brief A graph point.
          \param lean   Lean of the fallen skater the animation recovers from.
          \param twist  Twist of the fallen skater the animation recovers from.
          \param anim   Name of the recovery animation.
        */
        // 0x8285A908
        WipeoutRecoverGraphPoint(float lean, float twist, const Util::FastString<36> &anim)
        : mLean(lean),
          mTwist(twist),
          mAnim(anim)
        {
        }

        WipeoutRecoverGraphPoint();
    };

    enum
    {
        NUM_WIPEOUTRECOVER_ANIMS = 10,
    };

    typedef eastl::fixed_vector<SkaterAnimShared::WipeoutRecoverGraphPoint,10,1,eastl::allocator> WipeoutRecoverGraph;
private:
    PushAttributes mRegularPushAttributes;
    PushAttributes mMongoPushAttributes;
    eastl::fixed_vector<SkaterAnimShared::WipeoutRecoverGraphPoint,10,1,eastl::allocator> mWipeoutRecoverGraph;

public:
    /**
      \brief Zero push timings and an empty recovery graph (filled by Init).
    */
    // 0x82A4A538
    SkaterAnimShared()
    {
    }

    /**
      \brief Frees the recovery graph's storage if it outgrew the fixed buffer.
    */
    // 0x82A47980
    ~SkaterAnimShared()
    {
    }

    void Init(const Anim::PlaybackData *playbackData);

    /**
      \brief The push timings of the regular or the mongo push animations.
      \param getRegular  true: regular push, false: mongo push.
      \return            The push attributes.
    */
    // 0x8302FF18
    const PushAttributes &GetPushAttributes(bool getRegular) const
    {
        if (getRegular)
            return mRegularPushAttributes;
        return mMongoPushAttributes;
    }

    const Util::FastString<36> &GetWipeoutRecoverAnim(float lean, float twist) const;

private:
    void InitPushAttributes(const Anim::PlaybackData *playbackData, const Util::FastString<36> &lsp_hst, const Util::FastString<36> &hsp_hst, const Util::FastString<36> &lsp_lst, const Util::FastString<36> &hsp_lst, PushAttributes &pushAttributes);

    void GetPushAttributesForAnim(const Anim::PlaybackData *playbackData, const Util::FastString<36> &animName, float &animLength, float &beginVel, float &endVel);

    void InitWipeoutRecoverGraph(const Anim::PlaybackData *playbackData);
};

} // namespace Skater
} // namespace Sk8

#endif // ANIM_SKATERANIMSHARED_H
