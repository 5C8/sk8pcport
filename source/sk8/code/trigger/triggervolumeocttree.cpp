// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::cTriggerVolumeTree: the octree of the trigger volumes, with its exact (OBB) collision test
/// and its debug drawing.

#include "triggervolumeocttree.h"

#include "triggervolumeutils.h"
#include "physics/physicsutility.h"
#include "rw/math/vpu/detail/xbox2/matrix44affine_operation_platform_inline.h"
#include "pegasus/cmodeldata.h"

namespace Sk8 {

static cVarBoolRef kShowTriggerVolumeAABB("Challenge_TriggerVolumes", "kShowTriggerVolumeAABB", "Show Trigger Volume AABB", false, NULL);
static cVarBoolRef kShowTriggerVolumeOBB("Challenge_TriggerVolumes", "kShowTriggerVolumeOBB", "Show Trigger Volume OBB", true, NULL);
static cVarBoolRef kShowTriggerVolumeCollisionMesh("Challenge_TriggerVolumes", "kShowTriggerVolumeCollisionMesh", "Show Trigger Volume Collision Mesh", false, NULL);
static cVarBoolRef kShowLeadingToTrailingDirection("Challenge_TriggerVolumes", "kShowLeadingToTrailingDirection", "Show Leading to Trailing Direction", false, NULL);
static cVarBoolRef kDoOBBTest("Challenge_TriggerVolumes", "kDoOBBTest", "Do Off-Axis Collision Test", true, NULL);

/**
  \brief Constructs an empty tree (no octree until Init); NULL marks a free entry.
*/
// 0x83094BC8
cTriggerVolumeTree::cTriggerVolumeTree()
    : cManagedOctTree<pegasus::tTriggerInstance const *,256>(NULL)
    , CollisionTestVolume(NULL)
{
}

// 0x83093B50
cTriggerVolumeTree::~cTriggerVolumeTree()
{
}

/**
  \brief Creates the octree over boundingBox, and the unit collision box that the box version of
         CollisionValid places on the tester box.
  \param boundingBox  The space the octree covers.
  \param allocator    Gives the memory of the octree and of the collision box.
*/
// 0x830930B0
void cTriggerVolumeTree::Init(const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &boundingBox, rw::IResourceAllocator &allocator)
{
    CollisionTestVolume = Physics::PhysicsUtility::CreateCollisionBox(allocator, 1.0f, 1.0f, 1.0f);
    cManagedOctTree<pegasus::tTriggerInstance const *,256>::Init(boundingBox, allocator);
}

/**
  \brief Frees the collision box and the octree.
  \param allocator  The allocator Init took them from.
*/
// 0x83093118
void cTriggerVolumeTree::DeInit(rw::IResourceAllocator &allocator)
{
    allocator.Free(CollisionTestVolume);
    CollisionTestVolume = NULL;
    cManagedOctTree<pegasus::tTriggerInstance const *,256>::DeInit(allocator);
}

/**
  \brief Confirms an octree hit of a box against the trigger volume itself.
  \param testerBBox  The box tested.
  \param volume      The trigger volume the octree found.
  \return            True if the box touches the volume (always, while kDoOBBTest is off).
*/
// 0x830931A0
bool cTriggerVolumeTree::CollisionValid(const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &testerBBox, const pegasus::tTriggerInstance *const &volume) const
{
    if (kDoOBBTest)
        return TriggerVolumeUtils::IsColldingWithTriggerVolume(testerBBox, *volume, true, CollisionTestVolume);

    return true;
}

/**
  \brief Confirms an octree hit of a collision volume against the trigger volume itself.
  \param testerVolume  The volume tested.
  \param transform     Its transform.
  \param volume        The trigger volume the octree found.
  \return              True if the volume touches the trigger volume (always, while kDoOBBTest is off).
*/
// 0x83091E28
bool cTriggerVolumeTree::CollisionValid(const rw::collision::Volume &testerVolume, const rw::math::vpu::Matrix44Affine &transform, const pegasus::tTriggerInstance *const &volume) const
{
    if (kDoOBBTest)
        return TriggerVolumeUtils::IsColldingWithTriggerVolume(testerVolume, transform, *volume, true);

    return true;
}

/**
  \brief Draws a trigger volume as the Challenge_TriggerVolumes console variables ask: its bounding
         volume, its collision mesh, its name and GUIDs, and the leading-to-trailing edge arrow.
  \param debugOverlay  The overlay to draw on.
  \param bbox          The volume's octree box.
  \param entry         The trigger volume.
  \param colour        The colour the octree draws the box with; half-transparent white once the
                       bounding volume is drawn.
  \return              True if the octree should draw the box too (kShowTriggerVolumeAABB).
*/
// 0x83091E70
bool cTriggerVolumeTree::CustomDebugDraw(Debug::DebugOverlay &debugOverlay, const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &bbox, const pegasus::tTriggerInstance *const &entry, xcore::tRGBA &colour) const
{
    const pegasus::tTriggerInstance &instance = *entry;

    // The text goes at the top corner of the box (at a corner of the bounding box volume, if any).
    rw::math::vpu::Vector3 textPosition(bbox.Min().GetX(), bbox.Max().GetY(), bbox.Min().GetZ());

    if (kShowTriggerVolumeOBB && instance.m_pCModel != NULL && instance.m_pCModel->m_BoundingVolume.m_pVolume != NULL)
    {
        const rw::collision::Volume *boundingVolume = instance.m_pCModel->m_BoundingVolume.m_pVolume;
        debugOverlay.DrawPhysicsVolume(instance.m_TransformMatrix, *boundingVolume, colour, colour, 1);

        if (boundingVolume->GetType() == rw::collision::VOLUMETYPEBOX)
        {
            rw::math::vpu::Vector3 corner;
            static_cast<const rw::collision::BoxVolume *>(boundingVolume)->GetDimensions(corner);
            const rw::math::vpu::Matrix44Affine fullTransform = rw::math::vpu::Mult(*boundingVolume->GetRelativeTransform(), instance.m_TransformMatrix);
            textPosition = rw::math::vpu::TransformVector(corner, fullTransform) + fullTransform.WAxis();
        }

        colour = xcore::tRGBA::kWhite;
        colour.Alpha() = 0.5f;
    }

    if (kShowTriggerVolumeCollisionMesh && instance.m_pCModel != NULL)
    {
        xcore::tRGBA flatColour = xcore::tRGBA::kBlack;
        flatColour.Alpha() = 0.5f;
        xcore::tRGBA wireColour = xcore::tRGBA::kWhite;
        wireColour.Alpha() = 0.5f;
        debugOverlay.DrawCollisionModel(instance.m_TransformMatrix, *instance.m_pCModel, wireColour, flatColour, 1);
    }

    debugOverlay.DrawText3D(textPosition, 200.0f, xcore::tRGBA::kOrange, reinterpret_cast<const char *>(instance.m_Name.Pointer));
    textPosition.SetY(textPosition.GetY() - 0.75f);
    debugOverlay.DrawText3D(textPosition, 200.0f, xcore::tRGBA::kOrange, "Full Path GUID: %I64u [ 0x%016I64x ]", instance.m_uiGuid, instance.m_uiGuid);
    textPosition.SetY(textPosition.GetY() - 0.75f);
    debugOverlay.DrawText3D(textPosition, 200.0f, xcore::tRGBA::kOrange, "Local GUID: %I64u [ 0x%016I64x ]", instance.m_uiGuidLocal, instance.m_uiGuidLocal);

    if (kShowLeadingToTrailingDirection)
        debugOverlay.DrawArrow(instance.m_BasePlaneLeadingEdge[0], instance.m_BasePlaneTrailingEdge[0], xcore::tRGBA::kBlue, xcore::tRGBA::kBlue, 1);

    return kShowTriggerVolumeAABB;
}

} // namespace Sk8
