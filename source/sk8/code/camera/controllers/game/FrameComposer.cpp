// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The camera frame composer: the reference point a shot frames (a weighted blend of skater body points) and the
/// camera rotation and roll that frame it.

#include "framecomposer.h"

#include "framingtechnique.h"
#include "gamecameraparameters.h"
#include "shotinstance.h"
#include "debug/debugoverlay.h"
#include "debug/widget/widgetrenderer.h"
#include "entity/actor.h"
#include "physics/iphysical.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_air.h"
#include "physics/output/data/physout_grinds.h"
#include "physics/output/data/physout_ground.h"
#include "physics/output/data/physout_skateboardreckoning.h"
#include "physics/output/data/physout_skeleton.h"
#include "physics/output/data/physout_systemreckoning.h"
#include "rw/math/vpu.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/core/math/math.h"
#include "scaffold/util/singletonholder.h"
SK8_MOD_offboard(namespace Mods { namespace OffBoard { rw::math::vpu::Vector3 OffBoardCameraDeckDelta(const Sk8::Physics::PhysOut *physOut); } })  // MOD(offboard) H42

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;

namespace Sk8 {
namespace Camera {

// Defined (static) in CameraManager.cpp, which the camera_lib unity build includes before this file: debug drawing
// is skipped while the camera updates in jobs.
extern cVarBoolRef kbEnableMultithreadedCamera;

/**
  \brief A composer with no roll, the identity rotation and the relative framing technique.
  \param parameters  The game camera parameters (dutch interpolation speed).
  \param actor       The subject whose physics output gives the reference point.
*/
// 0x82989F90
FrameComposer::FrameComposer(const GameCameraParameters *parameters, const Sk8::Actor *actor)
: mParameters(parameters), mActor(actor), mLastRoll(0.0f), mLastRotation(0.0f, 0.0f, 0.0f, 1.0f)
{
    memset(mTechnique, 0, sizeof(mTechnique));
    mAnchorPos = rw::math::vpu::GetVector3_Zero();
    mTechnique[FRAMINGTECHNIQUE_RELATIVE] = new (kMemCategory_Camera, "RelativeFramingTechnique", EA::Allocator::MEM_PERM) RelativeFramingTechnique;
}

/**
  \brief Deletes the framing techniques.
*/
// 0x829685B8
FrameComposer::~FrameComposer()
{
    for (int i = 0; i < FRAMINGTECHNIQUE_MAX; ++i)
    {
        delete mTechnique[i];
    }
}

/**
  \brief The point the camera frames: the weighted average of the skater's head, hips, grind target, centre of
         mass, board and trajectory points and the anchor position.
  \param subjectPos        The subject position, used when the subject has no physics output or the weights sum
                           to (about) 0.
  \param headWeight        Weight of the skeleton head position.
  \param hipsWeight        Weight of the skeleton hips position.
  \param grindWeight       Weight of the grind camera target (the board position when not grinding).
  \param COMWeight         Weight of the centre of mass.
  \param boardWeight       Weight of the deck position (kept above the last ground position when the trajectory
                           is not valid).
  \param trajectoryWeight  Weight of the trajectory point (the shipped code uses the centre of mass).
  \param anchorWeight      Weight of the anchor position (SetAnchorPos).
  \return                  The reference point.
*/
// 0x8298A080: the asserts report lines 102 to 104.
#line 49
rw::math::vpu::Vector3 FrameComposer::CalculateReferencePoint(const rw::math::vpu::Vector3 &subjectPos, float headWeight, float hipsWeight, float grindWeight, float COMWeight, float boardWeight, float trajectoryWeight, float anchorWeight)
{
    rw::math::vpu::Vector3 referencePoint;

    // Without a physical interface there is nothing to weigh: the subject position is used as is.
    const Physics::IPhysical *physical;
    if (mActor->QueryInterface(&physical))
    {
        const Physics::PhysOut *physOut = physical->GetPhysOut();

        const rw::math::vpu::Vector3 headPos = physOut->GetSkeleton()->GetSkeletonHeadPos();
        const rw::math::vpu::Vector3 hipsPos = physOut->GetSkeleton()->GetSkeletonHipsPos();

        const rw::math::vpu::Vector3 centreOfMass = physOut->GetSystemReckoning()->GetCentreOfMass();
        const rw::math::vpu::Vector3 trajectoryPos = centreOfMass;
        rw::math::vpu::Vector3 grindPos;

        rw::math::vpu::Vector3 boardPos = physOut->GetSkateboardReckoning()->GetDeckPosition()SK8_MOD_offboard( - ::Mods::OffBoard::OffBoardCameraDeckDelta(physOut));  // MOD(offboard) H42: off board the skater, not the board

        if (!physOut->GetAir()->GetIsTrajValid())
        {
            // Off a valid trajectory the board point is kept from rising above the last ground position.
            boardPos.SetY(rw::math::vpu::Min(boardPos.GetY(), physOut->GetGround()->GetLastGroundPos().GetY()));
        }

        if (physOut->GetGrinds()->GetIsGrinding())
        {
            grindPos = physOut->GetGrinds()->GetCamTargetRoot();
        }
        else
        {
            grindPos = boardPos;
        }
        SK8_MOD_highcam(::Mods::HighCam::AdjustReferencePoints(this, physOut, boardPos, grindPos);)  // MOD(highcam) HC7: Skate 3's board point (the deck, no ground clamp) + ReferenceBoardOffset

        // The weighted sum of the points, divided by the sum of the weights below.
        referencePoint = headPos * headWeight;
        referencePoint = referencePoint + hipsPos * hipsWeight;
        referencePoint = referencePoint + grindPos * grindWeight;
        referencePoint = referencePoint + centreOfMass * COMWeight;
        referencePoint = referencePoint + boardPos * boardWeight;
        referencePoint = referencePoint + trajectoryPos * trajectoryWeight;
        referencePoint = referencePoint + mAnchorPos * anchorWeight;
        const float totalWeight = headWeight + hipsWeight + grindWeight + COMWeight + boardWeight + trajectoryWeight + anchorWeight;

        if (rw::math::vpu::VecFloat(0.0001f) > rw::math::fpu::Abs(totalWeight))
        {
            referencePoint = subjectPos;
        }
        else
        {
            referencePoint = referencePoint * (1.0f / totalWeight);
        }

        XCORE_ASSERT_MSG(!Math::IsNaN(referencePoint.GetX()), "Float is NaN\n");
        XCORE_ASSERT_MSG(!Math::IsNaN(referencePoint.GetY()), "Float is NaN\n");
        XCORE_ASSERT_MSG(!Math::IsNaN(referencePoint.GetZ()), "Float is NaN\n");

        return referencePoint;
    }

    return subjectPos;
}

/**
  \brief The camera rotation of one shot: the reference point of the shot's weights, framed by the relative
         framing technique, normalized.
  \param dT            Frame time.
  \param shot          The shot.
  \param subjectPos    The subject position.
  \param cameraPos     The camera position.
  \param aspectRatio   Screen aspect ratio.
  \param mirroring     1 or -1: mirrors the horizontal framing.
  \return              The camera rotation.
*/
// 0x8298A510
rw::math::vpu::Quaternion FrameComposer::DoSingleFraming(const float dT, const ShotInstance &shot, const rw::math::vpu::Vector3 &subjectPos, const rw::math::vpu::Vector3 &cameraPos, float aspectRatio, float mirroring)
{
    IFramingTechnique *technique = GetTechnique(FRAMINGTECHNIQUE_RELATIVE);
    const rw::math::vpu::Vector3 referencePt = CalculateReferencePoint(subjectPos,
        shot.GetFloatParameterValue(HeadWeight), shot.GetFloatParameterValue(HipsWeight),
        shot.GetFloatParameterValue(GrindWeight), shot.GetFloatParameterValue(COMWeight),
        shot.GetFloatParameterValue(BoardWeight), shot.GetFloatParameterValue(TrajectoryWeight),
        shot.GetFloatParameterValue(AnchorWeight))SK8_MOD_offboard( + ::Mods::OffBoard::OffBoardCameraReferenceDelta(mActor, shot));  // MOD(offboard) H45: sk83 DampedCOM reference weight

    rw::math::vpu::Quaternion rotation = technique->Apply(dT, shot, referencePt, cameraPos, 0.0f, aspectRatio, mirroring);
    rotation = rw::math::vpu::Normalize(rotation);
    return rotation;
}

/**
  \brief The camera rotation of a shot (only the shot itself is framed; blend shots are not recursed into).
  \param dT            Frame time.
  \param shot          The shot.
  \param subjectPos    The subject position.
  \param cameraPos     The camera position.
  \param aspectRatio   Screen aspect ratio.
  \param mirroring     1 or -1: mirrors the horizontal framing.
  \return              The camera rotation.
*/
// 0x8298A6C0
rw::math::vpu::Quaternion FrameComposer::DoFramingRecursive(const float dT, const ShotInstance &shot, const rw::math::vpu::Vector3 &subjectPos, const rw::math::vpu::Vector3 &cameraPos, float aspectRatio, float mirroring)
{
    return DoSingleFraming(dT, shot, subjectPos, cameraPos, aspectRatio, mirroring);
}

/**
  \brief The camera rotation of a shot transition: the framings of the previous and the current shot, blended,
         and the roll moved towards the current shot's fixed dutch angle.
  \param dT                    Frame time; 0 or less sets the roll at once.
  \param previousQuat          The previous camera rotation (unused).
  \param previousShot          The shot transitioned from.
  \param currentShot           The shot transitioned to.
  \param framingInterpolation  The blend from the previous (0) to the current (1) shot's framing.
  \param subjectPos            The subject position.
  \param cameraPos             The camera position.
  \param aspectRatio           Screen aspect ratio.
  \param mirroring             1 or -1: mirrors the horizontal framing.
  \return                      The camera rotation.
*/
// 0x8298A700
rw::math::vpu::Quaternion FrameComposer::DoFraming(const float dT, const rw::math::vpu::Quaternion &previousQuat, const ShotInstance &previousShot, const ShotInstance &currentShot, float framingInterpolation, const rw::math::vpu::Vector3 &subjectPos, const rw::math::vpu::Vector3 &cameraPos, float aspectRatio, float mirroring)
{
    const rw::math::vpu::Quaternion quatB = DoSingleFraming(dT, currentShot, subjectPos, cameraPos, aspectRatio, mirroring);
    const rw::math::vpu::Quaternion quatA = DoSingleFraming(dT, previousShot, subjectPos, cameraPos, aspectRatio, mirroring);
    const rw::math::vpu::Quaternion rotation = rw::math::vpu::SLerp(quatA, quatB, rw::math::vpu::VecFloat(framingInterpolation));

    float roll = currentShot.GetAngleParameterValue(FixedDutch);
    if (dT > 0.0f)
    {
        InterpolateRoll(dT, roll);
    }
    else
    {
        mLastRoll = roll;
    }

    return rotation;
}

/**
  \brief The framing technique of an ID (NULL for one not created).
*/
// 0x82968638
IFramingTechnique *FrameComposer::GetTechnique(FramingTechniqueID id)
{
    return mTechnique[id];
}

/**
  \brief Releases a framing technique: nothing to do, the composer owns them.
*/
// 0x82968650
void FrameComposer::ReleaseTechnique(IFramingTechnique *technique)
{
}

/**
  \brief The dutch angle from the subject turning: always 0.
*/
// 0x82968658
float FrameComposer::CalculateTurningDutchAngle(const float dT, const ShotInstance &shot)
{
    return 0.0f;
}

/**
  \brief Sets the rotation axes of a camera matrix from a quaternion; the position is kept.
  \param quat          The camera rotation (unit quaternion).
  \param cameraMatrix  The matrix whose x, y and z axes are set.
*/
// 0x82968668
void FrameComposer::ConstructCameraMatrix(const rw::math::vpu::Quaternion &quat, rw::math::vpu::Matrix44Affine &cameraMatrix)
{
    cameraMatrix = rw::math::vpu::Matrix44Affine(quat, cameraMatrix.GetW());
}

/**
  \brief Moves the last roll towards roll at the dutch interpolation speed.
  \param dT    Frame time.
  \param roll  The target roll; receives the new roll.
*/
// 0x82968738
void FrameComposer::InterpolateRoll(const float dT, float &roll)
{
    roll = (roll - mLastRoll) * mParameters->mDutchInterpolationSpeed * dT + mLastRoll;
    mLastRoll = roll;
}

/**
  \brief Draws a locator: a small sphere with a cross of three axis lines, 1 m long.
  \param pos     The locator position.
  \param rgba    Colour.
  \param direct  Draw at once through the widget renderer (else queued on the debug overlay, skipped while the
                 camera updates in jobs).
*/
// 0x8298A858
void FrameComposer::DrawLocator(const rw::math::vpu::Vector3 &pos, xcore::tRGBA rgba, bool direct)
{
    if (direct)
    {
        Sk8::Debug::WidgetRenderer::DrawSphere(pos, 0.1f, rgba, xcore::tRGBA::kTransparent);
        Sk8::Debug::WidgetRenderer::DrawLine3D(pos + rw::math::vpu::Vector3(-0.5f, 0.0f, 0.0f), pos + rw::math::vpu::Vector3(0.5f, 0.0f, 0.0f), rgba);
        Sk8::Debug::WidgetRenderer::DrawLine3D(pos + rw::math::vpu::Vector3(0.0f, -0.5f, 0.0f), pos + rw::math::vpu::Vector3(0.0f, 0.5f, 0.0f), rgba);
        Sk8::Debug::WidgetRenderer::DrawLine3D(pos + rw::math::vpu::Vector3(0.0f, 0.0f, -0.5f), pos + rw::math::vpu::Vector3(0.0f, 0.0f, 0.5f), rgba);
    }
    else
    {
        Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get(eSingletonThreadOwnerShipTransfer_DoNotTransferOwnership);
        if (!kbEnableMultithreadedCamera)
            overlay.DrawSphere(pos, 0.1f, rgba, xcore::tRGBA::kTransparent, 1);
        if (!kbEnableMultithreadedCamera)
            overlay.DrawLine3D(pos + rw::math::vpu::Vector3(-0.5f, 0.0f, 0.0f), pos + rw::math::vpu::Vector3(0.5f, 0.0f, 0.0f), 1, rgba, 1);
        if (!kbEnableMultithreadedCamera)
            overlay.DrawLine3D(pos + rw::math::vpu::Vector3(0.0f, -0.5f, 0.0f), pos + rw::math::vpu::Vector3(0.0f, 0.5f, 0.0f), 1, rgba, 1);
        if (!kbEnableMultithreadedCamera)
            overlay.DrawLine3D(pos + rw::math::vpu::Vector3(0.0f, 0.0f, -0.5f), pos + rw::math::vpu::Vector3(0.0f, 0.0f, 0.5f), 1, rgba, 1);
    }
}

/**
  \brief Draws the reference point of a shot's weights as a green locator.
  \param subjectPos  The subject position.
  \param shot        The shot whose reference weights are used.
  \param direct      Draw at once (see DrawLocator).
*/
// 0x8298ADB0
void FrameComposer::DrawReferencePoint(const rw::math::vpu::Vector3 &subjectPos, const ShotParameterCollection *shot, bool direct)
{
    DrawLocator(CalculateReferencePoint(subjectPos,
        shot->GetFloatParameterValue(HeadWeight), shot->GetFloatParameterValue(HipsWeight),
        shot->GetFloatParameterValue(GrindWeight), shot->GetFloatParameterValue(COMWeight),
        shot->GetFloatParameterValue(BoardWeight), shot->GetFloatParameterValue(TrajectoryWeight),
        shot->GetFloatParameterValue(AnchorWeight)), xcore::tRGBA::kGreen, direct);
}

} // namespace Camera
} // namespace Sk8
