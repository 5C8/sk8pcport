// (c) Electronic Arts. All Rights Reserved.

/// \file
/// State graph context: what a state graph instance runs on (entity, controller, state data).

#ifndef STATE_STATECONTEXT_H
#define STATE_STATECONTEXT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/impl/thread.h"
#include "livingworld/collision/livingworldcollisionbody.h"
namespace Sk8 {

class Entity;

namespace Camera {

class GameCameraController;

} // namespace Camera

namespace LivingWorld {

class IBehaviourSource;
class IBehaviourSink;

} // namespace LivingWorld
} // namespace Sk8

namespace StateGraph {

class HierarchicalController;
class Instance;

/// The context a state graph runs in: the entity, its hierarchical controller, the instance
/// data of the running behaviour, the game camera controller and the living-world behaviour
/// source and sink.
class Context
{
    HierarchicalController *mController;
    Sk8::Entity *mEntity;
    Instance *mInstance;
    Sk8::Camera::GameCameraController *mGameCameraController;
    Sk8::LivingWorld::IBehaviourSource *mBehaviourSource;
    Sk8::LivingWorld::IBehaviourSink *mBehaviourSink;

public:
    // 0x82964410
    Context(Sk8::Entity *pEntity)
    : mEntity(pEntity),
          mController(NULL),
          mInstance(NULL),
          mGameCameraController(NULL),
          mBehaviourSource(NULL),
          mBehaviourSink(NULL)
    {
    }

    bool operator==(const Context &) const;

    // 0x82B73C28
    HierarchicalController *GetController() const
    {
        return mController;
    }

    // 0x82FE4D30
    void SetController(HierarchicalController *pController)
    {
        mController = pController;
    }

    // 0x82B73B48
    Sk8::Entity *GetEntity()
    {
        return mEntity;
    }

    // 0x82A39E28
    const Sk8::Entity *GetEntity() const
    {
        return mEntity;
    }

    // 0x82964438
    void SetEntity(Sk8::Entity *entity)
    {
        mEntity = entity;
    }

    // 0x82FE4D40
    void SetInstance(Instance *instance)
    {
        mInstance = instance;
    }

    /**
      \brief Returns the instance data of the running behaviour as its concrete type.
      \return The instance, cast to T (a StateGraph::Instance subclass, the behaviour's Data).
    */
    // 0x82B7E350: StateGraph::Context::GetInstance<Sk8::Behaviours::SecurityGuardInvestigate::Data>
    // 0x82B7E3A0: StateGraph::Context::GetInstance<Sk8::Behaviours::PedestrianColliding::tCollidingData>
    // 0x82B7E408: StateGraph::Context::GetInstance<Sk8::Behaviours::TargetProp::Data>
    // 0x82B7E418: StateGraph::Context::GetInstance<Sk8::Behaviours::Wander::Data>
    // 0x82B7E428: StateGraph::Context::GetInstance<Sk8::Behaviours::AvoidSkater::Data>
    // 0x82B7E438: StateGraph::Context::GetInstance<Sk8::Behaviours::RestFromChase::Data>
    // 0x82B7E4A0: StateGraph::Context::GetInstance<Sk8::Behaviours::ConverseGreet::Data>
    // 0x82B7E4B0: StateGraph::Context::GetInstance<Sk8::Behaviours::AttemptTakeDown::Data>
    // 0x82B7E4F0: StateGraph::Context::GetInstance<Sk8::Behaviours::StandAndWatchSkater::Data>
    // 0x82B7E558: StateGraph::Context::GetInstance<Sk8::PhotographerActions::ReviewingPictures::tReviewingData>
    // 0x82BC8AF8: StateGraph::Context::GetInstance<Sk8::Behaviours::Spectate::Data>
    // 0x82FFB830: StateGraph::Context::GetInstance<Sk8::Behaviours::CreateConstMGIntent::Data>
    // 0x82FFCB58: StateGraph::Context::GetInstance<Sk8::Behaviours::CreateTrickIntentFromGesture::Data>
    // 0x830013B0: StateGraph::Context::GetInstance<Sk8::Behaviours::CreateMGIntentFromAGIntent::Data>
    // 0x83003780: StateGraph::Context::GetInstance<Sk8::Behaviours::BoardAdjust::Data>
    // 0x83005168: StateGraph::Context::GetInstance<Sk8::Behaviours::CreateMGTimeIntentFromAGIntent::Data>
    // 0x830055A8: StateGraph::Context::GetInstance<Sk8::Behaviours::BodyFlippingSignal::Data>
    // 0x83005D10: StateGraph::Context::GetInstance<Sk8::Behaviours::JuiceHook::Data>
    // 0x8300C288: StateGraph::Context::GetInstance<Sk8::Behaviours::SettingBodyTilt::Data>
    // 0x8300CCB0: StateGraph::Context::GetInstance<Sk8::Behaviours::SetManualAngle::Data>
    // 0x83022D58: StateGraph::Context::GetInstance<Sk8::Behaviours::BodySpin::Data>
    // 0x83025078: StateGraph::Context::GetInstance<Sk8::Behaviours::Pumping::Data>
    // 0x83025CB8: StateGraph::Context::GetInstance<Sk8::Behaviours::FakieHeadChannel::Data>
    // 0x8302F318: StateGraph::Context::GetInstance<Sk8::Behaviours::JumpInto::Data>
    // 0x8302F7D8: StateGraph::Context::GetInstance<Sk8::Behaviours::SetPushCoefs::Data>
    // 0x830305A8: StateGraph::Context::GetInstance<Sk8::Behaviours::ComputeFirstPushStrength::Data>
    // 0x83031B38: StateGraph::Context::GetInstance<Sk8::Behaviours::PushCycle::Data>
    // 0x83033620: StateGraph::Context::GetInstance<Sk8::Behaviours::KickTurnSteering::Data>
    // 0x83035F78: StateGraph::Context::GetInstance<Sk8::Behaviours::Wipeout::Data>
    // 0x8303B228: StateGraph::Context::GetInstance<Sk8::Behaviours::ControlAirLegExtension::Data>
    // 0x8303C498: StateGraph::Context::GetInstance<Sk8::Behaviours::StoreLandingData::Data>
    // 0x830423F8: StateGraph::Context::GetInstance<Sk8::Behaviours::GrindControlFade::Data>
    // 0x83043708: StateGraph::Context::GetInstance<Sk8::Behaviours::ControlGrindCrouch::Data>
    // 0x83048448: StateGraph::Context::GetInstance<Sk8::Behaviours::FilterMotionGraphIntent::Data>
    // 0x83048C10: StateGraph::Context::GetInstance<Sk8::Behaviours::SlowMotionController::Data>
    // 0x83049970: StateGraph::Context::GetInstance<Sk8::Behaviours::UpdateRidingFakie::Data>
    // 0x8304A400: StateGraph::Context::GetInstance<Sk8::Behaviours::PowerSliding::Data>
    // 0x8304C4E0: StateGraph::Context::GetInstance<Sk8::Behaviours::PowerSlideDecel::Data>
    // 0x83051688: StateGraph::Context::GetInstance<Sk8::Behaviours::SetTurning::Data>
    // 0x83058460: StateGraph::Context::GetInstance<Sk8::Behaviours::PlayAnimation::Data>
    // 0x83064A00: StateGraph::Context::GetInstance<Sk8::Behaviours::Crouching::Data>
    // 0x83067858: StateGraph::Context::GetInstance<Sk8::Behaviours::DisableTricks::Data>
    template <class T>
    T *GetInstance() const
    {
        return static_cast<T *>(mInstance);
    }

    // 0x82FE80D0
    void SetBehaviourSource(Sk8::LivingWorld::IBehaviourSource *pSource)
    {
        // The watchdog asserts that no two threads use the behaviour source at the same time.
        static volatile unsigned __int64 sWatchDogId;
        xcore::WatchDog watchDog(sWatchDogId);
        mBehaviourSource = pSource;
    }

    // 0x82B86580
    Sk8::LivingWorld::IBehaviourSource *GetBehaviourSource() const
    {
        static volatile unsigned __int64 sWatchDogId;
        xcore::WatchDog watchDog(sWatchDogId);
        return mBehaviourSource;
    }

    // 0x82B865E0
    void SetCurrentBehaviourSink(Sk8::LivingWorld::IBehaviourSink *pSink)
    {
        static volatile unsigned __int64 sWatchDogId;
        xcore::WatchDog watchDog(sWatchDogId);
        mBehaviourSink = pSink;
    }

    // 0x82B86650
    Sk8::LivingWorld::IBehaviourSink *GetBehaviourSink() const
    {
        static volatile unsigned __int64 sWatchDogId;
        xcore::WatchDog watchDog(sWatchDogId);
        return mBehaviourSink;
    }

    // 0x82964448
    void SetGameCameraController(Sk8::Camera::GameCameraController *pGameCameraController)
    {
        mGameCameraController = pGameCameraController;
    }

    // 0x82967530
    Sk8::Camera::GameCameraController *GetGameCameraController() const
    {
        return mGameCameraController;
    }
};

} // namespace StateGraph

#endif // STATE_STATECONTEXT_H
