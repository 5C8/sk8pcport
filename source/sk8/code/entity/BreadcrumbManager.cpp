// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Skater::BreadCrumbManager: the skater's bread crumbs (safe positions to respawn at) and the tests a respawn position must pass.

#include "breadcrumbmanager.h"

#include "actor.h"
#include "challenge/sk8challengesystem.h"
#include "debug/debugoverlay.h"
#include "generated/attribsys/classes/skater_breadcrumbs.h"
#include "livingworld/livingworldmanager.h"
#include "livingworld/meshman.h"
#include "livingworld_ai/pathogen/meshstore.h"
#include "pegasus/collisionsurfacetypes.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_collision.h"
#include "physics/output/data/physout_grinds.h"
#include "physics/output/data/physout_skateboardreckoning.h"
#include "physics/output/data/physout_skeleton.h"
#include "physics/output/data/physout_state.h"
#include "physics/physicsutility.h"
#include "physics/physicsworld.h"
#include "scaffold/core/confman/consolevar.h"
#include "sim/sim.h"
#include "util/synclog.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/print.h"

/// Attribute collection key of the "default" skater_breadcrumbs collection.
#define BREADCRUMBS_COLLECTION_DEFAULT 0xD7EDBD362D7D2152ull

// The file's definitions sit at global scope (its console variables have no namespace in the PDB).
using namespace Sk8;
using namespace Sk8::Skater;

/// The debug overlay singleton the bread crumbs are drawn with.
typedef SingletonHolder<Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Debug::DebugOverlay> > TheDebugOverlay;

/// The bread crumb manager's state: the actor, its spawn position, the ring buffer of bread crumbs,
/// the respawn override, the last known wipeout spot and the breadcrumb tuning attributes.
class BreadCrumbManager::Implementation
{
public:
    /// Capacity of the bread crumb ring buffer (its vector holds one element more).
    enum
    {
        kMaxBreadCrumbs = 32,
    };

    /// The living world limits a respawn position must keep: the living world manager and the
    /// minimum distances to pedestrians and vehicles.
    struct LWRespawConstraintsContants
    {
        Sk8::LivingWorld::Manager &LWMan;
        float MinDistToPedestriansForRespawn;
        float MinDistToVehicleForRespawn;

#line 54
       LWRespawConstraintsContants(Sk8::LivingWorld::Manager &lwman)
           : LWMan(lwman)
       {
        }
    };

    typedef xcore::xring_buffer<BreadCrumbManager::tBreadCrumb,42,1> tBreadCrumbs;
private:
    Sk8::Actor *mActor;
    const rw::math::vpu::Matrix44Affine mSpawnPosition;
    Sk8::Physics::World &mPhysicsWorld;
    Sk8::LivingWorld::Manager &mLWMan;
    Pathogen::MeshStore *mpMeshStore;
    xcore::xring_buffer<BreadCrumbManager::tBreadCrumb,42,1> mBreadCrumbs;
    bool mOverrideRespawnSet;
    BreadCrumbManager::tBreadCrumb mOverrideRespawnPosition;
    rw::math::vpu::Matrix44Affine mLastKnownOrientation;
    rw::math::vpu::Vector3 mLastKnownActorPosition;
    Attrib::Gen::skater_breadcrumbs mAttribs;

public:
    Implementation(Sk8::Actor *pActor, const rw::math::vpu::Matrix44Affine &pos);
    void Update();
    void ClearBreadCrumbs();
    void DropBreadCrumb(const rw::math::vpu::Matrix44Affine &mat);
    void SetRespawnPosition(const rw::math::vpu::Matrix44Affine &mat);
    BreadCrumbManager::tBreadCrumb GetSuggestedBreadCrumb();
    BreadCrumbManager::tBreadCrumb GetSuggestedRespawnPosition() const;
    bool IsPostionOk(const rw::math::vpu::Matrix44Affine &mat) const;
    void GetSyncLog(Sk8::SyncLog &log) const;

private:
    bool _TestForLWRespawnContraints(const BreadCrumbManager::Implementation::LWRespawConstraintsContants &constants, const rw::math::vpu::Matrix44Affine &inmat) const;
    bool _TestForCollisionConstraints(const rw::math::vpu::Matrix44Affine &inmat) const;
    bool _TestForNavMeshConstraints(const rw::math::vpu::Matrix44Affine &inmat) const;
    bool _TestForPhysicsConstraints(const Sk8::Physics::PhysOut *pActorPhysOut);
};

/**
  \brief Creates the implementation, which drops a first bread crumb at the spawn position.
  \param pActor  The skater.
  \param pos     The spawn position.
*/
// 0x82A5B340
BreadCrumbManager::BreadCrumbManager(Sk8::Actor *pActor, const rw::math::vpu::Matrix44Affine &pos)
#line 89
{
    pImpl = new (kMemCategory_Sim, "BreadCrumb::Implementation", EA::Allocator::MEM_PERM) BreadCrumbManager::Implementation(pActor, pos);
}

// 0x82A574E0
BreadCrumbManager::~BreadCrumbManager()
#line 94
{
    delete pImpl;
}

// 0x82A4AE50
void BreadCrumbManager::Update()
#line 99
{
    pImpl->Update();
}

// 0x82A4CF08
BreadCrumbManager::tBreadCrumb BreadCrumbManager::GetSuggestedBreadCrumb()
#line 104
{
    return pImpl->GetSuggestedBreadCrumb();
}

// 0x82A4AE60
BreadCrumbManager::tBreadCrumb BreadCrumbManager::GetSuggestedRespawnPosition() const
#line 109
{
    return pImpl->GetSuggestedRespawnPosition();
}

// 0x82A47C38
void BreadCrumbManager::ClearBreadCrumbs()
#line 114
{
    pImpl->ClearBreadCrumbs();
}

// 0x82A47C60
void BreadCrumbManager::DropBreadCrumb(const rw::math::vpu::Matrix44Affine &mat)
#line 118
{
    pImpl->DropBreadCrumb(mat);
}

// 0x82A44BA0
void BreadCrumbManager::SetRespawnPosition(const rw::math::vpu::Matrix44Affine &mat)
#line 122
{
    pImpl->SetRespawnPosition(mat);
}

// 0x82A47C70
void BreadCrumbManager::GetSyncLog(Sk8::SyncLog &log) const
#line 127
{
    pImpl->GetSyncLog(log);
}

// 0x82A47C80
bool BreadCrumbManager::IsPostionOk(const rw::math::vpu::Matrix44Affine &mat) const
#line 132
{
    return pImpl->IsPostionOk(mat);
}

/**
  \brief Caches the physics world, the living world manager and its nav mesh store, makes room for
         the bread crumbs, reads the "default" breadcrumb attributes and drops the first bread crumb
         at the spawn position.
  \param pActor  The skater.
  \param pos     The spawn position.
*/
// 0x82A5A0D8
BreadCrumbManager::Implementation::Implementation(Sk8::Actor *pActor, const rw::math::vpu::Matrix44Affine &pos)
    : mActor(pActor)
    , mSpawnPosition(pos)
    , mPhysicsWorld(TheSimulation::Get().GetPhysicsWorld())
    , mLWMan(TheSimulation::Get().GetLivingWorldManager())
    , mpMeshStore(&TheSimulation::Get().GetLivingWorldManager().GetMeshMan().GetMeshStore())
    , mBreadCrumbs(kMaxBreadCrumbs)
    , mOverrideRespawnSet(false)
    , mOverrideRespawnPosition(pos)
    , mLastKnownOrientation(rw::math::vpu::GetMatrix44Affine_Identity())
    , mLastKnownActorPosition(pos.wAxis)
    , mAttribs(BREADCRUMBS_COLLECTION_DEFAULT, 0)
#line 153
{

    DropBreadCrumb(pos);
}

/// Debug: draws the bread crumbs (spheres and axes).
#line 180
static cVarBoolRef kbDrawBreadCrumbs("BreadCrumbs", "kbDrawBreadCrumbs", "Draw Bread Crumbs", false, NULL);
static cVarBoolRef kbDrawCollisionTest("BreadCrumbs", "kbDrawCollisionTest", "Draw Collision Test", false, NULL);
/// Whether a respawn position must lie on a nav mesh cell scored below MaxNavMeshScoreForBreadCrumb.

static cVarBoolRef kbEnableNavMeshConstraints("BreadCrumbs", "kbEnableNavMeshConstraints", "Enable NavMesh Constraints", true, NULL);

/**
  \brief Remembers the skater's hips position and drops a bread crumb at the skater's respawn
         transform once the board is far enough from the last one and every test passes.
*/
// 0x82A47C90
void BreadCrumbManager::Implementation::Update()
#line 187
{
    const Physics::PhysOut *pActorPhysOut = mActor->GetPhysOut();

    // The hips are where a wipeout leaves the skater: GetSuggestedRespawnPosition tries that spot first.



    mLastKnownActorPosition = pActorPhysOut->GetSkeleton()->GetSkeletonHipsPos();

    bool dropBreadCrumb = true;
    if (!mBreadCrumbs.empty())
    {
        // No new bread crumb until the board is MinDistBeforeNewBreadCrumb away from the last one.



        const rw::math::vpu::VecFloat minDist(mAttribs.MinDistBeforeNewBreadCrumb());
        const rw::math::vpu::Vector3 deckPosition = pActorPhysOut->GetSkateboardReckoning()->GetDeckPosition();
#line 204
        if (rw::math::vpu::MagnitudeSquared(mBreadCrumbs.back().transform.wAxis - deckPosition) < minDist * minDist)
        {
            dropBreadCrumb = false;
        }
    }

    if (dropBreadCrumb)
    {
        if (_TestForPhysicsConstraints(pActorPhysOut))
        {
            const rw::math::vpu::Matrix44Affine transform = mActor->CalcRespawnTransform();

            if (_TestForCollisionConstraints(transform))
            {
                if (_TestForNavMeshConstraints(transform))
                {
                    DropBreadCrumb(transform);
                }
            }
        }
    }


    if (kbDrawBreadCrumbs)
    {
        // Newest first: an orange/gray sphere and the axes at each bread crumb.
        Debug::DebugOverlayScope scope(this, Debug::DebugOverlayScope::ET_Always);

        Debug::DebugOverlay &debugOverlay = TheDebugOverlay::Get();


        tBreadCrumbs::const_reverse_iterator it = mBreadCrumbs.rbegin();
        const tBreadCrumbs::const_reverse_iterator itEnd = mBreadCrumbs.rend();
        for (; it != itEnd; ++it)
        {
            debugOverlay.DrawSphere((*it).transform, 0.1f, xcore::tRGBA::kOrange, xcore::tRGBA::kGray, 1);
            debugOverlay.DrawAxes((*it).transform, 0.3f, 1);
        }

    }

}

/**
  \brief Whether the skater may drop a bread crumb here: riding on the ground for more than
         MinTicksInStateBeforeBreadCrumb ticks without a teleport, not hanging from a grind and not on
         an unrideable surface. Also remembers the respawn transform as the last known orientation and
         draws its axes 3 m up.
  \param pActorPhysOut  The skater's physics output.
  \return               True when a bread crumb may be dropped.
*/
// 0x82A44C00
bool BreadCrumbManager::Implementation::_TestForPhysicsConstraints(const Sk8::Physics::PhysOut *pActorPhysOut)
#line 248
{


    bool result = false;
    const Physics::PhysOut_State *pState = pActorPhysOut->GetState();


    if (!pState->GetPhysicsRequestedTeleport())
    {
        if (pState->GetPhysicsState() == Physics::PHYSICS_STATE_PHYSICS_GROUND)
        {
            // The orientation a wipeout respawn at mLastKnownActorPosition uses.



            mLastKnownOrientation = mActor->CalcRespawnTransform();

            // Shown 3 m above the skater.


            rw::math::vpu::Matrix44Affine axesToDraw = mLastKnownOrientation;
            axesToDraw.SetW(axesToDraw.GetW() + rw::math::vpu::Vector3(0.0f, 3.0f, 0.0f));
            TheDebugOverlay::Get().DrawAxes(axesToDraw, 0.05f, 1);




            if (pState->GetStateUpdateCount() > mAttribs.MinTicksInStateBeforeBreadCrumb())
            {

                if (!pActorPhysOut->GetGrinds()->GetHangPrimitiveExists())
                {


                    if (pActorPhysOut->GetCollision()->GetPhysicsSurfaceType() != pegasus::ePhysicsSurfaceType_Unrideable)
                    {
#line 292
                        result = true;
                    }
                }
            }
        }
    }

#line 307
    return result;
}

/**
  \brief Whether no vehicle or pedestrian of the living world is too close to a respawn position
         (network games skip the test).
  \param constants  The living world manager and the minimum distances.
  \param inmat      The respawn transform.
  \return           True when the position is clear.
*/
// 0x82A44DB8
bool BreadCrumbManager::Implementation::_TestForLWRespawnContraints(const BreadCrumbManager::Implementation::LWRespawConstraintsContants &constants, const rw::math::vpu::Matrix44Affine &inmat) const
#line 311
{
    bool result = false;

    if (!TheSimulation::Get().IsNetworkGame())
    {
        const rw::math::vpu::Vector3 position = inmat.wAxis;


        if (!constants.LWMan.DoesAnyVehicleIntersectSphere(position, constants.MinDistToVehicleForRespawn)

            && !constants.LWMan.DoesAnyPedestrianIntersectSphere(position,
                   constants.MinDistToPedestriansForRespawn))
        {
            result = true;
        }
    }
    else
    {
        result = true;
    }


    return result;
}

/**
  \brief Whether a respawn position is safe: a line test finds ground at most
         MaxDistToGroundForRespawn below it, not too steep and not unrideable, a capsule above it
         touches no collision volume, and (network games) it lies inside the invisible boundary.
         Each failure is printed on the BreadCrumbs channel.
  \param inmat  The respawn transform.
  \return       True when the position is safe.
*/
// 0x82A44ED0
bool BreadCrumbManager::Implementation::_TestForCollisionConstraints(const rw::math::vpu::Matrix44Affine &inmat) const
#line 341
{
#line 346
    const rw::math::vpu::Vector3 Pos = inmat.wAxis;
    const rw::math::vpu::Vector3 endPos = Pos + rw::math::vpu::Vector3(0.0f, -10.0f, 0.0f);

    // Down to the ground, at most 10 m.
    Physics::PhysicsUtility::CollTestResult collTestResult;
    Physics::PhysicsUtility::LineWorldCollisionTest(Pos, endPos, mActor->GetPhysicsIsland(), &collTestResult);

#line 352
    if (!collTestResult.mHit)
    {

        XCORE_PRINT("BreadCrumbs", "RESPAWN: Position(%0.3f, %0.3f, %0.3f) line test failed try higher up\n", Pos.GetX().GetFloat(), Pos.GetY().GetFloat(), Pos.GetZ().GetFloat());
        return false;
    }



    if (collTestResult.mNormal.GetY() < mAttribs.MinAllowedYAxisYSlope())
    {
        XCORE_PRINT("BreadCrumbs", "RESPAWN: Position(%0.3f, %0.3f, %0.3f) line test normal too steep (%0.4f) (Min = %0.3f)\n", Pos.GetX().GetFloat(), Pos.GetY().GetFloat(), Pos.GetZ().GetFloat(), collTestResult.mNormal.GetY().GetFloat(), mAttribs.MinAllowedYAxisYSlope());
        return false;
    }

#line 372
    const rw::math::vpu::VecFloat distToGround = Pos.GetY() - collTestResult.mPosition.GetY();

    if (distToGround > rw::math::vpu::VecFloat(mAttribs.MaxDistToGroundForRespawn()))
    {
        XCORE_PRINT("BreadCrumbs", "RESPAWN: too high (%0.3f) (Max Allowed = %0.3f)\n", distToGround.GetFloat(), mAttribs.MaxDistToGroundForRespawn());
        return false;
    }




    if (pegasus::cSurfaceID::GetPhysicsSurface((unsigned short)collTestResult.mSurfaceID) == pegasus::ePhysicsSurfaceType_Unrideable)
    {



        return false;
    }

    // The skater's volume: a capsule from one radius above the ground, CapsuleHeightForCollisionTest long.
#line 396
    const float capsuleRadius = mAttribs.CapsuleRadiusForCollisionTest();


    const rw::math::vpu::Vector3 FatLineStartPos = Pos + rw::math::vpu::Vector3(0.0f, capsuleRadius, 0.0f);
    const rw::math::vpu::Vector3 FatLineEndPos = FatLineStartPos + rw::math::vpu::Vector3(0.0f, mAttribs.CapsuleHeightForCollisionTest(), 0.0f);

#line 406
    if (kbDrawCollisionTest)
    {
        Debug::DebugOverlayScope scope(this, Debug::DebugOverlayScope::ET_Always);
        Debug::DebugOverlay &debugOverlay = TheDebugOverlay::Get();

        debugOverlay.DrawCapsule(FatLineStartPos, FatLineEndPos, capsuleRadius, xcore::tRGBA::kOrange, xcore::tRGBA::kGray, 1);
    }

    rw::collision::VolumeLineSegIntersectResult volLineResult;

    const unsigned int numVolumes = mPhysicsWorld.LineCollisionTestComprehensive(FatLineStartPos, FatLineEndPos, &volLineResult, 1, capsuleRadius);
    if (numVolumes != 0)
    {
        XCORE_PRINT("BreadCrumbs", "RESPAWN: vol test found a volume\n");
        return false;
    }



    if (TheSimulation::Get().IsNetworkGame())
    {
        if (!TheSimulation::Get().GetChallengeSys().GetInvisibleBoundaryManager().IsPositionOk(Pos))
        {
            XCORE_PRINT("BreadCrumbs", "RESPAWN: invisible boundary test failed\n");
            return false;
        }
    }


    XCORE_PRINT("BreadCrumbs", "RESPAWN: succesful (%0.3f, %0.3f, %0.3f)\n", Pos.GetX().GetFloat(), Pos.GetY().GetFloat(), Pos.GetZ().GetFloat());

    return true;
}

/**
  \brief Whether a respawn position is on a nav mesh cell scored below MaxNavMeshScoreForBreadCrumb
         (always true with kbEnableNavMeshConstraints off or off the nav mesh).
  \param inmat  The respawn transform.
  \return       False when the position's cell scores too high.
*/
// 0x82A45480
bool BreadCrumbManager::Implementation::_TestForNavMeshConstraints(const rw::math::vpu::Matrix44Affine &inmat) const
#line 441
{
    if (kbEnableNavMeshConstraints)
    {
        // The mesh store cached by the constructor must still be the living world's.
#line 449
        XCORE_ASSERT_MSG(mpMeshStore == &TheSimulation::Get().GetLivingWorldManager().GetMeshMan().GetMeshStore(), "BreadCrumb Manager Assert! The Cached Mesh Store has changed! Talk to Jon Lawlor");

        const Pathogen::tMeshCell meshcell = mpMeshStore->GetMeshCell(inmat.wAxis);
        if (meshcell.IsValid())
        {
#line 453
            const float cellScore = Pathogen::MeshStore::GetCellScore(meshcell, 0.0f);
            if (cellScore >= mAttribs.MaxNavMeshScoreForBreadCrumb())
            {
#line 462
                return false;
            }
        }
    }

#line 476
    return true;

}

/**
  \brief The respawn position to use next: the position set by SetRespawnPosition (once), else
         GetSuggestedRespawnPosition.
*/
// 0x82A4AEA8
BreadCrumbManager::tBreadCrumb BreadCrumbManager::Implementation::GetSuggestedBreadCrumb()
#line 514
{

    if (mOverrideRespawnSet)
    {
        mOverrideRespawnSet = false;
        return mOverrideRespawnPosition;
    }

    return GetSuggestedRespawnPosition();
}

/// Whether a respawn tries the wipeout spot (GetSuggestedRespawnPosition) before the bread crumbs.

static cVarBoolRef kEnableWipeoutSpotBreadCrumb("BreadCrumbs", "kEnableWipeoutSpotBreadCrumb", "Enable Wipeout Spot Bread Crumb", true, NULL);

/**
  \brief The respawn position after a bail: the wipeout spot when kEnableWipeoutSpotBreadCrumb is on
         and it passes the collision, nav mesh and living world tests; else the newest bread crumb
         clear of the living world; else the newest bread crumb, or the spawn position when there is
         none.
*/
// 0x82A47FA0
BreadCrumbManager::tBreadCrumb BreadCrumbManager::Implementation::GetSuggestedRespawnPosition() const
#line 531
{



    if (kEnableWipeoutSpotBreadCrumb)
    {
        // The wipeout spot (the original adds a zero offset to it).
        rw::math::vpu::Matrix44Affine outmat = mLastKnownOrientation;
        outmat.wAxis = mLastKnownActorPosition + rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);

        if (_TestForCollisionConstraints(outmat)

            && _TestForNavMeshConstraints(outmat))
        {

            LWRespawConstraintsContants LWrespawnconstants(mLWMan);
            LWrespawnconstants.MinDistToPedestriansForRespawn = mAttribs.MinDistToPedestriansForRespawn();
            LWrespawnconstants.MinDistToVehicleForRespawn = mAttribs.MinDistToVehicleForRespawn();
            if (_TestForLWRespawnContraints(LWrespawnconstants, outmat))
            {
#line 561
                const FootForward footForward = mActor->GetFootForwardWithFakie();




                return tBreadCrumb(outmat, footForward);
            }
        }
    }

    // The newest bread crumb no vehicle or pedestrian is near.
#line 584
    LWRespawConstraintsContants LWrespawnconstants(mLWMan);
    LWrespawnconstants.MinDistToPedestriansForRespawn = mAttribs.MinDistToPedestriansForRespawn();
    LWrespawnconstants.MinDistToVehicleForRespawn = mAttribs.MinDistToVehicleForRespawn();
#line 585
    tBreadCrumbs::const_reverse_iterator it = mBreadCrumbs.rbegin(), itEnd = mBreadCrumbs.rend();
    for (; it != itEnd; ++it)
    {
        const tBreadCrumb &breadCrumb = *it;

        if (_TestForLWRespawnContraints(LWrespawnconstants, breadCrumb.transform))
        {


            return breadCrumb;
        }
    }

    // None is clear: the newest one anyway, or the spawn position.
    if (mBreadCrumbs.empty())
    {



        return tBreadCrumb(mSpawnPosition, mActor->GetFootForwardWithFakie());
    }




    return *mBreadCrumbs.rbegin();

}

// 0x82A45608
bool BreadCrumbManager::Implementation::IsPostionOk(const rw::math::vpu::Matrix44Affine &mat) const
#line 615
{
    return _TestForCollisionConstraints(mat);
}

// 0x82A45610
void BreadCrumbManager::Implementation::ClearBreadCrumbs()
#line 620
{
    mBreadCrumbs.clear();
}

/**
  \brief Adds a bread crumb (the oldest one goes when the ring buffer is full).
  \param mat  The skater's transform; the stance is the actor's current one.
*/
// 0x82A45630
void BreadCrumbManager::Implementation::DropBreadCrumb(const rw::math::vpu::Matrix44Affine &mat)
#line 626
{
    const FootForward footForward = mActor->GetFootForwardWithFakie();



    mBreadCrumbs.push_back(tBreadCrumb(mat, footForward));
}

/**
  \brief Sets the position the next GetSuggestedBreadCrumb returns (stance FOOTFORWARD_RIGHT).
*/
// 0x82A41BE0
void BreadCrumbManager::Implementation::SetRespawnPosition(const rw::math::vpu::Matrix44Affine &mat)
#line 636
{
    mOverrideRespawnSet = true;
    mOverrideRespawnPosition = tBreadCrumb(mat);
}

/**
  \brief Adds the bread crumbs (index, transform, stance), the respawn override and the last known
         orientation and position to the sync log and its checksum.
*/
// 0x82A456E0
void BreadCrumbManager::Implementation::GetSyncLog(Sk8::SyncLog &log) const
#line 643
{
    log.AddToken(MakeTableToken(log, "BreadCrumbManager", TableSyncToken::PUSH));

    int i = 0;
#line 646
    const tBreadCrumbs::const_iterator itEnd = mBreadCrumbs.end();
    for (tBreadCrumbs::const_iterator it = mBreadCrumbs.begin(); it != itEnd; ++it, ++i)
    {
        DoCRC(log, i); log.AddToken(MakeValueToken(log, "Index", i));
        DoCRC(log, it->transform); log.AddToken(MakeValueToken(log, "Crumb", it->transform));
        DoCRC(log, (int)it->footforward); log.AddToken(MakeValueToken(log, "Stance", (int)it->footforward));
    }

    DoCRC(log, mOverrideRespawnSet); log.AddToken(MakeValueToken(log, "mOverrideRespawnSet", mOverrideRespawnSet));
    DoCRC(log, mOverrideRespawnPosition.transform); log.AddToken(MakeValueToken(log, "mOverrideRespawnPosition", mOverrideRespawnPosition.transform));
    DoCRC(log, mLastKnownOrientation); log.AddToken(MakeValueToken(log, "mLastKnownOrientation", mLastKnownOrientation));
    DoCRC(log, mLastKnownActorPosition); log.AddToken(MakeValueToken(log, "mLastKnownActorPosition", mLastKnownActorPosition));

    log.AddToken(MakeTableToken(log, NULL, TableSyncToken::POP));
}
