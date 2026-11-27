// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::LivingWorld::GatheringArea: the waypoint group where pedestrians of one gather category converse in a ring.

#include "gatheringarea.h"
#include "debug/debugoverlay.h"
#include "interfaces/ipedestrian.h"
#include "livingworld/entity/pedestrian/anim/pedestriananimdata.h"
#include "livingworld/entity/pedestrian/Pedestrian.h"
#include "scaffold/core/confman/consolevar.h"

namespace Sk8 {
namespace LivingWorld {

static cVarBoolRef kDebugDrawGatheringArea("AI_Prop", "kDebugDrawGatheringArea", "Debug Draw Gathering Area", false, NULL);

typedef SingletonHolder<Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Debug::DebugOverlay> > DebugOverlayHolder;

// 0x82B8FAF8
GatheringArea::GatheringArea(unsigned __int64 entityKey)
    : Sk8::WaypointGroup(entityKey),
      mMinRingRadius(3.0f),
      mRingRadiusMultiplier(2.0f),
      mGatherCategory(0)
{
}

// 0x82B8FC08
GatheringArea::~GatheringArea()
{
}

/**
  \brief Constructs a GatheringArea in pBlock (the living world entity factory's callback).
  \param pBlock     The memory for the prop, or NULL.
  \param entityKey  The prop's entity key (the first key; the generator had named the second).
  \param modelKey   Not used.
  \param info       Not used.
  \return           The prop, or NULL without memory.
*/
// 0x82B8FC58
Sk8::ILivingEntity *GatheringArea::Create(char *pBlock, unsigned __int64 entityKey, unsigned __int64 modelKey, const Sk8::tPedestrianAnimConstructInfo *info)
{
    return new (pBlock) GatheringArea(entityKey);
}

/**
  \brief The radius of the gatherers' ring: mRingRadiusMultiplier per gatherer, at least mMinRingRadius.
  \return The radius.
*/
// 0x82B7CCC0
float GatheringArea::GetRadius() const
{
    // The binary reads the count through the inline GetNumGatherers without a virtual call (the qualified
    // call; an unqualified one would go through GatheringArea's vtable).
    return rw::math::fpu::Max(mRingRadiusMultiplier * GatheringArea::GetNumGatherers(), mMinRingRadius);
}

/**
  \brief Whether an entity leads the conversation of the area.
  \param pEntity  The gatherer (not used).
  \return         Always true.
*/
// 0x82B7CD40
bool GatheringArea::IsLeadConverser(Sk8::ILivingEntity *pEntity)
{
    return true;
}

/**
  \brief Whether an entity may join the area: any entity while it is empty, else a pedestrian of the
         area's gather category.
  \param pEntity  The entity that wants to join.
  \return         Whether it may join.
*/
// 0x82BB2CA0
bool GatheringArea::IsCompatibleEntityType(Sk8::ILivingEntity *pEntity) const
{
    if (GetBehaviourSinkCount() == 0)
    {
        return true;
    }

    Pedestrian *pPedestrian = static_cast<Pedestrian *>(UCOM::QueryInterface<IPedestrian>(pEntity));
    if (pPedestrian != NULL)
    {
        return mGatherCategory == pPedestrian->GetPedCategory();
    }
    return false;
}

/**
  \brief Draws the prop, a yellow post above it and the gatherers' ring.
*/
// 0x82BB2D70
void GatheringArea::FullFPSDebugDraw()
{
    Prop::FullFPSDebugDraw();

    Debug::DebugOverlay &overlay = DebugOverlayHolder::Get();
    overlay.DrawLine3D(GetPosition(), GetPosition() + rw::math::vpu::Vector3(0.0f, 3.0f, 0.0f), 1, xcore::tRGBA::kYellow, 1);
    overlay.DrawCircle(GetPosition() + rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f), GetRadius(), 12, xcore::tRGBA::kYellow, xcore::tRGBA::kGray, 1);
}

} // namespace LivingWorld
} // namespace Sk8
