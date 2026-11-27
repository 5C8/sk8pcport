// (c) Electronic Arts. All Rights Reserved.
/// \file
/// TriggerVolumeUtils: trigger volume IDs, the characters' trigger test volumes and the exact
/// collision test against a trigger volume's collision model.
#include "triggervolumeutils.h"

#include "entity/actor.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_skateboardreckoning.h"
#include "physics/output/data/physout_systemreckoning.h"
#include "physics/physicsutility.h"
#include "rw/collision/box.h"
#include "rw/collision/capsule.h"
#include "rw/collision/primitivepairquery.h"
#include "rw/math/vpu/detail/xbox2/matrix44affine_operation_platform_inline.h"
#include "scaffold/core/confman/consolevarman.h"
#include "scaffold/core/math/math.h"
#include "scaffold/util/singletonholder.h"
#include "pegasus/cmodeldata.h"

namespace Sk8 {
namespace TriggerVolumeUtils {

static cVarFloatRef kTriggerVolumeCharacterHeight("Challenge_TriggerVolumes", "kTriggerVolumeCharacterHeight", "Trigger Volume Character Height", 0.56f, 0.05f, 5.0, NULL);
static cVarFloatRef kTriggerVolumeCharacterWidth("Challenge_TriggerVolumes", "kTriggerVolumeCharacterWidth", "Trigger Volume Character Width", 0.34f, 0.05f, 5.0, NULL);
static cVarFloatRef kTriggerAABBCharacterHeight("Challenge_TriggerVolumes", "kTriggerAABBCharacterHeight", "Trigger AABB Character Height", 1.74f, 0.05f, 5.0, NULL);
static cVarFloatRef kTriggerAABBCharacterWidth("Challenge_TriggerVolumes", "kTriggerAABBCharacterWidth", "Trigger AABB Character Width", 0.58f, 0.05f, 5.0, NULL);

typedef SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> > TheXAllocator;

/**
  \brief Tells whether a script volume ID (a GUID converted to float) names a trigger volume.
  \param triggerVolume  The volume.
  \param volumeID       The ID.
  \return               True if it is the volume's GUID or local GUID.
*/
// 0x8308FA18
bool IsTriggerVolume(const pegasus::tTriggerInstance &triggerVolume, float volumeID)
{
    if (volumeID == (float)triggerVolume.m_uiGuid)
        return true;

    if (volumeID == (float)triggerVolume.m_uiGuidLocal)
        return true;

    return false;
}

/**
  \brief Tells whether a GUID names a trigger volume.
  \param triggerVolume  The volume.
  \param volumeID       The GUID.
  \return               True if it is the volume's GUID or local GUID.
*/
// 0x8308FAA0
bool IsTriggerVolume(const pegasus::tTriggerInstance &triggerVolume, unsigned __int64 volumeID)
{
    if (volumeID == triggerVolume.m_uiGuid)
        return true;

    if (volumeID == triggerVolume.m_uiGuidLocal)
        return true;

    return false;
}

/**
  \brief Converts a trigger volume GUID to the float ID scripts use.
  \param triggerID  The GUID.
  \return           The ID.
*/
// 0x8308FAD8
const float ConvertTriggerIDtoVolumeID(const unsigned __int64 triggerID)
{
    return (float)triggerID;
}

/**
  \brief The trigger test box of a character, around its skateboard's deck.
  \param actor   The character.
  \param aabbox  Receives the box.
*/
// 0x83091C10
void GenerateActorBBox(const Sk8::Actor *actor, AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &aabbox)
{
    rw::math::vpu::Vector3 position = actor->GetPhysOut()->GetSkateboardReckoning()->GetDeckPosition();

    GenerateActorBBox(position, aabbox);
}

/**
  \brief The trigger test box of a character at a location: kTriggerAABBCharacterWidth wide
         around it, from it up to kTriggerAABBCharacterHeight above it.
  \param location  The character's location (its deck).
  \param aabbox    Receives the box.
*/
// 0x83090670
void GenerateActorBBox(const rw::math::vpu::Vector3 &location, AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &aabbox)
{
    rw::math::vpu::Vector3 height = rw::math::vpu::GetVector3_YAxis() * (float)kTriggerAABBCharacterHeight;
    rw::math::vpu::Vector3 halfWidth(kTriggerAABBCharacterWidth * 0.5f, 0.0f, kTriggerAABBCharacterWidth * 0.5f);

    aabbox.m_min = location - halfWidth;
    aabbox.m_max = location + halfWidth + height;
}

/**
  \brief Places a character's trigger test capsule (kTriggerVolumeCharacterWidth radius,
         kTriggerVolumeCharacterHeight half height) along the line from its centre of mass to its
         deck.
  \param actor      The character.
  \param volume     The capsule volume to initialize.
  \param transform  Receives the capsule's transform.
*/
// 0x83090740
void GenerateActorVolume(const Sk8::Actor *actor, rw::collision::Volume &volume, rw::math::vpu::Matrix44Affine &transform)
{
    rw::math::vpu::Vector3 deckPosition = actor->GetPhysOut()->GetSkateboardReckoning()->GetDeckPosition();
    rw::math::vpu::Vector3 centreOfMass = actor->GetPhysOut()->GetSystemReckoning()->GetCentreOfMass();

    // The look-at matrix needs an up vector off the capsule's axis: X, unless the axis points
    // along X (then Z).
    rw::math::vpu::Vector3 up = rw::math::vpu::Dot(deckPosition - centreOfMass, rw::math::vpu::GetVector3_XAxis()) > 0.001f ? rw::math::vpu::GetVector3_XAxis() : rw::math::vpu::GetVector3_ZAxis();

    transform = Math::Matrix44AffineFromLookAtUpEyePos(deckPosition, up, centreOfMass);
    rw::collision::CapsuleVolume::Initialize(rw::Resource(&volume), kTriggerVolumeCharacterWidth, kTriggerVolumeCharacterHeight);
}

/**
  \brief Turns a box into a box volume and its transform (a translation to the box's centre).
  \param aabbox     The box.
  \param boxVoume   Receives the half size.
  \param boxMatrix  Receives the transform.
*/
// 0x83091C88
void GenerateBoxVolumeData(const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &aabbox, rw::collision::BoxVolume &boxVoume, rw::math::vpu::Matrix44Affine &boxMatrix)
{
    rw::math::vpu::Vector3 size = (aabbox.Max() - aabbox.Min()) * 0.5f;

    boxMatrix = rw::math::vpu::GetMatrix44Affine_Identity();
    boxMatrix.wAxis = aabbox.Min() + size;
    boxVoume.SetDimensions(size);
}

/**
  \brief Tests a box against a trigger volume's collision model.
  \param aabbox              The box.
  \param instance            The trigger volume.
  \param valueWithoutCModel  The result for a volume without a collision model.
  \param cacheCollisionBox   A box volume to use; NULL makes (and frees) a temporary one.
  \return                    True if the box touches the model.
*/
// 0x83092ED8
bool IsColldingWithTriggerVolume(const AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &aabbox, const pegasus::tTriggerInstance &instance, bool valueWithoutCModel, rw::collision::BoxVolume *cacheCollisionBox)
#line 114
{
    if (instance.m_pCModel != NULL)
    {
        rw::collision::BoxVolume *testerVolume = cacheCollisionBox;

        if (testerVolume == NULL)
        {
            rw::IResourceAllocator &allocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_Challenge);

            testerVolume = Physics::PhysicsUtility::CreateCollisionBox(allocator, 1.0f, 1.0f, 1.0f);
#line 129
            XCORE_ASSERT(testerVolume != 0);
        }

        rw::math::vpu::Matrix44Affine testerMtx = rw::math::vpu::GetMatrix44Affine_Identity();

        GenerateBoxVolumeData(aabbox, *testerVolume, testerMtx);

        bool colliding = IsColldingWithTriggerVolume(*testerVolume, testerMtx, instance, valueWithoutCModel);

        if (cacheCollisionBox == NULL)
            TheXAllocator::Get().GetResourceAllocator(kMemCategory_Challenge).Free(testerVolume);

        return colliding;
    }

    return valueWithoutCModel;
}

/**
  \brief Tests a placed volume against a trigger volume's collision model.
  \param volume              The volume.
  \param transform           Its transform.
  \param instance            The trigger volume.
  \param valueWithoutCModel  The result for a volume without a collision model.
  \return                    True if the volume touches the model's bounding volume.
*/
// 0x83091D78
bool IsColldingWithTriggerVolume(const rw::collision::Volume &volume, const rw::math::vpu::Matrix44Affine &transform, const pegasus::tTriggerInstance &instance, bool valueWithoutCModel)
#line 157
{
    if (instance.m_pCModel != NULL)
    {
        const pegasus::tCModelData::tCollisionMesh &mesh = instance.m_pCModel->m_BoundingVolume;

#line 163
        XCORE_ASSERT(mesh.m_pVolume != 0);

        rw::collision::PrimitivePairIntersectResult result;

        return rw::collision::PrimitivePairIntersect(result, &volume, &transform, mesh.m_pVolume, &instance.m_TransformMatrix, 0.0f, NULL) != 0;
    }

    return valueWithoutCModel;
}

/**
  \brief The centre of a trigger volume: its collision model's bounding volume placed by the
         volume's transform, or without one the centre of its box.
  \param instance  The trigger volume.
  \return          The centre.
*/
// 0x83090918
rw::math::vpu::Vector3 ComputeTriggerVolumeCenter(const pegasus::tTriggerInstance &instance)
#line 178
{
    rw::math::vpu::Vector3 center;

    if (instance.m_pCModel != NULL && instance.m_pCModel->m_BoundingVolume.m_pVolume != NULL)
    {
        rw::math::vpu::Matrix44Affine fullTransform = rw::math::vpu::Mult(*instance.m_pCModel->m_BoundingVolume.m_pVolume->GetRelativeTransform(), instance.m_TransformMatrix);

        center = fullTransform.wAxis;
    }
    else
    {
        center = (rw::math::vpu::Vector3(instance.m_BBox.m_Min) + rw::math::vpu::Vector3(instance.m_BBox.m_Max)) / 2.0f;
    }

    return center;
}

} // namespace TriggerVolumeUtils
} // namespace Sk8
