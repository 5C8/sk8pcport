// (c) Electronic Arts. All Rights Reserved.
/// \file
/// State graph behaviours of the photographer pedestrian: tracking the skater with the camera (bearing and pitch
/// fed to the animation) and reviewing the pictures, registered with the behaviour factory.
#include "debug/debugoverlay.h"
#include "entity/actor.h"
#include "entity/SkaterManager.h"
#include "interfaces/ianimatable.h"
#include "interfaces/ipedestrian.h"
#include "livingworld/entity/pedestrian/Pedestrian.h"
#include "livingworld/livingworldorientationoperations.h"
#include "livingworld_ai/state/pedestrianaistate.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_systemreckoning.h"
#include "scaffold/util/singletonholder.h"
#include "sim/sim.h"
#include "state/statebehaviour.h"
#include "state/statecontext.h"
#include "state/statehierarchicalcontroller.h"
#include "state/statefactory.h"
#include "state/StateState.h"

#include <xboxmath.h>

namespace Sk8 {
namespace PhotographerActions {

// 0x8416FB88
#line 17
static cVarBoolRef kShowPhotographerTargetInfo("AI_Photographer", "kShowPhotographerTargetInfo", "Show Photographer Target Info", false, NULL);

// The classes live only in this file; their members are defined in the class bodies (the linker map flags them
// inline; the generator's photographerbehaviours.h, which no PDB file list names, is an empty stub now).

/// Behaviour "TrackLocalSkater": the photographer turns its camera on the skater; the bearing and pitch from its
/// head to the skater drive the "BearingToTarget" and "PitchToTarget" animation attributes.
class TrackLocalSkater : public StateGraph::Behaviour
{
public:
    // 0x82B79260
#line 25
    TrackLocalSkater(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82BA3A38
#line 29
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return eastl::intrusive_ptr<StateGraph::Instance>();
    }

    // 0x82BA3A48
#line 34
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *photographer = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
#line 36
        XCORE_ASSERT(photographer != 0);
        photographer->ClearAllIntents();
        photographer->SuggestNextIntent("TrackSkater");
    }

    // 0x82BCEDF8
#line 43
    virtual void Update(StateGraph::Context &context) const
    {
        Pedestrian *photographer = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
#line 45
        XCORE_ASSERT(photographer != 0);
        photographer->SetAudioState(Audio::ePedestrianAudioState_PictureTaking);

        const Actor *skater = TheSimulation::Get().GetSkaterManager().GetLocal();
#line 51
        XCORE_ASSERT(skater != 0);
        const rw::math::vpu::Vector3 skaterPosition = skater->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass();
        const float bearing = LivingWorldOrientationOps::GetBearingToTarget(photographer->GetTargetTransform(), skaterPosition);
        const rw::math::vpu::Vector3 photographerHeadPosition = photographer->GetPosition() + rw::math::vpu::GetVector3_YAxis() * 0.9f;
        const float pitch = GetPitchToTarget(photographerHeadPosition, skaterPosition);

        if (kShowPhotographerTargetInfo)
        {
            Debug::DebugOverlay &debugOverlay = SingletonHolder<Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Debug::DebugOverlay> >::Get();
            const rw::math::vpu::Vector3 arrowEnd = rw::math::vpu::Normalize(skaterPosition - photographerHeadPosition) + photographerHeadPosition;
            debugOverlay.DrawArrow(photographerHeadPosition, arrowEnd, xcore::tRGBA::kPurple, xcore::tRGBA::kPurple, 1);
            debugOverlay.DrawText3D(arrowEnd, 40.0f, xcore::tRGBA::kOrange, "Bearing %f Pitch %f", bearing, pitch);
        }

        Anim::IAnimatable *animatable;
        photographer->QueryInterface(&animatable);
        if (animatable == NULL)
            return;

        animatable->AddSettableAtt(Util::FastString<30>("PitchToTarget"), pitch, false);
        animatable->AddSettableAtt(Util::FastString<30>("BearingToTarget"), bearing, false);
    }

    /**
      \brief The pitch (degrees) from a position up to a target point.
      \param currentPosition  Where the camera is.
      \param targetPoint      What it looks at.
      \return                 The elevation angle in degrees: the arc tangent of the height difference over the
                              distance on the ground plane.
    */
    // 0x82B8B058
#line 80
    float GetPitchToTarget(const rw::math::vpu::Vector3 &currentPosition, const rw::math::vpu::Vector3 &targetPoint) const
    {
        rw::math::vpu::Vector3 groundDelta = targetPoint - currentPosition;
        const rw::math::vpu::VecFloat height = rw::math::vpu::VecFloat(targetPoint.Y()) - rw::math::vpu::VecFloat(currentPosition.Y());
        groundDelta.SetY(0.0f);
        const rw::math::vpu::VecFloat groundDistance = rw::math::vpu::Magnitude(groundDelta);
        return (rw::math::vpu::ATan(rw::math::vpu::VecFloat(height.GetFloat() / groundDistance.GetFloat())) * 57.29578f).GetFloat();
    }
};

/// Behaviour "ReviewingPictures": the photographer reviews its pictures for 30 seconds (tReviewingData), then
/// clears its "reviewing pictures" flag.
class ReviewingPictures : public StateGraph::Behaviour
{
public:
    // 0x82B792C8
#line 96
    ReviewingPictures(StateGraph::State *parent, IAttributeMap &attr) : StateGraph::Behaviour(parent, attr) {}

    // 0x82BB85B8
#line 100
    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const
    {
        return new tReviewingData;
    }

    // 0x82BA3B40
#line 105
    virtual void Begin(StateGraph::Context &context) const
    {
        Pedestrian *photographer = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
#line 107
        XCORE_ASSERT(photographer != 0);
        photographer->ClearAllIntents();
        photographer->SuggestNextIntent("ReviewRecent");
    }

    // 0x82BA3C38
#line 114
    virtual void Update(StateGraph::Context &context) const
    {
        Pedestrian *photographer = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(context.GetEntity()));
#line 116
        XCORE_ASSERT(photographer != 0);

        tReviewingData *data = context.GetInstance<tReviewingData>();
#line 119
        XCORE_ASSERT(data != 0);
        data->ReviewTimer -= context.GetController()->GetDeltaTime();
        if (data->ReviewTimer < 0.0f)
            photographer->GetAIStateStorage().mPhotographerReviewingPictures = false;
    }

    /// Per-photographer state: the seconds of reviewing left.
    class tReviewingData : public StateGraph::Instance
    {
    public:
        float ReviewTimer;

        // 0x82BA3D50
#line 137
        tReviewingData() : ReviewTimer(30.0f) {}
    };
};

/// The behaviour factory the behaviours register with.
typedef StateGraph::Factory<StateGraph::Behaviour, StateGraph::State> tBehaviourFactory;
typedef SingletonHolder<tBehaviourFactory, DynamicMemorySingletonTypeTraits<tBehaviourFactory> > tBehaviourFactorySingleton;

// 0x8416FBE8
#line 145
static bool RegisteredReviewingPictures = tBehaviourFactorySingleton::Instance().RegisterNewClass<ReviewingPictures>("ReviewingPictures");
static bool RegisteredTrackLocalSkater = tBehaviourFactorySingleton::Instance().RegisterNewClass<TrackLocalSkater>("TrackLocalSkater"); // 0x8416FC38

} // namespace PhotographerActions
} // namespace Sk8
