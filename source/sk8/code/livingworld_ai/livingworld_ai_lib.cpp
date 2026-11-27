// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The living world AI library's bulk-build unit (livingworld_ai_lib.obj): a constant the PDB
/// gives no source line, and the compiler-generated functions it attributes to the unit.

// Member list recovered from the final build's PDB: sk8_na_f_na_f.pdb (Oct 11 2007) gives
// module livingworld_ai_lib.obj the source files below (DBI module source list); sk8_na_f_na_f.map places
// their functions in livingworld_ai_lib.obj. Order: the address of each member's first function in the
// module's line table (a bulk unit emits its members' code in include order); members
// with no code in the final build sit at their alphabetical place. On the Xbox these
// sources were one translation unit, so file-static data is shared between them.
#include "sk8/code/livingworld_ai/state/plugin/pluginoverrideconditions.cpp"
#include "sk8/code/livingworld_ai/state/plugin/pluginoverridebehaviours.cpp"
#include "sk8/code/livingworld_ai/state/intent/intentconditions.cpp"
#include "sk8/code/livingworld_ai/state/locomotion/locomotionconditions.cpp"
#include "sk8/code/livingworld_ai/state/channel/channelconditions.cpp"
#include "sk8/code/livingworld_ai/state/collision/collidingconditions.cpp"
#include "sk8/code/livingworld_ai/state/collision/collidingbehaviour.cpp"
#include "sk8/code/livingworld_ai/state/PedestrianBehaviours.cpp"
#include "sk8/code/livingworld_ai/state/pedestrianconditions.cpp"
#include "sk8/code/livingworld_ai/state/photographer/photographerbehaviours.cpp"
#include "sk8/code/livingworld_ai/state/photographer/photographerconditions.cpp"
#include "sk8/code/livingworld_ai/state/securityguardbehaviours.cpp"
#include "sk8/code/livingworld_ai/state/securityguardconditions.cpp"
#include "sk8/code/livingworld_ai/state/VehicleBehaviours.cpp"
#include "sk8/code/livingworld_ai/state/vehicleconditions.cpp"
#include "sk8/code/livingworld_ai/state/VehicleTransitionHooks.cpp"
#include "sk8/code/livingworld_ai/state/ChaseManager.cpp"
#include "sk8/code/livingworld_ai/state/PedestrianAIState.cpp"
#include "sk8/code/livingworld_ai/transferable/transferconditions.cpp"
#include "sk8/code/livingworld_ai/transferable/transferablecontent.cpp"
#include "sk8/code/livingworld_ai/Navigation/navigation.cpp"
#include "sk8/code/livingworld_ai/Navigation/VehicleAvoidanceNavModifier.cpp"
#include "sk8/code/livingworld_ai/Navigation/physicsnavigation.cpp"
#include "sk8/code/livingworld_ai/Navigation/targetlist.cpp"
#include "sk8/code/livingworld_ai/Navigation/GeneralNavModifier.cpp"
#include "sk8/code/livingworld_ai/Navigation/chaseglue.cpp"
#include "sk8/code/livingworld_ai/Navigation/SkaterAvoidanceNavModifier.cpp"
#include "sk8/code/livingworld_ai/Navigation/waypointtargetiterator.cpp"
#include "sk8/code/livingworld_ai/Navigation/fleetargetiterator.cpp"
#include "sk8/code/livingworld_ai/Navigation/securitychasetargetiterator.cpp"
#include "sk8/code/livingworld_ai/Navigation/pedestrianchasetargetiterator.cpp"
#include "sk8/code/livingworld_ai/Navigation/randomdirectiontargetiterator.cpp"
#include "sk8/code/livingworld_ai/Navigation/vehiclefleetargetiterator.cpp"
#include "sk8/code/livingworld_ai/Navigation/navigationutil.cpp"
#include "sk8/code/livingworld_ai/intent/IntentGen.cpp"
#include "sk8/code/livingworld_ai/intent/intentgenpacket.cpp"
#include "sk8/code/livingworld_ai/prop/ActorTracker.cpp"
#include "sk8/code/livingworld_ai/prop/simside_particleemitter.cpp"
#include "sk8/code/livingworld_ai/prop/gatheringarea.cpp"
#include "sk8/code/livingworld_ai/pathogen/solver.cpp"
#include "sk8/code/livingworld_ai/pathogen/meshstore.cpp"
#include "sk8/code/livingworld_ai/pathogen/types.cpp"
#include "sk8/code/livingworld_ai/pathogen/targetprovider.cpp"
#include "sk8/code/livingworld_ai/pathogen/navrig.cpp"
#include "sk8/code/livingworld_ai/pathogen/entitynavigation.cpp"
#include "sk8/code/livingworld_ai/pathogen/navrigvalidator.cpp"
#include "sk8/code/livingworld_ai/waypoint/waypointgroup.cpp"
#include "sk8/code/livingworld_ai/waypoint/waypoint.cpp"

// The definitions the PDB gives this unit without a source line are in their sources:
// DEFAULT_ARRIVAL_RADIUS to sk8/code/livingworld_ai/Navigation/navigation.cpp.

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x82B73A98: Sk8::Conditions::IsPluginCollisionOverride::~IsPluginCollisionOverride (compiler-generated)
// 0x82B73AF0: Sk8::Conditions::IsPluginAvoidOverride::~IsPluginAvoidOverride (compiler-generated)
// 0x82B73B58: Sk8::Behaviours::OverridePluginCollision::~OverridePluginCollision (compiler-generated)
// 0x82B73BC0: Sk8::Behaviours::OverridePluginAvoid::~OverridePluginAvoid (compiler-generated)
// 0x82B73C38: Sk8::Behaviours::MonitoredIntentComplete::~MonitoredIntentComplete (compiler-generated)
// 0x82B73C90: Sk8::Behaviours::IsLocomotionTransitioning::~IsLocomotionTransitioning (compiler-generated)
// 0x82B73CE8: Sk8::Behaviours::IsLocomotionTurning::~IsLocomotionTurning (compiler-generated)
// 0x82B73D40: Sk8::Behaviours::CanPlayPedestrianChannel::~CanPlayPedestrianChannel (compiler-generated)
// 0x82B73DD0: Sk8::Behaviours::IsPedestrianChannelComplete::~IsPedestrianChannelComplete (compiler-generated)
// 0x82B73E98: Sk8::Behaviours::IsPedRequiredToBeginColliding::~IsPedRequiredToBeginColliding (compiler-generated)
// 0x82B73F60: Sk8::Behaviours::IsCollisionWithLocalSkater::~IsCollisionWithLocalSkater (compiler-generated)
// 0x82B74028: Sk8::Behaviours::IsCollisionWithActor::~IsCollisionWithActor (compiler-generated)
// 0x82B74080: Sk8::Behaviours::IsPedestrianColliding::~IsPedestrianColliding (compiler-generated)
// 0x82B74868: Sk8::Behaviours::PedestrianColliding::~PedestrianColliding (compiler-generated)
// 0x82B74C58: Sk8::Behaviours::LookAt::~LookAt (compiler-generated)
// 0x82B74D18: Sk8::Behaviours::TargetProp::~TargetProp (compiler-generated)
// 0x82B74D90: Sk8::Behaviours::ExitPlugin::~ExitPlugin (compiler-generated)
// 0x82B74E00: Sk8::Behaviours::Plugin::~Plugin (compiler-generated)
// 0x82B74F80: Sk8::Behaviours::Wander::~Wander (compiler-generated)
// 0x82B75138: Sk8::Behaviours::AvoidSkater::~AvoidSkater (compiler-generated)
// 0x82B751F0: Sk8::Behaviours::RestFromChase::~RestFromChase (compiler-generated)
// 0x82B75310: Sk8::Behaviours::SuggestVelocity::~SuggestVelocity (compiler-generated)
// 0x82B753B0: Sk8::Behaviours::PedestrianWarn::~PedestrianWarn (compiler-generated)
// 0x82B75420: Sk8::Behaviours::ChannelWarn::~ChannelWarn (compiler-generated)
// 0x82B754C0: Sk8::Behaviours::PedestrianChaseSkater::~PedestrianChaseSkater (compiler-generated)
// 0x82B75528: Sk8::Behaviours::PedestrianDoTakeDown::~PedestrianDoTakeDown (compiler-generated)
// 0x82B75598: Sk8::Behaviours::Greet_Sink::~Greet_Sink (compiler-generated)
// 0x82B756F8: Sk8::Behaviours::ConverseGreet::~ConverseGreet (compiler-generated)
// 0x82B75770: Sk8::Behaviours::PedestrianAlert::~PedestrianAlert (compiler-generated)
// 0x82B757D8: Sk8::Behaviours::Cell_Sink::~Cell_Sink (compiler-generated)
// 0x82B75850: Sk8::Behaviours::Exit_Cell::~Exit_Cell (compiler-generated)
// 0x82B75908: Sk8::Behaviours::StopChannel::~StopChannel (compiler-generated)
// 0x82B75A88: Sk8::Behaviours::Converse::~Converse (compiler-generated)
// 0x82B75C08: Sk8::Behaviours::TargetConverse::~TargetConverse (compiler-generated)
// 0x82B75C70: Sk8::Behaviours::ExitConverse::~ExitConverse (compiler-generated)
// 0x82B75CE8: Sk8::Behaviours::StopSpectate::~StopSpectate (compiler-generated)
// 0x82B75D58: Sk8::Behaviours::LockAndTargetWayPoint::~LockAndTargetWayPoint (compiler-generated)
// 0x82B75DC8: Sk8::Behaviours::UnlockWaypoint::~UnlockWaypoint (compiler-generated)
// 0x82B75E38: Sk8::Behaviours::Patrol::~Patrol (compiler-generated)
// 0x82B75EA0: Sk8::Behaviours::PlayerRecognition::~PlayerRecognition (compiler-generated)
// 0x82B75F88: Sk8::Behaviours::AttemptTakeDown::~AttemptTakeDown (compiler-generated)
// 0x82B76038: Sk8::Behaviours::TakeDownFailure::~TakeDownFailure (compiler-generated)
// 0x82B760A0: Sk8::Behaviours::TakeDownSuccess::~TakeDownSuccess (compiler-generated)
// 0x82B761A8: Sk8::Behaviours::WanderAmbience::~WanderAmbience (compiler-generated)
// 0x82B76210: Sk8::Behaviours::CollisionNearbyReaction::~CollisionNearbyReaction (compiler-generated)
// 0x82B762B8: Sk8::Behaviours::DoGather::~DoGather (compiler-generated)
// 0x82B76358: Sk8::Behaviours::RunFromHonker::~RunFromHonker (compiler-generated)
// 0x82B763C0: Sk8::Behaviours::WanderWait::~WanderWait (compiler-generated)
// 0x82B76430: Sk8::Behaviours::DoTakeDownPredictions::~DoTakeDownPredictions (compiler-generated)
// 0x82B764A0: Sk8::Behaviours::ScanForLeadPedestrian::~ScanForLeadPedestrian (compiler-generated)
// 0x82B76548: Sk8::Behaviours::WanderOnRoad::~WanderOnRoad (compiler-generated)
// 0x82B765B8: Sk8::Behaviours::WanderFollow::~WanderFollow (compiler-generated)
// 0x82B76620: Sk8::Behaviours::PreventAvoidSkater::~PreventAvoidSkater (compiler-generated)
// 0x82B766F8: Sk8::Behaviours::StandAndWatchSkater::~StandAndWatchSkater (compiler-generated)
// 0x82B76760: Sk8::Behaviours::BigBlackPatrol::~BigBlackPatrol (compiler-generated)
// 0x82B767C8: Sk8::Behaviours::TurnToFaceSkater::~TurnToFaceSkater (compiler-generated)
// 0x82B76830: Sk8::Behaviours::TauntSkater::~TauntSkater (compiler-generated)
// 0x82B76898: Sk8::Behaviours::Disappoint::~Disappoint (compiler-generated)
// 0x82B76940: Sk8::Behaviours::ProTrackSkater::~ProTrackSkater (compiler-generated)
// 0x82B769A8: Sk8::Behaviours::ProWaitingForSkater::~ProWaitingForSkater (compiler-generated)
// 0x82B76A28: Sk8::Behaviours::RegisterRecognizer::~RegisterRecognizer (compiler-generated)
// 0x82B76B18: Sk8::Behaviours::UseCrossWalk::~UseCrossWalk (compiler-generated)
// 0x82B76B80: Sk8::Behaviours::NoRoadWander::~NoRoadWander (compiler-generated)
// 0x82B76BE8: Sk8::Behaviours::IgnoreCollision::~IgnoreCollision (compiler-generated)
// 0x82B76C60: Sk8::Behaviours::WaitForCrossWalk::~WaitForCrossWalk (compiler-generated)
// 0x82B76CC8: Sk8::Behaviours::DisableHeavyCollision::~DisableHeavyCollision (compiler-generated)
// 0x82B76D30: Sk8::Behaviours::DisableCollisionSliding::~DisableCollisionSliding (compiler-generated)
// 0x82B76D98: Sk8::Behaviours::DisableNavigation::~DisableNavigation (compiler-generated)
// 0x82B76E40: Sk8::Behaviours::TargetEdgeOfPathBoundary::~TargetEdgeOfPathBoundary (compiler-generated)
// 0x82B76EB8: Sk8::Behaviours::LockToCurrentPosition::~LockToCurrentPosition (compiler-generated)
// 0x82B76FB8: Sk8::Behaviours::OverrideAnimData::~OverrideAnimData (compiler-generated)
// 0x82B77020: Sk8::Behaviours::FaceInterimTarget::~FaceInterimTarget (compiler-generated)
// 0x82B77088: Sk8::Behaviours::DisableNavRigOverrides::~DisableNavRigOverrides (compiler-generated)
// 0x82B77110: Sk8::Conditions::IsStopped::~IsStopped (compiler-generated)
// 0x82B77168: Sk8::Conditions::HasPlugin::~HasPlugin (compiler-generated)
// 0x82B77348: Sk8::Conditions::OutsideOfGroupRadius::~OutsideOfGroupRadius (compiler-generated)
// 0x82B773F0: Sk8::Conditions::MemberOfGroup::~MemberOfGroup (compiler-generated)
// 0x82B77498: Sk8::Conditions::SkaterVelocityExceeds::~SkaterVelocityExceeds (compiler-generated)
// 0x82B77540: Sk8::Conditions::CanHearSkater::~CanHearSkater (compiler-generated)
// 0x82B77690: Sk8::Conditions::CanSeeSkater::~CanSeeSkater (compiler-generated)
// 0x82B77788: Sk8::Conditions::IsFacingSkater::~IsFacingSkater (compiler-generated)
// 0x82B77848: Sk8::Conditions::IsFacingInterimTarget::~IsFacingInterimTarget (compiler-generated)
// 0x82B778F0: Sk8::Conditions::PredictedToCrossSkaterPath::~PredictedToCrossSkaterPath (compiler-generated)
// 0x82B77998: Sk8::Conditions::SkaterVelocityMadeGoodExceeds::~SkaterVelocityMadeGoodExceeds (compiler-generated)
// 0x82B77A40: Sk8::Conditions::InSkaterRadius::~InSkaterRadius (compiler-generated)
// 0x82B77A98: Sk8::Conditions::InvestigateTimeExceeded::~InvestigateTimeExceeded (compiler-generated)
// 0x82B77C48: Sk8::Conditions::WarnCount::~WarnCount (compiler-generated)
// 0x82B77CE0: Sk8::Conditions::ShouldFlee::~ShouldFlee (compiler-generated)
// 0x82B77D38: Sk8::Conditions::MinTimeAfterWarn::~MinTimeAfterWarn (compiler-generated)
// 0x82B77D90: Sk8::Conditions::IsExhausted::~IsExhausted (compiler-generated)
// 0x82B77DE8: Sk8::Conditions::IsRested::~IsRested (compiler-generated)
// 0x82B77E40: Sk8::Conditions::SkaterIsBeingChasedGeneral::~SkaterIsBeingChasedGeneral (compiler-generated)
// 0x82B77F90: Sk8::Conditions::SkaterInFrontalCone::~SkaterInFrontalCone (compiler-generated)
// 0x82B780C0: Sk8::Conditions::DistanceFromProp::~DistanceFromProp (compiler-generated)
// 0x82B78118: Sk8::Conditions::LookAtTimeOut::~LookAtTimeOut (compiler-generated)
// 0x82B78170: Sk8::Conditions::AlertComplete::~AlertComplete (compiler-generated)
// 0x82B781C8: Sk8::Conditions::CanAttemptTakeDown::~CanAttemptTakeDown (compiler-generated)
// 0x82B78220: Sk8::Conditions::DidCollideWithSkater::~DidCollideWithSkater (compiler-generated)
// 0x82B78278: Sk8::Conditions::ShouldWarn::~ShouldWarn (compiler-generated)
// 0x82B782D0: Sk8::Conditions::ShouldChaseSkaterAfterWarning::~ShouldChaseSkaterAfterWarning (compiler-generated)
// 0x82B78380: Sk8::Conditions::SimpleRandom::~SimpleRandom (compiler-generated)
// 0x82B783D8: Sk8::Conditions::SourceEntitySharesPlugin::~SourceEntitySharesPlugin (compiler-generated)
// 0x82B78498: Sk8::Conditions::HasArrivedAtTarget::~HasArrivedAtTarget (compiler-generated)
// 0x82B784F0: Sk8::Conditions::BothEntitiesInConversePosition::~BothEntitiesInConversePosition (compiler-generated)
// 0x82B78548: Sk8::Conditions::TimedRangeRandom::~TimedRangeRandom (compiler-generated)
// 0x82B785A0: Sk8::Conditions::IsOnIntersection::~IsOnIntersection (compiler-generated)
// 0x82B785F8: Sk8::Conditions::IsOnRoad::~IsOnRoad (compiler-generated)
// 0x82B78650: Sk8::Conditions::EntityTypesAreSame::~EntityTypesAreSame (compiler-generated)
// 0x82B786A8: Sk8::Conditions::ShouldSyncExitConverse::~ShouldSyncExitConverse (compiler-generated)
// 0x82B78758: Sk8::Conditions::IsAtWaypoint::~IsAtWaypoint (compiler-generated)
// 0x82B787B0: Sk8::Conditions::HasWaypointLocked::~HasWaypointLocked (compiler-generated)
// 0x82B78808: Sk8::Conditions::IsTargetingWaypoint::~IsTargetingWaypoint (compiler-generated)
// 0x82B78860: Sk8::Conditions::SpectatorIsBored::~SpectatorIsBored (compiler-generated)
// 0x82B788B8: Sk8::Conditions::TakedownAnimComplete::~TakedownAnimComplete (compiler-generated)
// 0x82B78910: Sk8::Conditions::TakeDownAttemptSuccessful::~TakeDownAttemptSuccessful (compiler-generated)
// 0x82B78968: Sk8::Conditions::TakeDownAttemptFailed::~TakeDownAttemptFailed (compiler-generated)
// 0x82B78A00: Sk8::Conditions::IsEntityCategory::~IsEntityCategory (compiler-generated)
// 0x82B78A58: Sk8::Conditions::ColliderNearby::~ColliderNearby (compiler-generated)
// 0x82B78AB0: Sk8::Conditions::IsPatrolling::~IsPatrolling (compiler-generated)
// 0x82B78B08: Sk8::Conditions::InGatherArea::~InGatherArea (compiler-generated)
// 0x82B78B60: Sk8::Conditions::GatherTimedOut::~GatherTimedOut (compiler-generated)
// 0x82B78BB8: Sk8::Conditions::IsGathering::~IsGathering (compiler-generated)
// 0x82B78C68: Sk8::Conditions::AtGatherDistance::~AtGatherDistance (compiler-generated)
// 0x82B78CC0: Sk8::Conditions::IsBeingHonkedAt::~IsBeingHonkedAt (compiler-generated)
// 0x82B78D18: Sk8::Conditions::CanRecognizePlayer::~CanRecognizePlayer (compiler-generated)
// 0x82B78D70: Sk8::Conditions::WanderWaitTimer::~WanderWaitTimer (compiler-generated)
// 0x82B78DC8: Sk8::Conditions::HasLeadPedestrian::~HasLeadPedestrian (compiler-generated)
// 0x82B78E80: Sk8::Conditions::MaxRecognizersExceeded::~MaxRecognizersExceeded (compiler-generated)
// 0x82B78ED8: Sk8::Conditions::TargetConverseTimeout::~TargetConverseTimeout (compiler-generated)
// 0x82B78F40: Sk8::Conditions::WalkSignSaysGo::~WalkSignSaysGo (compiler-generated)
// 0x82B78FE0: Sk8::Conditions::IsNearCrossWalk::~IsNearCrossWalk (compiler-generated)
// 0x82B79038: Sk8::Conditions::IsEnteringCrossWalk::~IsEnteringCrossWalk (compiler-generated)
// 0x82B79090: Sk8::Conditions::HasCrossedCrossWalk::~HasCrossedCrossWalk (compiler-generated)
// 0x82B790E8: Sk8::Conditions::AlternatePathingTimedOut::~AlternatePathingTimedOut (compiler-generated)
// 0x82B79198: Sk8::Conditions::AStarTargetUnreachable::~AStarTargetUnreachable (compiler-generated)
// 0x82B791F0: Sk8::Conditions::SkaterIsOnNonZeroMeshCell::~SkaterIsOnNonZeroMeshCell (compiler-generated)
// 0x82B79258: Sk8::Conditions::PathingFailureLastSeek::~PathingFailureLastSeek (compiler-generated)
// 0x82B792B0: Sk8::PhotographerActions::TrackLocalSkater::~TrackLocalSkater (compiler-generated)
// 0x82B79318: Sk8::PhotographerActions::ReviewingPictures::~ReviewingPictures (compiler-generated)
// 0x82B79380: Sk8::Behaviours::IsPhotographerTakingPictures::~IsPhotographerTakingPictures (compiler-generated)
// 0x82B793D8: Sk8::Behaviours::IsPhotographerReviewingPictures::~IsPhotographerReviewingPictures (compiler-generated)
// 0x82B79440: Sk8::Behaviours::GuardArea::~GuardArea (compiler-generated)
// 0x82B79650: Sk8::Behaviours::ChaseSkater::~ChaseSkater (compiler-generated)
// 0x82B796B8: Sk8::Behaviours::BreakOffChase::~BreakOffChase (compiler-generated)
// 0x82B79760: Sk8::Behaviours::ReturnToGuardArea::~ReturnToGuardArea (compiler-generated)
// 0x82B79878: Sk8::Behaviours::SecurityGuardInvestigate::~SecurityGuardInvestigate (compiler-generated)
// 0x82B79950: Sk8::Behaviours::SecurityGuardFollowSkater::~SecurityGuardFollowSkater (compiler-generated)
// 0x82B79A08: Sk8::Behaviours::SecurityWatchWarnedSkater::~SecurityWatchWarnedSkater (compiler-generated)
// 0x82B79AD8: Sk8::Behaviours::SecurityGuardIssueWarning::~SecurityGuardIssueWarning (compiler-generated)
// 0x82B79B98: Sk8::Behaviours::SecurityWaitForSkaterToLeaveBuffer::~SecurityWaitForSkaterToLeaveBuffer (compiler-generated)
// 0x82B79C00: Sk8::Behaviours::SecurityGuardAlert::~SecurityGuardAlert (compiler-generated)
// 0x82B79C80: Sk8::Behaviours::SecurityGuardCollideState::~SecurityGuardCollideState (compiler-generated)
// 0x82B79CE8: Sk8::Behaviours::RecordSkaterNoSkateZonePosition::~RecordSkaterNoSkateZonePosition (compiler-generated)
// 0x82B79D88: Sk8::Behaviours::StartBeginChaseTimer::~StartBeginChaseTimer (compiler-generated)
// 0x82B79DF0: Sk8::Behaviours::ClearBeginChaseTimer::~ClearBeginChaseTimer (compiler-generated)
// 0x82B79E90: Sk8::Behaviours::StartForceWarnTimer::~StartForceWarnTimer (compiler-generated)
// 0x82B79EF8: Sk8::Behaviours::SetIsDangerous::~SetIsDangerous (compiler-generated)
// 0x82B79FA0: Sk8::Behaviours::TauntUnreachableSkater::~TauntUnreachableSkater (compiler-generated)
// 0x82B7A018: Sk8::Behaviours::CatchSkater::~CatchSkater (compiler-generated)
// 0x82B7A0A0: Sk8::Behaviours::PauseChaseTimer::~PauseChaseTimer (compiler-generated)
// 0x82B7A1D8: Sk8::Conditions::DistanceFromChaseStart::~DistanceFromChaseStart (compiler-generated)
// 0x82B7A258: Sk8::Conditions::IsReturningToGuardArea::~IsReturningToGuardArea (compiler-generated)
// 0x82B7A2D8: Sk8::Conditions::IsHighAlert::~IsHighAlert (compiler-generated)
// 0x82B7A330: Sk8::Conditions::SkaterIsOutsideGuardAreaAndBuffer::~SkaterIsOutsideGuardAreaAndBuffer (compiler-generated)
// 0x82B7A388: Sk8::Conditions::SkaterInGuardArea::~SkaterInGuardArea (compiler-generated)
// 0x82B7A3E0: Sk8::Conditions::SkaterIsInGuardsGuardBuffer::~SkaterIsInGuardsGuardBuffer (compiler-generated)
// 0x82B7A438: Sk8::Conditions::GuardIsInOwnGuardArea::~GuardIsInOwnGuardArea (compiler-generated)
// 0x82B7A580: Sk8::Conditions::SkaterToGuardClosingVelocity::~SkaterToGuardClosingVelocity (compiler-generated)
// 0x82B7A710: Sk8::Conditions::SkaterIsOutOfViewTimeout::~SkaterIsOutOfViewTimeout (compiler-generated)
// 0x82B7A768: Sk8::Conditions::SGAlertComplete::~SGAlertComplete (compiler-generated)
// 0x82B7A7D0: Sk8::Conditions::HasCollideWithSkater::~HasCollideWithSkater (compiler-generated)
// 0x82B7A848: Sk8::Conditions::IsBreakOffChaseForced::~IsBreakOffChaseForced (compiler-generated)
// 0x82B7A8A0: Sk8::Conditions::LeaveNoSkaterBufferTimeout::~LeaveNoSkaterBufferTimeout (compiler-generated)
// 0x82B7A8F8: Sk8::Conditions::AttemptTakeDownTimeout::~AttemptTakeDownTimeout (compiler-generated)
// 0x82B7A950: Sk8::Conditions::TakeDownSuccessTimeout::~TakeDownSuccessTimeout (compiler-generated)
// 0x82B7A9A8: Sk8::Conditions::ReturnToGuardAreaIgnoreTimeout::~ReturnToGuardAreaIgnoreTimeout (compiler-generated)
// 0x82B7AA00: Sk8::Conditions::SGIntentPacketComplete::~SGIntentPacketComplete (compiler-generated)
// 0x82B7AA58: Sk8::Conditions::DistanceFromSkater::~DistanceFromSkater (compiler-generated)
// 0x82B7AAB0: Sk8::Conditions::YDistanceFromSkater::~YDistanceFromSkater (compiler-generated)
// 0x82B7AB08: Sk8::Conditions::StartChaseTimerExpired::~StartChaseTimerExpired (compiler-generated)
// 0x82B7AB60: Sk8::Conditions::ForceFirstWarningHasExpired::~ForceFirstWarningHasExpired (compiler-generated)
// 0x82B7ABB8: Sk8::Conditions::IsChasingSkater::~IsChasingSkater (compiler-generated)
// 0x82B7AC10: Sk8::Conditions::SkaterIsWipedOut::~SkaterIsWipedOut (compiler-generated)
// 0x82B7ACA8: Sk8::Behaviours::ContinueFollowingLane::~ContinueFollowingLane (compiler-generated)
// 0x82B7AD50: Sk8::Behaviours::ContinueImpatience::~ContinueImpatience (compiler-generated)
// 0x82B7ADC8: Sk8::Behaviours::ContinueChangingLane::~ContinueChangingLane (compiler-generated)
// 0x82B7AE40: Sk8::Behaviours::ContinuePullingOver::~ContinuePullingOver (compiler-generated)
// 0x82B7AEE8: Sk8::Behaviours::ContinueStayingParked::~ContinueStayingParked (compiler-generated)
// 0x82B7AF60: Sk8::Behaviours::ContinuePullingOut::~ContinuePullingOut (compiler-generated)
// 0x82B7AFE0: Sk8::Behaviours::ContinuePassingIntersection::~ContinuePassingIntersection (compiler-generated)
// 0x82B7B068: Sk8::Conditions::IsRequiredToPassIntersection::~IsRequiredToPassIntersection (compiler-generated)
// 0x82B7B0D0: Sk8::Conditions::IsRequiredToBeImpatient::~IsRequiredToBeImpatient (compiler-generated)
// 0x82B7B138: Sk8::Conditions::IsRequiredToChangeLane::~IsRequiredToChangeLane (compiler-generated)
// 0x82B7B190: Sk8::Conditions::IsRequiredToPullOver::~IsRequiredToPullOver (compiler-generated)
// 0x82B7B1E8: Sk8::Conditions::IsRequiredToPullOut::~IsRequiredToPullOut (compiler-generated)
// 0x82B7B338: Sk8::Conditions::IsRequiredToStopAlarming::~IsRequiredToStopAlarming (compiler-generated)
// 0x82B7B3C0: Sk8::Conditions::IsImpatienceComplete::~IsImpatienceComplete (compiler-generated)
// 0x82B7B490: Sk8::Conditions::IsLaneChangePassageComplete::~IsLaneChangePassageComplete (compiler-generated)
// 0x82B7B508: Sk8::Conditions::IsIntersectionPassageComplete::~IsIntersectionPassageComplete (compiler-generated)
// 0x82B7B560: Sk8::Conditions::IsRequiredToRegisterToIntersection::~IsRequiredToRegisterToIntersection (compiler-generated)
// 0x82B7B5B8: Sk8::Conditions::IsRequiredToUnregisterFromIntersection::~IsRequiredToUnregisterFromIntersection (compiler-generated)
// 0x82B7B6D8: Sk8::Behaviours::ToImpatience::~ToImpatience (compiler-generated)
// 0x82B7B740: Sk8::Behaviours::ToChangingLane::~ToChangingLane (compiler-generated)
// 0x82B7B7A8: Sk8::Behaviours::ToPullingOver::~ToPullingOver (compiler-generated)
// 0x82B7B810: Sk8::Behaviours::ToStayingParked::~ToStayingParked (compiler-generated)
// 0x82B7B878: Sk8::Behaviours::ToPullingOut::~ToPullingOut (compiler-generated)
// 0x82B7B908: Sk8::Behaviours::ToPassingIntersection::~ToPassingIntersection (compiler-generated)
// 0x82B7B970: Sk8::Behaviours::FromChangingLaneToFollowingLane::~FromChangingLaneToFollowingLane (compiler-generated)
// 0x82B7B9D8: Sk8::Behaviours::FromPassingIntersectionToFollowingLane::~FromPassingIntersectionToFollowingLane (compiler-generated)
// 0x82B7BA58: Sk8::Behaviours::StopAlarming::~StopAlarming (compiler-generated)
// 0x82B7BAD0: Sk8::Behaviours::RegisterToIntersection::~RegisterToIntersection (compiler-generated)
// 0x82B7BB38: Sk8::Behaviours::UnregisterFromIntersection::~UnregisterFromIntersection (compiler-generated)
// 0x82B7C0F0: Sk8::LivingWorld::tNavTarget::tNavTarget (compiler-generated)
// 0x82B7D1B8: Pathogen::NavRig::tMeshInfo::tMeshInfo (compiler-generated)
// 0x82B7D9D8: Pathogen::tNavRigTest::tNavRigTest (compiler-generated)
// 0x82B85FA0: eastl::pair<unsigned int const ,Sk8::util::tListProxy<Sk8::LivingWorld::cIntentGenPacket> >::pair(const eastl::pair<unsigned int const ,Sk8::util::tListProxy<Sk8::LivingWorld::cIntentGenPacket> > &) (compiler-generated)
// 0x82B86BE8: StateGraph::RefMemBase::~RefMemBase (compiler-generated)
// 0x82B874C8: StateGraph::RefMemBase::RefMemBase (compiler-generated)
// 0x82B8D590: Sk8::BehaviourGraph::Conditions::EntityEquals::~EntityEquals (compiler-generated)
// 0x82B8DA10: Sk8::BehaviourGraph::Conditions::SourceSinkFacing::~SourceSinkFacing (compiler-generated)
// 0x82B8DB78: Sk8::BehaviourGraph::Conditions::AreSameEntityClass::~AreSameEntityClass (compiler-generated)
// 0x82B8DC28: Sk8::BehaviourGraph::Conditions::ConversationEntityMapTrue::~ConversationEntityMapTrue (compiler-generated)
// 0x82B8DD08: Sk8::BehaviourGraph::Conditions::PluginTransferOdds::~PluginTransferOdds (compiler-generated)
// 0x82B8DE58: Sk8::BehaviourGraph::Conditions::HasAvailableWaypoint::~HasAvailableWaypoint (compiler-generated)
// 0x82B8DF08: Sk8::BehaviourGraph::Conditions::IsPedestrian::~IsPedestrian (compiler-generated)
// 0x82B8E1D0: Sk8::BehaviourGraph::Conditions::NearAvailableWaypoint::~NearAvailableWaypoint (compiler-generated)
// 0x82B8E280: Sk8::BehaviourGraph::Conditions::CanEnterGatheringArea::~CanEnterGatheringArea (compiler-generated)
// 0x82B8E330: Sk8::BehaviourGraph::Conditions::HasLineOfSightToProp::~HasLineOfSightToProp (compiler-generated)
// 0x82B8E430: Sk8::BehaviourGraph::Conditions::CanRecognizePlayer::~CanRecognizePlayer (compiler-generated)
// 0x82B8E4E0: Sk8::BehaviourGraph::Conditions::IsOnRoad::~IsOnRoad (compiler-generated)
// 0x82B8E5D0: Sk8::BehaviourGraph::Conditions::IsNearCrossWalk::~IsNearCrossWalk (compiler-generated)
// 0x82B8E680: Sk8::BehaviourGraph::TransferableBehaviours::LookAt::~LookAt (compiler-generated)
// 0x82B8E730: Sk8::BehaviourGraph::TransferableBehaviours::GatherBehaviourGeneric::~GatherBehaviourGeneric (compiler-generated)
// 0x82B8E7E0: Sk8::BehaviourGraph::TransferableBehaviours::SpectatorWaypointGeneric::~SpectatorWaypointGeneric (compiler-generated)
// 0x82B8E890: Sk8::BehaviourGraph::TransferableBehaviours::ActorTrackerSpectate::~ActorTrackerSpectate (compiler-generated)
// 0x82B8E940: Sk8::BehaviourGraph::TransferableBehaviours::Sit::~Sit (compiler-generated)
// 0x82B8EB48: Sk8::geotest::tIntersectInfo::tIntersectInfo (compiler-generated)
// 0x82B94A18: StateGraph::Instance::Instance (compiler-generated)
// 0x82B950B0: Sk8::Behaviours::TargetProp::Data::~Data (compiler-generated)
// 0x82B956E0: Sk8::Behaviours::Wander::Data::~Data (compiler-generated)
// 0x82B95DA8: Sk8::Behaviours::AvoidSkater::Data::~Data (compiler-generated)
// 0x82B96078: Sk8::Behaviours::RestFromChase::Data::~Data (compiler-generated)
// 0x82B97220: Sk8::Behaviours::ConverseGreet::Data::~Data (compiler-generated)
// 0x82B99480: Sk8::Behaviours::AttemptTakeDown::Data::~Data (compiler-generated)
// 0x82B9BE40: Sk8::Behaviours::StandAndWatchSkater::Data::~Data (compiler-generated)
// 0x82BA3DB0: Sk8::PhotographerActions::ReviewingPictures::tReviewingData::~tReviewingData (compiler-generated)
// 0x82BA5C50: Sk8::Behaviours::SecurityGuardInvestigate::Data::~Data (compiler-generated)
// 0x82BB7DA0: xcore::xvector<rw::math::vpu::Vector3,26,0>::xvector (compiler-generated)
// 0x82BB89D0: eastl::fixed_vector<unsigned int,8,0,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x82BB9A18: eastl::list<Sk8::LivingWorld::cIntentGenPacket *,eastl::fixed_node_pool<12,32,4,0,0,eastl::allocator> >::~list (compiler-generated)
// 0x82BBC418: Sk8::Behaviours::SetStandardMotionIntent::~SetStandardMotionIntent (compiler-generated)
// 0x82BBCD60: Sk8::BehaviourGraph::Conditions::EntityCount::~EntityCount (compiler-generated)
// 0x82BBD210: Sk8::BehaviourGraph::Conditions::Distance::~Distance (compiler-generated)
// 0x82BBD618: eastl::fixed_list<Sk8::LivingWorld::cIntentGenPacket *,32,0,eastl::allocator>::~fixed_list (compiler-generated)
// 0x82BBEB80: eastl::vector_set<Pathogen::tMeshCell,eastl::less<Pathogen::tMeshCell>,eastl::allocator,eastl::fixed_vector<Pathogen::tMeshCell,512,0,eastl::allocator> >::~vector_set (compiler-generated)
// 0x82BBEB88: eastl::set<Pathogen::tMeshEdge,eastl::less<Pathogen::tMeshEdge>,eastl::fixed_node_pool<24,256,4,0,0,eastl::allocator> >::~set (compiler-generated)
// 0x82BBF520: eastl::map<unsigned int,Pathogen::NavTileHandle *,eastl::less<unsigned int>,eastl::fixed_node_pool<24,32,4,0,1,eastl::allocator> >::~map (compiler-generated)
// 0x82BC2418: Sk8::Behaviours::PedestrianColliding::tCollidingData::~tCollidingData (compiler-generated)
// 0x82BC8B08: Sk8::Behaviours::Spectate::~Spectate (compiler-generated)
// 0x82BC8FB8: Sk8::Behaviours::Spectate::Data::~Data (compiler-generated)
// 0x82BD49A0: eastl::queue<Sk8::LivingWorld::cIntentGenPacket *,eastl::fixed_list<Sk8::LivingWorld::cIntentGenPacket *,32,0,eastl::allocator> >::~queue (compiler-generated)
// 0x82BD6048: eastl::fixed_set<Pathogen::tMeshEdge,256,0,eastl::less<Pathogen::tMeshEdge> >::~fixed_set (compiler-generated)
// 0x82BD6118: eastl::fixed_map<unsigned int,Pathogen::NavTileHandle *,32,1,eastl::less<unsigned int>,eastl::allocator>::~fixed_map (compiler-generated)
// 0x82BD6618: xcore::xmap<char const *,StateGraph::TransitionHook * (__cdecl*)(char const *,StateGraph::Transition *,IAttributeMap &),45,1,xcore::string_no_case_less>::xmap (compiler-generated)
