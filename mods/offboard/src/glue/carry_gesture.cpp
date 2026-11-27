// glue/carry_gesture.cpp - hook H55: gestures while the board is carried (session 34).
//
// Skate 1's gestures (D-pad: CharacterGesture, MotionGraphBehaviours.cpp; a root behaviour of the motion graph, so it runs
// off board too) play the gesture set's two-handed animation on the gesture channel when both hands are free, else the
// one-handed Left / Right animation on the free hand's channel: the left channel while the front-side hand is free
// (GrabState mFsHandBusy), the right channel while the back-side hand is free (mBsHandBusy). Grabs mark their hand busy
// with the HandBusy behaviour. Off board nothing did, so a gesture with the board in the hand played the two-handed
// animation and took the carrying arm off the board.
// User decision (session 34): gestures still play while carrying, with Skate 1's own one-handed animation on the free hand;
// the board hand keeps its grip. So while the board is held the carrying hand counts as busy for CharacterGesture only
// (Skate 1's GrabState is not touched: the off-board graph classes read it, sk83_anim_iface.h).
// Which channel: SkateboardController::HoldSkateboard (sk83 0x83055010, port/src/physsystems/skateboardcontroller.cpp) puts the
// board in the skeleton's left hand when the animation is mirrored, else the right, i.e. always the animation's right
// hand; a mirrored skater's one-handed clips are mirrored too, so the right channel (and the two-handed one) is the one
// that moves the carrying arm in both cases, and the left channel the free arm.
// OFFBOARD_TEST_OLDGESTURE=1: Skate 1's choice (both hands free off board), for A / B.

#include "glue/player.h"
#include "glue/mod_state.h"
#if defined(SK8_MOD_OFFBOARD_PORT) && SK8_MOD_OFFBOARD_PORT
#include "glue/player_systems.h"
#endif

#include "glue/access.h"

#include "anim/animtree/blendposebuffer.h"
#include "entity/actor.h"
#include "entity/entity.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_state.h"

#include "sk8pc/log.h"

#include <stdio.h>
#include <stdlib.h>

namespace Mods {
namespace OffBoard {

// H55 MotionGraphBehaviours.cpp CharacterGesture::Update: the gesture channels the carried board blocks, bit 0 = the
// right (back-side) channel, bit 1 = the left (front-side) one; 0 = none (on board, not held, the mod off).
int GestureBoardHands(const ::Sk8::Entity *entity)
{
    static const bool old = getenv("OFFBOARD_TEST_OLDGESTURE") != NULL;
    if (old || entity == NULL || !Active())
        return 0;
    const Player *p = NULL;
    for (int i = 0; i < kMaxPlayers && p == NULL; ++i)
    {
        const Player &c = Players()[i];
        if (c.used && c.actor != NULL && static_cast<const ::Sk8::Entity *>(c.actor) == entity)
            p = &c;
    }
    if (p == NULL || p->s1PhysOut == NULL)
        return 0;
    const int state = static_cast<int>(GetPhysOutVar(p->s1PhysOut, State, PhysicsState));
    if (!IsModState(state) || !p->offBoard.mIsHoldingSkateboard)
        return 0;
    // the board is in the animation's right hand (HoldSkateboard: skeleton left when mirrored, else right)
    return 1;
}

// H57 anim/animtree/channelblend.cpp ChannelBlend::EvalBlendPose: guards `buffer.Blend(channelBuffer, mBlendCoef)`.
// Session 37b (user: "during a gesture the hand holding the board loses its grip during the gesture (the hand gets into a
// default pose) the grip on the board should be held throughout the gesture"). Skate 1's hands and face are blend-pose
// token streams (BlendPoseBuffer, one per part: LeftHand / RightHand / Face). A channel blends every stream its animation
// evaluates over the animation below, and Skate 1's one-handed gesture clips (B_GSTR_*_LEFT / _RIGHT) key both hands:
// the busy hand with pose 0 (the default open hand). OFFBOARD_TRACE_GRIP (g_g_gdiag / g_r_gdiag): GestureLeft, base
// board hand K45 (Skate 3's deck grip, H54), channel board hand K0 at coefficient 1 for the whole gesture: the carried
// board was held by an open hand. (On board Skate 1 picks the one-handed clip only while the other hand grabs.)
// Here, for a gesture channel of a skater carrying the board (GestureBoardHands), the stream of the hand that holds it
// (SkateboardController mHandHoldingSkateboard: the skeleton's left when the animation is mirrored, else the right; at
// this level the streams carry the skeleton's names, g_r_gdiag) is left out of the blend, so it keeps the grip of the
// animation below; the other streams blend as Skate 1's Blend
// (anim/animtree/blendposebuffer.cpp, same tokens and order). NOT RETAIL (H55's one-handed gestures are the user's
// choice). OFFBOARD_TEST_OLDGRIP=1: Skate 1's Blend (A / B).
bool GestureBlendPose(const ::Anim::AnimTree::ChannelBlend *node, ::Anim::AnimTree::BlendPoseBuffer &buffer,
                      ::Anim::AnimTree::BlendPoseBuffer &channel, float coef)
{
#if defined(SK8_MOD_OFFBOARD_PORT) && SK8_MOD_OFFBOARD_PORT
    using ::Anim::AnimTree::BlendPoseBuffer;
    static const bool old = getenv("OFFBOARD_TEST_OLDGRIP") != NULL;
    if (old || node == NULL || !Active())
        return false;
    static const Util::FastString<36> kChannels[3] = { Util::FastString<36>("GestureLeft"), Util::FastString<36>("GestureRight"),
                                                       Util::FastString<36>("GestureBoth") };
    const Player *p = NULL;
    int which = -1;
    for (int i = 0; i < kMaxPlayers && p == NULL; ++i)
    {
        const Player &c = Players()[i];
        if (!c.used || c.actor == NULL || c.systems == NULL || c.systems->skateboardController == NULL ||
            GestureBoardHands(c.actor) == 0)
            continue;
        ::Sk8::Skater::ISkaterAnim *ia = NULL;
        if (!c.actor->QueryInterface(&ia) || ia == NULL)
            continue;
        const ::Sk8::Skater::SkaterAnim *sa = static_cast<const ::Sk8::Skater::SkaterAnim *>(ia);
        for (int k = 0; k < 3; ++k)
            if (Access::ChannelNode(*sa, kChannels[k]) == node)
            {
                p = &c;
                which = k;
                break;
            }
    }
    if (p == NULL)
        return false;
    typedef OBP::SkateboardController SBC;
    // mHandHoldingSkateboard (private; +0x1A8, SK3_CHECK_OFFSET in skateboardcontroller.h)
    const int hand = *reinterpret_cast<const int *>(reinterpret_cast<const char *>(p->systems->skateboardController) + 0x1A8);
    if (hand != SBC::eHandDriveLeft && hand != SBC::eHandDriveRight)
        return false;
    static const Util::FastString<36> kLeftHand("LeftHand"), kRightHand("RightHand");   // Skater::Skeleton::szLeftHand / szRightHand
    const Util::FastString<36> &boardHand = hand == SBC::eHandDriveLeft ? kLeftHand : kRightHand;

    // OFFBOARD_TRACE_GRIP=1 (test only): the channel's and the animation's streams before the blend, the board hand's after
    static const int trace = getenv("OFFBOARD_TRACE_GRIP") ? 1 : 0;
    char line[1400];
    int n = 0;
    if (trace)
        n = sprintf(line, "[offboard] grip u=%d ch=%d coef=%.3f hand=%d", p->s1Ppi ? (int)p->s1Ppi->mUpdateCount : -1, which, coef, hand);
    for (int pass = 0; trace && pass < 2; ++pass)
    {
        BlendPoseBuffer &b = pass == 0 ? channel : buffer;
        n += sprintf(line + n, pass == 0 ? " | chan" : " | base");
        for (int st = 0; st < b.GetNbStreams() && n < 1000; ++st)
        {
            char name[37];
            b.GetStreamName(st).ToUpperString(name);
            n += sprintf(line + n, " %s:", name);
            const unsigned int *t = b.GetStream(st);
            for (int i = 0; i < b.GetNbTokens(st) && n < 1000; ++i)
            {
                if (BlendPoseBuffer::GET_TYPE(t[i]) == BlendPoseBuffer::KEY)
                    n += sprintf(line + n, "K%d,", BlendPoseBuffer::GET_POSE(t[i]));
                else if (BlendPoseBuffer::GET_TYPE(t[i]) == BlendPoseBuffer::BLENDCOEF)
                    n += sprintf(line + n, "c%.2f,", BlendPoseBuffer::GET_COEF(t[i]));
                else
                    n += sprintf(line + n, "B%u,", BlendPoseBuffer::GET_NBLEND(t[i]));
            }
        }
    }

    // Skate 1's BlendPoseBuffer::Blend (anim/animtree/blendposebuffer.cpp) but for the board hand's stream
    for (int st = 0; st < channel.GetNbStreams(); ++st)
    {
        const Util::FastString<36> &partname = channel.GetStreamName(st);
        int dst = buffer.GetStreamIndex(partname);
        bool blend = true;
        if (dst < 0)
        {
            dst = buffer.CreateStream(partname, channel.GetMirrorStreamName(st));
            blend = false;
        }
        else if (partname == boardHand)
            continue;   // the grip of the animation below stays
        const unsigned int *t = channel.GetStream(st);
        const int nb = channel.GetNbTokens(st);
        for (int i = 0; i < nb; ++i)
        {
            switch (BlendPoseBuffer::GET_TYPE(t[i]))
            {
            case BlendPoseBuffer::KEY: buffer.PushPose(dst, BlendPoseBuffer::GET_POSE(t[i])); break;
            case BlendPoseBuffer::BLENDCOEF: buffer.PushBlendCoef(dst, BlendPoseBuffer::GET_COEF(t[i])); break;
            case BlendPoseBuffer::BLENDN: buffer.PushBlendCommand(dst, BlendPoseBuffer::GET_NBLEND(t[i])); break;
            }
        }
        if (blend)
        {
            buffer.PushBlendCoef(dst, coef);
            buffer.PushBlendCommand(dst, 2);
        }
    }
    if (trace)
    {
        const int st = buffer.GetStreamIndex(boardHand);
        n += sprintf(line + n, " | out board hand:");
        if (st >= 0)
        {
            const unsigned int *t = buffer.GetStream(st);
            for (int i = 0; i < buffer.GetNbTokens(st) && n < 1350; ++i)
                n += sprintf(line + n, BlendPoseBuffer::GET_TYPE(t[i]) == BlendPoseBuffer::KEY ? "K%d," : "t,",
                             BlendPoseBuffer::GET_POSE(t[i]));
        }
        sk8pc::Logf("%s\n", line);
    }
    return true;
#else
    (void)node; (void)buffer; (void)channel; (void)coef;
    return false;
#endif
}

} // namespace OffBoard
} // namespace Mods
