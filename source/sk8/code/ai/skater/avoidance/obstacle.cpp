// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ProxyObstacle and Obstacle: the actors an AI skater has to avoid, placed on its path, with
/// the speeds and path widths that get past them.

#include "obstacle.h"

#include "ai/aipaths/aipath.h"
#include "ai/pathcontroller.h"
#include "ai/skater/aicontroller.h"
#include "debug/debugoverlay.h"
#include "entity/actor.h"
#include "generated/attribsys/classes/ai_skater.h"
#include "physics/phystypes.h"
#include "rw/core/stdc/string.h"
#include "rw/math/fpu/constants.h"
#include "scaffold/core/math/math.h"
#include "scaffold/core/math/mathstd.h"
#include "util/globalattributecollection.h"

#include <xboxmath.h>

namespace Sk8 {
namespace AI {

typedef SingletonHolder<Sk8::GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<Sk8::GlobalAttributeCollection> > TheGlobalAttributeCollection;

// 0x827F9028
#line 25
ProxyObstacle::ProxyObstacle()
: mPosition(rw::math::vpu::GetVector3_Zero())
, mVelocity(rw::math::vpu::GetVector3_Zero())
, mHeading(rw::math::vpu::GetVector3_Zero())
, mWidth(0.0f)
, mLength(0.0f)
, mPathController(NULL)
{
}

/**
    \brief Takes the obstacle state of an actor: an AI skater's velocity comes from its path
           controller, any other actor's from the actor itself.
    \param actor  The actor that is the obstacle.
*/
// 0x827F9070
#line 31
ProxyObstacle::ProxyObstacle(const Sk8::Actor *actor)
{
    mPosition = actor->GetPosition();
    const AIController *aiController = actor->GetAIController();
    mPathController = (aiController != NULL) ? aiController->GetPathController() : NULL;
    mVelocity = (mPathController != NULL) ? mPathController->GetActorVelocity() : actor->GetVelocity();
    mHeading = actor->GetEffectiveTransform().ZAxis();
    // Footprint of a skater.
    mWidth = 0.75f;
    mLength = 1.0f;
}

// 0x827F9180
#line 46
ProxyObstacle::~ProxyObstacle()
{
}

// 0x82821390
#line 73
Obstacle::Obstacle()
: mPosition(rw::math::vpu::GetVector3_Zero())
, mVelocity(rw::math::vpu::GetVector3_Zero())
, mWidth(0.0f)
, mLength(0.0f)
, mDistance(0.0f)
, mAngleFromForward(0.0f)
, mMinPassAheadSpeed(0.0f)
, mMaxPassBehindSpeed(0.0f)
, mMinPassableWidthRatio(0.0f)
, mMaxPassableWidthRatio(0.0f)
, mApproachSpeed(0.0f)
, mTimeToCollision(0.0f)
, mBothActorsOnSamePath(false)
, mLocalActorJoinedToPath(false)
, mObstacleActorJoinedToPath(false)
, mIsApproaching(false)
, mMustBeAvoidedNow(false)
, mMinPassAheadSpeedSet(false)
, mMaxPassBehindSpeedSet(false)
, mOverlapsPath(false)
, mIsApproachingHeadOn(false)
{
}

// 0x82821490
#line 78
Obstacle::~Obstacle()
{
}

/**
    \brief Half the obstacle's extent across the local skater's direction of travel: its width
           when it comes head on, its length when it crosses.
*/
// 0x827F9188
#line 83
float Obstacle::GetRelativeWidthRadius() const
{
    if (mIsApproachingHeadOn)
    {
        return mWidth * 0.5f;
    }
    else
    {
        return mLength * 0.5f;
    }
}

/**
    \brief Half the obstacle's extent along the local skater's direction of travel: its length
           when it comes head on, its width when it crosses.
*/
// 0x827F91C0
#line 96
float Obstacle::GetRelativeLengthRadius() const
{
    if (mIsApproachingHeadOn)
    {
        return mLength * 0.5f;
    }
    else
    {
        return mWidth * 0.5f;
    }
}

/**
    \brief Works out whether the obstacle overlaps the path at its nearest path node, and which
           stretch of the path's width (as ratios of the half width, -1 left edge to 1 right
           edge) it blocks.
    \param aiPath  The path (not read: the nearest node is already interpolated).
*/
// 0x82806B30
#line 109
void Obstacle::CalculatePathObstruction(const Sk8::AIPath::Path *aiPath)
{
    // Extra clearance kept around the obstacle.
    const float obstacleRadius = GetRelativeWidthRadius() + 0.5f;

    const rw::math::vpu::Vector3 nearestNodePos = mNearestPathNode.GetPos();
    const rw::math::vpu::Vector3 nodeToObstacle = mPosition - nearestNodePos;
    const float distanceFromPathSqr = rw::math::vpu::MagnitudeSquared(nodeToObstacle);
    const float pathHalfWidth = mNearestPathNode.GetHalfWidthInMeters();

    if (distanceFromPathSqr < (pathHalfWidth + obstacleRadius) * (pathHalfWidth + obstacleRadius))
    {
        mOverlapsPath = true;

        if (pathHalfWidth > 0.0001f)
        {
            // Signed distance of the obstacle from the path centre line, positive on the side
            // GetWidePos puts positive width ratios.
            float sidewaysDistance = rw::math::vpu::Sqrt(distanceFromPathSqr);
            const rw::math::vpu::Vector3 pathDirection = mNearestPathNode.GetDirection();
            const rw::math::vpu::Vector3 sideVector = rw::math::vpu::Cross(rw::math::vpu::Normalize(pathDirection), rw::math::vpu::GetVector3_YAxis());
            if (rw::math::vpu::Dot(nodeToObstacle, sideVector * pathHalfWidth) < 0.0f)
            {
                sidewaysDistance = -sidewaysDistance;
            }

            const float invPathHalfWidth = 1.0f / pathHalfWidth;
            mMaxPassableWidthRatio = invPathHalfWidth * (sidewaysDistance + obstacleRadius);
            mMinPassableWidthRatio = -(invPathHalfWidth * (obstacleRadius - sidewaysDistance));
        }
        else
        {
            // A path without width: the obstacle blocks all of it.
            mMinPassableWidthRatio = -10000.0f;
            mMaxPassableWidthRatio = 10000.0f;
        }
    }
    else
    {
        mOverlapsPath = false;
    }
}

/**
    \brief Finds the point of the local skater's path nearest the obstacle (searching up to
           three seconds ahead of the skater's node) and how much of the path it blocks.
    \param localPathController  The local skater's path controller.
*/
// 0x828169B0
#line 168
void Obstacle::FindOnPath(const PathController *localPathController)
{
    // How far ahead of the skater's current node to look, in recorded frames (3 seconds).
    const unsigned int kMaxFramesToSearchForwards = 180;

    const Sk8::AIPath::Path *path = localPathController->GetPath();
    const int nearestNodeIndex = path->GetNearestNodeIndexWithinNumFrames(mPosition, localPathController->GetCurrentNodeIndex(), kMaxFramesToSearchForwards);
    float approximatedNodeRatio = 0.0f;
    const int nodeIndex = path->GetApproximatedNodeIndex(mPosition, nearestNodeIndex, approximatedNodeRatio);
    mNearestPathNode.Set(path, nodeIndex, approximatedNodeRatio);
    CalculatePathObstruction(path);
}

/**
    \brief Records whether each skater has joined its path and whether both follow the same one.
    \param localPathController     The local skater's path controller.
    \param obstaclePathController  The obstacle's path controller (NULL unless it is an AI skater).
*/
// 0x827F91F8
#line 186
void Obstacle::TestPathSharing(const PathController *localPathController, const PathController *obstaclePathController)
{
    mLocalActorJoinedToPath = localPathController->IsActorJoinedToPath();
    mObstacleActorJoinedToPath = (obstaclePathController != NULL) ? obstaclePathController->IsActorJoinedToPath() : false;
    mBothActorsOnSamePath = obstaclePathController != NULL && localPathController->GetPathID() == obstaclePathController->GetPathID();
}

/**
    \brief Works out whether the obstacle and the local skater close in on each other over the
           next update, how fast, and how long until they touch.
    \param localActor           The local AI skater.
    \param localPathController  Its path controller.
*/
// 0x82816A50
#line 202
void Obstacle::TestIfApproaching(const Sk8::Actor *localActor, const PathController *localPathController)
{
    const rw::math::vpu::Vector3 nextObstaclePosition = mPosition + mVelocity * kUpdateTime;
    const rw::math::vpu::Vector3 nextLocalPosition = localActor->GetPosition() + localPathController->GetActorVelocity() * kUpdateTime;
    const float nextDistance = rw::math::vpu::Magnitude(nextObstaclePosition - nextLocalPosition);

    mApproachSpeed = (mDistance - nextDistance) * kfUpdateHz;
    if (mApproachSpeed > 0.0f)
    {
        mIsApproaching = true;

        const float localSkaterRadius = TheGlobalAttributeCollection::Get().ai_skater_default->LocalSkaterRadius();
        const float gap = mDistance - (GetRelativeLengthRadius() + localSkaterRadius);
        if (gap > 0.0f)
        {
            mTimeToCollision = gap / mApproachSpeed;
        }
        else
        {
            mTimeToCollision = 0.0f;
        }
    }
    else
    {
        mIsApproaching = false;
        mTimeToCollision = rw::math::fpu::MAX_FLOAT;
    }
}

/**
    \brief The point of a line nearest a point.
    \param point       The point.
    \param lineStart   A point on the line.
    \param lineVector  The line's direction (any length but zero).
    \return            The projection of point onto the line.
*/
// 0x827F9298
#line 240
rw::math::vpu::Vector3 ProjectPointOntoLine(const rw::math::vpu::Vector3 &point, const rw::math::vpu::Vector3 &lineStart, const rw::math::vpu::Vector3 &lineVector)
{
    const float lineRatio = rw::math::vpu::Dot(point - lineStart, lineVector) / rw::math::vpu::Dot(lineVector, lineVector);
    return lineStart + lineVector * lineRatio;
}

/**
    \brief Works out the speeds at which the local skater passes ahead of the obstacle (it
           reaches the crossing point before the obstacle does) or behind it (after the obstacle
           has gone by), from where the two lines of travel cross.
    \param localActor           The local AI skater.
    \param localPathController  Its path controller.
*/
// 0x82816CB8
#line 251
void Obstacle::CalculateMinMaxAvoidanceSpeeds(const Sk8::Actor *localActor, const PathController *localPathController)
{
    const rw::math::vpu::Vector3 localPosition = localActor->GetPosition();

    const float obstacleSpeed = rw::math::vpu::Magnitude(mVelocity);
    if (obstacleSpeed >= 0.001f)
    {
        const rw::math::vpu::Vector3 localVelocity = localPathController->GetActorVelocity();
        const float localSpeed = rw::math::vpu::Magnitude(localVelocity);
        if (localSpeed >= 0.001f)
        {
            // Distance of the obstacle from the local skater's line of travel.
            const rw::math::vpu::Vector3 obstaclePosition = mPosition;
            const float distanceToLine = rw::math::vpu::Magnitude(ProjectPointOntoLine(obstaclePosition, localPosition, localVelocity) - obstaclePosition);
            if (distanceToLine >= 0.001f)
            {
                // Sine of the angle between the two directions of travel.
                const float cosAngle = rw::math::vpu::Clamp((1.0f / (localSpeed * obstacleSpeed)) * rw::math::vpu::Dot(mVelocity, localVelocity), rw::math::vpu::VecFloat(-1.0f), rw::math::vpu::VecFloat(1.0f));
                const float sinAngle = rw::math::vpu::Sin(rw::math::vpu::ACos(cosAngle));
                if (sinAngle >= 0.0001f)
                {
                    const float invObstacleSpeed = 1.0f / obstacleSpeed;
                    const float invSinAngle = 1.0f / sinAngle;

                    // Where (and when) the obstacle reaches the local skater's line of travel.
                    const float timeToCrossing = distanceToLine * invSinAngle * invObstacleSpeed;
                    const rw::math::vpu::Vector3 localToCrossing = (obstaclePosition + mVelocity * timeToCrossing) - localPosition;
                    const float distanceToCrossing = rw::math::vpu::Magnitude(localToCrossing);

                    bool crossingIsBehind = false;
                    if (distanceToCrossing > 0.001f && rw::math::vpu::Dot(localToCrossing, localVelocity) < 0.0f)
                    {
                        crossingIsBehind = true;
                    }

                    const float localSkaterRadius = TheGlobalAttributeCollection::Get().ai_skater_default->LocalSkaterRadius();
                    const float clearance = GetRelativeWidthRadius() + localSkaterRadius;
                    const float speedAdjustment = TheGlobalAttributeCollection::Get().ai_skater_default->AvoidanceSpeedAdjustment();

                    // Passing ahead: be at the crossing point before the obstacle's near edge gets there.
                    if (distanceToLine > clearance + 0.0001f || (crossingIsBehind && distanceToLine > localSkaterRadius))
                    {
                        mMinPassAheadSpeedSet = true;
                        if (crossingIsBehind)
                        {
                            mMinPassAheadSpeed = 0.0f;
                        }
                        else
                        {
                            mMinPassAheadSpeed = distanceToCrossing / ((distanceToLine - clearance) * invSinAngle * invObstacleSpeed);
                        }
                        mMinPassAheadSpeed += speedAdjustment;
                    }

                    // Passing behind: reach the crossing point no sooner than the obstacle's far edge has left it.
                    mMaxPassBehindSpeedSet = true;
                    const float timeToClearCrossing = (clearance + distanceToLine) * invSinAngle * invObstacleSpeed;
                    mMaxPassBehindSpeed = rw::math::fpu::Max(0.0f, rw::math::fpu::Max(0.0f, distanceToCrossing - GetRelativeLengthRadius()) / timeToClearCrossing - speedAdjustment);
                }
            }
        }
    }
}

/**
    \brief Sets the obstacle from a proxy as seen by the local AI skater, then places it on the
           skater's path and works out how it must be avoided.
    \param localActor       The local AI skater.
    \param obstacle         The obstacle's state.
    \param distance         Distance from the local skater to the obstacle.
    \param angleFromForward Angle of the obstacle from the local skater's forward direction.
*/
// 0x82817268
#line 361
void Obstacle::Set(const Sk8::Actor *localActor, const ProxyObstacle *obstacle, float distance, float angleFromForward)
{
    mPosition = obstacle->GetPosition();
    mVelocity = obstacle->GetVelocity();
    mHeading = obstacle->GetHeading();
    mWidth = obstacle->GetWidth();
    mLength = obstacle->GetLength();

#line 369
    XCORE_ASSERT(localActor->GetAIController() != 0);
    const PathController *localPathController = localActor->GetAIController()->GetPathController();

    float angleBetweenHeadings = Math::AngleBetweenVectors(mHeading, localPathController->GetActorVelocity());
#line 373
    XCORE_ASSERT((angleBetweenHeadings >= 0.0f) && (angleBetweenHeadings <= Math::PI));
    // Coming towards or going away: either way it is the angle off the line of travel that counts.
    if (angleBetweenHeadings >= rw::math::fpu::HALF_PI)
    {
        angleBetweenHeadings = Math::PI - angleBetweenHeadings;
    }

    // Within PI / 5 (36 degrees) of the line of travel.
    mIsApproachingHeadOn = Math::Abs(angleBetweenHeadings) < 0.62831855f;
    mDistance = distance;
    mAngleFromForward = angleFromForward;

    FindOnPath(localPathController);
    TestPathSharing(localPathController, obstacle->GetPathController());
    TestIfApproaching(localActor, localPathController);

    mMinPassAheadSpeedSet = false;
    mMaxPassBehindSpeedSet = false;
    mMustBeAvoidedNow = false;

    if (mIsApproaching && mOverlapsPath)
    {
        CalculateMinMaxAvoidanceSpeeds(localActor, localPathController);

        // Close obstacles must be avoided now; a bit further off, only those nearly straight ahead.
        const Attrib::Gen::ai_skater *aiSkaterAttributes = TheGlobalAttributeCollection::Get().ai_skater_default;
        const float smallAngle = aiSkaterAttributes->AvoidanceMinDistanceCriticalToAvoidSmallAngle() * rw::math::fpu::DEGREES_TO_RADIANS;
        const float criticalDistance = aiSkaterAttributes->AvoidanceMinDistanceCriticalToAvoid();
        const float criticalDistanceForSmallAngle = aiSkaterAttributes->AvoidanceMinDistanceCriticalToAvoidForSmallAngle();
        const float distanceToEdge = mDistance - GetRelativeLengthRadius();
        if (distanceToEdge < criticalDistance || (distanceToEdge < criticalDistanceForSmallAngle && Math::Abs(mAngleFromForward) < smallAngle))
        {
            mMustBeAvoidedNow = true;
        }
    }
}

/**
    \brief Draws the obstacle: its footprint (coloured by state: red must be avoided now, green
           on the same path, orange approaching, yellow otherwise), an arrow from the local
           skater, its nearest path node, the edges of the stretch of path it blocks, and its
           velocity relative to the local skater (red) and absolute (blue).
    \param debugOverlay  The overlay to draw into.
    \param localActor    The local AI skater.
*/
// 0x82806E98
#line 410
void Obstacle::Draw(Sk8::Debug::DebugOverlay &debugOverlay, const Sk8::Actor *localActor) const
{
    const rw::math::vpu::Vector3 arrowStartOffset(0.0f, 0.5f, 0.0f);

    xcore::tRGBA obstacleColor;
    if (mMustBeAvoidedNow)
    {
        obstacleColor = xcore::tRGBA::kRed;
    }
    else if (mBothActorsOnSamePath && mLocalActorJoinedToPath && mObstacleActorJoinedToPath)
    {
        obstacleColor = xcore::tRGBA::kGreen;
    }
    else if (mIsApproaching)
    {
        obstacleColor = xcore::tRGBA::kOrange;
    }
    else
    {
        obstacleColor = xcore::tRGBA::kYellow;
    }

    const rw::math::vpu::Vector3 actorDrawPosition = localActor->GetPosition() + arrowStartOffset;

    debugOverlay.DrawSphere(mPosition, GetRelativeWidthRadius(), obstacleColor, xcore::tRGBA::kTransparent, 1);
    debugOverlay.DrawSphere(mPosition, GetRelativeLengthRadius(), xcore::tRGBA::kWhite, xcore::tRGBA::kTransparent, 1);
    debugOverlay.DrawArrow(actorDrawPosition, mPosition, xcore::tRGBA::kBlack, obstacleColor, 1);

    debugOverlay.DrawSphere(mNearestPathNode.GetNode()->GetDrawPos(), 0.15f, obstacleColor, xcore::tRGBA::kTransparent, 1);
    // Ratios beyond the path edges (+-1.1) are not drawn.
    if (mMinPassableWidthRatio > -1.1f)
    {
        const rw::math::vpu::Vector3 minPassablePoint = mNearestPathNode.GetNode()->GetWidePos(mMinPassableWidthRatio) + rw::math::vpu::GetVector3_YAxis() * 0.1f;
        debugOverlay.DrawSphere(minPassablePoint, 0.05f, obstacleColor, xcore::tRGBA::kTransparent, 1);
    }
    if (mMaxPassableWidthRatio < 1.1f)
    {
        const rw::math::vpu::Vector3 maxPassablePoint = mNearestPathNode.GetNode()->GetWidePos(mMaxPassableWidthRatio) + rw::math::vpu::GetVector3_YAxis() * 0.1f;
        debugOverlay.DrawSphere(maxPassablePoint, 0.05f, obstacleColor, xcore::tRGBA::kTransparent, 1);
    }

    const PathController *localPathController = localActor->GetAIController()->GetPathController();
    debugOverlay.DrawArrow(mPosition, mPosition + (mVelocity - localPathController->GetActorVelocity()), xcore::tRGBA::kBlack, xcore::tRGBA::kRed, 1);
    debugOverlay.DrawArrow(mPosition, mPosition + mVelocity, xcore::tRGBA::kBlack, xcore::tRGBA::kBlue, 1);
}

/**
    \brief Prints one line about the obstacle: distance, time to collision, angle, the pass
           ahead / pass behind speeds and the blocked stretch of path width.
    \param debugOverlay  The overlay to draw into.
    \param textX         Screen x of the line.
    \param textY         Screen y of the line; moved down one line.
*/
// 0x828073F0
#line 465
void Obstacle::DrawDebugText(Sk8::Debug::DebugOverlay &debugOverlay, int textX, int &textY) const
{
    char minSpeedString[32];
    if (mMinPassAheadSpeedSet)
    {
        rw::core::stdc::Snprintf(minSpeedString, sizeof(minSpeedString), "%2.2f m/s", mMinPassAheadSpeed);
    }
    else
    {
        rw::core::stdc::Snprintf(minSpeedString, sizeof(minSpeedString), "%s", "?");
    }

    char maxSpeedString[32];
    if (mMaxPassBehindSpeedSet)
    {
        rw::core::stdc::Snprintf(maxSpeedString, sizeof(maxSpeedString), "%2.2f m/s", mMaxPassBehindSpeed);
    }
    else
    {
        rw::core::stdc::Snprintf(maxSpeedString, sizeof(maxSpeedString), "%s", "?");
    }

    const float angleFromForwardInDegrees = mAngleFromForward * rw::math::fpu::RADIANS_TO_DEGREES;

    // Keep the time to two digits.
    const float timeToCollision = (mTimeToCollision >= 100.0f) ? 9.99f : mTimeToCollision;

    debugOverlay.DrawText2DOutlined(textX, textY, xcore::tRGBA::kWhite, xcore::tRGBA::kBlack,
        "Obstacle: %2.2fm %2.2fs %3.0fd (> %s || < %s) (%1.2f .. %1.2f)",
        mDistance, timeToCollision, angleFromForwardInDegrees,
        minSpeedString, maxSpeedString, mMinPassableWidthRatio, mMaxPassableWidthRatio);
    textY += 18;
}

} // namespace AI
} // namespace Sk8
