// (c) Electronic Arts. All Rights Reserved.
/// \file
/// DirectionIndicator: the arrow that points the player at a ped to follow or at a security guard (over
/// the ped while it is on screen, at the title-safe edge while it is off screen), and its console variables.

#include "fe_indicator.h"

#include "assets/gameassetmanager.h"
#include "assets/gameassets.h"
#include "generated/eventsys/messages/cmsgenabledirectionindicator.h"
#include "presentation/livingworld/livingworldpresentitymanager.h"
#include "presentation/livingworld/pedestrian/prespedestrian.h"
#include "presentation/presentation.h"
#include "rw/audio/core/private/pbase.h"
#include "rw/math/fpu/constants.h"

namespace Sk8 {
namespace FE {

/// The game asset manager singleton.
typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > TheGameAssetManager;

float DirectionIndicator::TEXTURE_WIDTH = 64.0f;
float DirectionIndicator::TEXTURE_HEIGHT = 64.0f;

#if 0 /* 10/10 link only: in 10/11 fe_minimap.cpp (earlier in fe_lib) defines Sk8::FE::STANDARD_UV */
const rw::math::vpu::Vector2 STANDARD_UV[4] = {
    rw::math::vpu::Vector2(0.0f, 0.0f),
    rw::math::vpu::Vector2(1.0f, 0.0f),
    rw::math::vpu::Vector2(1.0f, 1.0f),
    rw::math::vpu::Vector2(0.0f, 1.0f)
};
#endif

namespace {

cVarBoolRef kFEIndicatorEnabled("FE_DirectionIndicator", "kFEIndicatorEnabled", "Enable", true, NULL);
cVarFloatRef kFEIndicatorRadiusOffsetX("FE_DirectionIndicator", "kFEIndicatorRadiusOffsetX", "Radius X offset (compass)", 20.0f, -100.0f, 300.0f, NULL);
cVarFloatRef kFEIndicatorRadiusOffsetY("FE_DirectionIndicator", "kFEIndicatorRadiusOffsetY", "Radius Y offset (compass)", 20.0f, -100.0f, 300.0f, NULL);
cVarFloatRef kFEIndicatorSkaterOffsetY("FE_DirectionIndicator", "kFEIndicatorSkaterOffsetY", "Y Offset from target", 1.15f, 0.0f, 4.0f, NULL);
cVarFloatRef kFEIndicatorArrowMinAlpha("FE_DirectionIndicator", "kFEIndicatorArrowMinAlpha", "Arrow Alpha - far point", 0.5f, 0.0f, 1.0f, NULL);
cVarFloatRef kFEIndicatorMaxAlphaDistance("FE_DirectionIndicator", "kFEIndicatorMaxAlphaDistance", "Far point", 35.0f, 0.0f, 200.0f, NULL);
cVarFloatRef kFEIndicatorMinAlphaDistance("FE_DirectionIndicator", "kFEIndicatorMinAlphaDistance", "Near point", 8.0f, 0.0f, 200.0f, NULL);
cVarFloatRef kFEIndicatorSecurityGuardOffset("FE_DirectionIndicator", "kFEIndicatorSecurityGuardOffset", "Security guard Y offset", 0.72f, 0.0f, 4.0f, NULL);
cVarFloatRef kFEIndicatorBlinkPeriod("FE_DirectionIndicator", "kFEIndicatorBlinkPeriod", "Security guard blink period", 30.0f, 2.0f, 60.0f, NULL);

} // namespace

// 0x8380AAB8
/**
  \brief Starts hidden, with the follow and chase arrow textures and an 85% title-safe area.
*/
DirectionIndicator::DirectionIndicator()
: mMode(DIM_None),
  mPedId(0),
  mTick(0),
  mArrowAsset("minimap\\minimap_icons\\mini_icon_followarrow.Texture"),
  mChaseArrowAsset("minimap\\minimap_icons\\mini_icon_chaserarrow.Texture"),
  mTitleSafeFactor(0.85f)
{
}

// 0x8380AB40
/**
  \brief Destructor.
*/
DirectionIndicator::~DirectionIndicator()
{
}

// 0x8380AB48
/**
  \brief Takes the mode and ped from the message. Hiding and following always switch; a security guard
         warning or chase is ignored while an AI ped is followed.
  \param msg  The enable message.
*/
void DirectionIndicator::ReceiveMessage(const cMsgEnableDirectionIndicator &msg)
{
    eDirectionIndicatorMode mode = (eDirectionIndicatorMode)msg.GetMode();

    switch (mode)
    {
        case DIM_None:
        case DIM_AI:
            SwitchMode(mode, msg.GetId());
            break;

        case DIM_SecurityGuardWarn:
        case DIM_SecurityGuardChase:
            if (mMode == DIM_AI)
                break;

            SwitchMode(mode, msg.GetId());
            break;
    }
}

// 0x8380AC00
/**
  \brief Draws the arrow at the edge of the title-safe area, on an ellipse around the screen centre at the
         angle of the ped, rotated to point at it.
  \param angle     Screen angle of the ped from the centre (radians).
  \param distance  Distance to the ped (sets the opacity).
*/
void DirectionIndicator::RenderOffScreenArrow(const float angle, float distance)
{
    float widthmultiplier = 1.0f;

    const float screenWidth = Sk8::Render::GfxMan->GetScreenWidth() * widthmultiplier;
    const float screenHeight = Sk8::Render::GfxMan->GetScreenHeight();
    const float centerX = screenWidth / 2.0f;
    const float centerY = screenHeight / 2.0f;

    // The ellipse the arrow runs on: the title-safe half extents plus the console offsets.
    const float radiusX = (screenWidth * mTitleSafeFactor) / 2.0f + kFEIndicatorRadiusOffsetX;
    const float radiusY = (screenHeight * mTitleSafeFactor) / 2.0f + kFEIndicatorRadiusOffsetY;

    float outX = radiusX * rw::math::vpu::Cos(angle) + centerX;
    float outY = radiusY * rw::math::vpu::Sin(angle) + centerY;

    // Keep the whole arrow texture inside the title-safe area.
    outX = rw::math::vpu::Clamp(outX, centerX - (screenWidth * mTitleSafeFactor) / 2.0f + TEXTURE_WIDTH / 2.0f, centerX + (screenWidth * mTitleSafeFactor) / 2.0f - TEXTURE_WIDTH / 2.0f);
    outY = rw::math::vpu::Clamp(outY, centerY - (screenHeight * mTitleSafeFactor) / 2.0f + TEXTURE_HEIGHT / 2.0f, centerY + (screenHeight * mTitleSafeFactor) / 2.0f - TEXTURE_HEIGHT / 2.0f);

    tGameTextureAsset *asset = NULL;

    if (mMode == DIM_AI)
        asset = TheGameAssetManager::Get().GetRegistryObject<tGameTextureAsset>(mArrowAsset);
    else
        asset = TheGameAssetManager::Get().GetRegistryObject<tGameTextureAsset>(mChaseArrowAsset);

    if (asset == NULL)
        return;

    const float zDepth = 0.5f;

    // The arrow quad around its centre, then turned to point along the angle.
    rw::math::vpu::Vector4 points[4] = {
        rw::math::vpu::Vector4(-TEXTURE_WIDTH / 2.0f, -TEXTURE_HEIGHT / 2.0f, zDepth, 1.0f),
        rw::math::vpu::Vector4(TEXTURE_WIDTH / 2.0f, -TEXTURE_HEIGHT / 2.0f, zDepth, 1.0f),
        rw::math::vpu::Vector4(TEXTURE_WIDTH / 2.0f, TEXTURE_HEIGHT / 2.0f, zDepth, 1.0f),
        rw::math::vpu::Vector4(-TEXTURE_WIDTH / 2.0f, TEXTURE_HEIGHT / 2.0f, zDepth, 1.0f)
    };

    for (int i = 0; i < 4; ++i)
    {
        RotatePoint(points[i], angle + rw::math::HALF_PI);
    }

    Sk8::Render::eCAMERAIDX oldCamera = Sk8::Render::GfxMan->GetCurrentCameraIndex();

    Sk8::Render::GfxMan->SetCurrentCameraIndex(Sk8::Render::CAMERAIDX_ORTHO_SCREENSPACE);

    rw::math::vpu::Vector4 verts[4] = {
        rw::math::vpu::Vector4(outX + points[0].GetX().GetFloat(), outY + points[0].GetY().GetFloat(), zDepth, 1.0f),
        rw::math::vpu::Vector4(outX + points[1].GetX().GetFloat(), outY + points[1].GetY().GetFloat(), zDepth, 1.0f),
        rw::math::vpu::Vector4(outX + points[2].GetX().GetFloat(), outY + points[2].GetY().GetFloat(), zDepth, 1.0f),
        rw::math::vpu::Vector4(outX + points[3].GetX().GetFloat(), outY + points[3].GetY().GetFloat(), zDepth, 1.0f)
    };

    float alpha = GetAlpha(distance);

    Sk8::Render::SimpleDraw::Draw_QuadListTextured(4, verts, STANDARD_UV, asset->mTexture, xcore::tRGBA(1.0f, 1.0f, 1.0f, alpha));

    Sk8::Render::GfxMan->SetCurrentCameraIndex(oldCamera);
}

// 0x8380B390
/**
  \brief Draws the arrow pointing down at a screen position (its tip there, the quad above it).
  \param x         Screen x of the ped.
  \param y         Screen y of the ped.
  \param distance  Distance to the ped (sets the opacity).
*/
void DirectionIndicator::RenderOnScreenArrow(float x, float y, float distance)
{
    const float zDepth = 0.5f;

    tGameTextureAsset *asset = NULL;

    if (mMode == DIM_AI)
        asset = TheGameAssetManager::Get().GetRegistryObject<tGameTextureAsset>(mArrowAsset);
    else
        asset = TheGameAssetManager::Get().GetRegistryObject<tGameTextureAsset>(mChaseArrowAsset);

    if (asset == NULL)
        return;

    rw::math::vpu::Vector4 points[4] = {
        rw::math::vpu::Vector4(TEXTURE_WIDTH / 2.0f, 0.0f, zDepth, 1.0f),
        rw::math::vpu::Vector4(-TEXTURE_WIDTH / 2.0f, 0.0f, zDepth, 1.0f),
        rw::math::vpu::Vector4(-TEXTURE_WIDTH / 2.0f, -TEXTURE_HEIGHT, zDepth, 1.0f),
        rw::math::vpu::Vector4(TEXTURE_WIDTH / 2.0f, -TEXTURE_HEIGHT, zDepth, 1.0f)
    };

    Sk8::Render::eCAMERAIDX oldCamera = Sk8::Render::GfxMan->GetCurrentCameraIndex();

    Sk8::Render::GfxMan->SetCurrentCameraIndex(Sk8::Render::CAMERAIDX_ORTHO_SCREENSPACE);

    rw::math::vpu::Vector4 verts[4] = {
        rw::math::vpu::Vector4(x + points[0].GetX().GetFloat(), y + points[0].GetY().GetFloat(), zDepth, 1.0f),
        rw::math::vpu::Vector4(x + points[1].GetX().GetFloat(), y + points[1].GetY().GetFloat(), zDepth, 1.0f),
        rw::math::vpu::Vector4(x + points[2].GetX().GetFloat(), y + points[2].GetY().GetFloat(), zDepth, 1.0f),
        rw::math::vpu::Vector4(x + points[3].GetX().GetFloat(), y + points[3].GetY().GetFloat(), zDepth, 1.0f)
    };

    float alpha = GetAlpha(distance);

    Sk8::Render::SimpleDraw::Draw_QuadListTextured(4, verts, STANDARD_UV, asset->mTexture, xcore::tRGBA(1.0f, 1.0f, 1.0f, alpha));

    Sk8::Render::GfxMan->SetCurrentCameraIndex(oldCamera);
}

// 0x8380B7A8
/**
  \brief Rotates a point's x and y about the origin.
  \param point  The point (z and w unchanged).
  \param angle  Rotation in radians.
*/
void DirectionIndicator::RotatePoint(rw::math::vpu::Vector4 &point, float angle)
{
    float x = point.GetX() * rw::math::vpu::Cos(angle) - point.GetY() * rw::math::vpu::Sin(angle);
    float y = point.GetY() * rw::math::vpu::Cos(angle) + point.GetX() * rw::math::vpu::Sin(angle);

    point.SetX(x);
    point.SetY(y);
}

// 0x8380B930
/**
  \brief The arrow's opacity: a warning guard's arrow pulses (cosine over the blink period); otherwise it is
         opaque up to the near point, fades linearly to the minimum alpha at the far point and stays there.
  \param distance  Distance to the ped.
  \return          The alpha, 0 to 1.
*/
float DirectionIndicator::GetAlpha(float distance) const
{
    float alpha = 1.0f;

    if (mMode == DIM_SecurityGuardWarn)
    {
        alpha = (rw::math::vpu::Cos(mTick / kFEIndicatorBlinkPeriod * (2.0f * rw::math::PI)) + 1.0f) * 0.5f;
    }
    else if (distance < kFEIndicatorMinAlphaDistance)
    {
        alpha = 1.0f;
    }
    else if (distance >= kFEIndicatorMinAlphaDistance && distance < kFEIndicatorMaxAlphaDistance)
    {
        float percent = (kFEIndicatorMaxAlphaDistance - distance) / (kFEIndicatorMaxAlphaDistance - kFEIndicatorMinAlphaDistance);
        alpha = kFEIndicatorArrowMinAlpha + percent * (1.0f - kFEIndicatorArrowMinAlpha);
    }
    else
    {
        alpha = kFEIndicatorArrowMinAlpha;
    }

    return alpha;
}

// 0x8380BB40
/**
  \brief Finds the target (the second skater for DIM_AI, the guard ped raised by the guard offset
         otherwise), projects it to the screen and draws the on-screen arrow over it when it is in front of
         the camera and inside the title-safe area, else the off-screen arrow at the angle between the camera
         heading and the direction to it.
  \param dT  Elapsed time (unused).
*/
void DirectionIndicator::Render(unsigned int dT)
{
    if (!kFEIndicatorEnabled || mMode == DIM_None)
        return;

    ++mTick;

    Sk8::Presentation *presentation = Sk8::Presentation::Get();
    if (presentation == NULL)
        return;

    const Sk8::SkaterPresentation &skater_pres = presentation->GetSkaterPresentation();
    unsigned int local_player_index = skater_pres.GetLocalPlayerIndex();
    if (local_player_index == -1)
        return;

    const Sk8::CameraPresentation &camera_pres = presentation->GetCameraPresentation();
    rw::math::vpu::Vector3 skaterPos;
    rw::math::vpu::Vector3 debugPos;

    if (mMode == DIM_AI)
    {
        if (skater_pres.GetSkaterCount() < 2)
            return;

        // The followed AI is always skater 1.
        const unsigned int aiPlayerIndex = 1;
        skaterPos = skater_pres.GetHipsPos(aiPlayerIndex);
        debugPos = skaterPos;
    }
    else if (mMode == DIM_SecurityGuardWarn || mMode == DIM_SecurityGuardChase)
    {
        const Sk8::cLivingWorldPresEntityManager &lwEntityPres = presentation->GetLivingWorldPresentation().GetEntityManager();
        const Sk8::cPresPedestrian *pPed = lwEntityPres.GetPresPedestrian(mPedId);

        if (pPed == NULL)
            return;

        const rw::math::vpu::Matrix44 &pedMatrix = pPed->GetLocalToWorldMatrix();
        skaterPos = pedMatrix.GetRow(3);
        debugPos = skaterPos;

        skaterPos.SetY(skaterPos.GetY().GetFloat() + kFEIndicatorSecurityGuardOffset);
    }

    rw::math::vpu::Vector3 localPlayerPos = skater_pres.GetHipsPos(local_player_index);
    rw::math::vpu::Vector3 disp = skaterPos - localPlayerPos;
    const float distance = rw::math::vpu::Magnitude(disp);

    rw::math::vpu::Vector4 skaterPos4(skaterPos, 1.0f);
    skaterPos4.SetY(skaterPos.GetY().GetFloat() + kFEIndicatorSkaterOffsetY);

    float screenX = 0.0f, screenY = 0.0f;
    Sk8::Render::PostFX &postFX = Sk8::Render::RenderMan::Get()->GetPostFX();
    float zdepth = postFX.CalculateScreenPos(screenX, screenY, skaterPos4, Sk8::Render::CAMERAIDX_GAMEVIEWPORT1);

    if (zdepth > 0.0f && IsInTitleSafe(screenX, screenY))
    {
        RenderOnScreenArrow(screenX, screenY, distance);
    }
    else
    {
        // Angle between the flattened camera heading and the flattened direction to the target; the sign
        // of the cross product's y picks the side.
        rw::math::vpu::Vector3 lookAt = camera_pres.GetHeading();

        lookAt.SetY(0.0f);
        disp.SetY(0.0f);

        lookAt = rw::math::vpu::Normalize(lookAt);
        disp = rw::math::vpu::Normalize(disp);

        rw::math::vpu::Vector3 cross = rw::math::vpu::Cross(lookAt, disp);

        float angle = rw::math::vpu::ACos(rw::math::vpu::Clamp(rw::math::vpu::Dot(lookAt, disp), rw::math::vpu::VecFloat(-1.0f), rw::math::vpu::VecFloat(1.0f)));
        float dir = cross.GetY().GetFloat() > 0.0f ? -1.0f : 1.0f;
        angle = dir * angle - rw::math::HALF_PI;

        RenderOffScreenArrow(angle, distance);
    }
}

// 0x8380BFE8
/**
  \brief Whether a screen position is inside the title-safe area.
  \param screenX  Screen x.
  \param screenY  Screen y.
*/
bool DirectionIndicator::IsInTitleSafe(float screenX, float screenY) const
{
    float widthmultiplier = 1.0f;

    const float screenWidth = Sk8::Render::GfxMan->GetScreenWidth() * widthmultiplier;
    const float screenHeight = Sk8::Render::GfxMan->GetScreenHeight();
    const float centerX = screenWidth / 2.0f;
    const float centerY = screenHeight / 2.0f;
    const float radiusX = (screenWidth * mTitleSafeFactor) / 2.0f;
    const float radiusY = (screenHeight * mTitleSafeFactor) / 2.0f;

    return screenX >= centerX - radiusX && screenX <= centerX + radiusX
        && screenY >= centerY - radiusY && screenY <= centerY + radiusY;
}

// 0x8380C178
/**
  \brief Sets the mode and the ped pointed at.
  \param mode   The new mode.
  \param pedId  The ped.
*/
void DirectionIndicator::SwitchMode(eDirectionIndicatorMode mode, unsigned int pedId)
{
    mMode = mode;
    mPedId = pedId;
}

} // namespace FE
} // namespace Sk8
