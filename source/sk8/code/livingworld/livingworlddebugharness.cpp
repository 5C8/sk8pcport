// (c) Electronic Arts. All Rights Reserved.
/// \file
/// LivingWorldDebugHarness: the LiveDev cursor for picking, placing and inspecting living world entities.
#include "livingworlddebugharness.h"

#include "livingworldmanager.h"
#include "presentation/presentation.h"
#include "livingworld/entity/pedestrian/Pedestrian.h"
#include "livingworld/entity/vehicle/vehicle.h"
#include "livingworld_ai/Navigation/navigation.h"

namespace Sk8 {
namespace LivingWorld {

typedef SingletonHolder<Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Debug::DebugOverlay> > DebugOverlayHolder;

/// kSelectMode choices.
enum { kSelectMode_None = 0, kSelectMode_Pedestrian = 1, kSelectMode_Vehicle = 2 };

#line 16
static cVarBoolRef kEnable_LiveDev("AI_LiveDev", "kEnable_LiveDev", "0.  Enable LiveDev", false, NULL);
static cVarEnumRef kSelectMode("AI_LiveDev", "kSelectMode", "1 Select Mode", 1, "None, Pedestrian, Vehicle", NULL);
static cVarEnumRef kTransformMode("AI_LiveDev", "kTransformMode", "2 Transform Mode", 3, "Free, ForceToGround, Placed, None", NULL);
static cVarEnumRef kEntityPickupMode("AI_LiveDev", "kEntityPickupMode", "2 Pickup Mode", 0, "Locked, Free", NULL);

static cVarCallbackRef __DropSelectedEntity("AI_LiveDev", "DropSelectedEntity", "Drop Selected Entity", DropSelectedEntity, NULL);

static cVarCallbackRef __ForceSeekSelectedEntity("AI_LiveDev", "ForceSeekSelectedEntity", "Force Nav Seek for Selected Entity", ForceSeekSelectedEntity, NULL);


static cVarBoolRef kCullAllButSelectedEntity("AI_LiveDev", "kCullAllButSelectedEntity", "3. Cull All But Selected Entity", false, NULL);

/**
  \brief Console callback: drops the debug harness's selected entity.
*/
// 0x82AE7C88
void DropSelectedEntity(void *)
#line 29
{
    TheSimulation::Get().GetLivingWorldManager().GetDebugHarness().DropSelectedEntity();
}

/**
  \brief Console callback: makes the selected pedestrian seek.
*/
// 0x82B05E08
void ForceSeekSelectedEntity(void *)
#line 35
{
    TheSimulation::Get().GetLivingWorldManager().GetDebugHarness().ForceSeekForSelectedEntity();
}

// 0x82ACBC88
LivingWorldDebugHarness::LivingWorldDebugHarness()
    : mEntityId(0),
      mbCullAllButSelectedEntity(false)
#line 40
{
}

/**
  \brief While LiveDev is enabled: follows the culling option, moves the cursor with the camera and updates the
         selection; otherwise nothing is culled.
*/
// 0x82B1B160
void LivingWorldDebugHarness::Update()
#line 48
{
    if (!kEnable_LiveDev)
    {
        mbCullAllButSelectedEntity = false;
    }
    else
    {
        mbCullAllButSelectedEntity = kCullAllButSelectedEntity;
        rw::math::vpu::Matrix44Affine camMat = Presentation::Get()->GetCameraPresentation().GetMatrix();
        UpdateCursor(camMat);
        UpdateSelection();
    }
}

/**
  \brief Selects the pedestrian or vehicle (kSelectMode) nearest the cursor within 2 m, unless an entity is held in
         Locked pickup mode; nothing found (or select mode None) clears the selection.
*/
// 0x82B176C8
void LivingWorldDebugHarness::UpdateSelection()
#line 65
{
    Manager &livingWorldManager = TheSimulation::Get().GetLivingWorldManager();

    if (kEntityPickupMode != 0 || mEntityId == 0)
    {
        const rw::math::vpu::Vector3 cursorPos = mCursorTransform.GetW();
        unsigned int numEntities = 0;
        ILivingEntity *entities[2];
        float distances[2];

        switch (kSelectMode)
        {
        case kSelectMode_Pedestrian:
            livingWorldManager.GetPedestriansWithinRange(rw::math::vpu::Vector2(cursorPos.GetX(), cursorPos.GetZ()), 2.0f, 2, entities, distances, numEntities);
            break;

        case kSelectMode_Vehicle:
            livingWorldManager.GetVehiclesWithinRange(rw::math::vpu::Vector2(cursorPos.GetX(), cursorPos.GetZ()), 2.0f, 2, entities, distances, numEntities);
            break;

        default:
            mEntityId = 0;
            return;
        }

        if (numEntities != 0)
        {
            mEntityId = entities[0]->GetID();
        }
        else
        {
            mEntityId = 0;
        }
    }
}

/**
  \brief Places the cursor 4 m in front of the camera and 1 m down (unless the transform mode is Placed), draws it,
         and draws a sphere on the selected entity.
  \param camMat  The camera matrix.
*/
// 0x82AFAAA8
void LivingWorldDebugHarness::UpdateCursor(rw::math::vpu::Matrix44Affine &camMat)
#line 108
{
    if (kTransformMode != eTransformDebugMode_Locked)
    {
        const rw::math::vpu::Vector3 cursorPos = camMat.GetW() + camMat.GetZ() * 4.0f + rw::math::vpu::Vector3(0.0f, -1.0f, 0.0f);
        mCursorTransform = camMat;
        mCursorTransform.GetW() = cursorPos;

        Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
        debugOverlay.DrawLine3D(cursorPos, cursorPos + rw::math::vpu::Vector3(0.0f, 10.0f, 0.0f), 1, xcore::tRGBA::kRed, 1);
        debugOverlay.DrawCircle(cursorPos, 2.0f, 5, xcore::tRGBA::kWhite, xcore::tRGBA::kTransparent, 1);
        debugOverlay.DrawCircle(cursorPos + rw::math::vpu::Vector3(0.0f, -1.0f, 0.0f), 2.0f, 5, xcore::tRGBA::kWhite, xcore::tRGBA::kTransparent, 1);

        if (mEntityId != 0)
        {
            rw::math::vpu::Vector3 selectedPos = mCursorTransform.GetW();
            ILivingEntity *selectedEntity = TheSimulation::Get().GetLivingWorldManager().GetPedestrian(mEntityId);
            if (selectedEntity == NULL)
            {
                selectedEntity = TheSimulation::Get().GetLivingWorldManager().GetVehicle(mEntityId);
            }
            if (selectedEntity != NULL)
            {
                selectedPos = selectedEntity->GetPosition();
            }
            debugOverlay.DrawSphere(selectedPos, 2.0f, xcore::tRGBA::kWhite, xcore::tRGBA::kTransparent, 1);
        }
    }
}

// 0x82ACBCB0
rw::math::vpu::Matrix44Affine LivingWorldDebugHarness::GetTransform()
#line 147
{
    return mCursorTransform;
}

// 0x82ACBCF8
eTransformDebugMode LivingWorldDebugHarness::GetTransformMode()
#line 152
{
    return (eTransformDebugMode)(int)kTransformMode;
}

/**
  \brief Clears the selection and sets the select mode to None.
*/
// 0x82ACBD18
void LivingWorldDebugHarness::DropSelectedEntity()
#line 158
{
    if (mEntityId != 0)
    {
        kSelectMode.Set(kSelectMode_None);
        mEntityId = 0;
    }
}

/**
  \brief Makes the selected pedestrian's navigation seek.
*/
// 0x82AFAE90
void LivingWorldDebugHarness::ForceSeekForSelectedEntity()
#line 169
{
    if (mEntityId != 0)
    {
        Pedestrian *pedestrian = TheSimulation::Get().GetLivingWorldManager().GetPedestrian(mEntityId);
        if (pedestrian != NULL)
        {
            pedestrian->GetNavigation()->Seek(true);
        }
    }
}

} // namespace LivingWorld
} // namespace Sk8
