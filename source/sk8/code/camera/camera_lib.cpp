// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The camera library's bulk-build unit (camera_lib.obj): four camera tuning globals the PDB
/// gives no source line, and the compiler-generated functions it attributes to the unit.

// Member list recovered from the final build's PDB: sk8_na_f_na_f.pdb (Oct 11 2007) gives
// module camera_lib.obj the source files below (DBI module source list); sk8_na_f_na_f.map places
// their functions in camera_lib.obj. Order: the address of each member's first function in the
// module's line table (a bulk unit emits its members' code in include order); members
// with no code in the final build sit at their alphabetical place. On the Xbox these
// sources were one translation unit, so file-static data is shared between them.
#include "sk8/code/camera/basiccamera.cpp"
#include "sk8/code/camera/CameraAttribManager.cpp"
#include "sk8/code/camera/cameraframe.cpp"
#include "sk8/code/camera/CameraLuaBinding.cpp"
#include "sk8/code/camera/CameraManager.cpp"
#include "sk8/code/camera/controllers/game/anchorpoint.cpp"
#include "sk8/code/camera/controllers/game/BreadcrumbManager.cpp"
#include "sk8/code/camera/controllers/game/cameracompass.cpp"
#include "sk8/code/camera/controllers/game/CameraGraph.cpp"
#include "sk8/code/camera/controllers/game/FrameComposer.cpp"
#include "sk8/code/camera/controllers/game/GameCameraController.cpp"
#include "sk8/code/camera/controllers/game/globalconditiondata.cpp"
#include "sk8/code/camera/controllers/game/GrindDetector.cpp"
#include "sk8/code/camera/controllers/game/logicalcamerapositioner.cpp"
#include "sk8/code/camera/controllers/game/pathevaluator.cpp"
#include "sk8/code/camera/controllers/game/Rig.cpp"
#include "sk8/code/camera/controllers/game/shakeeffect.cpp"
#include "sk8/code/camera/controllers/game/ShotDatabase.cpp"
#include "sk8/code/camera/controllers/game/ShotDefinition.cpp"
#include "sk8/code/camera/controllers/game/shotdefinitionfile.cpp"
#include "sk8/code/camera/controllers/game/ShotEditor.cpp"   // no code in the final build
#include "sk8/code/camera/controllers/game/ShotEditorWidgets.cpp"   // no code in the final build
#include "sk8/code/camera/controllers/game/shotinstance.cpp"
#include "sk8/code/camera/controllers/game/ShotManager.cpp"
#include "sk8/code/camera/controllers/game/shotparameter.cpp"
#include "sk8/code/camera/controllers/game/shotparametercollection.cpp"
#include "sk8/code/camera/controllers/game/framingtechnique.cpp"

// The definitions the PDB gives this unit without a source line are in their sources: kNearClippingDist,
// kBlendHeightMinSpeedSqr, kHeadingUmbra and kHeadingPenumbra to sk8/code/camera/CameraAttribManager.cpp.

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x829613B0: Sk8::Render::IRenderObject::IRenderObject (compiler-generated)
// 0x82962F50: Sk8::IAttributeChangedNotifiable::IAttributeChangedNotifiable (compiler-generated)
// 0x82963220: Sk8::Camera::ShotParameter::ShotParameter (compiler-generated)
// 0x82965EF8: Math::IInterpolator::IInterpolator (compiler-generated)
// 0x82966428: Sk8::ISkaterObserver::ISkaterObserver (compiler-generated)
// 0x82966710: Sk8::Camera::CameraFrame::operator=(const Sk8::Camera::CameraFrame &) (compiler-generated)
// 0x82966860: Sk8::Camera::CameraCompassInput::operator=(const Sk8::Camera::CameraCompassInput &) (compiler-generated)
// 0x82967270: Sk8::Camera::CameraCompassInput::CameraCompassInput (compiler-generated)
// 0x82967278: Sk8::Camera::CameraCompassOutput::CameraCompassOutput (compiler-generated)
// 0x82967420: Sk8::Camera::ITransitionResolver::ITransitionResolver (compiler-generated)
// 0x829675C0: Sk8::Camera::CameraSubjectAcceleration::~CameraSubjectAcceleration (compiler-generated)
// 0x82967618: Sk8::Camera::CameraSubjectSpeed::~CameraSubjectSpeed (compiler-generated)
// 0x82967670: Sk8::Camera::CameraSubjectSpeedY::~CameraSubjectSpeedY (compiler-generated)
// 0x829676C8: Sk8::Camera::InclineAlignmentAngle::~InclineAlignmentAngle (compiler-generated)
// 0x82967758: Sk8::Camera::TransferAngle::~TransferAngle (compiler-generated)
// 0x829677B0: Sk8::Camera::InclineAngle::~InclineAngle (compiler-generated)
// 0x82967808: Sk8::Camera::InclineAngleAbs::~InclineAngleAbs (compiler-generated)
// 0x82967860: Sk8::Camera::LaunchInclineAngle::~LaunchInclineAngle (compiler-generated)
// 0x829678B8: Sk8::Camera::LandingInclineAngle::~LandingInclineAngle (compiler-generated)
// 0x82967910: Sk8::Camera::TrajectoryProgressWarped::~TrajectoryProgressWarped (compiler-generated)
// 0x82967968: Sk8::Camera::UpcomingGrindAngle::~UpcomingGrindAngle (compiler-generated)
// 0x829679C0: Sk8::Camera::PredictedAirTime::~PredictedAirTime (compiler-generated)
// 0x82967A40: Sk8::Camera::PredictedLandingHeight::~PredictedLandingHeight (compiler-generated)
// 0x82967AC0: Sk8::Camera::PredictedMaxHeight::~PredictedMaxHeight (compiler-generated)
// 0x82967B50: Sk8::Camera::PredictedHeightDistanceRatio::~PredictedHeightDistanceRatio (compiler-generated)
// 0x82967BD0: Sk8::Camera::TurningTime::~TurningTime (compiler-generated)
// 0x82967C50: Sk8::Camera::TurningCentredTime::~TurningCentredTime (compiler-generated)
// 0x82967CA8: Sk8::Camera::HeightRelativeToTakeoff::~HeightRelativeToTakeoff (compiler-generated)
// 0x82967D30: Sk8::Camera::IsWipingOut::~IsWipingOut (compiler-generated)
// 0x82967DB0: Sk8::Camera::IsFrontside::~IsFrontside (compiler-generated)
// 0x82967E08: Sk8::Camera::IsInManual::~IsInManual (compiler-generated)
// 0x82967E60: Sk8::Camera::SkaterIsGrinding::~SkaterIsGrinding (compiler-generated)
// 0x82967EB8: Sk8::Camera::SkaterWasGrinding::~SkaterWasGrinding (compiler-generated)
// 0x82967F10: Sk8::Camera::SkaterIsBeingChased::~SkaterIsBeingChased (compiler-generated)
// 0x82967F68: Sk8::Camera::IsGrindForwards::~IsGrindForwards (compiler-generated)
// 0x82967FC0: Sk8::Camera::IsNoseslide::~IsNoseslide (compiler-generated)
// 0x82968018: Sk8::Camera::IsTailslide::~IsTailslide (compiler-generated)
// 0x82968070: Sk8::Camera::IsGrindType5050::~IsGrindType5050 (compiler-generated)
// 0x829680C8: Sk8::Camera::IsGrindTypeBoardslide::~IsGrindTypeBoardslide (compiler-generated)
// 0x82968120: Sk8::Camera::IsGrindType5O::~IsGrindType5O (compiler-generated)
// 0x82968178: Sk8::Camera::FrontsideAngle::~FrontsideAngle (compiler-generated)
// 0x82968208: Sk8::Camera::PreviousHeading::~PreviousHeading (compiler-generated)
// 0x82968288: Sk8::Camera::IsReentry::~IsReentry (compiler-generated)
// 0x829682F0: Sk8::Camera::IsUpcomingGrindValid::~IsUpcomingGrindValid (compiler-generated)
// 0x829683F8: Sk8::Camera::IsPlayerSkateboardOnGround::~IsPlayerSkateboardOnGround (compiler-generated)
// 0x82968450: Sk8::Camera::IsPreparingToJump::~IsPreparingToJump (compiler-generated)
// 0x829684C8: Sk8::Camera::IsGrindLedgeLeft::~IsGrindLedgeLeft (compiler-generated)
// 0x82968530: Sk8::Camera::IsGrindLedgeRight::~IsGrindLedgeRight (compiler-generated)
// 0x82968598: Sk8::Camera::SkaterIsOnRoad::~SkaterIsOnRoad (compiler-generated)
// 0x829685A0: Sk8::Camera::IFramingTechnique::IFramingTechnique (compiler-generated)
// 0x82968798: Sk8::Camera::HipsAnchorPoint::HipsAnchorPoint (compiler-generated)
// 0x829687D0: Sk8::Camera::AirAnchorPoint::AirAnchorPoint (compiler-generated)
// 0x82968808: Sk8::Camera::GrindAnchorPoint::GrindAnchorPoint (compiler-generated)
// 0x82968840: Sk8::Camera::WorldAnchorPoint::WorldAnchorPoint (compiler-generated)
// 0x82968878: Math::SCurveInterpolator::SCurveInterpolator (compiler-generated)
// 0x829688F0: Sk8::Camera::HipsAnchorPoint::~HipsAnchorPoint (compiler-generated)
// 0x82968908: Sk8::Camera::AirAnchorPoint::~AirAnchorPoint (compiler-generated)
// 0x82968920: Sk8::Camera::GrindAnchorPoint::~GrindAnchorPoint (compiler-generated)
// 0x82968938: Sk8::Camera::WorldAnchorPoint::~WorldAnchorPoint (compiler-generated)
// 0x82968A38: Sk8::Camera::CameraCompassOutput::operator=(const Sk8::Camera::CameraCompassOutput &) (compiler-generated)
// 0x829696C0: Sk8::Camera::PathEvaluatorInput::operator=(const Sk8::Camera::PathEvaluatorInput &) (compiler-generated)
// 0x82969708: Sk8::Camera::PathEvaluatorInput::PathEvaluatorInput (compiler-generated)
// 0x8296A870: Sk8::Camera::ShotDefinitionFileXbox2::~ShotDefinitionFileXbox2 (compiler-generated)
// 0x8296B2A0: Sk8::Debug::FunctionMenuItemWidget::~FunctionMenuItemWidget (compiler-generated)
// 0x8296B3D8: Sk8::Camera::ShotParameterMenuItemWidget::~ShotParameterMenuItemWidget (compiler-generated)
// 0x8296B668: Sk8::Camera::FloatParameterMenuItemWidget::~FloatParameterMenuItemWidget (compiler-generated)
// 0x8296B750: Sk8::Camera::ToggleParameterMenuItemWidget::~ToggleParameterMenuItemWidget (compiler-generated)
// 0x8296B848: Sk8::Debug::IWidgetContext::IWidgetContext (compiler-generated)
// 0x8296B860: Sk8::Debug::IWidgetContext::~IWidgetContext (compiler-generated)
// 0x8296C030: Sk8::Camera::ToggleMenuItemWidget::~ToggleMenuItemWidget (compiler-generated)
// 0x8296C288: Sk8::Camera::ToggleOptionMenuItemWidget::~ToggleOptionMenuItemWidget (compiler-generated)
// 0x8296C540: Sk8::Camera::ShotChoiceParameterMenuItemWidget::~ShotChoiceParameterMenuItemWidget (compiler-generated)
// 0x8296DA30: Sk8::Physics::tCollisionData::tCollisionData (compiler-generated)
// 0x8296DA38: Sk8::Camera::DiscreteParameterMenuItemWidget<enum Sk8::Camera::ShotTypeID>::~DiscreteParameterMenuItemWidget (compiler-generated)
// 0x8296EA00: Sk8::Camera::Obstacle::Obstacle(const Sk8::Camera::Obstacle &) (compiler-generated)
// 0x8296EA28: Sk8::AI::PerceptualTracker<Math::Angle,Math::Angle,float,float>::Input::Input (compiler-generated)
// 0x8296EA68: eastl::fixed_vector_allocator<1,64,1,0,1,eastl::allocator>::fixed_vector_allocator(const eastl::fixed_vector_allocator<1,64,1,0,1,eastl::allocator> &) (compiler-generated)
// 0x82970208: Sk8::Camera::Obstacle::operator=(const Sk8::Camera::Obstacle &) (compiler-generated)
// 0x82971630: Sk8::Camera::tPlane::tPlane (compiler-generated)
// 0x829726D8: Sk8::Camera::GameCameraParameters::GameCameraParameters (compiler-generated)
// 0x82972940: Sk8::Camera::SkateboardAnchorPoint::~SkateboardAnchorPoint (compiler-generated)
// 0x82972CB0: Math::LinearInterpolator::LinearInterpolator (compiler-generated)
// 0x829741B0: Sk8::Camera::ShotTypeShotParameter::ShotTypeShotParameter (compiler-generated)
// 0x82974220: Sk8::Camera::CollisionShotParameter::CollisionShotParameter (compiler-generated)
// 0x82974290: Sk8::Camera::SubjectsShotParameter::SubjectsShotParameter (compiler-generated)
// 0x82974300: Sk8::Camera::AnchorShotParameter::AnchorShotParameter (compiler-generated)
// 0x82974370: Sk8::Camera::CompassNorthShotParameter::CompassNorthShotParameter (compiler-generated)
// 0x829743E0: Sk8::Camera::BlendTypeShotParameter::BlendTypeShotParameter (compiler-generated)
// 0x82974450: Sk8::Camera::ToggleShotParameter::ToggleShotParameter (compiler-generated)
// 0x82977BA8: Sk8::Camera::RelativeFramingTechnique::RelativeFramingTechnique (compiler-generated)
// 0x82977BC0: Sk8::Camera::RelativeFramingTechnique::~RelativeFramingTechnique (compiler-generated)
// 0x82978898: Sk8::Physics::GrindDataQueryResult::GrindDataQueryResult (compiler-generated)
// 0x8297A0A0: Sk8::Camera::ShotGroupMenuItemWidget::~ShotGroupMenuItemWidget (compiler-generated)
// 0x8297A3B0: Sk8::Camera::ChooseShotFunctionMenuItemWidget::~ChooseShotFunctionMenuItemWidget (compiler-generated)
// 0x8297A568: Sk8::Camera::SaveFunctionMenuItemWidget::~SaveFunctionMenuItemWidget (compiler-generated)
// 0x8297A720: Sk8::Camera::ExitFunctionMenuItemWidget::~ExitFunctionMenuItemWidget (compiler-generated)
// 0x8297A8D8: Sk8::Camera::MirrorFunctionMenuItemWidget::~MirrorFunctionMenuItemWidget (compiler-generated)
// 0x8297F8A0: Sk8::Physics::PredictionResults::PredictionResults (compiler-generated)
// 0x829847A0: Sk8::Camera::TransitionTimeShotParameter::TransitionTimeShotParameter (compiler-generated)
// 0x82984898: Sk8::Camera::ArmLengthShotParameter::ArmLengthShotParameter (compiler-generated)
// 0x82984990: Sk8::Camera::LensLengthShotParameter::LensLengthShotParameter (compiler-generated)
// 0x82984A88: Sk8::Camera::DirectionSmoothingShotParameter::DirectionSmoothingShotParameter (compiler-generated)
// 0x82984B80: Sk8::Camera::ElevationSmoothingShotParameter::ElevationSmoothingShotParameter (compiler-generated)
// 0x82984C78: Sk8::Camera::PanSmoothingShotParameter::PanSmoothingShotParameter (compiler-generated)
// 0x82984D70: Sk8::Camera::TiltSmoothingShotParameter::TiltSmoothingShotParameter (compiler-generated)
// 0x82984E68: Sk8::Camera::HeadWeightShotParameter::HeadWeightShotParameter (compiler-generated)
// 0x82984F60: Sk8::Camera::HipsWeightShotParameter::HipsWeightShotParameter (compiler-generated)
// 0x82985058: Sk8::Camera::GrindWeightShotParameter::GrindWeightShotParameter (compiler-generated)
// 0x82985150: Sk8::Camera::COMWeightShotParameter::COMWeightShotParameter (compiler-generated)
// 0x82985248: Sk8::Camera::BoardWeightShotParameter::BoardWeightShotParameter (compiler-generated)
// 0x82985340: Sk8::Camera::TrajectoryWeightShotParameter::TrajectoryWeightShotParameter (compiler-generated)
// 0x82985438: Sk8::Camera::AnchorWeightShotParameter::AnchorWeightShotParameter (compiler-generated)
// 0x82985530: Sk8::Camera::FollowSubjectInAirShotParameter::FollowSubjectInAirShotParameter (compiler-generated)
// 0x829855A0: Sk8::Camera::MirrorForStanceShotParameter::MirrorForStanceShotParameter (compiler-generated)
// 0x82985610: Sk8::Camera::SnapToReferencePointShotParameter::SnapToReferencePointShotParameter (compiler-generated)
// 0x82985680: Sk8::Camera::UsePreviousShotShotParameter::UsePreviousShotShotParameter (compiler-generated)
// 0x829856F0: Sk8::Camera::ShotBlurShotParameter::ShotBlurShotParameter (compiler-generated)
// 0x829857E8: Sk8::Camera::TransitionBlurShotParameter::TransitionBlurShotParameter (compiler-generated)
// 0x829858E0: Sk8::Camera::OpacityShotParameter::OpacityShotParameter (compiler-generated)
// 0x829859D8: Sk8::Camera::BlendPoint1ShotParameter::BlendPoint1ShotParameter (compiler-generated)
// 0x82985AD0: Sk8::Camera::BlendPoint2ShotParameter::BlendPoint2ShotParameter (compiler-generated)
// 0x82985BC8: Sk8::Camera::BlendPoint3ShotParameter::BlendPoint3ShotParameter (compiler-generated)
// 0x82985CC0: Sk8::Camera::BlendPoint4ShotParameter::BlendPoint4ShotParameter (compiler-generated)
// 0x82985DB8: Sk8::Camera::BlendPoint5ShotParameter::BlendPoint5ShotParameter (compiler-generated)
// 0x82985EB0: Sk8::Camera::BlendValueShotParameter::BlendValueShotParameter (compiler-generated)
// 0x82985FA8: Sk8::Camera::BlendSmoothingShotParameter::BlendSmoothingShotParameter (compiler-generated)
// 0x829860A0: Sk8::Camera::WorldArmOrientationShotParameter::WorldArmOrientationShotParameter (compiler-generated)
// 0x82986160: Sk8::Camera::WorldCameraOrientationShotParameter::WorldCameraOrientationShotParameter (compiler-generated)
// 0x82986220: Sk8::Camera::AngleShotParameter::AngleShotParameter (compiler-generated)
// 0x82997998: Sk8::Camera::HeadingShotParameter::HeadingShotParameter (compiler-generated)
// 0x82997A40: Sk8::Camera::ElevationShotParameter::ElevationShotParameter (compiler-generated)
// 0x82997AE8: Sk8::Camera::FixedDutchShotParameter::FixedDutchShotParameter (compiler-generated)
// 0x82997B90: Sk8::Camera::FramingXShotParameter::FramingXShotParameter (compiler-generated)
// 0x82997C38: Sk8::Camera::FramingYShotParameter::FramingYShotParameter (compiler-generated)
// 0x82997CE0: Sk8::Camera::WorldHeadingShotParameter::WorldHeadingShotParameter (compiler-generated)
// 0x82997D98: eastl::fixed_vector<Sk8::Camera::ShotGroup *,32,1,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x8299B018: Sk8::Camera::PathEvaluator::~PathEvaluator (compiler-generated)
// 0x829A0FD0: eastl::fixed_string<char,64,1,eastl::allocator>::~fixed_string (compiler-generated)
// 0x829A1828: Sk8::cManagedOctTree<pegasus::tTriggerInstance const *,256>::tManagedOctTreeCollisionInfo::tManagedOctTreeCollisionInfo (compiler-generated)
// 0x829A3C90: eastl::map<char const *,StateGraph::Condition * (__cdecl*)(char const *,StateGraph::ExpressionOperator *,IAttributeMap &),xcore::string_no_case_less,xcore::eastl_allocator<45,1> >::~map (compiler-generated)
// 0x829A5388: Sk8::Camera::ShotDefinition::~ShotDefinition (compiler-generated)
// 0x829A63B8: xcore::xmap<char const *,StateGraph::Condition * (__cdecl*)(char const *,StateGraph::ExpressionOperator *,IAttributeMap &),45,1,xcore::string_no_case_less>::xmap (compiler-generated)
// 0x829A6F68: Sk8::Camera::InterpolatedShotInstance::~InterpolatedShotInstance (compiler-generated)
// 0x829A7068: Sk8::Camera::IsInVolume::~IsInVolume (compiler-generated)
// 0x829AD2D8: Sk8::Camera::CameraChooseShot::~CameraChooseShot (compiler-generated)
