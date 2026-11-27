// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The living world's transfer conditions: tests between an entity and the behaviour source offering it a
/// transferable behaviour (distance, facing, waypoints, gathering areas, crosswalks ...), registered with the
/// TransferCondition factory.

#include "debug/debugoverlay.h"
#include "EASTL/string.h"
#include "interfaces/ibehavioursource.h"
#include "interfaces/ipedestrian.h"
#include "livingworld/datatypes.h"
#include "livingworld/entity/pedestrian/Pedestrian.h"
#include "livingworld/livingworldmanager.h"
#include "livingworld/rain/intersection.h"
#include "livingworld/rain/irainitem.h"
#include "livingworld/rainman.h"
#include "livingworld/util/geotests.h"
#include "livingworld_ai/prop/actortracker.h"
#include "livingworld_ai/prop/gatheringarea.h"
#include "livingworld_ai/waypoint/waypoint.h"
#include "livingworld_ai/waypoint/waypointgroup.h"
#include "physics/physicsisland.h"
#include "scaffold/core/math/math.h"
#include "physics/physicsworld.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/util/singletonholder.h"
#include "scaffold/util/UCOM.h"
#include "sim/sim.h"
#include "state/statecontext.h"
#include "state/statefactory.h"
#include "state/transferable/transfercondition.h"

#include <string.h>

namespace
{
    typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > DebugOverlayHolder;
}

static cVarBoolRef kDebugSourceSinkFacing("AI_Plugin", "kDebugSourceSinkFacing", "Debug Source Sink Facing", false, NULL);
static cVarBoolRef kShowIsOnRoadTransferTests("AI_Plugin", "kShowIsOnRoadTransferTests", "Show IsOnRoad TransferTests", false, NULL);

namespace Sk8 {
namespace BehaviourGraph {
namespace Conditions {

using rw::math::vpu::Vector3;
using rw::math::vpu::VecFloat;

// The classes live only in this file (the binary's symbols put them in Sk8::BehaviourGraph, where an
// unqualified BehaviourGraph:: names this namespace, so the global one is written ::BehaviourGraph::).
// Their members were defined in the class bodies (the linker map flags them inline). Each condition reads
// its parameters from the IAttributeMap in the constructor; ActivationFunc tests it for an entity, mostly
// against the behaviour source (the prop offering the behaviour) the state graph context holds.

/// Transfer condition "EntityEquals": the entity's key is the census key of the "censustargetkey" attribute.
class EntityEquals : public ::BehaviourGraph::TransferCondition, public Sk8::LivingWorld::MemBase
{
    unsigned __int64 mKeyToMatch;

public:
    // 0x82B8D3D8
    EntityEquals(::BehaviourGraph::TransferExpression *parent, IAttributeMap &attr)
        : ::BehaviourGraph::TransferCondition(parent, attr)
    {
        mKeyToMatch = Attrib::StringToKey(attr.GetString("censustargetkey"));
    }

    /**
      \brief Tests whether the entity is of the census entity type the condition names.
      \param context  The state graph context (unused).
      \param pEntity  The entity tested.
      \return         Whether its entity key is mKeyToMatch.
    */
    // 0x82B8D4A0
    virtual bool ActivationFunc(const StateGraph::Context &context, Sk8::ILivingEntity *pEntity) const
    {
        bool matches = pEntity->GetEntityKey() == mKeyToMatch;
        if (matches)
            return matches;
        return false;
    }
};

/// Transfer condition "EntityCount": compares the number of behaviour sinks registered with the behaviour
/// source with the "count" attribute.
class EntityCount : public ::BehaviourGraph::TransferCondition, public Sk8::LivingWorld::MemBase
{
public:
    /// Comparison from the "op" attribute: "lt", "gt", anything else is equals.
    enum eLogical
    {
        eLogical_LessThan = 0,
        eLogical_GreaterThan = 1,
        eLogical_Equals = 2,
    };

private:
    unsigned int mTargetCount;
    eastl::basic_string<char,eastl::allocator> mLogicString;
    EntityCount::eLogical mLogical;

public:
    // 0x82BBCA88
    EntityCount(::BehaviourGraph::TransferExpression *parent, IAttributeMap &attr)
        : ::BehaviourGraph::TransferCondition(parent, attr)
    {
        // A negative count is taken as 0.
        float count = attr.GetFloat("count");
        if (count < 0.0f)
            mTargetCount = 0;
        else
            mTargetCount = (unsigned int)count;

        mLogicString = attr.GetString("op");
        if (strcmp(mLogicString.c_str(), "lt") == 0)
            mLogical = eLogical_LessThan;
        else if (strcmp(mLogicString.c_str(), "gt") == 0)
            mLogical = eLogical_GreaterThan;
        else
            mLogical = eLogical_Equals;
    }

    /**
      \brief Compares the behaviour source's sink count with the target count.
      \param context  The state graph context, holding the behaviour source.
      \param pEntity  The entity tested (unused).
      \return         Whether "sink count <op> mTargetCount" holds.
    */
    // 0x82BBCC88
    virtual bool ActivationFunc(const StateGraph::Context &context, Sk8::ILivingEntity *pEntity) const
    {
        unsigned int sinkCount = context.GetBehaviourSource()->GetBehaviourSinkCount();

        switch (mLogical)
        {
        case eLogical_LessThan:
            return sinkCount < mTargetCount;
        case eLogical_GreaterThan:
            return sinkCount > mTargetCount;
        case eLogical_Equals:
            return sinkCount == mTargetCount;
        default:
            return sinkCount == mTargetCount;
        }
    }
};

/// Transfer condition "Distance": compares the distance from the entity to the behaviour source with the
/// "value" attribute.
class Distance : public ::BehaviourGraph::TransferCondition, public Sk8::LivingWorld::MemBase
{
public:
    /// Comparison from the "op" attribute: "lt", "gt", anything else is equals.
    enum eLogical
    {
        eLogical_LessThan = 0,
        eLogical_GreaterThan = 1,
        eLogical_Equals = 2,
    };

private:
    float mDistance;
    eastl::basic_string<char,eastl::allocator> mLogicString;
    Distance::eLogical mLogical;

public:
    // 0x82BBCEC0
    Distance(::BehaviourGraph::TransferExpression *parent, IAttributeMap &attr)
        : ::BehaviourGraph::TransferCondition(parent, attr)
    {
        mDistance = attr.GetFloat("value");

        mLogicString = attr.GetString("op");
        if (strcmp(mLogicString.c_str(), "lt") == 0)
            mLogical = eLogical_LessThan;
        else if (strcmp(mLogicString.c_str(), "gt") == 0)
            mLogical = eLogical_GreaterThan;
        else
            mLogical = eLogical_Equals;
    }

    /**
      \brief Compares the distance between the entity and the behaviour source with mDistance.
      \param context  The state graph context, holding the behaviour source.
      \param pEntity  The entity tested.
      \return         Whether "distance <op> mDistance" holds.
    */
    // 0x82BBD098
    virtual bool ActivationFunc(const StateGraph::Context &context, Sk8::ILivingEntity *pEntity) const
    {
        Sk8::LivingWorld::IBehaviourSource *pSource = context.GetBehaviourSource();
        float distance = Magnitude(pSource->GetPosition() - pEntity->GetPosition());

        switch (mLogical)
        {
        case eLogical_LessThan:
            return distance < mDistance;
        case eLogical_GreaterThan:
            return distance > mDistance;
        case eLogical_Equals:
        default:
            return distance == mDistance;
        }
    }
};

/// Transfer condition "SourceSinkFacing": the entity and the entity containing the behaviour source are in
/// each other's view cone ("angle" attribute, 33 degrees by default).
class SourceSinkFacing : public ::BehaviourGraph::TransferCondition, public Sk8::LivingWorld::MemBase
{
    float angle;

public:
    // 0x82B8D5B8
    SourceSinkFacing(::BehaviourGraph::TransferExpression *parent, IAttributeMap &attr)
        : ::BehaviourGraph::TransferCondition(parent, attr)
    {
        if (attr.HasAttribute("angle"))
            angle = attr.GetFloat("angle");
        else
            angle = 33.0f;
    }

    /**
      \brief Tests whether the entity and the behaviour source's containing entity face each other: each one's
             position lies in a cone of half-angle `angle` and length 15 along the other's z axis.
      \param context  The state graph context, holding the behaviour source.
      \param pEntity  The entity tested.
      \return         Whether both are in the other's cone.
    */
    // 0x82B8D6A0
    virtual bool ActivationFunc(const StateGraph::Context &context, Sk8::ILivingEntity *pEntity) const
    {
        VecFloat distance(15.0f);   // length of the view cones
        Sk8::ILivingEntity *pSourceEntity = context.GetBehaviourSource()->GetContainingEntity();

        bool entityInSourceCone = Sk8::geotest::PointInCone(pEntity->GetPosition(), pSourceEntity->GetPosition(),
                                                            pSourceEntity->GetTransform().zAxis, VecFloat(angle), distance);
        bool sourceInEntityCone = Sk8::geotest::PointInCone(pSourceEntity->GetPosition(), pEntity->GetPosition(),
                                                            pEntity->GetTransform().zAxis, VecFloat(angle), distance);

        if (kDebugSourceSinkFacing)
        {
            Sk8::geotest::DebugDraw_PointInCone(pEntity->GetPosition(), pSourceEntity->GetPosition(),
                                                pSourceEntity->GetTransform().zAxis, VecFloat(angle), distance);
            Sk8::geotest::DebugDraw_PointInCone(pSourceEntity->GetPosition(), pEntity->GetPosition(),
                                                pEntity->GetTransform().zAxis, VecFloat(angle), distance);
        }

        return entityInSourceCone && sourceInEntityCone;
    }
};

/// Transfer condition "AreSameEntityClass": the entity has the entity key of the entity containing the
/// behaviour source.
class AreSameEntityClass : public ::BehaviourGraph::TransferCondition, public Sk8::LivingWorld::MemBase
{
public:
    // 0x82B8DA38
    AreSameEntityClass(::BehaviourGraph::TransferExpression *parent, IAttributeMap &attr)
        : ::BehaviourGraph::TransferCondition(parent, attr)
    {
    }

    /**
      \brief Tests whether the entity and the behaviour source's containing entity are the same kind of entity.
      \param context  The state graph context, holding the behaviour source.
      \param pEntity  The entity tested.
      \return         Whether their entity keys are equal.
    */
    // 0x82B8DAC0
    virtual bool ActivationFunc(const StateGraph::Context &context, Sk8::ILivingEntity *pEntity) const
    {
        Sk8::ILivingEntity *pSourceEntity = context.GetBehaviourSource()->GetContainingEntity();
        bool sameType = pEntity->GetEntityKey() == pSourceEntity->GetEntityKey();
        if (sameType)
            return sameType;
        return false;
    }
};

/// Transfer condition "ConversationEntityMapTrue": a pedestrian and the entity containing the behaviour
/// source make a pair that may hold a conversation (same entity type, or one of the pairs of census types
/// in the map below).
class ConversationEntityMapTrue : public ::BehaviourGraph::TransferCondition, public Sk8::LivingWorld::MemBase
{
public:
    // 0x82B8DBA0
    ConversationEntityMapTrue(::BehaviourGraph::TransferExpression *parent, IAttributeMap &attr)
        : ::BehaviourGraph::TransferCondition(parent, attr)
    {
    }

    /**
      \brief Tests whether the pedestrian and the behaviour source's containing entity may talk to each other.
      \param context  The state graph context, holding the behaviour source.
      \param pEntity  The entity tested; only pedestrians pass.
      \return         Whether both have the same entity key or their keys make one of the mapped pairs.
    */
    // 0x82BAE598
    virtual bool ActivationFunc(const StateGraph::Context &context, Sk8::ILivingEntity *pEntity) const
    {
        /// Two census entity types that converse.
        struct tEntityMap
        {
            unsigned __int64 key1;
            unsigned __int64 key2;
        };

        const tEntityMap map[] =
        {
            { Attrib::StringToKey("adult_male01"), Attrib::StringToKey("adult_female01") },
            { Attrib::StringToKey("young_female01"), Attrib::StringToKey("adult_female01") },
            { Attrib::StringToKey("adult_male01"), Attrib::StringToKey("young_male01") },
            { Attrib::StringToKey("young_male01"), Attrib::StringToKey("young_female01") },
            { Attrib::StringToKey("business_male02"), Attrib::StringToKey("business_male01") },
            { Attrib::StringToKey("business_male01"), Attrib::StringToKey("business_female01") },
            { Attrib::StringToKey("business_male02"), Attrib::StringToKey("business_female01") },
        };

        Sk8::Pedestrian *pPedestrian = static_cast<Sk8::Pedestrian *>(UCOM::QueryInterface<Sk8::IPedestrian>(pEntity));
        if (pPedestrian == NULL)
            return false;

        Sk8::ILivingEntity *pSourceEntity = context.GetBehaviourSource()->GetContainingEntity();
        unsigned __int64 pedestrianKey = pPedestrian->GetEntityKey();
        unsigned __int64 sourceKey = pSourceEntity->GetEntityKey();
        bool sameType = pedestrianKey == sourceKey;
        if (sameType)
            return sameType;

        // Either one may be either side of a pair.
        for (unsigned int i = 0; i < sizeof(map) / sizeof(map[0]); ++i)
        {
            if ((pedestrianKey == map[i].key1 || sourceKey == map[i].key1) &&
                (pedestrianKey == map[i].key2 || sourceKey == map[i].key2))
            {
                return true;
            }
        }

        return false;
    }
};

/// Transfer condition "PluginTransferOdds": passes at random with the "percentage" attribute's odds.
class PluginTransferOdds : public ::BehaviourGraph::TransferCondition, public Sk8::LivingWorld::MemBase
{
    float percentage;

public:
    // 0x82B8DC50
    PluginTransferOdds(::BehaviourGraph::TransferExpression *parent, IAttributeMap &attr)
        : ::BehaviourGraph::TransferCondition(parent, attr)
    {
        // Stored as a fraction in [0, 1].
        float percent = attr.GetFloat("percentage");
        if (percent != 0.0f)
            percentage = percent * 0.01f;
        else
            percentage = 0.0f;
    }

    /**
      \brief Draws a random number from the simulation's generator.
      \param context  The state graph context (unused).
      \param pEntity  The entity tested (unused).
      \return         Whether the draw in [0, 1) is below the odds.
    */
    // 0x82BAE8B0
    virtual bool ActivationFunc(const StateGraph::Context &context, Sk8::ILivingEntity *pEntity) const
    {
        if (percentage > (float)Sk8::TheSimulation::Get().GetRandomValue() * (1.0f / 4294967296.0f))
            return true;
        return false;
    }
};

/// Transfer condition "HasAvailableWaypoint": the behaviour source is a waypoint group with an unlocked
/// waypoint.
class HasAvailableWaypoint : public ::BehaviourGraph::TransferCondition, public Sk8::LivingWorld::MemBase
{
public:
    // 0x82B8DD30
    HasAvailableWaypoint(::BehaviourGraph::TransferExpression *parent, IAttributeMap &attr)
        : ::BehaviourGraph::TransferCondition(parent, attr)
    {
    }

    /**
      \brief Tests whether the behaviour source's waypoint group has a waypoint no pedestrian has locked.
      \param context  The state graph context, holding the behaviour source.
      \param pEntity  The entity tested (unused).
      \return         Whether there is a source and an unlocked waypoint in it.
    */
    // 0x82B8DDB8
    virtual bool ActivationFunc(const StateGraph::Context &context, Sk8::ILivingEntity *pEntity) const
    {
        Sk8::WaypointGroup *pWaypointGroup = static_cast<Sk8::WaypointGroup *>(context.GetBehaviourSource());
        if (pWaypointGroup != NULL && pWaypointGroup->GetFirstUnlockedWaypoint() != NULL)
            return true;
        return false;
    }
};

/// Transfer condition "IsPedestrian": the entity implements IPedestrian.
class IsPedestrian : public ::BehaviourGraph::TransferCondition, public Sk8::LivingWorld::MemBase
{
public:
    // 0x82B8DE80
    IsPedestrian(::BehaviourGraph::TransferExpression *parent, IAttributeMap &attr)
        : ::BehaviourGraph::TransferCondition(parent, attr)
    {
    }

    /**
      \brief Tests whether the entity is a pedestrian.
      \param context  The state graph context (unused).
      \param pEntity  The entity tested.
      \return         Whether it implements IPedestrian.
    */
    // 0x82BAEAD8
    virtual bool ActivationFunc(const StateGraph::Context &context, Sk8::ILivingEntity *pEntity) const
    {
        Sk8::Pedestrian *pPedestrian = static_cast<Sk8::Pedestrian *>(UCOM::QueryInterface<Sk8::IPedestrian>(pEntity));
        if (pPedestrian != NULL)
            return true;
        return false;
    }
};

/// Transfer condition "NearAvailableWaypoint": an unlocked waypoint of the behaviour source's waypoint group is
/// closer to the entity than the "distance" attribute.
class NearAvailableWaypoint : public ::BehaviourGraph::TransferCondition, public Sk8::LivingWorld::MemBase
{
    float distance;

public:
    // 0x82B8DF30
    NearAvailableWaypoint(::BehaviourGraph::TransferExpression *parent, IAttributeMap &attr)
        : ::BehaviourGraph::TransferCondition(parent, attr),
          distance(attr.GetFloat("distance"))
    {
    }

    /**
      \brief Looks for an unlocked waypoint of the behaviour source's waypoint group within `distance` of the
             entity.
      \param context  The state graph context, holding the behaviour source.
      \param pEntity  The entity tested.
      \return         Whether there is one.
    */
    // 0x82B8DFC8
    virtual bool ActivationFunc(const StateGraph::Context &context, Sk8::ILivingEntity *pEntity) const
    {
        Sk8::WaypointGroup *pWaypointGroup = static_cast<Sk8::WaypointGroup *>(context.GetBehaviourSource());
        if (pWaypointGroup == NULL)
            return false;

        for (unsigned int waypointId = 0; waypointId < pWaypointGroup->GetNumWaypoints(); ++waypointId)
        {
            Sk8::Waypoint *pWaypoint = pWaypointGroup->GetWaypoint(waypointId);
            if (pWaypoint != NULL && !pWaypoint->IsLocked())
            {
                if (Magnitude(pEntity->GetPosition() - pWaypoint->GetLocation()) < distance)
                    return true;
            }
        }

        return false;
    }
};

/// Transfer condition "CanEnterGatheringArea": the behaviour source is a gathering area that takes the
/// entity's type and the entity is within five times its radius.
class CanEnterGatheringArea : public ::BehaviourGraph::TransferCondition, public Sk8::LivingWorld::MemBase
{
public:
    // 0x82B8E1F8
    CanEnterGatheringArea(::BehaviourGraph::TransferExpression *parent, IAttributeMap &attr)
        : ::BehaviourGraph::TransferCondition(parent, attr)
    {
    }

    /**
      \brief Tests whether the entity may join the behaviour source's gathering area.
      \param context  The state graph context, holding the behaviour source.
      \param pEntity  The entity tested.
      \return         Whether the area accepts the entity's type and the entity is close enough.
    */
    // 0x82BB8B58
    virtual bool ActivationFunc(const StateGraph::Context &context, Sk8::ILivingEntity *pEntity) const
    {
        Sk8::LivingWorld::IBehaviourSource *pSource = context.GetBehaviourSource();
        Sk8::LivingWorld::GatheringArea *pGatheringArea = static_cast<Sk8::LivingWorld::GatheringArea *>(pSource);
        if (pGatheringArea == NULL || !pGatheringArea->IsCompatibleEntityType(pEntity))
            return false;

        float enterRadius = pGatheringArea->GetRadius() * 5.0f;
        return Magnitude(pSource->GetPosition() - pEntity->GetPosition()) < enterRadius;
    }
};

/// Transfer condition "HasLineOfSightToProp": nothing in the physics world blocks the line from the entity's
/// head to the behaviour source.
class HasLineOfSightToProp : public ::BehaviourGraph::TransferCondition, public Sk8::LivingWorld::MemBase
{
public:
    // 0x82B8E2A8
    HasLineOfSightToProp(::BehaviourGraph::TransferExpression *parent, IAttributeMap &attr)
        : ::BehaviourGraph::TransferCondition(parent, attr)
    {
    }

    /**
      \brief Tests the line from 1.8 above the entity's position to the behaviour source against the visual
             physics island.
      \param context  The state graph context, holding the behaviour source.
      \param pEntity  The entity tested.
      \return         Whether the line hits nothing.
    */
    // 0x82BAED70
    virtual bool ActivationFunc(const StateGraph::Context &context, Sk8::ILivingEntity *pEntity) const
    {
        Sk8::LivingWorld::IBehaviourSource *pSource = context.GetBehaviourSource();
        const Sk8::Physics::Island &island = Sk8::TheSimulation::Get().GetPhysicsWorld().GetVisualIsland();
        Vector3 eyePosition = pEntity->GetPosition() + Vector3(0.0f, 1.8f, 0.0f);
        return island.LineCollisionTest(eyePosition, pSource->GetPosition(), 0.0f) == NULL;
    }
};

/// Transfer condition "CanRecognizePlayer": a pedestrian that can recognize the player while the actor
/// tracker has fewer recognizers than the "maxrecognizers" attribute (5 by default).
class CanRecognizePlayer : public ::BehaviourGraph::TransferCondition, public Sk8::LivingWorld::MemBase
{
    unsigned int maxRecognizers;

public:
    // 0x82B8E358
    CanRecognizePlayer(::BehaviourGraph::TransferExpression *parent, IAttributeMap &attr)
        : ::BehaviourGraph::TransferCondition(parent, attr),
          maxRecognizers(5)
    {
        if (attr.HasAttribute("maxrecognizers"))
            maxRecognizers = (unsigned int)attr.GetFloat("maxrecognizers");
    }

    /**
      \brief Tests whether the pedestrian may become one more recognizer of the player.
      \param context  The state graph context (unused).
      \param pEntity  The entity tested; only pedestrians pass.
      \return         Whether the pedestrian can recognize the player and the recognizer limit is not reached.
    */
    // 0x82BAEFD0
    virtual bool ActivationFunc(const StateGraph::Context &context, Sk8::ILivingEntity *pEntity) const
    {
        Sk8::Pedestrian *pPedestrian = static_cast<Sk8::Pedestrian *>(UCOM::QueryInterface<Sk8::IPedestrian>(pEntity));
        Sk8::ActorTracker *pActorTracker = Sk8::TheSimulation::Get().GetLivingWorldManager().GetActorTracker();
        if (pPedestrian == NULL || pActorTracker == NULL)
            return false;

        bool belowLimit = pActorTracker->GetNumRecognizers() < maxRecognizers;
        return pPedestrian->CanRecognizePlayer() && belowLimit;
    }
};

/// Transfer condition "IsOnRoad": the entity is on the road network.
class IsOnRoad : public ::BehaviourGraph::TransferCondition, public Sk8::LivingWorld::MemBase
{
public:
    // 0x82B8E458
    IsOnRoad(::BehaviourGraph::TransferExpression *parent, IAttributeMap &attr)
        : ::BehaviourGraph::TransferCondition(parent, attr)
    {
    }

    /**
      \brief Tests whether the entity is on the road network; with kShowIsOnRoadTransferTests it draws a stack
             of circles over the entity's head, green when it is and gray when not.
      \param context  The state graph context (unused).
      \param pEntity  The entity tested.
      \return         Whether it is on the road network.
    */
    // 0x82BAF1E8
    virtual bool ActivationFunc(const StateGraph::Context &context, Sk8::ILivingEntity *pEntity) const
    {
        bool onRoad = pEntity->IsOnRoadNetwork();

        if (kShowIsOnRoadTransferTests)
        {
            Sk8::Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
            xcore::tRGBA wireColour = xcore::tRGBA::kGray;
            if (onRoad)
                wireColour = xcore::tRGBA::kGreen;
            xcore::tRGBA flatColour = wireColour;
            flatColour.SetW(0.5f);

            debugOverlay.DrawCircle(pEntity->GetPosition() + Vector3(0.0f, 1.8f, 0.0f), 0.1f, 5, wireColour, flatColour, 6);
            debugOverlay.DrawCircle(pEntity->GetPosition() + Vector3(0.0f, 1.85f, 0.0f), 0.2f, 5, wireColour, flatColour, 5);
            debugOverlay.DrawCircle(pEntity->GetPosition() + Vector3(0.0f, 1.9f, 0.0f), 0.3f, 5, wireColour, flatColour, 4);
            debugOverlay.DrawCircle(pEntity->GetPosition() + Vector3(0.0f, 1.95f, 0.0f), 0.4f, 5, wireColour, flatColour, 3);
            debugOverlay.DrawCircle(pEntity->GetPosition() + Vector3(0.0f, 2.0f, 0.0f), 0.5f, 5, wireColour, flatColour, 3);
        }

        return onRoad;
    }
};

/// Transfer condition "IsNearCrossWalk": a pedestrian in an intersection is within the "distance" attribute
/// of one of its outer corners (where the crosswalks start).
class IsNearCrossWalk : public ::BehaviourGraph::TransferCondition, public Sk8::LivingWorld::MemBase
{
    float mDistance;

public:
    // 0x82B8E508
    IsNearCrossWalk(::BehaviourGraph::TransferExpression *parent, IAttributeMap &attr)
        : ::BehaviourGraph::TransferCondition(parent, attr)
    {
        // Without the attribute mDistance stays unset.
        if (attr.HasAttribute("distance"))
            mDistance = attr.GetFloat("distance");
    }

    /**
      \brief Tests whether the pedestrian is near a corner of the intersection it is in.
      \param context  The state graph context (unused).
      \param pEntity  The entity tested; only pedestrians pass.
      \return         Whether an outer corner of its intersection is within mDistance.
    */
    // 0x82BAF700
    virtual bool ActivationFunc(const StateGraph::Context &context, Sk8::ILivingEntity *pEntity) const
    {
        Sk8::Pedestrian *pPedestrian = static_cast<Sk8::Pedestrian *>(UCOM::QueryInterface<Sk8::IPedestrian>(pEntity));
        if (pPedestrian == NULL)
            return false;

        Sk8::LivingWorld::tRAINItemData *pIntersectionData =
            Sk8::TheSimulation::Get().GetLivingWorldManager().GetRAINMan().GetIntersectionData(pPedestrian->GetPositionXZ());
        if (pIntersectionData == NULL || pIntersectionData->mpRAINItem == NULL)
            return false;

        Sk8::LivingWorld::RAIN::Intersection *pIntersection =
            static_cast<Sk8::LivingWorld::RAIN::Intersection *>(pIntersectionData->mpRAINItem);
        for (unsigned int corner = 0; corner < Sk8::LivingWorld::RAIN::Intersection::kINTERSECTION_SIDES; ++corner)
        {
            if (Math::CompareDistance(pPedestrian->GetPosition(), pIntersection->GetOuterCornerPos(corner), mDistance) <= 0.0f)
                return true;
        }

        return false;
    }
};

/// The factory these conditions register with.
typedef StateGraph::Factory< ::BehaviourGraph::TransferCondition, ::BehaviourGraph::TransferExpression> tConditionFactory;
typedef SingletonHolder<tConditionFactory, DynamicMemorySingletonTypeTraits<tConditionFactory> > tConditionFactorySingleton;

// 0x84171B18 ... 0x84171F78: dynamic initializers, in this order
static bool RegisteredIsNearCrossWalk = tConditionFactorySingleton::Instance().RegisterNewClass<IsNearCrossWalk>("IsNearCrossWalk");
static bool RegisteredIsOnRoad = tConditionFactorySingleton::Instance().RegisterNewClass<IsOnRoad>("IsOnRoad");
static bool RegisteredCanRecognizePlayer = tConditionFactorySingleton::Instance().RegisterNewClass<CanRecognizePlayer>("CanRecognizePlayer");
static bool RegisteredHasLineOfSightToProp = tConditionFactorySingleton::Instance().RegisterNewClass<HasLineOfSightToProp>("HasLineOfSightToProp");
static bool RegisteredCanEnterGatheringArea = tConditionFactorySingleton::Instance().RegisterNewClass<CanEnterGatheringArea>("CanEnterGatheringArea");
static bool RegisteredNearAvailableWaypoint = tConditionFactorySingleton::Instance().RegisterNewClass<NearAvailableWaypoint>("NearAvailableWaypoint");
static bool RegisteredHasAvailableWaypoint = tConditionFactorySingleton::Instance().RegisterNewClass<HasAvailableWaypoint>("HasAvailableWaypoint");
static bool RegisteredConversationEntityMapTrue = tConditionFactorySingleton::Instance().RegisterNewClass<ConversationEntityMapTrue>("ConversationEntityMapTrue");
static bool RegisteredPluginTransferOdds = tConditionFactorySingleton::Instance().RegisterNewClass<PluginTransferOdds>("PluginTransferOdds");
static bool RegisteredAreSameEntityClass = tConditionFactorySingleton::Instance().RegisterNewClass<AreSameEntityClass>("AreSameEntityClass");
static bool RegisteredSourceSinkFacing = tConditionFactorySingleton::Instance().RegisterNewClass<SourceSinkFacing>("SourceSinkFacing");
static bool RegisteredDistance = tConditionFactorySingleton::Instance().RegisterNewClass<Distance>("Distance");
static bool RegisteredIsPedestrian = tConditionFactorySingleton::Instance().RegisterNewClass<IsPedestrian>("IsPedestrian");
static bool RegisteredEntityEquals = tConditionFactorySingleton::Instance().RegisterNewClass<EntityEquals>("EntityEquals");
static bool RegisteredEntityCount = tConditionFactorySingleton::Instance().RegisterNewClass<EntityCount>("EntityCount");

} // namespace Conditions
} // namespace BehaviourGraph
} // namespace Sk8
