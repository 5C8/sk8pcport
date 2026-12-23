// graph/sk83_anim_iface.cpp - the mod side of the sk83 anim / motion graph interface views (graph/sk83_anim_iface.h):
// the sk83-only methods (cadence, side channel bits, channel elapsed time, clip attributes) and the PlayAnimation
// parameter helpers Skate 1 keeps private to its MotionGraphBehaviours.cpp.

#include "glue/port_prelude.h"
#include "graph/sk83_anim_iface.h"

#include "anim/anim_api.h"
#include "anim/animtree/attribute.h"
#include "anim/animtree/channelblend.h"
#include "anim/channelanimatable.h"
#include "glue/access.h"
#include "anim/database.h"
#include "entity/actor.h"
#include "glue/player.h"
#include "rw/core/stdc/string.h"
#include "state/StateCommon.h"
#include "state/statecontext.h"
#include "xcore/impl/assert.h"

#include <string.h>
#include <stdlib.h>
#include "sk8pc/log.h"

namespace Mods {
namespace OffBoard {
namespace {

/// The player whose actor (the skater entity) implements the interface `iface` (looked up by Skate 1's handle
/// S1::_IName, compared by address). NULL for an interface of an entity the mod does not know (AI, ghosts).
template <class S1>
Player *FindPlayerByInterface(const void *iface)
{
    if (iface == NULL)
        return NULL;
    Player *players = Players();
    for (int i = 0; i < kMaxPlayers; ++i)
    {
        if (!players[i].used || players[i].actor == NULL)
            continue;
        const ::Sk8::Entity *entity = players[i].actor;
        const S1 *found = NULL;
        if (entity->QueryInterface(&found) && static_cast<const void *>(found) == iface)
            return &players[i];
    }
    return NULL;
}

Player::AnimSideChannel *SideChannelOfSkaterAnim(const ::Sk8::Skater::ISkaterAnim *iface)
{
    Player *p = FindPlayerByInterface< ::Sk8::Skater::ISkaterAnim>(iface);
    return p != NULL ? &p->anim : NULL;
}

Player::AnimSideChannel *SideChannelOfSkaterMotionGraph(const ::Sk8::Skater::ISkaterMotionGraph *iface)
{
    Player *p = FindPlayerByInterface< ::Sk8::Skater::ISkaterMotionGraph>(iface);
    return p != NULL ? &p->anim : NULL;
}

/// TimeElapsedInChannel bookkeeping: the channel's TimeLeftInChannel right after the last TransitionTo / SequenceTo
/// through the view. A small ring (the skater uses 4 channels; a few skaters).
struct ChannelStart
{
    const void *animatable;
    Util::FastString<36> channel;
    float timeLeftAtStart;
};
enum { kMaxChannelStarts = 32 };
ChannelStart gChannelStarts[kMaxChannelStarts];
int gNextChannelStart = 0;

ChannelStart *FindChannelStart(const void *animatable, const Util::FastString<36> &channel)
{
    for (int i = 0; i < kMaxChannelStarts; ++i)
        if (gChannelStarts[i].animatable == animatable && gChannelStarts[i].channel == channel)
            return &gChannelStarts[i];
    return NULL;
}

void NoteChannelStart(const ::Anim::IChannelAnimatable *animatable, const Util::FastString<36> &channel)
{
    ChannelStart *s = FindChannelStart(animatable, channel);
    if (s == NULL)
    {
        s = &gChannelStarts[gNextChannelStart];
        gNextChannelStart = (gNextChannelStart + 1) % kMaxChannelStarts;
        s->animatable = animatable;
        s->channel = channel;
    }
    s->timeLeftAtStart = static_cast<const ::Andale::IChannelAnimatable *>(animatable)->TimeLeftInChannel(channel);
}

/// sk83 ChannelBlend flag bit 6 (Init / InitForTransition, from TransitionTo's third bool): GetAttributes merges the
/// channel animation's attributes over the base's. Skate 1's ChannelBlend has no spare member for it, so the mod
/// keeps the flagged nodes here; H21 (Init) forgets a node, the view's TransitionTo / SequenceTo set it.
enum { kMaxFlaggedNodes = 64 };
const ::Anim::AnimTree::ChannelBlend *gFlaggedNodes[kMaxFlaggedNodes];

int FindFlaggedNode(const ::Anim::AnimTree::ChannelBlend *node)
{
    for (int i = 0; i < kMaxFlaggedNodes; ++i)
        if (gFlaggedNodes[i] == node)
            return i;
    return -1;
}

void SetChannelAttributesFlag(const ::Anim::IChannelAnimatable *iface, const Util::FastString<36> &channel, bool on)
{
    const ::Anim::ChannelAnimatable *a = static_cast<const ::Anim::ChannelAnimatable *>(iface);   // the only implementor
    const ::Anim::AnimTree::ChannelBlend *node = Access::ChannelNode(*a, channel);
    if (node == NULL)
        return;
    const int i = FindFlaggedNode(node);
    if (on && i < 0)
    {
        const int freeSlot = FindFlaggedNode(NULL);
        if (freeSlot >= 0)
            gFlaggedNodes[freeSlot] = node;
    }
    else if (!on && i >= 0)
    {
        gFlaggedNodes[i] = NULL;
    }
}

} // namespace

void ChannelBlendInit(const ::Anim::AnimTree::ChannelBlend *node)
{
    const int i = FindFlaggedNode(node);
    if (i >= 0)
        gFlaggedNodes[i] = NULL;
}

/// sk83 ChannelBlend::GetAttributes 0x82FFE4E8 with flag bit 6: the base's and the channel's attributes (both sorted
/// by name) merged in name order, the channel's winning a name both have, appended to `attributes`.
bool ChannelBlendAttributes(const ::Anim::AnimTree::ChannelBlend *node, const ::Anim::AnimTree::Animation *baseAnim,
                            const ::Anim::AnimTree::Animation *channelAnim, ::Anim::AnimTree::Attributes &attributes,
                            unsigned char f)
{
    if (FindFlaggedNode(node) < 0)
        return false;
    ::Anim::AnimTree::Attributes base;
    ::Anim::AnimTree::Attributes chan;
    baseAnim->GetAttributes(base, f);
    channelAnim->GetAttributes(chan, f);
    ::Anim::AnimTree::Attributes::const_iterator b = base.begin(), c = chan.begin();
    while (b != base.end() && c != chan.end())
    {
        if (b->GetName() < c->GetName())
            attributes.push_back(*b++);
        else if (c->GetName() < b->GetName())
            attributes.push_back(*c++);
        else
        {
            attributes.push_back(*c++);
            ++b;
        }
    }
    for (; b != base.end(); ++b)
        attributes.push_back(*b);
    for (; c != chan.end(); ++c)
        attributes.push_back(*c);
    return true;
}

} // namespace OffBoard
} // namespace Mods

namespace Andale {

bool IAnimatable::GetTreeAttr(const Util::FastString<30> &name, ClipAttribute &attribute) const
{
    ::Anim::AnimTree::Attribute s1;
    if (!static_cast<const ::Anim::IAnimatable *>(this)->GetTreeAttr(name, s1))
        return false;
    if (s1.GetType() == ::Anim::AnimTree::ATT_REAL)
        attribute.mValue = s1.AsReal();
    attribute.mBegin = s1.GetBeginTime();
    attribute.mType = static_cast<unsigned char>(s1.GetType());
    attribute.mFlags = s1.GetFlags();
    return true;
}

void IAnimatable::SetCadence(float cadence)
{
    ::Mods::OffBoard::SetCadence(this, cadence);
}

eChannelStatus IChannelAnimatable::TransitionTo(const Util::FastString<36> &channel, const Util::FastString<36> &anim,
                                                float blendTime, tChannelParams params, bool, bool, bool channelAttributes)
{
    const bool ok = static_cast< ::Anim::IChannelAnimatable *>(this)->TransitionTo(channel, anim, blendTime, params);
    if (ok)
        ::Mods::OffBoard::SetChannelAttributesFlag(this, channel, channelAttributes);
    ::Mods::OffBoard::NoteChannelStart(this, channel);
    return ok ? CHANNEL_OK : CHANNEL_ANIM_NOT_FOUND;
}

eChannelStatus IChannelAnimatable::SequenceTo(const Util::FastString<36> &channel, const Util::FastString<36> &anim,
                                              tChannelParams params, bool, bool, bool channelAttributes)
{
    const bool ok = static_cast< ::Anim::IChannelAnimatable *>(this)->SequenceTo(channel, anim, params);
    if (ok)
        ::Mods::OffBoard::SetChannelAttributesFlag(this, channel, channelAttributes);
    return ok ? CHANNEL_OK : CHANNEL_ANIM_NOT_FOUND;
}

float IChannelAnimatable::TimeLeftInChannel(const Util::FastString<36> &channel, int) const
{
    const ::Anim::ChannelAnimatable *a = static_cast<const ::Anim::ChannelAnimatable *>(
        static_cast<const ::Anim::IChannelAnimatable *>(this));
    ::Anim::AnimTree::ChannelBlend *node = ::Mods::OffBoard::Access::ChannelNode(*a, channel);
    if (node == NULL)
    {
        if (getenv("OFFBOARD_TRACE"))   // PORT-DEBUG
            sk8pc::Logf("[offboard] TimeLeftInChannel: no node (a=%p has=%d)\n", (const void *)a, (int)a->HasChannel(channel));
        return 0.0f;
    }
    const ::Anim::AnimTree::Animation *channelAnim = node->GetChannelAnim();
    const float left = channelAnim->GetLength() - channelAnim->GetTime();
    return left > 0.0f ? left : 0.0f;
}

// RETAIL ChannelAnimatable::TimeElapsedInChannel 0x82D1D4B8 (sk83 0x82FFB870, same code): the channel animation's own
// time, clamped to [0, its length] (after a TransitionTo, the new animation's time). Session 38b (user: "board still not
// aligning properly with the hand"): the mod measured from the time left at the last TransitionTo, which also counted
// the previous animation, so ToggleBoard's WaitingForEnd ended the retrieve Out (and the drop / throw play-out) on its
// first update: the Out's grip (pose 45 from its first frame, the board held up, then lowered) was blended away at once
// and the catching hand went from the Cyc's open pose 5 through the base animation's open pose 0 while the board swung
// down. OFFBOARD_TEST_OLDELAPSED=1: the old measure (A / B).
float IChannelAnimatable::TimeElapsedInChannel(const Util::FastString<36> &channel) const
{
    static const bool old = getenv("OFFBOARD_TEST_OLDELAPSED") != NULL;
    if (!old)
    {
        const ::Anim::ChannelAnimatable *a = static_cast<const ::Anim::ChannelAnimatable *>(
            static_cast<const ::Anim::IChannelAnimatable *>(this));
        ::Anim::AnimTree::ChannelBlend *node = ::Mods::OffBoard::Access::ChannelNode(*a, channel);
        if (node == NULL)
            return 0.0f;
        const ::Anim::AnimTree::Animation *channelAnim = node->GetChannelAnim();
        const float t = channelAnim->GetTime();
        const float length = channelAnim->GetLength();
        const float clamped = t > 0.0f ? t : 0.0f;
        return clamped < length ? clamped : length;
    }
    const ::Anim::IChannelAnimatable *self = this;
    const ::Mods::OffBoard::ChannelStart *s = ::Mods::OffBoard::FindChannelStart(self, channel);
    if (s == NULL || !HasChannel(channel))
        return 0.0f;
    const float elapsed = s->timeLeftAtStart - TimeLeftInChannel(channel);
    return elapsed > 0.0f ? elapsed : 0.0f;
}

bool GetClipAttribute(const char *db, const char *clip, const char *attrName, ClipAttribute &out)
{
    (void)db;   // sk83 "OffBoard" = the mod's SkaterOffBoardDB (every use in the merged graph)
    const ::Anim::DataBase *dataBase = ::Mods::OffBoard::OffBoardAnimDataBase();
    if (dataBase == NULL || clip == NULL || attrName == NULL)
        return false;
    const ::Anim::DataHeaderSt *header = dataBase->GetClipByName(Util::FastString<36>(clip));
    if (header == NULL || header->GetType() != ::Anim::HT_ANIMATION)
        return false;
    const ::Anim::AnimationData *data = static_cast<const ::Anim::AnimationData *>(header->GetData());
    const Util::FastString<30> wanted(attrName);
    const ::Anim::AttributeHeader_ *attr = data->GetAttributes();
    for (unsigned int i = 0; i < data->GetNbAttributes(); ++i, attr = attr->GetNext())
    {
        if (!(attr->GetName() == wanted))
            continue;
        if (attr->GetType() != ::Anim::AnimTree::ATT_REAL)
            return false;
        out.mValue = *static_cast<const float *>(attr->GetData());
        // sk83 Andale::Attribute::Init 0x82FF2130 scales the stored (normalised) times by the clip length
        // (AnimationData frames / fps, 0x82FFC350): a whole-clip attribute (-1, -1) gets -length, which the biped's
        // gait speeds divide by (-AnimTransZ / -length).
        const float length = data->mFPS > 0.0f ? data->mNbFrames / data->mFPS : 0.0f;
        out.mBegin = attr->GetBeginTime() * length;
        out.mEnd = attr->GetEndTime() * length;
        return true;
    }
    return false;
}

} // namespace Andale

namespace Sk8 {
namespace OB {

constexpr const char *(*IMotionGraph::_IName)();
namespace Skater {
constexpr const char *(*ISkaterMotionGraph::_IName)();
}

Andale::TransitionParams IMotionGraph::GetNextAnimTransOveride() const
{
    const ::Anim::TransitionParams &s1 = S1()->GetNextAnimTransOveride();
    Andale::TransitionParams params;
    params.mTransType = s1.mTransType;
    params.mBlendLength = s1.mBlendLength;
    params.mTransPlacement = s1.mTransPlacement;
    params.mBlendMode = s1.mBlendWithCurrentFrame ? Andale::BLEND_MODE_CURRENT_FRAME : Andale::BLEND_MODE_NONE;
    params.mFlags = s1.mUseChannelFromWeights ? 0x80000000u : 0u;
    return params;
}

namespace Skater {

void ISkaterMotionGraph::SetUnderflipFlip(bool on)
{
    if (::Mods::OffBoard::Player::AnimSideChannel *c = ::Mods::OffBoard::SideChannelOfSkaterMotionGraph(S1()))
        c->underflipFlip = on;
}

void ISkaterMotionGraph::SetUnderflipDarkCatch(bool on)
{
    if (::Mods::OffBoard::Player::AnimSideChannel *c = ::Mods::OffBoard::SideChannelOfSkaterMotionGraph(S1()))
        c->underflipDarkCatch = on;
}

void ISkaterMotionGraph::SetIsAirBodyTweaking(bool on)
{
    if (::Mods::OffBoard::Player::AnimSideChannel *c = ::Mods::OffBoard::SideChannelOfSkaterMotionGraph(S1()))
        c->mgAirBodyTweaking = on;
}

void ISkaterAnim::FlipBoardBackwards()
{
    if (::Mods::OffBoard::Player::AnimSideChannel *c = ::Mods::OffBoard::SideChannelOfSkaterAnim(this))
        ++c->boardBackwardsToggles;
    // SkaterAnim is the only ISkaterAnim (anim/skateranim.h)
    ::Mods::OffBoard::Access::FlipBoardBackwards(*static_cast< ::Sk8::Skater::SkaterAnim *>(static_cast< ::Sk8::Skater::ISkaterAnim *>(this)));
}

void ISkaterAnim::SetAirDismountRevert(int frames)
{
    if (::Mods::OffBoard::Player::AnimSideChannel *c = ::Mods::OffBoard::SideChannelOfSkaterAnim(this))
    {
        c->airDismountRevertFrames = frames;
        c->airDismountRevert = true;
    }
}

const float *ISkaterAnim::GetMovingObjectFacing() const
{
    static const float kNoFacing[8] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
    return kNoFacing;   // pushing objects is phase 2 (DECISIONS default 6)
}

void ISkaterAnim::SetApplyPosture(bool apply)
{
    if (::Mods::OffBoard::Player::AnimSideChannel *c = ::Mods::OffBoard::SideChannelOfSkaterAnim(this))
        c->applyPosture = apply;
}

void ISkaterAnim::RequestAirBodyTweakAbort()
{
    if (::Mods::OffBoard::Player::AnimSideChannel *c = ::Mods::OffBoard::SideChannelOfSkaterAnim(this))
        c->airBodyTweakAbort = true;
}

void ISkaterAnim::SetIsAirBodyTweaking(bool on)
{
    if (::Mods::OffBoard::Player::AnimSideChannel *c = ::Mods::OffBoard::SideChannelOfSkaterAnim(this))
        c->airBodyTweaking = on;
}

} // namespace Skater

namespace Behaviours {

// Skate 1 PlayAnimation::AddParam (0x83085960), same asserts.
void AddAttributeParam(eastl::vector<AttributeParam, eastl::allocator> &list, IAttributeMap &attr)
{
    AttributeParam param;
    XCORE_ASSERT(attr.HasAttribute("from"));
    const char *from = attr.GetString("from");
    if (!rw::core::stdc::StringCompare(from, "intent"))
    {
        XCORE_ASSERT(attr.HasAttribute("intent"));
        param.mType = AttributeParam::FROM_INTENT;
        param.mIntent = attr.GetString("intent");
        param.mNormalize = attr.GetBool("normalize", false);
    }
    else if (!rw::core::stdc::StringCompare(from, "lastAnim"))
    {
        XCORE_ASSERT(attr.HasAttribute("attribute"));
        param.mType = AttributeParam::FROM_LAST_ANIM;
        param.mAttribute = attr.GetString("attribute");
    }
    else
    {
        XCORE_ASSERT(!rw::core::stdc::StringCompare(from, "filteredIntent"));
        XCORE_ASSERT(attr.HasAttribute("filteredIntent"));
        param.mType = AttributeParam::FROM_FILTERED_INTENT;
        param.mIntent = attr.GetString("filteredIntent");
        param.mNormalize = attr.GetBool("normalize", false);
    }
    param.mHasRename = attr.HasAttribute("rename");
    if (param.mHasRename)
        param.mRename = attr.GetString("rename");
    list.push_back(param);
}

// Skate 1 UpdateAttributes (0x83055958) + UpdateIntentAttrRename (0x83055880).
void UpdateAttributes(const eastl::vector<AttributeParam, eastl::allocator> &list, StateGraph::Context &context,
                      bool begin)
{
    ::Anim::IAnimatable *animatable;
    ::Sk8::Skater::ISkaterMotionGraph *skaterMotionGraph;
    ::Sk8::IMotionGraph *motionGraph;
    if (!context.GetEntity()->QueryInterface(&animatable) || !context.GetEntity()->QueryInterface(&skaterMotionGraph)
        || !context.GetEntity()->QueryInterface(&motionGraph))
        return;
    for (eastl::vector<AttributeParam, eastl::allocator>::const_iterator param = list.begin(); param != list.end();
         ++param)
    {
        switch (param->mType)
        {
        case AttributeParam::FROM_LAST_ANIM:
            if (begin)
            {
                ::Anim::AnimTree::Attribute attribute;
                if (animatable->GetTreeAttr(param->mAttribute, attribute))
                {
                    const char type = attribute.GetType();
                    if (type == ::Anim::AnimTree::ATT_REAL || type == ::Anim::AnimTree::ATT_UNSUPPORTED)
                        animatable->AddSettableAtt(param->mHasRename ? param->mRename : param->mAttribute,
                                                   attribute.AsReal(), false);
                }
            }
            break;
        case AttributeParam::FROM_INTENT:
        {
            float value;
            if (motionGraph->GetMotionGraphIntents().HasIntent(param->mIntent, value))
            {
                const Util::FastString<30> name = param->mHasRename ? param->mRename : Util::FastString<30>(param->mIntent);
                animatable->AddSettableAtt(name, value, param->mNormalize);
            }
            break;
        }
        case AttributeParam::FROM_FILTERED_INTENT:
        {
            float value;
            if (skaterMotionGraph->GetFilteredMotionGraphIntents().HasIntent(param->mIntent, value))
            {
                const Util::FastString<30> name = param->mHasRename ? param->mRename : Util::FastString<30>(param->mIntent);
                animatable->AddSettableAtt(name, value, param->mNormalize);
            }
            break;
        }
        }
    }
}

} // namespace Behaviours
} // namespace OB
} // namespace Sk8
