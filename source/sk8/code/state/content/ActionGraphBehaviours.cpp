// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The action graph behaviours: turn the skater's action graph intents (and gestures, the board adjust stick,
/// body flips, Juice trick requests) into motion graph intents, registered with the state graph behaviour factory.

#include "signalfilter.h"
#include "gesturetrickmapping.h"
#include "skaterintentnames.h"
#include "anim/shared/names.h"
#include "entity/iactiongraph.h"
#include "entity/imotiongraph.h"
#include "entity/intents.h"
#include "entity/SkaterManager.h"
#include "generated/attribsys/classes/anim_motion.h"
#include "interfaces/iskateranim.h"
#include "juice/juiceskatesimmanager.h"
#include "physics/iphysical.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_filtered.h"
#include "physics/physdata.h"
#include "rw/core/stdc/string.h"
#include "sim/sim.h"
#include "state/statebehaviour.h"
#include "state/statecontext.h"
#include "state/statefactory.h"
#include "state/statehierarchicalcontroller.h"
#include "state/stateinstance.h"
#include "util/globalattributecollection.h"

namespace Sk8 {
namespace Behaviours {

typedef SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> > TheGlobalAttributeCollection;
typedef SingletonHolder<Juice::SkateSimManager::JuiceSkateSimManager, DynamicMemorySingletonTypeTraits<Juice::SkateSimManager::JuiceSkateSimManager> > TheJuiceSkateSimManager;

// The classes live only in this file; their members are defined in the class bodies (the linker map flags
// them inline). Each behaviour reads its parameters from the IAttributeMap in the constructor; Begin, Update
// and End run on the state graph context of one skater, whose Data instance (CreateInstance) holds the
// per-skater state. Intents are read from the entity's action graph and written to its motion graph.

/// Writes the constant "value" to the motion graph intent "MGIntent": once on Begin (removed again on the next
/// update) or, with "onUpdate", for as long as the state runs.
class CreateConstMGIntent : public StateGraph::Behaviour
{
public:
    /// Per-context state: whether the next update is the first one after Begin.
    class Data : public StateGraph::Instance
    {
    public:
        bool mFirstUpdate;

        // 0x82FFB840
        Data() : mFirstUpdate(false)
        {
        }
    };
private:
    Util::FastString<36> mMgIntent;
    float mValue;
    bool mOnUpdate;
public:
    // 0x82FFABE0
    CreateConstMGIntent(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mValue(0.0f), mOnUpdate(true)
    {
        XCORE_ASSERT(attr.HasAttribute("MGIntent"));
        mMgIntent = attr.GetString("MGIntent");
        if (attr.HasAttribute("value"))
            mValue = attr.GetFloat("value");
        else
            mValue = 0.0f;
        mOnUpdate = attr.GetBool("onUpdate", true);
    }


    // 0x83088E88
    virtual void Begin(StateGraph::Context &context) const
    {
        CreateIntent(context);
        context.GetInstance<Data>()->mFirstUpdate = true;
    }

    // 0x8307A9F8
    virtual void Update(StateGraph::Context &context) const
    {
        Data *data = context.GetInstance<Data>();

        // Without onUpdate the intent lasts from Begin to the first update.
        if (!mOnUpdate && !data->mFirstUpdate)
            RemoveIntent(context);
        data->mFirstUpdate = false;
    }

    // 0x8307AA58
    virtual void End(StateGraph::Context &context) const
    {
        RemoveIntent(context);
    }

    // 0x82FFB8A8
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return new Data;
    }

private:
    // 0x83083DA8
    void CreateIntent(StateGraph::Context &context) const
    {
        IMotionGraph *motionGraph;
        if (context.GetEntity()->QueryInterface(&motionGraph))
            motionGraph->GetMotionGraphIntents()[mMgIntent] = mValue;
    }

    // 0x82FFBD70
    void RemoveIntent(StateGraph::Context &context) const
    {
        IMotionGraph *motionGraph;
        if (context.GetEntity()->QueryInterface(&motionGraph))
            motionGraph->GetMotionGraphIntents().erase(mMgIntent);
    }
};

/// Turns a flick gesture of the gesture group "group" in the action graph intents into its trick's motion graph
/// intent (the mirrored one when the skater is mirrored, unless the action graph says DontMirrorTrick), or into
/// the trick "override"; a held trick also gets its held intent once the gesture intent is gone.
class CreateTrickIntentFromGesture : public StateGraph::Behaviour
{
public:
    /// Per-context state: the trick intent written on Begin and its held intent.
    class Data : public StateGraph::Instance
    {
    public:
        bool mFirstUpdate;
        bool mFound;
        Util::FastString<36> mGesture;
        Util::FastString<36> mHeldIntent;
        bool mIsHeldTrick;

        // 0x82FFCC48
        Data() : mFirstUpdate(true), mFound(false), mIsHeldTrick(false)
        {
        }
    };

private:
    Sk8::Skater::GestureTrickMapping::eGestureGroup mGestureGroup;
    bool mHasOverride;
    Util::FastString<36> mOverride;

public:
    // 0x82FFBDE8
    CreateTrickIntentFromGesture(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr),
          mHasOverride(false)
    {
        XCORE_ASSERT_MSG(attr.HasAttribute("group"), "CreateTrickIntentFromGesture -- Must pass group attribute");
        const char *group = attr.GetString("group");
        if (rw::core::stdc::StringCompare(group, "Square") == 0)
        {
            mGestureGroup = Skater::GestureTrickMapping::eGestureGroup_Square;
        }
        else if (rw::core::stdc::StringCompare(group, "Nose") == 0)
        {
            mGestureGroup = Skater::GestureTrickMapping::eGestureGroup_Nose;
        }
        else if (rw::core::stdc::StringCompare(group, "Tail") == 0)
        {
            mGestureGroup = Skater::GestureTrickMapping::eGestureGroup_Tail;
        }
        else if (rw::core::stdc::StringCompare(group, "90Nose") == 0)
        {
            mGestureGroup = Skater::GestureTrickMapping::eGestureGroup_90Nose;
        }
        else if (rw::core::stdc::StringCompare(group, "90Tail") == 0)
        {
            mGestureGroup = Skater::GestureTrickMapping::eGestureGroup_90Tail;
        }
        else if (rw::core::stdc::StringCompare(group, "N90Nose") == 0)
        {
            mGestureGroup = Skater::GestureTrickMapping::eGestureGroup_N90Nose;
        }
        else if (rw::core::stdc::StringCompare(group, "N90Tail") == 0)
        {
            mGestureGroup = Skater::GestureTrickMapping::eGestureGroup_N90Tail;
        }
        else
        {
            XCORE_ASSERT_MSG(false, "CreateTrickIntentFromGesture -- Invalid gesture group %s", group);
        }

        if (attr.HasAttribute("override"))
        {
            mHasOverride = true;
            mOverride = Util::FastString<36>(attr.GetString("override"));
        }
    }

    // 0x83083E38
    virtual void Begin(StateGraph::Context &context) const
    {
        IActionGraph *actionGraph;
        if (!context.GetEntity()->QueryInterface(&actionGraph))
            return;
        IMotionGraph *motionGraph;
        if (!context.GetEntity()->QueryInterface(&motionGraph))
            return;
        Skater::ISkaterAnim *skaterAnim;
        if (!context.GetEntity()->QueryInterface(&skaterAnim))
            return;

        Intents &motionGraphIntents = motionGraph->GetMotionGraphIntents();
        const Intents &actionGraphIntents = actionGraph->GetActionGraphIntents();

        Skater::GestureTrickMapping::tTrickIntents mgIntents;
        // Both names cleared.
        mgIntents.mMGIntent = 0u;
        mgIntents.mMirroredMGIntent = 0u;
        const Skater::GestureTrickMapping &gestureMap = TheSimulation::Get().GetSkaterManager().GetGestureTrickMapping();
        if (gestureMap.GetGestureIntents(actionGraphIntents, mGestureGroup, &mgIntents))
        {
            Data *data = context.GetInstance<Data>();
            data->mFound = true;
            if (mHasOverride)
            {
                motionGraphIntents[mOverride] = 0.0f;
                data->mGesture = mOverride;
            }
            else if (!skaterAnim->GetIsMirrored() || actionGraphIntents.HasIntent(Skater::DontMirrorTrickIntent))
            {
                motionGraphIntents[mgIntents.mMGIntent] = 0.0f;
                data->mGesture = mgIntents.mMGIntent;
            }
            else
            {
                motionGraphIntents[mgIntents.mMirroredMGIntent] = 0.0f;
                data->mGesture = mgIntents.mMirroredMGIntent;
            }
            data->mIsHeldTrick = gestureMap.GetHeldTrickIntent(data->mGesture, &data->mHeldIntent);
        }
    }

    /**
      \brief From the second update on, swaps a held trick's gesture intent for its held intent.
    */
    // 0x83084178
    virtual void Update(StateGraph::Context &context) const
    {
        Data *data = context.GetInstance<Data>();

        // From the second update on, a held trick replaces the gesture intent with its held intent.
        if (!data->mFirstUpdate && data->mFound)
        {
            IMotionGraph *motionGraph;
            if (context.GetEntity()->QueryInterface(&motionGraph) && data->mIsHeldTrick)
            {
                Intents &motionGraphIntents = motionGraph->GetMotionGraphIntents();
                motionGraphIntents.erase(data->mGesture);
                motionGraphIntents[data->mHeldIntent] = 0.0f;
            }
        }
        data->mFirstUpdate = false;
    }


    // 0x82FFCF10
    virtual void End(StateGraph::Context &context) const
    {
        Data *data = context.GetInstance<Data>();
        if (data->mFound)
        {
            IMotionGraph *motionGraph;
            if (context.GetEntity()->QueryInterface(&motionGraph))
            {
                if (data->mIsHeldTrick)
                    motionGraph->GetMotionGraphIntents().erase(data->mHeldIntent);
                motionGraph->GetMotionGraphIntents().erase(data->mGesture);
            }
        }
    }

    // 0x82FFCDF8
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return new Data;
    }
};

/// Copies the action graph intent "AGIntent" to the motion graph intent "MGIntent", scaled by "scale" and passed
/// through the filters "filter" (or "filter1"), "filter2", "fakieFilter" (riding fakie) and "mirrorFilter"
/// (mirrored); without the intent the motion graph intent is removed, unless "defaultValue" is given.
class CreateMGIntentFromAGIntent : public StateGraph::Behaviour
{
public:
    /// Per-context state: whether the next update is the first one after Begin.
    class Data : public StateGraph::Instance
    {
    public:
        bool mFirstUpdate;

        // 0x830013C0
        Data()
            : mFirstUpdate(true)
        {
        }
    };

private:
    Util::FastString<36> mMgIntent;
    Util::FastString<36> mAgIntent;
    bool mOnUpdate;
    bool mHasDefaultValue;
    float mDefaultValue;
    float mScale;
    eFilter mFilter1;
    eFilter mFilter2;
    eFilter mFakieFilter;
    eFilter mMirrorFilter;

public:
    // 0x82FFCFC0
    CreateMGIntentFromAGIntent(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr),
          mOnUpdate(true),
          mHasDefaultValue(false),
          mDefaultValue(0.0f),
          mScale(1.0f),
          mFilter1(FILTER_NONE),
          mFilter2(FILTER_NONE),
          mFakieFilter(FILTER_NONE),
          mMirrorFilter(FILTER_NONE)
    {
        XCORE_ASSERT(attr.HasAttribute("MGIntent") && attr.HasAttribute("AGIntent"));
        mMgIntent = attr.GetString("MGIntent");
        mAgIntent = attr.GetString("AGIntent");
        if (attr.HasAttribute("defaultValue"))
        {
            mHasDefaultValue = true;
            mDefaultValue = attr.GetFloat("defaultValue");
        }
        mScale = attr.GetFloat("scale", 1.0f);

        // "filter1" is another name of "filter".
        mFilter1 = ParseFilter(attr.GetString("filter", "none"));
        if (attr.HasAttribute("filter1"))
            mFilter1 = ParseFilter(attr.GetString("filter1", "none"));
        mFilter2 = ParseFilter(attr.GetString("filter2", "none"));
        mFakieFilter = ParseFilter(attr.GetString("fakieFilter", "none"));
        mMirrorFilter = ParseFilter(attr.GetString("mirrorFilter", "none"));
        mOnUpdate = attr.GetBool("onUpdate", true);
    }






    /**
      \brief Writes the motion graph intent and marks the first update.
      \param context  The state graph context.

      Data::mFirstUpdate tells Update that the intent was written by Begin: without onUpdate
      the intent then lasts exactly until that first update.
    */
    // 0x83088F10
    virtual void Begin(StateGraph::Context &context) const
    {
        CreateIntent(context);
        context.GetInstance<Data>()->mFirstUpdate = true;
    }


    // 0x83088F58
    virtual void Update(StateGraph::Context &context) const
    {
        Data *data = context.GetInstance<Data>();

        // Without onUpdate the intent lasts from Begin to the first update; with it, it is renewed every update.
        if (!mOnUpdate && !data->mFirstUpdate)
            RemoveIntent(context);
        if (mOnUpdate)
            CreateIntent(context);
        data->mFirstUpdate = false;
    }

    /**
      \brief Removes the motion graph intent.
      \param context  The state graph context.
    */
    // 0x8307AAD0
    virtual void End(StateGraph::Context &context) const
    {
        RemoveIntent(context);
    }

    // 0x83001520
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return new Data;
    }

private:
    // 0x83084250
    void CreateIntent(StateGraph::Context &context) const
    {
        IActionGraph *actionGraph;
        if (!context.GetEntity()->QueryInterface(&actionGraph))
            return;
        IMotionGraph *motionGraph;
        if (!context.GetEntity()->QueryInterface(&motionGraph))
            return;

        Intents &motionGraphIntents = motionGraph->GetMotionGraphIntents();
        const Intents &actionGraphIntents = actionGraph->GetActionGraphIntents();
        float value = mDefaultValue;
        if (actionGraphIntents.HasIntent(mAgIntent, value) || mHasDefaultValue)
        {
            const float filtered = ApplyFilters(context, mScale * value);
            motionGraphIntents[mMgIntent] = filtered;
        }
        else
            motionGraphIntents.erase(mMgIntent);
    }

    // 0x83001718
    void RemoveIntent(StateGraph::Context &context) const
    {
        IMotionGraph *motionGraph;
        if (context.GetEntity()->QueryInterface(&motionGraph))
            motionGraph->GetMotionGraphIntents().erase(mMgIntent);
    }


    // 0x83001418
    float ApplyFilters(StateGraph::Context &context, float value) const
    {
        Skater::ISkaterAnim *skaterAnim;
        if (context.GetEntity()->QueryInterface(&skaterAnim))
        {
            float filtered = ApplyFilter(ApplyFilter(value, mFilter1), mFilter2);
            if (skaterAnim->GetIsRidingFakie())
                filtered = ApplyFilter(filtered, mFakieFilter);
            if (skaterAnim->GetIsMirrored())
                return ApplyFilter(filtered, mMirrorFilter);
            return filtered;
        }
        return value;
    }
};

/// Board adjust: copies the action graph's board adjust stick (BoardAdjustMag / BoardAdjustAngle intents) to the
/// motion graph intents "MGIntentMag" and "MGIntentAngle", the angle through "angleFilter" and negated when
/// mirrored ("negateOnMirror"). An angle that swings through the back (+-PI) is held at +-PI until it comes
/// back on the side it left, so the animation does not flip from one side to the other.
class BoardAdjust : public StateGraph::Behaviour
{
public:
    /// Per-context state: whether the angle is held at -PI (FROMNEG) or PI (FROMPOS), and the last angle.
    class Data : public StateGraph::Instance
    {
    public:
        enum eState
        {
            STATE_OK = 0,
            STATE_FROMNEG = 1,
            STATE_FROMPOS = 2,
        };

        BoardAdjust::Data::eState mState;
        float mLastAngle;




        /**
          \brief The state starts at STATE_OK; mLastAngle is set by Begin.
        */
        // 0x83003790
        Data()
            : mState(STATE_OK)
        {
        }
    };
private:
    Util::FastString<36> mMgIntentMag;
    Util::FastString<36> mMgIntentAngle;
    eFilter mAngleFilter;
    const bool mNegateOnMirror;
public:
    // 0x83001790
    BoardAdjust(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr), mAngleFilter(FILTER_NONE), mNegateOnMirror(attr.GetBool("negateOnMirror", true))
    {
        XCORE_ASSERT(attr.HasAttribute("MGIntentMag") && attr.HasAttribute("MGIntentAngle"));
        mMgIntentMag = attr.GetString("MGIntentMag");
        mMgIntentAngle = attr.GetString("MGIntentAngle");

        // Only the angle filters make sense for an angle (the intent is one, in radians,
        // passed on as it is otherwise).
        mAngleFilter = ParseFilter(attr.GetString("angleFilter", "none"));
        XCORE_ASSERT(mAngleFilter == FILTER_NONE || mAngleFilter == FILTER_ANGLE_FLIP || mAngleFilter == FILTER_ANGLE_ROT90 || mAngleFilter == FILTER_ANGLE_ROTN90);
    }
    // 0x830037E0
    virtual void Begin(StateGraph::Context &context) const
    {
        Data *data = context.GetInstance<Data>();
        data->mLastAngle = 0.0f;
        data->mState = Data::STATE_OK;
    }
    // 0x83084388
    virtual void Update(StateGraph::Context &context) const
    {
        Data *data = context.GetInstance<Data>();
        IActionGraph *actionGraph;
        IMotionGraph *motionGraph;
        Skater::ISkaterAnim *skaterAnim;
        if (!context.GetEntity()->QueryInterface(&actionGraph) || !context.GetEntity()->QueryInterface(&motionGraph)
            || !context.GetEntity()->QueryInterface(&skaterAnim))
            return;
        Intents &motionGraphIntents = motionGraph->GetMotionGraphIntents();
        const Intents &actionGraphIntents = actionGraph->GetActionGraphIntents();
        float mag = 0.0f;
        float angle = 0.0f;
        const bool hasAngle = actionGraphIntents.HasIntent(Skater::BoardAdjustAngleIntent, angle);
        if (!actionGraphIntents.HasIntent(Skater::BoardAdjustMagIntent, mag) || !hasAngle)
        {
            // The stick is released.
            motionGraphIntents.erase(mMgIntentMag);
            motionGraphIntents.erase(mMgIntentAngle);
            data->mLastAngle = 0.0f;
            data->mState = Data::STATE_OK;
            return;
        }
        motionGraphIntents[mMgIntentMag] = mag;
        angle = ApplyFilter(angle, mAngleFilter);
        if (mNegateOnMirror && skaterAnim->GetIsMirrored())
            angle *= -1.0f;

        // The angle wrapped through the back: its sign changed while the last angle was beyond 90 degrees.
        const float lastAngle = data->mLastAngle;
        bool wrapped = false;
        if (lastAngle * angle < 0.0f && fabsf(lastAngle) > rw::math::fpu::HALF_PI)
            wrapped = true;

        switch (data->mState)
        {
        case Data::STATE_OK:
            // Wrapping from either side starts holding the angle at that side.
            if (wrapped)
            {
                if (lastAngle < 0.0f)
                    data->mState = Data::STATE_FROMNEG;
                else if (lastAngle > 0.0f)
                    data->mState = Data::STATE_FROMPOS;
                else
                    XCORE_ASSERT(0);
            }
            break;

        // A held angle is released when the stick wraps back the way it came; the last angle
        // then lies on the side the hold is for. Wrapping on through the front (the sign
        // changes near 0 degrees) is no wrap: there the last angle is within 90 degrees.

        case Data::STATE_FROMNEG:
            // Held at -PI: the stick went from the negative side through the back to the
            // positive side. Wrapping back (from positive to negative) releases the hold.
            if (wrapped && lastAngle > 0.0f)
            {
                data->mState = Data::STATE_OK;
            }
            break;

        case Data::STATE_FROMPOS:
            // Held at PI: the stick went from the positive side through the back to the
            // negative side. Wrapping back (from negative to positive) releases the hold.
            // (The mirror image of STATE_FROMNEG.)
            if (wrapped && lastAngle < 0.0f)
            {
                data->mState = Data::STATE_OK;
            }
            break;

        default:
            // Not a state.
            XCORE_ASSERT(0);
            break;
        }

        // The filtered angle is remembered even while the output is held, so the wrap back
        // is detected on the stick's real movement (the stick, not the motion graph intent,
        // decides).
        data->mLastAngle = angle;

        // While held, the angle stays at the side it left from.
        switch (data->mState)
        {
        case Data::STATE_OK:
            break;

        case Data::STATE_FROMNEG:
            angle = -rw::math::fpu::PI;
            break;

        case Data::STATE_FROMPOS:
            angle = rw::math::fpu::PI;
            break;

        default:
            // Not a state.
            XCORE_ASSERT(0);
            break;
        }
        motionGraphIntents[mMgIntentAngle] = angle;
    }



    /**
      \brief Removes both motion graph intents.
      \param context  The state graph context.
    */
    // 0x83003A18
    virtual void End(StateGraph::Context &context) const
    {
        IMotionGraph *motionGraph;
        if (context.GetEntity()->QueryInterface(&motionGraph))
        {
            Intents &motionGraphIntents = motionGraph->GetMotionGraphIntents();
            motionGraphIntents.erase(mMgIntentMag);
            motionGraphIntents.erase(mMgIntentAngle);
        }
    }

    // 0x83003820
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return new Data;
    }
};

/// Writes how long the action graph intent "AGIntent" has been present (seconds) to the motion graph intent
/// "MGIntent"; without the intent the time restarts and the motion graph intent is removed.
class CreateMGTimeIntentFromAGIntent : public StateGraph::Behaviour
{
public:
    /// Per-context state: the time the intent has been present.
    class Data : public StateGraph::Instance
    {
    public:
        float mTime;

        // 0x83005178
        Data()
            : mTime(0.0f)
        {
        }
    };

private:
    Util::FastString<36> mMGIntent;
    Util::FastString<36> mAGIntent;

public:
    // 0x83003AB0
    CreateMGTimeIntentFromAGIntent(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr)
    {
        XCORE_ASSERT(attr.HasAttribute("MGIntent") && attr.HasAttribute("AGIntent"));
        mMGIntent = attr.GetString("MGIntent");
        mAGIntent = attr.GetString("AGIntent");
    }

    // 0x83084768
    virtual void Update(StateGraph::Context &context) const
    {
        Data *data = context.GetInstance<Data>();
        IActionGraph *actionGraph;
        if (!context.GetEntity()->QueryInterface(&actionGraph))
            return;
        IMotionGraph *motionGraph;
        if (!context.GetEntity()->QueryInterface(&motionGraph))
            return;

        Intents &motionGraphIntents = motionGraph->GetMotionGraphIntents();
        const Intents &actionGraphIntents = actionGraph->GetActionGraphIntents();
        if (actionGraphIntents.HasIntent(mAGIntent))
        {
            data->mTime += context.GetController()->GetDeltaTime();
            motionGraphIntents[mMGIntent] = data->mTime;
        }
        else
        {
            data->mTime = 0.0f;
            motionGraphIntents.erase(mMGIntent);
        }
    }

    // 0x830053F0
    virtual void End(StateGraph::Context &context) const
    {
        IMotionGraph *motionGraph;
        if (context.GetEntity()->QueryInterface(&motionGraph))
            motionGraph->GetMotionGraphIntents().erase(mMGIntent);
    }

    // 0x830051F0
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return new Data;
    }
};

/// Copies the action graph's Manual intent to the motion graph (removed while the action graph has none).
class ManualSignal : public StateGraph::Behaviour
{
public:

    /**
      \brief Has no parameters.
    */
    // 0x83005468
    ManualSignal(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr)
    {
    }

    // 0x83084878
    virtual void Update(StateGraph::Context &context) const
    {
        IActionGraph *actionGraph;
        if (!context.GetEntity()->QueryInterface(&actionGraph))
            return;
        IMotionGraph *motionGraph;
        if (!context.GetEntity()->QueryInterface(&motionGraph))
            return;

        Intents &motionGraphIntents = motionGraph->GetMotionGraphIntents();
        const Intents &actionGraphIntents = actionGraph->GetActionGraphIntents();
        float val = 0.0f;
        if (actionGraphIntents.HasIntent(Skater::ManualIntent, val))
            motionGraphIntents[Skater::ManualIntent] = val;
        else
            motionGraphIntents.erase(Skater::ManualIntent);
    }

    // 0x830054B8
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        // No per-context state.
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }
};

/// Signals a body flip (FrontFlip / BackFlip intent) to the motion graph: the last flip intent of the action graph
/// stays set for anim_motion extend_bodyflip_gesture seconds after it is released, and only within
/// extend_takeoff_point seconds after the skater left the ground.
class BodyFlippingSignal : public StateGraph::Behaviour
{
public:
    /// Per-context state: time since the flip intent was released, that flip, and the time in the air.
    class Data : public StateGraph::Instance
    {
    public:
        float mBodyFlipTime;
        Util::FastString<36> mLastFlipName;
        bool mIsFlipping;
        float mTimeInAir;

        // 0x830057F8
        Data()
            : mBodyFlipTime(0.0f),
              mIsFlipping(false),
              mTimeInAir(0.0f)
        {
        }
    };

    // 0x83005558
    BodyFlippingSignal(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr)
    {
    }

    // 0x830055D8
    virtual void Begin(StateGraph::Context &context) const
    {
        // Both windows start closed.
        Data *data = context.GetInstance<Data>();
        data->mBodyFlipTime = TheGlobalAttributeCollection::Get().anim_motion_body_flip->extend_bodyflip_gesture();
        data->mTimeInAir = TheGlobalAttributeCollection::Get().anim_motion_body_flip->extend_takeoff_point();
    }

    // 0x83084990
    virtual void Update(StateGraph::Context &context) const
    {
        Data *data = context.GetInstance<Data>();
        const bool inBodyFlipWindow = BodyFlipWindow(context);
        const bool inTakeOffWindow = TakeOffWindow(context);

        IMotionGraph *motionGraph;
        if (context.GetEntity()->QueryInterface(&motionGraph))
        {
            Intents &motionGraphIntents = motionGraph->GetMotionGraphIntents();
            if (inBodyFlipWindow && inTakeOffWindow)
            {
                motionGraphIntents[data->mLastFlipName] = 1.0f;
            }
            else
            {
                motionGraphIntents.erase(Skater::FrontFlipIntent);
                motionGraphIntents.erase(Skater::BackFlipIntent);
            }
        }
    }










    /**
      \brief Creates the per-context state.
      \return The new Data.

      Begin then sets both times to their windows' lengths, so neither window is open
      before a flip intent or a take-off has been seen.
    */
    // 0x83005948
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return new Data;
    }

private:
    /**
      \brief Tracks the flip intents of the action graph.
      \param context  The state graph context.
      \return         Whether a flip intent is held or was released less than extend_bodyflip_gesture seconds ago.
    */
    // 0x83005A60
    bool BodyFlipWindow(StateGraph::Context &context) const
    {
        Data *data = context.GetInstance<Data>();
        IActionGraph *actionGraph;
        if (context.GetEntity()->QueryInterface(&actionGraph))
        {
            const Intents &actionGraphIntents = actionGraph->GetActionGraphIntents();
            if (actionGraphIntents.HasIntent(Skater::FrontFlipIntent))
            {
                data->mBodyFlipTime = 0.0f;
                data->mLastFlipName = Skater::FrontFlipIntent;
            }
            else if (actionGraphIntents.HasIntent(Skater::BackFlipIntent))
            {
                data->mBodyFlipTime = 0.0f;
                data->mLastFlipName = Skater::BackFlipIntent;
            }
            else
            {
                // Released: the time runs up to the window's length and stops there.
                const float window = TheGlobalAttributeCollection::Get().anim_motion_body_flip->extend_bodyflip_gesture();
                data->mBodyFlipTime = rw::math::fpu::Min(data->mBodyFlipTime + context.GetController()->GetDeltaTime(), window);
            }

            if (data->mBodyFlipTime < TheGlobalAttributeCollection::Get().anim_motion_body_flip->extend_bodyflip_gesture())
                return true;
        }
        return false;
    }

    /**
      \brief Tracks the time in the air.
      \param context  The state graph context.
      \return         Whether the skater is in the air and left the ground less than extend_takeoff_point seconds ago.
    */
    // 0x83005678
    bool TakeOffWindow(StateGraph::Context &context) const
    {
        Data *data = context.GetInstance<Data>();
        const Physics::IPhysical *physical;
        if (context.GetEntity()->QueryInterface(&physical))
        {
            if (GetPhysOutVar(physical->GetPhysOut(), Filtered, FilteredPhysicsState) != Physics::FILTERED_PHYSICS_STATE_AIR)
            {
                data->mTimeInAir = 0.0f;
            }
            else
            {
                // In the air: the time runs up to the window's length and stops there.
                const float window = TheGlobalAttributeCollection::Get().anim_motion_body_flip->extend_takeoff_point();
                data->mTimeInAir = rw::math::fpu::Min(data->mTimeInAir + context.GetController()->GetDeltaTime(), window);
            }

            if (data->mTimeInAir > 0.0f && data->mTimeInAir < TheGlobalAttributeCollection::Get().anim_motion_body_flip->extend_takeoff_point())
                return true;
        }
        return false;
    }
};

/// Hook for Juice (the debug tool): performs the trick Juice::SkateSimManager asks for, by writing the Trick,
/// trick name and TrickHeight intents to the motion graph for one update.
class JuiceHook : public StateGraph::Behaviour
{
public:
    /// Per-context state: the trick name intent written last.
    class Data : public StateGraph::Instance
    {
    public:
        Util::FastString<36> mTrickName;

        // 0x83005DB0
        Data()
            : mTrickName(nullStringName)
        {
        }
    };

    // 0x83005C90
    JuiceHook(StateGraph::State *parent, IAttributeMap &attr)
        : StateGraph::Behaviour(parent, attr)
    {
    }

    // 0x83084A80
    virtual void Update(StateGraph::Context &context) const
    {
        RemoveIntent(context);

        Data *data = context.GetInstance<Data>();
        if (TheJuiceSkateSimManager::Get().GetEnableTrickPerform())
        {
            data->mTrickName = Util::FastString<36>(TheJuiceSkateSimManager::Get().GetTrickToPerform());
            const float trickHeight = TheJuiceSkateSimManager::Get().GetTrickHeight();

            IMotionGraph *motionGraph;
            if (context.GetEntity()->QueryInterface(&motionGraph))
            {
                Intents &motionGraphIntents = motionGraph->GetMotionGraphIntents();
                motionGraphIntents[Skater::TrickIntent] = 1.0f;
                motionGraphIntents[data->mTrickName] = 1.0f;
                motionGraphIntents[Skater::TrickHeightIntent] = trickHeight;
            }

            // The request is served once.
            TheJuiceSkateSimManager::Get().SetEnableTrickPerform(false);
        }
    }

    // 0x83005F28
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return new Data;
    }

private:
    // 0x83005FC8
    void RemoveIntent(StateGraph::Context &context) const
    {
        Data *data = context.GetInstance<Data>();
        IMotionGraph *motionGraph;
        if (context.GetEntity()->QueryInterface(&motionGraph))
        {
            motionGraph->GetMotionGraphIntents().erase(data->mTrickName);
            data->mTrickName = nullStringName;
        }
    }
};

/// The factory the behaviours register with.
typedef StateGraph::Factory<StateGraph::Behaviour, StateGraph::State> tBehaviourFactory;
typedef SingletonHolder<tBehaviourFactory, DynamicMemorySingletonTypeTraits<tBehaviourFactory> > tBehaviourFactorySingleton;

// Registration with the behaviour factory: 0x841E3348 ... 0x841E3578, dynamic initializers in this order.
static bool RegisteredCreateMGIntentFromAGIntent = tBehaviourFactorySingleton::Instance().RegisterNewClass<CreateMGIntentFromAGIntent>("CreateMGIntentFromAGIntent");
static bool RegisteredCreateConstMGIntent = tBehaviourFactorySingleton::Instance().RegisterNewClass<CreateConstMGIntent>("CreateConstMGIntent");
static bool RegisteredCreateMGTimeIntentFromAGIntent = tBehaviourFactorySingleton::Instance().RegisterNewClass<CreateMGTimeIntentFromAGIntent>("CreateMGTimeIntentFromAGIntent");
static bool RegisteredCreateTrickIntentFromGesture = tBehaviourFactorySingleton::Instance().RegisterNewClass<CreateTrickIntentFromGesture>("CreateTrickIntentFromGesture");
static bool RegisteredManualSignal = tBehaviourFactorySingleton::Instance().RegisterNewClass<ManualSignal>("ManualSignal");
static bool RegisteredBodyFlippingSignal = tBehaviourFactorySingleton::Instance().RegisterNewClass<BodyFlippingSignal>("BodyFlippingSignal");
static bool RegisteredBoardAdjust = tBehaviourFactorySingleton::Instance().RegisterNewClass<BoardAdjust>("BoardAdjust");
static bool RegisteredJuiceHook = tBehaviourFactorySingleton::Instance().RegisterNewClass<JuiceHook>("JuiceHook");

} // namespace Behaviours
} // namespace Sk8
