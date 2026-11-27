// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::SecurityGuard: the living world pedestrian that guards an area and chases skaters out of it.
#include "securityguard.h"

#include "be/map/be_mapmanager.h"
#include "debug/debugoverlay.h"
#include "livingworld/collision/lwsecurityguardcollision.h"
#include "livingworld/livingworldanimmanager.h"
#include "livingworld/livingworldmanager.h"
#include "livingworld/model/lwmodel.h"
#include "livingworld_ai/pathogen/navrig.h"
#include "livingworld_ai/state/chasemanager.h"
#include "livingworld_ai/state/pedestrianaistate.h"
#include "rw/math/vpu/detail/xbox2/matrix44affine_operation_platform_inline.h"
#include "scaffold/core/math/math.h"
#include "sim/sim.h"
#include "util/memstore.h"
#include "util/WorldPainter/layerman.h"

#include <string.h>

namespace Sk8 {

#line 14
static cVarIntRef kMaxAStarPathDepthForSecurityGuard("AI_Pathogen_AStar", "kMaxAStarPathDepthForSecurityGuard", "  Max AStar PathDepth for Security Guard", 24, 3, 500, NULL);
static cVarBoolRef kShowSecurityGuardNoSkateZoneName("AI_SecurityGuard", "kShowSecurityGuardNoSkateZoneName", "Show Security No Skate Data", false, NULL);
static cVarFloatRef kMagicSecurityGuardMeshCostThreshold("AI_SecurityGuard", "kMagicSecurityGuardMeshCostThreshold", "Security Guard NavMesh Cost Threshold", 0.51f, 0.0, 0.99f, NULL);

/// Leaves the chase manager and removes the guard's icon from the map.
// 0x82B50F18
SecurityGuard::~SecurityGuard()
#line 19
{
    TheSimulation::Get().GetLivingWorldManager().GetChaseManager().UnRegister(*this);
    static_cast<BE::MapBackEndManager *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_MAP))->RemovePedestrianIcon(GetID());
}

/// Moves the guard's map icon to its position and heading.
// 0x82B23AE8
void SecurityGuard::PostUpdateTransform()
#line 27
{
    const unsigned int id = GetID();
    BE::MapBackEndManager *pMapManager = static_cast<BE::MapBackEndManager *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_MAP));
    pMapManager->UpdateSecurityGuardIcon(id, GetPosition(), GetHeading());
}

/**
  \brief Starts guarding where the guard stands: no region looked up yet, no guardee, the chase glue on the mesh
         navigation, speed ramping on.
*/
// 0x82B23B68
void SecurityGuard::OnInitialize()
#line 34
{
    mszRegionName[0] = '\0';
    SetGuardAreaStart(GetPosition());
    mGuardeeClosingVelocity = 0.0f;
    mLastKnownGuardeePosition = rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);
    GetChaseGlue().Init(&GetMeshNavigation());
    GetNavigation()->SetSpeedRamping(true);
    GetNavigation()->SetMaxRampSpeedIncrement(0.5f);
}

/**
  \brief Constructs a SecurityGuard in pBlock (the living world entity factory's callback).
  \param pBlock     The memory for the guard, or NULL.
  \param entityKey  The guard's entity key.
  \param modelKey   The guard's model key.
  \param info       The guard's animation construction info.
  \return           The guard, or NULL without memory.
*/
// 0x82B510A0
ILivingEntity *SecurityGuard::Create(char *pBlock, unsigned __int64 entityKey, unsigned __int64 modelKey, const tPedestrianAnimConstructInfo *info)
#line 54
{
    return new (pBlock) SecurityGuard(entityKey, modelKey, *info);
}

/**
  \brief Adds the models to the world, always with world collisions.
  \param bAllowCollisionsWithWorld  Ignored.
*/
// 0x82B3D9D8
void SecurityGuard::AddModelsToWorld(bool bAllowCollisionsWithWorld)
#line 60
{
    ILivingEntity::AddModelsToWorld(true);
}

/// Creates the guard's collision (a security guard collision, which tracks skater contacts per part).
// 0x82B34D48
void SecurityGuard::CreateLivingWorldCollision()
#line 66
{
    void *pBlock = TheSimulation::Get().GetLivingWorldManager().GetLWMemory().RequestBlock(LivingWorld::Memory::eMemStore_CollisionObjectData);
    LivingWorld::cLWSecurityGuardCollision *pCollision = new (pBlock) LivingWorld::cLWSecurityGuardCollision();
#line 70
    XCORE_ASSERT(pCollision != 0);
    SetLivingWorldCollision(pCollision);
}

/**
  \brief Adds the four skater collision part transforms: the body twice (facing along the hips and standing along
         the spine while colliding or chasing, else along the target transform), then each forearm centred between
         elbow and hand, all moved on by the velocity over one update. Without animation the parts follow the
         target transform, lifted off the ground (except for collision models from a pipe).
  \param partTransforms  Receives the transforms.
*/
// 0x82B4A180
void SecurityGuard::FillSkaterCollisionPartTargetTransforms(eastl::fixed_vector<rw::math::vpu::Matrix44Affine,4,0,eastl::allocator> &partTransforms)
#line 76
{
    LivingWorld::cLivingWorldCollision *pCollision = GetLivingWorldCollision();
    rw::math::vpu::Matrix44Affine bodyTransform = GetTargetTransform();
    rw::math::vpu::Matrix44Affine leftArmTransform = bodyTransform;
    rw::math::vpu::Matrix44Affine rightArmTransform = bodyTransform;
    const rw::math::vpu::VecFloat half(0.5f);
    const rw::math::vpu::Matrix44Affine partOffset = rw::math::vpu::Matrix44AffineFromXRotationAngle(rw::math::vpu::VecFloat(rw::math::fpu::HALF_PI));

    if (LivingWorld::cLivingWorldAnimManager::ValidAnimatingPedestrian(this))
    {
        const bool colliding = pCollision->IsColliding();
        const bool chasing = IsChasingSkater();
        const LivingWorld::tAnimData &animData = GetAnimData();
        const rw::math::vpu::Matrix44Affine &hips = animData.SimLODBoneGlobal[LivingWorld::tAnimData::eAnimBoneLookup_Hips];
        rw::math::vpu::Vector3 forward = bodyTransform.zAxis;
        const rw::math::vpu::Vector3 hipsPosition = hips.wAxis;
        const rw::math::vpu::Vector3 hipsForward = hips.zAxis;
        rw::math::vpu::Vector3 up = bodyTransform.yAxis;
        if (colliding || chasing)
        {
            // Face along the hips and stand along the spine.
            forward = hipsForward;
            up = animData.SimLODBoneGlobal[LivingWorld::tAnimData::eAnimBoneLookup_Head].wAxis - hipsPosition;
        }
        bodyTransform = Math::Matrix44AffineFromLookAtUpEyePos(hipsPosition + forward, up, hipsPosition);

        leftArmTransform = animData.SimLODBoneGlobal[LivingWorld::tAnimData::eAnimBoneLookup_LeftForeArm];
        rightArmTransform = animData.SimLODBoneGlobal[LivingWorld::tAnimData::eAnimBoneLookup_RightForeArm];
        leftArmTransform.wAxis = (leftArmTransform.wAxis + animData.SimLODBoneGlobal[LivingWorld::tAnimData::eAnimBoneLookup_LeftHand].wAxis) * half;
        rightArmTransform.wAxis = (rightArmTransform.wAxis + animData.SimLODBoneGlobal[LivingWorld::tAnimData::eAnimBoneLookup_RightHand].wAxis) * half;
    }
    else if (!pCollision->GetLivingWorldModel()->IsSkaterCollisionModelFromPipe())
    {
        const rw::math::vpu::Vector3 upVector = rw::math::vpu::GetVector3_YAxis();
        bodyTransform.wAxis = bodyTransform.wAxis + pCollision->GetCollisionBodyShiftAmount(upVector) + upVector * 0.2f;
        leftArmTransform.wAxis = leftArmTransform.wAxis + pCollision->GetCollisionBodyShiftAmount(upVector) + upVector * 0.2f;
        rightArmTransform.wAxis = rightArmTransform.wAxis + pCollision->GetCollisionBodyShiftAmount(upVector) + upVector * 0.2f;
    }

    bodyTransform = rw::math::vpu::OrthoNormalize3x3(bodyTransform);
    leftArmTransform = rw::math::vpu::OrthoNormalize3x3(leftArmTransform);
    rightArmTransform = rw::math::vpu::OrthoNormalize3x3(rightArmTransform);

    const rw::math::vpu::Vector3 velocityStep = GetVelocity() * kUpdateTime;
    bodyTransform.wAxis += velocityStep;
    leftArmTransform.wAxis += velocityStep;
    rightArmTransform.wAxis += velocityStep;

    const rw::math::vpu::Matrix44Affine upperPart = rw::math::vpu::Mult(partOffset, bodyTransform);
    const rw::math::vpu::Matrix44Affine lowerPart = rw::math::vpu::Mult(partOffset, bodyTransform);
    partTransforms.push_back(upperPart);
    partTransforms.push_back(lowerPart);
    partTransforms.push_back(leftArmTransform);
    partTransforms.push_back(rightArmTransform);
}

/**
  \brief Before the state graph update: navigation settings for chasing, the pedestrian update, the guard region
         (looked up once; "HighAlert_" regions put the guard on high alert), the guardee's closing speed and the
         no-skate-zone debug display.
  \param dT  Frame time.
*/
// 0x82B34E60
void SecurityGuard::PreStateGraphUpdate(const float dT)
#line 155
{
    // Shipped as is: Pedestrian::PreStateGraphUpdate below runs the ILivingEntity update a second time.
    ILivingEntity::PreStateGraphUpdate(dT);

    GetNavigation()->SetSpeedRamping(true);
    LivingWorld::ITargetIterator *pTargetIterator = GetNavigation()->GetCurrentTargetIterator();
    if (pTargetIterator != NULL)
    {
        pTargetIterator->SetPathCostThreshold(kMagicSecurityGuardMeshCostThreshold);
    }

    Pedestrian::PreStateGraphUpdate(dT);

    if (mszRegionName[0] == '\0')
    {
        const char *pRegionName = TheSimulation::Get().GetWorldPainter().GetRegionName(WorldPainter::eSecurityGuardAreas, GetPositionXZ(), NULL);
        if (pRegionName != NULL)
        {
            // The guard region is the region's name without its "Area" suffix.
            char regionName[256];
            strncpy(regionName, pRegionName, sizeof(regionName));
            char *pAreaSuffix = strstr(regionName, "Area");
            if (pAreaSuffix != NULL)
            {
                *pAreaSuffix = '\0';
            }
            strncpy(mszRegionName, regionName, eMaxRegionNameSize);

            if (strcmp(mszRegionName, "HighAlert_") == 0)
            {
                mbIsHighAlert = 1;
            }
            else
            {
                mbIsHighAlert = 0;
            }
        }
        else
        {
            mszRegionName[0] = '\0';
        }
    }

    if (mpGuardee != NULL)
    {
        mGuardeeClosingVelocity = (1.0f / dT) * rw::math::vpu::Magnitude(mLastKnownGuardeePosition - mpGuardee->GetPosition());
        mLastKnownGuardeePosition = mpGuardee->GetPosition();
    }

    if (kShowSecurityGuardNoSkateZoneName)
    {
        Debug::DebugOverlay &debugOverlay = SingletonHolder<Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Debug::DebugOverlay> >::Get();
        if (mszRegionName[0] == '\0')
        {
            debugOverlay.DrawSphere(GetPosition() + rw::math::vpu::Vector3(0.0f, 2.0f, 0.0f), 2.0f, xcore::tRGBA::kBlue, xcore::tRGBA::kWhite, 12);
        }
        else
        {
            debugOverlay.DrawText3D(GetPosition() + rw::math::vpu::Vector3(0.0f, 2.0f, 0.0f), 200.0f, xcore::tRGBA::kBlue, "NoSkateZone>%s<", mszRegionName);
        }
    }
}

/**
  \brief Whether a position lies in the guard's area (the "<region>Area" region of the guard areas layer).
  \param pos  The position.
  \return     Whether it does.
*/
// 0x82B35398
bool SecurityGuard::PositionIsInGuardArea(const rw::math::vpu::Vector3 &pos) const
#line 220
{
    const char *pRegionName = TheSimulation::Get().GetWorldPainter().GetRegionName(WorldPainter::eSecurityGuardAreas, rw::math::vpu::Vector2(pos.GetX(), pos.GetZ()), NULL);
    if (pRegionName == NULL)
    {
        return false;
    }

    char areaName[256];
    strcpy(areaName, mszRegionName);
    strcat(areaName, "Area");
    return strncmp(pRegionName, areaName, sizeof(areaName)) == 0;
}

/**
  \brief Whether a position lies in the guard's buffer (the "<region>Buffer" region of the guard areas layer).
  \param pos  The position.
  \return     Whether it does.
*/
// 0x82B35500
bool SecurityGuard::PositionIsInGuardBuffer(const rw::math::vpu::Vector3 &pos) const
#line 249
{
    const char *pRegionName = TheSimulation::Get().GetWorldPainter().GetRegionName(WorldPainter::eSecurityGuardAreas, rw::math::vpu::Vector2(pos.GetX(), pos.GetZ()), NULL);
    if (pRegionName == NULL)
    {
        return false;
    }

    char bufferName[256];
    strcpy(bufferName, mszRegionName);
    strcat(bufferName, "Buffer");
    return strncmp(pRegionName, bufferName, sizeof(bufferName)) == 0;
}

// 0x82B23CE0
bool SecurityGuard::IsChaseGlueActive() const
#line 277
{
    return mNavModifier_ChaseGlue.IsGlueActive();
}

/// The challenge system may cull the guard while it has no guardee.
// 0x82B23D00
bool SecurityGuard::ChallengeSystemCanCull() const
#line 283
{
    return mpGuardee == 0;
}

// 0x82B23D18
void SecurityGuard::PreNavigationUpdate()
#line 290
{
}

/// Has the chase glue recommend a target while there is a guardee to chase.
// 0x82B23D20
void SecurityGuard::EvaluateNavModifiers()
#line 296
{
    if (mpGuardee != NULL && GetChaseGlue().IsEnabled())
    {
        GetChaseGlue().RecommendTarget(mpGuardee, GetNavRig());
    }
}

/**
  \brief When the path fails in automatic targeting, moves on to the next target.
  \param currentHeading  The guard's heading (unused).
*/
// 0x82B23DB8
void SecurityGuard::OnPathingFailure(const rw::math::vpu::Vector3 &currentHeading)
#line 307
{
    if (GetNavigation()->GetTargetMode() == LivingWorld::eNavTargetMode_Auto)
    {
        GetNavigation()->GetCurrentTargetIterator()->IncrementTarget(GetPosition(), 0.166666f);
    }
}

// 0x82B23EB0
unsigned int SecurityGuard::GetMaxAStarDepth()
#line 315
{
    return kMaxAStarPathDepthForSecurityGuard;
}

} // namespace Sk8
