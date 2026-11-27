// graph/sk83_anim_iface.h - the native (Skate 1) binding of the sk83 animation / motion graph interfaces the OffBoard
// graph classes call (state/motiongraph_lanee_anim.h includes this instead of its guest declarations).
//
// The decomp (lane E / E2) calls sk83's Andale::IAnimatable / IChannelAnimatable, Sk8::IMotionGraph and
// Sk8::Skater::ISkaterAnim / ISkaterMotionGraph by their sk83 slots. Skate 1 has the same interfaces (the skater's
// SkaterAnim implements IAnimatable + IChannelAnimatable + ISkaterAnim; SkaterMotionGraph IMotionGraph +
// ISkaterMotionGraph), with fewer methods and a few different signatures. Each sk83 interface is therefore declared
// here as a thin non-virtual view DERIVED from Skate 1's interface:
//   * it adds no member and no virtual, so `entity->QueryInterface(&p)` (Skate 1's UCOM lookup by the inherited
//     _IName) hands out exactly the pointer Skate 1's own code gets, seen through the view;
//   * methods both games have are Skate 1's (inherited);
//   * methods whose sk83 signature differs convert their arguments (TransitionBlendAnim's int blend mode,
//     IChannelAnimatable::TransitionTo's three extra bools, AddSettableAtt's int, the transition override);
//   * sk83-only methods (SetCadence, the air dismount / body tweak / underflip bits, FlipBoardBackwards,
//     TimeElapsedInChannel ...) go to the mod: the cadence map (anim/anim_api.h) or the per-player anim side channel
//     (glue/player.h Player::anim), found through the actor whose entity owns the interface.
// A view is never constructed (its implicit constructors are deleted: Skate 1's interfaces have protected ones).
//
// Andale::Animation is Skate 1's Anim::AnimTree::Animation here (the sk83-layout Andale::Animation of
// andale/treenodes/animation.h is the anim lane's and must not meet this header in one TU).
#pragma once

#if defined(SK3_GUEST)
#error "graph/sk83_anim_iface.h is the native binding; the guest build uses the declarations of motiongraph_lanee_anim.h"
#endif
#if defined(ANDALE_TREENODES_ANIMATION_H)
#error "andale/treenodes/animation.h (sk83 Andale::Animation) and graph/sk83_anim_iface.h (Andale::Animation = Skate 1's) in one TU"
#endif

#include "anim/animtree/animation.h"
#include "anim/animtree/attribute.h"
#include "anim/shared/animformats.h"
#include "entity/imotiongraph.h"
#include "entity/iskatermotiongraph.h"
#include "interfaces/iactor.h"
#include "interfaces/ianimatable.h"
#include "interfaces/ichannelanimatable.h"
#include "interfaces/iskateranim.h"
#include "entity/intents.h"
#include "scaffold/util/FastString.h"
#include "scaffold/util/UCOM.h"
#include "EASTL/vector.h"

class IAttributeMap;
namespace StateGraph {
class Context;
}

// ---------------------------------------------------------------------------------------------------------------------
// Andale (sk83 anim library) -> Skate 1 Anim
// ---------------------------------------------------------------------------------------------------------------------
namespace Andale {

// Same values in both games (Skate 1 anim/shared/animformats.h).
using ::Anim::eTransType;
using ::Anim::TRANS_TYPE_DEFAULT;
using ::Anim::TRANS_TYPE_PLAY;
using ::Anim::TRANS_TYPE_BLEND;
using ::Anim::TRANS_TYPE_CHANNELBLEND;
using ::Anim::TRANS_TYPE_SEQUENCE;
using ::Anim::eTransitionPlacement;
using ::Anim::OVER;
using ::Anim::UNDER;
using ::Anim::eChannelPriority;
using ::Anim::eChannelPriority_Low;
using ::Anim::eChannelPriority_Med;
using ::Anim::eChannelPriority_High;
using ::Anim::tChannelParams;   // same fields and order (Skate 2 PDB layout)

typedef ::Anim::AnimTree::Animation Animation;

/// sk83: Skate 2's TransitionParams::mBlendWithCurrentFrame bit became an int mode (PlayAnimation ctor 0x82E4B438).
/// Skate 1 knows only "blend with current frame" (bool): MATCH_PHASE plays as CURRENT_FRAME (0 uses in the merged
/// graph).
enum eBlendMode
{
    BLEND_MODE_NONE = 0,
    BLEND_MODE_CURRENT_FRAME = 1,
    BLEND_MODE_MATCH_PHASE = 2,
    BLEND_MODE_MATCH_FRAME = 3,   // RETAIL (PlayAnimation blendMatchFrame, 0x82BB4B38)
};

/// sk83 TransitionParams (0x14 bytes); a value type of the sk83 PlayAnimation only. Converted from / to Skate 1's
/// Anim::TransitionParams at the IMotionGraph view.
struct TransitionParams
{
    eTransType mTransType;
    float mBlendLength;
    eTransitionPlacement mTransPlacement;
    int mBlendMode;        // eBlendMode
    unsigned int mFlags;   // bit 31 = mUseChannelFromWeights
};

/// sk83 IChannelAnimatable::TransitionTo / SequenceTo result. Skate 1 answers bool: OK or ANIM_NOT_FOUND.
enum eChannelStatus
{
    CHANNEL_OK = 0,
    CHANNEL_BLENDING_OUT = 1,
    CHANNEL_ALREADY_EXISTS = 2,
    CHANNEL_NONE_FREE = 3,
    CHANNEL_ANIM_NOT_FOUND = 4,
};

/// sk83's clip attribute record (0x3C, filled by 0x82FFC288 / IAnimatable slot 24). Only mValue is read by the
/// OffBoard classes; the view fills it from Skate 1's Anim::AnimTree::Attribute (AsReal) and the begin / end times.
struct ClipAttribute
{
    float mValue;
    unsigned int mUnknown04[5];
    float mBegin;
    float mEnd;
    unsigned int mUnknown20[5];
    unsigned char mType;
    unsigned char mFlags;
    int mIndex;
};

/// sk83 0x82FFC288: the clip attribute `attrName` (e.g. "AnimTransZ") of clip `clip` in database `db`. The mod looks
/// in the OffBoard database (SkaterOffBoardDB, anim/anim_api.h; sk83's db name "OffBoard"). false when the database,
/// clip or attribute is missing (out untouched).
bool GetClipAttribute(const char *db, const char *clip, const char *attrName, ClipAttribute &out);

/// sk83 Andale::IAnimatable on Skate 1's Anim::IAnimatable.
struct IAnimatable : public ::Anim::IAnimatable
{
    using ::Anim::IAnimatable::AddSettableAtt;
    using ::Anim::IAnimatable::GetTreeAttr;

    /// sk83 slot 6: the blend mode is an int (Skate 1: bool blendWithCurrentFrame).
    bool TransitionBlendAnim(const Util::FastString<36> &name, float blendLength, float speed, float startTime,
                             int blendMode, eTransitionPlacement placement)
    {
        return static_cast< ::Anim::IAnimatable *>(this)->TransitionBlendAnim(name, blendLength, speed, startTime, blendMode != BLEND_MODE_NONE,
                                                        placement);
    }
    /// sk83 slot 7 (as slot 6).
    bool TransitionChannelBlendAnim(const Util::FastString<36> &name, float blendLength, float speed, float startTime,
                                    int blendMode, eTransitionPlacement placement, bool useChannelFromWeights)
    {
        return static_cast< ::Anim::IAnimatable *>(this)->TransitionChannelBlendAnim(name, blendLength, speed, startTime,
                                                               blendMode != BLEND_MODE_NONE, placement,
                                                               useChannelFromWeights);
    }
    /// sk83 slot 20: AddSettableAtt(name, value, bool, int); every OffBoard caller passes -1 (Skate 1 has no int).
    void AddSettableAtt(const Util::FastString<30> &name, float value, bool normalize, int)
    {
        static_cast< ::Anim::IAnimatable *>(this)->AddSettableAtt(name, value, normalize);
    }
    /// sk83 slot 24 with the sk83 record: Skate 1's GetTreeAttr, the value (AsReal) and times copied into it.
    bool GetTreeAttr(const Util::FastString<30> &name, ClipAttribute &attribute) const;
    /// sk83-only slot 10 (Animatable+0x393C): the gait phase -> the mod's cadence map (Mods::OffBoard::SetCadence).
    void SetCadence(float cadence);
};

/// sk83 Andale::IChannelAnimatable on Skate 1's Anim::IChannelAnimatable.
struct IChannelAnimatable : public ::Anim::IChannelAnimatable
{
    using ::Anim::IChannelAnimatable::TransitionTo;
    using ::Anim::IChannelAnimatable::SequenceTo;

    /// sk83 0x830003E8: three trailing bools Skate 1 does not have (passed to 0x82FFEB68 in sk83; names unknown):
    /// dropped. Also notes the channel's start for TimeElapsedInChannel.
    eChannelStatus TransitionTo(const Util::FastString<36> &channel, const Util::FastString<36> &anim, float blendTime,
                                tChannelParams params, bool, bool, bool);
    /// sk83 0x83000388 (blend time 0): as TransitionTo.
    eChannelStatus SequenceTo(const Util::FastString<36> &channel, const Util::FastString<36> &anim,
                              tChannelParams params, bool, bool, bool);
    /// sk83 semantics: the channel animation's time left (0 when the channel does not play). Skate 1's own
    /// ChannelAnimatable::TimeLeftInChannel (no Skate 1 caller) returns 0 for a playing channel, as in its binary.
    /// (The extra defaulted argument keeps it from overriding Skate 1's virtual of the same signature: a same-signature
    /// member would be an override and the call would still reach Skate 1's version through the vtable.)
    float TimeLeftInChannel(const Util::FastString<36> &channel, int sk83Semantics = 1) const;
    /// sk83 slot 7 (Skate 1 has none): time since the last TransitionTo of this channel through this view, from
    /// the drop of TimeLeftInChannel since then (playback speed 1, as every OffBoard caller); 0 when unknown.
    float TimeElapsedInChannel(const Util::FastString<36> &channel) const;
};

} // namespace Andale

// ---------------------------------------------------------------------------------------------------------------------
// Skater / motion graph interfaces (sk83 slots) -> Skate 1
// ---------------------------------------------------------------------------------------------------------------------
namespace Sk8 {
namespace OB {

/// sk83 IMotionGraph over Skate 1's Sk8::IMotionGraph. Not derived from it (sk83's GetNextAnimTransOveride has the
/// same name and parameters but returns sk83's TransitionParams, which a derived class could not declare): a view on
/// UCOM::IUnknown with Skate 1's interface handle, so QueryInterface finds the same object and `this` is the address
/// of Skate 1's IMotionGraph subobject (its IUnknown base is at offset 0).
struct IMotionGraph : public UCOM::IUnknown
{
    static constexpr const char *(*_IName)() = &::Sk8::IMotionGraph::_IName;

    ::Sk8::IMotionGraph *S1() { return reinterpret_cast< ::Sk8::IMotionGraph *>(this); }
    const ::Sk8::IMotionGraph *S1() const { return reinterpret_cast<const ::Sk8::IMotionGraph *>(this); }

    const Intents &GetMotionGraphIntents() const { return S1()->GetMotionGraphIntents(); }
    Intents &GetMotionGraphIntents() { return S1()->GetMotionGraphIntents(); }
    void ClearNextAnimTransOveride() { S1()->ClearNextAnimTransOveride(); }
    /// sk83 slot 7: the pending transition override in sk83's TransitionParams (by value; the decomp binds it to a
    /// const reference).
    Andale::TransitionParams GetNextAnimTransOveride() const;

private:
    IMotionGraph();
};

namespace Skater {
using namespace ::Sk8::Skater;

/// sk83 SkaterMotionGraph GrabState as Shove reads it (two words) = Skate 1's GrabState {mBsHandBusy, mFsHandBusy}.
struct GrabState
{
    int mWord0;   // Skate 1 mBsHandBusy
    int mWord4;   // Skate 1 mFsHandBusy
};

/// sk83 ISkaterMotionGraph over Skate 1's (a view on UCOM::IUnknown, as IMotionGraph: sk83's GetGrabStateWrite
/// returns its own GrabState type).
struct ISkaterMotionGraph : public UCOM::IUnknown
{
    static constexpr const char *(*_IName)() = &::Sk8::Skater::ISkaterMotionGraph::_IName;

    ::Sk8::Skater::ISkaterMotionGraph *S1() { return reinterpret_cast< ::Sk8::Skater::ISkaterMotionGraph *>(this); }
    const ::Sk8::Skater::ISkaterMotionGraph *S1() const
    {
        return reinterpret_cast<const ::Sk8::Skater::ISkaterMotionGraph *>(this);
    }

    /// sk83 slot 4 = Skate 1's.
    void AddMgAttribute(const Util::FastString<30> &name, float value) { S1()->AddMgAttribute(name, value); }
    /// sk83 slot 11: Skate 1's GetGrabStateWrite seen as sk83's two words.
    GrabState &GetGrabStateWrite() { return reinterpret_cast<GrabState &>(S1()->GetGrabStateWrite()); }
    /// sk83-only slots 46 / 48 / 50 (SkaterMotionGraph+0xCA4 bits 9 / 10 / 11) -> Player::anim.
    void SetUnderflipFlip(bool on);
    void SetUnderflipDarkCatch(bool on);
    void SetIsAirBodyTweaking(bool on);

private:
    ISkaterMotionGraph();
};

/// sk83 ISkaterAnim on Skate 1's (GetIsSwitch / GetIsMirrored / GetSelectedProSkater inherited).
struct ISkaterAnim : public ::Sk8::Skater::ISkaterAnim
{
    /// sk83 slot 9 (SkaterAnim+0xDC bit 31 = Skate 1's private SkaterAnim::mIsAnimBoardBackwards): toggled through Access
    /// (friend line in anim/skateranim.h); also counted in Player::anim.boardBackwardsToggles.
    void FlipBoardBackwards();
    /// sk83 slot 21 (+0xE0 = frames, +0xDC bit 20 -> AnimOutPhysIn bit 28 -> PPI mIsDoingAirDismountRevert).
    void SetAirDismountRevert(int frames);
    /// sk83 slot 22: the moving-object facing data ([0] current yaw, [6] target yaw). Pushing is deferred: zeros.
    const float *GetMovingObjectFacing() const;
    /// sk83 slot 27 (PlayAnimation applyPosture). Skate 1 has no posture layer (no HC3 hook needed): recorded only.
    void SetApplyPosture(bool apply);
    /// sk83 slots 28 / 29 (SkaterAnim+0x3B4C bits 16 / 15 -> AnimOutPhysIn -> PPI) -> Player::anim.
    void RequestAirBodyTweakAbort();
    void SetIsAirBodyTweaking(bool on);
};

} // namespace Skater

namespace Behaviours {
using namespace ::Sk8::Behaviours;

/// Skate 1's PlayAnimation attribute parameter (state/content/MotionGraphBehaviours.cpp AttributeParam, private to
/// that file): one <param> of a PlayAnimation. The sk83 PlayAnimation (OB_PlayAnimation) keeps a vector of them.
struct AttributeParam
{
    enum Type
    {
        FROM_LAST_ANIM = 0,
        FROM_INTENT = 1,
        FROM_FILTERED_INTENT = 2,
    };
    Type mType;
    Util::FastString<36> mIntent;
    Util::FastString<30> mAttribute;
    Util::FastString<30> mRename;
    bool mNormalize;
    bool mHasRename;

    AttributeParam() : mType(FROM_INTENT), mNormalize(false), mHasRename(false) {}
};

/// Skate 1's PlayAnimation::AddParam (0x83085960) for the sk83 PlayAnimation (sk83 0x82E63708, same parsing).
void AddAttributeParam(eastl::vector<AttributeParam, eastl::allocator> &list, IAttributeMap &attr);

/// sk83 0x82E55A70 = Skate 1 UpdateAttributes (0x83055958): feeds the parameters' intents / last-anim attributes to
/// the skater's anim tree.
void UpdateAttributes(const eastl::vector<AttributeParam, eastl::allocator> &list, StateGraph::Context &context,
                      bool begin);

} // namespace Behaviours

} // namespace OB
} // namespace Sk8
