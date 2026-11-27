// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The tracer manager: feeds an entity's path tracer and sets up its jump trajectory tracers from the debug
/// attributes.

#include "tracermanager.h"

#include "entity/iskateboard.h"
#include "generated/attribsys/classes/debugmanager.h"
#include "generated/attribsys/classes/physics.h"
#include "physics/skateboard/physicsskateboardbody.h"
#include "render/renderman.h"
#include "render/scenegraph.h"

/// Attribute collection "jumptrajectories" of debugmanager (Attrib::StringToKey("jumptrajectories")): one array
/// entry per jump trajectory tracer.
#define TRACER_COLLECTION_JUMPTRAJECTORIES 0x15137ACAE2BF47AFull
/// Attribute collection "path" of debugmanager (Attrib::StringToKey("path")): the path tracer settings.
#define TRACER_COLLECTION_PATH 0x604B6882E6182AD2ull
/// Attribute collection "default" (Attrib::StringToKey("default")).
#define TRACER_COLLECTION_DEFAULT 0xD7EDBD362D7D2152ull

namespace Sk8 {
namespace Debug {

/**
  \brief Starts the path at the entity's position, adds the path tracer and one jump trajectory tracer per
         "jumptrajectories" entry to the scene graph.
  \param pEntity  The traced entity (also the UCOM object the interface registers with).
*/
// 0x82A35EB0
TracerManager::TracerManager(Sk8::Entity *pEntity)
    : ITracerManager(pEntity), mPathTracer(1024)
{
    mpEntity = pEntity;
    mPathTracer.TryAddingPathPoint(pEntity->GetPosition(), rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f));
    Render::RenderMan::Get()->TemporaryGetSceneGraph().Add(&mPathTracer);

    Attrib::Gen::debugmanager jumpTrajectoryTracersAttributes(TRACER_COLLECTION_JUMPTRAJECTORIES, 0);
    mNumJumpTrajectoryTracers = jumpTrajectoryTracersAttributes.Num_jumptrajectoriesenabled();
    mJumpTrajectoryTracers.resize(mNumJumpTrajectoryTracers);
    for (unsigned int i = 0; i < mNumJumpTrajectoryTracers; ++i)
    {
        Render::RenderMan::Get()->TemporaryGetSceneGraph().Add(&mJumpTrajectoryTracers[i]);
    }
}

/**
  \brief Takes the path tracer and the jump trajectory tracers out of the scene graph.
*/
// 0x82A2BFC0
TracerManager::~TracerManager()
{
    Render::RenderMan::Get()->TemporaryGetSceneGraph().Remove(&mPathTracer);
    for (unsigned int i = 0; i < mNumJumpTrajectoryTracers; ++i)
    {
        Render::RenderMan::Get()->TemporaryGetSceneGraph().Remove(&mJumpTrajectoryTracers[i]);
    }
}

/**
  \brief Starts every jump trajectory at the entity's position, moving along the skateboard's horizontal
         velocity.
*/
// 0x82A1F690
void TracerManager::OnJump()
{
    ISkateboard *skateboard;
    if (mpEntity->QueryInterface(&skateboard))
    {
        const rw::math::vpu::Vector3 jumpPos = mpEntity->GetPosition();
        rw::math::vpu::Vector3 jumpFlatDir = skateboard->GetSkateboardBody()->GetVelocity();
        jumpFlatDir.SetY(0.0f);

        for (unsigned int i = 0; i < mNumJumpTrajectoryTracers; ++i)
        {
            mJumpTrajectoryTracers[i].SetJumpPosition(jumpPos);
            mJumpTrajectoryTracers[i].SetFlatDirection(jumpFlatDir);
            mJumpTrajectoryTracers[i].SetValid(true);
        }
    }
}

/**
  \brief Records the skateboard's position and velocity in the path, then reloads the path and jump trajectory
         settings from the debug attributes. Tracer i of n is coloured with red i / n (trajectory yellow to green,
         landing area white to cyan) and its landing area is lowered by i * 0.005 so the circles do not overlap.
*/
// 0x82A25E38
void TracerManager::Update()
{
    Attrib::Gen::debugmanager jumpTrajectoryTracersAttributes(TRACER_COLLECTION_JUMPTRAJECTORIES, 0);
    Attrib::Gen::debugmanager pathAttributes(TRACER_COLLECTION_PATH, 0);
    Attrib::Gen::physics physicsAttributes(TRACER_COLLECTION_DEFAULT, 0);

    ISkateboard *skateboard;
    if (mpEntity->QueryInterface(&skateboard))
    {
        mPathTracer.TryAddingPathPoint(mpEntity->GetPosition(), skateboard->GetSkateboardBody()->GetVelocity());
    }

    mPathTracer.SetMinShotDistance(pathAttributes.pathminshotdistance());
    mPathTracer.SetLength(pathAttributes.pathlength());
    mPathTracer.SetLineWidth(pathAttributes.pathlinewidth());
    mPathTracer.SetColorClampVel(pathAttributes.pathcolorclampingvelocity());
    mPathTracer.Show(pathAttributes.pathenabled());

    for (unsigned int i = 0; i < mNumJumpTrajectoryTracers; ++i)
    {
        JumpTrajectoryTracer &tracer = mJumpTrajectoryTracers[i];
        tracer.SetGravity(physicsAttributes.WorldGravity());
        tracer.SetTrajectoryHeight(jumpTrajectoryTracersAttributes.trajectoryheights(i));
        tracer.SetTrajectoryLineWidth(jumpTrajectoryTracersAttributes.trajectorylinewidth());
        tracer.SetTrajectoryResolution(jumpTrajectoryTracersAttributes.trajectoryresolution());
        tracer.SetTrajectoryColor(xcore::tRGBA((float)i / (float)mNumJumpTrajectoryTracers, 1.0f, 0.0f, 1.0f));
        tracer.SetLandingAreaRadius(jumpTrajectoryTracersAttributes.landingarearadii(i));
        tracer.SetLandingAreaResolution(jumpTrajectoryTracersAttributes.landingarearesolution());
        tracer.SetLandingAreaColor(xcore::tRGBA((float)i / (float)mNumJumpTrajectoryTracers, 1.0f, 1.0f, 0.1f));
        tracer.SetLandingAreaPositionOffset((float)i * 0.005f);
        tracer.Show(jumpTrajectoryTracersAttributes.jumptrajectoriesenabled(i));
    }
}

} // namespace Debug
} // namespace Sk8
