// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SkaterAnimShared: reads the push timings and the wipeout recovery graph from the animations.

#include "skateranimshared.h"

#include "playbackdata.h"
#include "anim/animtree/animation.h"
#include "anim/animtree/attribute.h"
#include "state/content/skaterattributenames.h"
#include "rw/math/fpu/constants.h"
#include "rw/math/fpu/scalar.h"
#include "xcore/impl/assert.h"

// The asserts name the attribute types unqualified (ATT_REAL).
using namespace Anim::AnimTree;

namespace Sk8 {
namespace Skater {

/**
  \brief Reads the regular and the mongo push timings and builds the wipeout recovery graph.
  \param playbackData  The skater animation playback data.
*/
// 0x828794D8
void SkaterAnimShared::Init(const Anim::PlaybackData *playbackData)
{
    InitPushAttributes(playbackData, "R_PUSHLSP_HSTR_N_0_CYC1", "R_PUSHHSP_HSTR_N_0_CYC1", "R_PUSHLSP_LSTR_N_0_CYC1",
                       "R_PUSHHSP_LSTR_N_0_CYC1", mRegularPushAttributes);
    InitPushAttributes(playbackData, "R_PUSHLSP_HSTR_MONGO_0_CYC1", "R_PUSHHSP_HSTR_MONGO_0_CYC1",
                       "R_PUSHLSP_LSTR_MONGO_0_CYC1", "R_PUSHHSP_LSTR_MONGO_0_CYC1", mMongoPushAttributes);
    InitWipeoutRecoverGraph(playbackData);
}

/**
  \brief The recovery animation of the graph point closest to a fallen skater's lean and twist.
  \param lean   The skater's lean.
  \param twist  The skater's twist.
  \return       The name of the recovery animation.
*/
// 0x828486C0
const Util::FastString<36> &SkaterAnimShared::GetWipeoutRecoverAnim(float lean, float twist) const
{
    WipeoutRecoverGraph::const_iterator closest = mWipeoutRecoverGraph.begin();
    float closestDistanceSq = rw::math::fpu::MAX_FLOAT;

    for (WipeoutRecoverGraph::const_iterator it = mWipeoutRecoverGraph.begin(); it != mWipeoutRecoverGraph.end(); ++it)
    {
        const float leanDelta = lean - it->mLean;
        const float twistDelta = twist - it->mTwist;
        const float distanceSq = leanDelta * leanDelta + twistDelta * twistDelta;
        if (distanceSq < closestDistanceSq)
        {
            closestDistanceSq = distanceSq;
            closest = it;
        }
    }

    return closest->mAnim;
}

/**
  \brief Reads the timings of four push animations and the ranges of begin velocity and velocity
         change they cover.
  \param playbackData    The skater animation playback data.
  \param lsp_hst         The low speed push animation, HSTR variant.
  \param hsp_hst         The high speed push animation, HSTR variant.
  \param lsp_lst         The low speed push animation, LSTR variant.
  \param hsp_lst         The high speed push animation, LSTR variant.
  \param pushAttributes  Receives the timings.
*/
// 0x82871D90
void SkaterAnimShared::InitPushAttributes(const Anim::PlaybackData *playbackData, const Util::FastString<36> &lsp_hst, const Util::FastString<36> &hsp_hst, const Util::FastString<36> &lsp_lst, const Util::FastString<36> &hsp_lst, PushAttributes &pushAttributes)
{
    using rw::math::fpu::Min;
    using rw::math::fpu::Max;

    GetPushAttributesForAnim(playbackData, lsp_hst, pushAttributes.mLength_lsp_hst, pushAttributes.mVel_b_lsp_hst, pushAttributes.mVel_e_lsp_hst);
    GetPushAttributesForAnim(playbackData, hsp_hst, pushAttributes.mLength_hsp_hst, pushAttributes.mVel_b_hsp_hst, pushAttributes.mVel_e_hsp_hst);
    GetPushAttributesForAnim(playbackData, lsp_lst, pushAttributes.mLength_lsp_lst, pushAttributes.mVel_b_lsp_lst, pushAttributes.mVel_e_lsp_lst);
    GetPushAttributesForAnim(playbackData, hsp_lst, pushAttributes.mLength_hsp_lst, pushAttributes.mVel_b_hsp_lst, pushAttributes.mVel_e_hsp_lst);

    pushAttributes.mVel_b_min = Min(Min(pushAttributes.mVel_b_lsp_hst, pushAttributes.mVel_b_hsp_hst),
                                    Min(pushAttributes.mVel_b_lsp_lst, pushAttributes.mVel_b_hsp_lst));
    pushAttributes.mVel_b_max = Max(Max(pushAttributes.mVel_b_lsp_hst, pushAttributes.mVel_b_hsp_hst),
                                    Max(pushAttributes.mVel_b_lsp_lst, pushAttributes.mVel_b_hsp_lst));

    // Velocity change over each push.
    const float dv_lsp_hst = pushAttributes.mVel_e_lsp_hst - pushAttributes.mVel_b_lsp_hst;
    const float dv_hsp_hst = pushAttributes.mVel_e_hsp_hst - pushAttributes.mVel_b_hsp_hst;
    const float dv_lsp_lst = pushAttributes.mVel_e_lsp_lst - pushAttributes.mVel_b_lsp_lst;
    const float dv_hsp_lst = pushAttributes.mVel_e_hsp_lst - pushAttributes.mVel_b_hsp_lst;
    pushAttributes.mDv_min = Min(Min(dv_lsp_hst, dv_hsp_hst), Min(dv_lsp_lst, dv_hsp_lst));
    pushAttributes.mDv_max = Max(Max(dv_lsp_hst, dv_hsp_hst), Max(dv_lsp_lst, dv_hsp_lst));
}

/**
  \brief Reads a push animation's length and its begin and end velocity attributes.
  \param playbackData  The skater animation playback data.
  \param animName      The push animation.
  \param animLength    Receives the animation's length.
  \param beginVel      Receives the begin velocity (HSTR or LSTR attribute); unchanged if it has none.
  \param endVel        Receives the end velocity; unchanged if it has none.
*/
// 0x82870430 (#line: the asserts report lines 95 and 100, as in the binary)
void SkaterAnimShared::GetPushAttributesForAnim(const Anim::PlaybackData *playbackData, const Util::FastString<36> &animName, float &animLength, float &beginVel, float &endVel)
{
    PoolStack<Animation> tree(256, 256, kMemCategory_Anim, 0, "Push Attributes Temp Tree");
    Animation *anim = playbackData->GetAnimTree(tree, animName, NULL);
    animLength = anim->GetLength();

    Attributes atts;
    anim->GetAttributes(atts, 15);
    const Attributes::const_iterator end = atts.end();
    for (Attributes::const_iterator it = atts.begin(); it != end; ++it)
    {
        if (it->GetName() == HStr_Vel_BName || it->GetName() == LStr_Vel_BName)
        {
#line 95
            XCORE_ASSERT((*it).GetType() == ATT_REAL);
            beginVel = it->AsReal();
        }
        if (it->GetName() == Vel_EName)
        {
            XCORE_ASSERT((*it).GetType() == ATT_REAL);
            endVel = it->AsReal();
        }
    }
}

/**
  \brief Builds the wipeout recovery graph: the lean and twist each recovery animation gets up from.

  A recovery animation with a non-zero twist is added a second time with the twist one turn
  closer to zero, so that GetWipeoutRecoverAnim finds it from either side.
  \param playbackData  The skater animation playback data.
*/
// 0x82873110 (#line: the asserts report lines 140 and 145, as in the binary)
void SkaterAnimShared::InitWipeoutRecoverGraph(const Anim::PlaybackData *playbackData)
{
    const Util::FastString<36> animNames[NUM_WIPEOUTRECOVER_ANIMS] =
    {
        "W_RECOVERY_ONBACKFACE_N_0_N",
        "W_RECOVERY_ONBACKLGUT_N_0_N",
        "W_RECOVERY_ONBACKLSPRAWL_N_0_N",
        "W_RECOVERY_ONBACKRFACE_N_0_N",
        "W_RECOVERY_ONBACKRSPRAWL_N_0_N",
        "W_RECOVERY_ONBACKSPRAWL_N_0_N",
        "W_RECOVERY_ONFRONT_N_0_N",
        "W_RECOVERY_ONLEFT_N_0_N",
        "W_RECOVERY_ONRIGHT_N_0_N",
        "W_RECOVERY_ONRIGHT_N_0_N"      // twice in the binary
    };

    PoolStack<Animation> tree(256, 256, kMemCategory_Anim, 0, "WipeoutRecover Temp Tree");
    for (int i = 0; i < NUM_WIPEOUTRECOVER_ANIMS; ++i)
    {
        tree.Clear();
        Animation *anim = playbackData->GetAnimTree(tree, animNames[i], NULL);

        float lean = 0.0f;
        float twist = 0.0f;
        Attributes atts;
        anim->GetAttributes(atts, 15);
        const Attributes::const_iterator end = atts.end();
        for (Attributes::const_iterator attIt = atts.begin(); attIt != end; ++attIt)
        {
            if (attIt->GetName() == LeanName)
            {
#line 140
                XCORE_ASSERT((*attIt).GetType() == ATT_REAL);
                lean = attIt->AsReal();
            }
            else if (attIt->GetName() == TwistName)
            {
                XCORE_ASSERT((*attIt).GetType() == ATT_REAL);
                twist = attIt->AsReal();
            }
        }

        mWipeoutRecoverGraph.push_back(WipeoutRecoverGraphPoint(lean, twist, animNames[i]));

        if (twist > 0.0f)
            mWipeoutRecoverGraph.push_back(WipeoutRecoverGraphPoint(lean, twist - rw::math::fpu::TWO_PI, animNames[i]));
        else if (twist < 0.0f)
            mWipeoutRecoverGraph.push_back(WipeoutRecoverGraphPoint(lean, twist + rw::math::fpu::TWO_PI, animNames[i]));
    }
}

} // namespace Skater
} // namespace Sk8
