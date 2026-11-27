// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Phantom: the static physics bodies that stand in for a ghost's skeleton and skateboard.

#include "phantom.h"

#include "debug/debugoverlay.h"
#include "ghost.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_state.h"
#include "physics/physicsisland.h"
#include "physics/physicsworld.h"
#include "physics/skateboard/physicsskateboardbody.h"
#include "physics/skeleton/physicsskeletondata.h"
#include "rw/collision/aggregatevolume.h"
#include "rw/collision/box.h"
#include "rw/collision/capsule.h"
#include "rw/collision/primitivepairquery.h"
#include "rw/collision/sphere.h"
#include "rw/math/vpu/detail/matrix44affine_operation_inline.h"
#include "rw/physics/rigidbodymethods.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include "scaffold/singletons/thexallocator.h"
#include "sim/sim.h"

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;
namespace {

cVarBoolRef kbShowVolumes("Ghost", "kbShowVolumes", "Show Volumes", false, NULL);

// 0x82A61F98
rw::collision::Volume *CloneVolume(const rw::collision::Volume *volume)
{
    // A copy of the volume for a phantom part; an aggregate becomes a sphere of the same radius.
    if (volume->GetType() != rw::collision::VOLUMETYPEAGGREGATE)
    {
        rw::collision::Volume *clone = static_cast<rw::collision::Volume *>(TheXAllocator::Get().GetCoreAllocator(kMemCategory_Physics).Alloc(sizeof(rw::collision::Volume), "VolumeClone", EA::Allocator::MEM_PERM, 16, 0));
        *clone = *volume;
        return clone;
    }
    return Sk8::Physics::PhysicsUtility::CreateCollisionSphere(TheXAllocator::Get().GetResourceAllocator(kMemCategory_Physics), volume->GetRadius());
}






/// Draws an enabled collision volume (the children of a simple mapped array too) in the debug overlay.
// 0x82A620D8
void DrawVolume(const rw::collision::Volume *volume, const rw::math::vpu::Matrix44Affine &mtx)
{
    if (!volume->IsEnabled())
        return;

    // Case code is laid out in this order in the binary.
    switch (volume->GetType())
    {
        case rw::collision::VOLUMETYPEBOX:
        {
            rw::math::vpu::Vector3 size;
            static_cast<const rw::collision::BoxVolume *>(volume)->GetDimensions(size);
            TheDebugOverlay::Get().DrawBox(mtx, size, xcore::tRGBA::kWhite, xcore::tRGBA::kBlue, 1);
            break;
        }
        case rw::collision::VOLUMETYPECAPSULE:
        {
            const rw::collision::CapsuleVolume *capsule = static_cast<const rw::collision::CapsuleVolume *>(volume);
            TheDebugOverlay::Get().DrawCapsule(mtx, capsule->GetRadius(), capsule->GetHalfHeight() * 2.0f, xcore::tRGBA::kWhite, xcore::tRGBA::kBlue, 1);
            break;
        }
        case rw::collision::VOLUMETYPESPHERE:
            TheDebugOverlay::Get().DrawSphere(mtx, volume->GetRadius(), xcore::tRGBA::kWhite, xcore::tRGBA::kBlue, 1);
            break;
        case rw::collision::VOLUMETYPETRIANGLE:
        {
            rw::math::vpu::Vector3 p1, p2, p3;
            static_cast<const rw::collision::TriangleVolume *>(volume)->GetPoints(p1, p2, p3, &mtx);
            TheDebugOverlay::Get().DrawTriangle(p1, p2, p3, volume->GetRadius(), xcore::tRGBA::kWhite, xcore::tRGBA::kBlue, 1);
            break;
        }
        case rw::collision::VOLUMETYPEAGGREGATE:
        {
            const rw::collision::Aggregate *aggregate = static_cast<const rw::collision::AggregateVolume *>(volume)->GetAggregate();
            if (aggregate->GetType() == rw::collision::RWCOBJECTTYPE_SIMPLEMAPPEDARRAY)
            {
                const rw::collision::MappedArray *mappedArray = static_cast<const rw::collision::MappedArray *>(aggregate);
                for (unsigned int volumeIndex = 0; volumeIndex < mappedArray->GetVolumeCount(); ++volumeIndex)
                    DrawVolume(mappedArray->GetVolume(static_cast<unsigned short>(volumeIndex)), mtx);
            }
            break;
        }
        default:
            break;
    }
}

Util::FastString<60> kPhantomSkeletonAssembly("PhantomSkeleton");
Util::FastString<60> kPhantomSkateboardAssembly("PhantomSkateBoard");

} // namespace

/// Which skeleton parts the skeleton phantom collides with (Physics::SkeletonData::PartIndex order).
static const bool kEnabledSkeletonParts[24] = {
    false,  // PART_SKATEBOARD_ROOT
    true,   // PART_NECK1
    true,   // PART_NECK
    false,  // PART_LEFTHAND
    false,  // PART_LEFTFOREARM
    false,  // PART_LEFTARM
    true,   // PART_LEFTSHOULDER
    false,  // PART_RIGHTHAND
    false,  // PART_RIGHTFOREARM
    false,  // PART_RIGHTARM
    true,   // PART_RIGHTSHOULDER
    true,   // PART_SPINE3
    true,   // PART_SPINE2
    true,   // PART_SPINE1
    true,   // PART_SPINE
    false,  // PART_LEFTTOEBASE
    false,  // PART_LEFTFOOT
    true,   // PART_LEFTLEG
    true,   // PART_LEFTUPLEG
    false,  // PART_RIGHTTOEBASE
    false,  // PART_RIGHTFOOT
    true,   // PART_RIGHTLEG
    true,   // PART_RIGHTUPLEG
    true    // PART_HIPS
};

namespace Sk8 {












// 0x82A65CE8
Phantom::Phantom(Ghost *ghost, const char *name)
: Physics::Body(name), mGhost(ghost)
{
}



// 0x82A63FC0
Phantom::~Phantom()
{
    RemoveFromIsland();
    TheDebugOverlay::Get().DestroyBlock(this);
}

/// Builds the assembly and adds it to the simulation island as a static body (the inventory owns its data).
// 0x82A65D58
void Phantom::Init()
{
    InitDefinition();
    rw::IResourceAllocator &allocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_Physics);
    SetAssembly(Physics::PhysicsUtility::CreateAssembly(allocator, GetAssemblyDefinition()));
    GetAssembly()->SetGroup(Physics::GR_PHANTOM);
    TheSimulation::Get().GetPhysicsWorld().GetSimulationIsland().AddBody(this, rw::physics::STATIC_BODY);
    Update();
    DontDeleteVolume();
    DontDeleteAssemblyDefinition();
}











/// Moves the phantom to its simulated body (no collisions while the ghost wipes out) and draws its
/// volumes when kbShowVolumes is on.
// 0x82A64AB0
void Phantom::Update()
{
    PROFILE_FUNCTION();
    Debug::DebugOverlayScope scope(this, Debug::DebugOverlayScope::ET_Always);

    // No collisions with the phantom while the ghost wipes out.
    if (IsWipingOut(GetGhost()))
        GetAssembly()->SetGroup(Physics::GR_NO_COLLISION);
    else
        GetAssembly()->SetGroup(Physics::GR_PHANTOM);
    UpdateFromSimulation();

    if (kbShowVolumes)
    {
        const unsigned int numParts = GetAssembly()->GetNumParts();
        for (unsigned int partIndex = 0; partIndex < numParts; ++partIndex)
        {
            const rw::physics::Part &part = GetAssembly()->Part(partIndex);
            DrawVolume(part.GetVolume(), part.GetTransform());
        }
    }

    SetDirty();
}








// 0x82A60708
bool Phantom::FilterPhantomCollision(const Physics::Body *other)
{
    return mGhost->IsBodyIgnored(other);
}

/// Copies the transforms of the simulated skeleton's parts to the phantom's parts.
// 0x82A64158
void PhantomSkeleton::UpdateFromSimulation()
{
    const rw::physics::Assembly *simAssembly = GetPhantomBody()->GetAssembly();
    const unsigned int numParts = GetAssembly()->GetNumParts();
    for (unsigned int partIndex = 0; partIndex < numParts; ++partIndex)
    {
        const rw::physics::Part &simPart = simAssembly->Part(partIndex);
        rw::physics::Part &part = GetAssembly()->Part(partIndex);
        part.SetTransform(simPart.GetTransform());
    }
}



/// Reports a body touching the skeleton phantom to the ghost: each contact point, in the space of
/// the touched part, with the part's index. Stops when the ghost's contact list is full.
// 0x82A60718
void PhantomSkeleton::OnPhantomCollision(const Physics::Body::CollisionInfo &collision)
{
    ContactData data;
    data.mPartIndex = -1;
    for (unsigned int partIndex = 0; partIndex < GetAssembly()->GetNumParts(); ++partIndex)
    {
        if (GetAssembly()->Part(partIndex).GetBody() == collision.ourBody)
        {
            data.mPartIndex = partIndex;
            break;
        }
    }


    XCORE_ASSERT(data.mPartIndex != -1);

    const rw::math::vpu::Matrix44Affine worldToPart = rw::math::vpu::Inverse(collision.ourBody->GetTransform());
    for (unsigned int hitIndex = 0; hitIndex < collision.hitCount; ++hitIndex)
    {
        for (unsigned int pointIndex = 0; pointIndex < collision.hits[hitIndex].numPoints; ++pointIndex)
        {
            data.mPoint = rw::math::vpu::TransformPoint(collision.hits[hitIndex].pointsOn2[pointIndex], worldToPart);
            data.mNormal = collision.hits[hitIndex].normal;
            if (!GetGhost()->AddSkeletonContact(data.mPoint, data.mNormal, data.mPartIndex))
                return;
        }
    }
}






/// Finds the skeleton phantom's assembly definition in the inventory or creates it: a copy of the
/// simulated skeleton's parts (volumes cloned into group 0, enabled per kEnabledSkeletonParts) with
/// every pair of parts culled.
// 0x82A68268
void PhantomSkeleton::InitDefinition()
{
    Inventory &inventory = TheSimulation::Get().GetInventory();
    if (!inventory.FindResource(kPhantomSkeletonAssembly, mDefinition))
    {
        const rw::physics::AssemblyDefinition *skeletonDef = GetPhantomBody()->GetAssemblyDefinition();
        rw::IResourceAllocator &allocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_Physics);
        const unsigned int numParts = Physics::SkeletonData::NUM_PHYSICS_BONES;

        XCORE_ASSERT(skeletonDef->GetNumParts() == numParts);

        rw::physics::AssemblyDefinition *assemblyDefinition = Physics::PhysicsUtility::CreateAssemblyDefinition(allocator, numParts, 0);
        mDefinition = inventory.AddResource(assemblyDefinition, kPhantomSkeletonAssembly);
        SetAssemblyDefinition(assemblyDefinition);

        // The phantom's parts never collide with one another.
        const rw::Resource resource = allocator.Allocate(rw::BitTable::GetResourceDescriptor(numParts, numParts));
        rw::BitTable *cullingTable = rw::BitTable::Initialize(resource, numParts, numParts);
        for (unsigned int row = 0; row < numParts; ++row)
        {
            for (unsigned int column = 0; column < numParts; ++column)
                cullingTable->SetBit(row, column);
        }
        GetAssemblyDefinition()->SetCullingTable(cullingTable);
        inventory.AddHiddenResource(cullingTable);

        const unsigned int skeletonParts = skeletonDef->GetNumParts();
        for (unsigned int partIndex = 0; partIndex < skeletonParts; ++partIndex)
        {
            const rw::collision::Volume *volume = skeletonDef->PartDef(partIndex).GetVolume();








            XCORE_ASSERT(volume);
            rw::collision::Volume *clone = CloneVolume(volume);
            clone->SetGroup(0);
            clone->SetEnabled(kEnabledSkeletonParts[partIndex]);
            GetAssemblyDefinition()->PartDef(partIndex).SetVolume(clone);
            inventory.AddHiddenResource(clone);
        }
    }
    else
    {
        SetAssemblyDefinition(mDefinition.Get());
    }
}


/// The simulated skeleton the phantom follows.
// 0x82A62468
const Physics::Body *PhantomSkeleton::GetPhantomBody()
{
    return GetSkeleton(GetGhost());
}

/// Reports a body touching the skateboard phantom to the ghost (as OnPhantomCollision of the skeleton).
// 0x82A60978
void PhantomSkateboard::OnPhantomCollision(const Physics::Body::CollisionInfo &collision)
{
    ContactData data;
    data.mPartIndex = -1;
    for (unsigned int partIndex = 0; partIndex < GetAssembly()->GetNumParts(); ++partIndex)
    {
        if (GetAssembly()->Part(partIndex).GetBody() == collision.ourBody)
        {
            data.mPartIndex = partIndex;
            break;
        }
    }


    XCORE_ASSERT(data.mPartIndex == 0);

    const rw::math::vpu::Matrix44Affine worldToPart = rw::math::vpu::Inverse(collision.ourBody->GetTransform());
    for (unsigned int hitIndex = 0; hitIndex < collision.hitCount; ++hitIndex)
    {
        for (unsigned int pointIndex = 0; pointIndex < collision.hits[hitIndex].numPoints; ++pointIndex)
        {
            data.mPoint = rw::math::vpu::TransformPoint(collision.hits[hitIndex].pointsOn2[pointIndex], worldToPart);
            data.mNormal = collision.hits[hitIndex].normal;
            if (!GetGhost()->AddSkateboardContact(data.mPoint, data.mNormal))
                return;
        }
    }
}









/// Moves the skateboard phantom's single part to the simulated skateboard's deck.
// 0x82A64208
void PhantomSkateboard::UpdateFromSimulation()
{
    const rw::physics::Part &deckPart = GetPhantomBody()->GetAssembly()->Part(Physics::SkateboardBody::DECK);
    rw::physics::Part &part = GetAssembly()->Part(0);
    part.SetTransform(deckPart.GetTransform());
}



/// Finds the skateboard phantom's assembly definition in the inventory or creates it: one part with
/// the skateboard's triangle deck volume in group 0.
// 0x82A686C8
void PhantomSkateboard::InitDefinition()
{
    Inventory &inventory = TheSimulation::Get().GetInventory();
    if (!inventory.FindResource(kPhantomSkateboardAssembly, mDefinition))
    {
        rw::IResourceAllocator &allocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_Physics);
        rw::physics::AssemblyDefinition *assemblyDefinition = Physics::PhysicsUtility::CreateAssemblyDefinition(allocator, 1, 0);
        mDefinition = inventory.AddResource(assemblyDefinition, kPhantomSkateboardAssembly);
        SetAssemblyDefinition(assemblyDefinition);

        rw::collision::AggregateVolume *deckVolume = Physics::SkateboardBody::CreateTriangleDeckAggregateVolume();
        deckVolume->SetGroup(0);
        GetAssemblyDefinition()->PartDef(0).SetVolume(deckVolume);
        inventory.AddHiddenResource<rw::collision::Volume>(deckVolume);
    }
    else
    {
        SetAssemblyDefinition(mDefinition.Get());
    }
}




/// The simulated skateboard the phantom follows.
// 0x82A624E0
const Physics::Body *PhantomSkateboard::GetPhantomBody()
{
    return GetSkateboard(GetGhost());
}

} // namespace Sk8
