// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::ActorTracker: the prop that follows the local skater and counts the entities recognizing him.
#include "actortracker.h"
#include "debug/debugoverlay.h"
#include "entity/actor.h"
#include "entity/SkaterManager.h"
#include "livingworld/entity/pedestrian/anim/pedestriananimdata.h"
#include "sim/sim.h"

static cVarBoolRef kDebugDrawActorTracker("AI", "kDebugDrawActorTracker", "Debug Draw ActorTracker", false, NULL);

namespace Sk8 {

typedef SingletonHolder<Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Debug::DebugOverlay> > DebugOverlayHolder;

// 0x82BBEA20
ActorTracker::ActorTracker(unsigned __int64 entityKey)
    : Prop(entityKey, 0)
{
}

// 0x82BBABC0
ActorTracker::~ActorTracker()
{
}

/**
  \brief Constructs an ActorTracker in pBlock (the living world entity factory's callback).
  \param pBlock          The memory for the prop, or NULL.
  \param entityKey       The prop's entity key (the first key; the generator had named the second).
  \param modelKey        Not used.
  \param info            Not used.
  \return                The prop, or NULL without memory.
*/
// 0x82BBEB60
ILivingEntity *ActorTracker::Create(char *pBlock, unsigned __int64 entityKey, unsigned __int64 modelKey, const tPedestrianAnimConstructInfo *info)
{
    return new (pBlock) ActorTracker(entityKey);
}

/**
  \brief Moves the prop to the local skater.
  \param dT  Not used.
*/
// 0x82BB2650
void ActorTracker::PreStateGraphUpdate(const float dT)
{
    const Actor *pLocalSkater = TheSimulation::Get().GetSkaterManager().GetLocal();
    if (pLocalSkater != NULL)
    {
        SetPropPosition(pLocalSkater->GetPosition());
    }
}

/**
  \brief Moves the prop to the local skater.
*/
// 0x82BB2730
void ActorTracker::PostUpdateTransform()
{
    const Actor *pLocalSkater = TheSimulation::Get().GetSkaterManager().GetLocal();
    if (pLocalSkater != NULL)
    {
        SetPropPosition(pLocalSkater->GetPosition());
    }
}

/**
  \brief With kDebugDrawActorTracker, draws three circles above the prop and the number of
         recognizers.
*/
// 0x82BB2810
void ActorTracker::FullFPSDebugDraw()
{
    using rw::math::vpu::Vector3;

    if (kDebugDrawActorTracker)
    {
        Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
        const Vector3 headOffset(0.0f, 1.8f, 0.0f);

        debugOverlay.DrawCircle(GetPosition() + headOffset, 0.5f, 5, xcore::tRGBA::kBlack, xcore::tRGBA::kTransparent, 1);
        debugOverlay.DrawCircle(GetPosition() + headOffset, 0.4f, 5, xcore::tRGBA::kYellow, xcore::tRGBA::kTransparent, 1);
        debugOverlay.DrawCircle(GetPosition() + headOffset, 0.3f, 5, xcore::tRGBA::kBlack, xcore::tRGBA::kTransparent, 1);
        const unsigned int numRecognizers = mNumRecognizers;
        debugOverlay.DrawText3D(GetPosition() + headOffset + Vector3(0.0f, 0.1f, 0.0f), 100.0f, xcore::tRGBA::kYellow, ">%d<", numRecognizers);
    }
}

/**
  \brief Adds an entity to the recognizers, unless it is one already.
  \param entity  The entity recognizing the local skater.
*/
// 0x82BDE270
void ActorTracker::RegisterRecognizer(ILivingEntity &entity)
{
    if (eastl::find(mRecognizerList.begin(), mRecognizerList.end(), entity.GetID()) == mRecognizerList.end())
    {
        mRecognizerList.push_back(entity.GetID());
        ++mNumRecognizers;
    }
}

/**
  \brief Removes an entity from the recognizers, if it is one.
  \param entity  The entity no longer recognizing the local skater.
*/
// 0x82BD5F88
void ActorTracker::UnRegisterRecognizer(ILivingEntity &entity)
{
    const recognizerlist_t::iterator it = eastl::find(mRecognizerList.begin(), mRecognizerList.end(), entity.GetID());
    if (it != mRecognizerList.end())
    {
        mRecognizerList.erase(it);
#line 127
        XCORE_ASSERT(mNumRecognizers>0);
        --mNumRecognizers;
    }
}

} // namespace Sk8
