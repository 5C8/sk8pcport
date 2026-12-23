// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::AptRenderingIntegration: Apt's rendering callbacks for the front end (colour transform, vertex matrix,
/// shapes with depth masks, strings, custom controls) and the rendering of the Apt screens.

#include "aptrenderingintegration.h"

#include "aptanimation.h"
#include "aptconstants.h"
#include "aptintegration.h"
#include "apt.h"
#include "AptStd/aptcxform.h"
#include "fe/fe.h"
#if 0 /* 10/10 link only: absent from sk8_na_zd 10/11 (no HUD2) */
#include "fe/hud2/ihudcomponent.h"
#endif
#include "fe/sk8aptstring.h"
#include "render/debugobjects.h"
#include "render/graphicsman.h"   // ViewCamera::ScreenAspect (PC)
#include "render/simpledraw.h"
#include "rw/math/vpu/detail/constants_operation_inline.h"
#include "rw/math/vpu/detail/vector4_type_inline.h"

#include <string.h>
#include <xtl.h>
#if !defined(EA_PLATFORM_XENON)
#include <time.h>
#include "fe/fe.h"
// Apt's update and render ticks (Apt.cpp), for SK8_FE_INPUT_TRACE.
extern int gnCurrUpdateTick;
extern int gnCurrRenderTick;
#endif

// The #line directives put each assert and print on the line the binary passes as __LINE__.

// 0x841FD800: dynamic initializer
/// Draw Apt's shapes.
static cVarBoolRef kRenderApt("Render_Settings", "kRenderApt", "Render Apt", true, NULL);
// 0x841FD858: dynamic initializer
/// Draw the title safe border over the front end.
static cVarBoolRef kRenderTitleSafe("FE", "kRenderTitleSafe", "Display Title Safe Border", false, NULL);

typedef cStateHandle<cDepthStateDefinition, renderengine::DepthStencilState>::AutoSetAndRestore AutoDepthState;
typedef cStateHandle<cBlendStateDefinition, renderengine::BlendState>::AutoSetAndRestore AutoBlendState;
typedef cStateHandle<cRasterizerStateDefinition, renderengine::RasterizerState>::AutoSetAndRestore AutoRasterizerState;
typedef SingletonHolder<Sk8::FE::FrontEndManager, DynamicMemorySingletonTypeTraits<Sk8::FE::FrontEndManager> > TheFrontEndManager;

/// Time step (ms) the custom controls (mini map, picture) are rendered with.
enum { kCustomControlRenderTime = 20 };

/// Share of the screen inside the title safe border.
#define TITLE_SAFE_FACTOR 0.85f

namespace Sk8 {
namespace FE {

#if !defined(EA_PLATFORM_XENON)
namespace {

/// The part of the stage (its coordinates) the Apt screens camera shows on the screen.
void VisibleStagePC(float &left, float &top, float &width, float &height)
{
    const float aspect = Sk8::Render::ViewCamera::ScreenAspect();
    if (aspect >= kAptScreenWidth / kAptScreenHeight)
    {
        width = kAptScreenHeight * aspect;
        height = kAptScreenHeight;
    }
    else
    {
        width = AptRenderingIntegration::IsWidescreen() ? kAptScreenWidth : kAptScreenHeight * 1.33333337f;
        height = width / aspect;
    }
    left = (kAptScreenWidth - width) * 0.5f;
    top = (kAptScreenHeight - height) * 0.5f;
}

/// PC (docs/video_settings.md): the stage keeps its proportions on any screen. Wider than 16:9: the whole 1280x720
/// stage centred with more of it to the sides (the HUD's edge elements move out with the edge offset,
/// FrontEndManager::SetScreenSize). Narrower: the stage's 16:9 width (widescreen) or its 4:3 middle (4:3 layout)
/// across the screen, with more above and below. Also after a live render size change (Render).
void SetupScreensCameraPC()
{
    Sk8::Render::ViewCamera &aptCamera = Sk8::Render::GfxMan->GetCamera(Sk8::Render::CAMERAIDX_APT_SCREENSCAMERA);
    float left, top, width, height;
    VisibleStagePC(left, top, width, height);
    aptCamera.SetOrthoMatrix(left, left + width, top, top + height, 0.0f, 1.0f);
}

/// The affine part of Apt's current vertex matrix (SetVertexMatrix).
float sAptA = 1.0f, sAptB = 0.0f, sAptC = 0.0f, sAptD = 1.0f, sAptTx = 0.0f, sAptTy = 0.0f;

/// The shape's bounds on the stage (Apt's current vertex matrix).
void ShapeBoundsPC(AptShape *pShape, float &minX, float &maxX, float &minY, float &maxY)
{
    minX = 1e30f, maxX = -1e30f, minY = 1e30f, maxY = -1e30f;
    for (int u = 0; u < pShape->GetNumUnits(); ++u)
    {
        AptRenderingUnit *unit = pShape->GetRenderingUnit(u);
        if (unit == NULL)
        {
            continue;
        }
        for (int s = 0; s < unit->PcStripCount(); ++s)
        {
            const tAptVectorStrip *strip = unit->PcStrip(s);
            for (int v = 0; strip != NULL && v < strip->NumVerts; ++v)
            {
                const float x = strip->pPositions[v].GetX();
                const float y = strip->pPositions[v].GetY();
                const float sx = sAptA * x + sAptC * y + sAptTx;
                const float sy = sAptB * x + sAptD * y + sAptTy;
                minX = sx < minX ? sx : minX;
                maxX = sx > maxX ? sx : maxX;
                minY = sy < minY ? sy : minY;
                maxY = sy > maxY ? sy : maxY;
            }
        }
    }
}

/// PC: the movies hide some pieces by parking them just past the screen's edge, where the console's TV overscan cut
/// off what still reached in (the trick display's action prompt, "ENTER STATION" / "SPOT INFORMATION": its torn
/// paper stays 23 stage pixels inside the left edge, at the left of the 21:9 screen with the HUD spread). The PC
/// shows the whole picture, so a shape that is more than half past an edge of the screen and reaches no further in
/// than the overscan (a tenth of the stage height) is not drawn. Panels, splats and vignettes that run off an
/// edge reach further in or lie mostly inside; a full-screen shape is never more than half outside.
bool ParkedOffScreenPC(AptShape *pShape)
{
    float l, t, w, h;
    VisibleStagePC(l, t, w, h);
    float minX, maxX, minY, maxY;
    ShapeBoundsPC(pShape, minX, maxX, minY, maxY);
    const float overscan = kAptScreenHeight * 0.1f;
    const float cx = (minX + maxX) * 0.5f, cy = (minY + maxY) * 0.5f;
    return (cx < l && maxX <= l + overscan) || (cx > l + w && minX >= l + w - overscan) ||
           (cy < t && maxY <= t + overscan) || (cy > t + h && minY >= t + h - overscan);
}

/// PC, a screen of another shape than the 16:9 stage: a shape that covers the stage's whole width (height) - the
/// full-screen backgrounds, dim overlays, fades, letterbox bars and vignettes of the menus and the HUD - is
/// stretched across the screen's whole width (height), the way the console's 4:3 screens get the stage's full
/// backgrounds; everything else (text, buttons, panels) stays in the centred stage. Returns the matrix to draw with
/// (`base`, Apt's vertex matrix, or `out`).
const rw::math::vpu::Matrix44 &StretchFullScreenShape(AptShape *pShape, const rw::math::vpu::Matrix44 &base,
                                                      rw::math::vpu::Matrix44 &out)
{
    float visibleL, visibleT, visibleW, visibleH;
    VisibleStagePC(visibleL, visibleT, visibleW, visibleH);
    const bool wider = visibleW > kAptScreenWidth + 1.0f;
    const bool taller = visibleH > kAptScreenHeight + 1.0f;
    if (!wider && !taller)
    {
        return base;
    }

    float minX, maxX, minY, maxY;
    ShapeBoundsPC(pShape, minX, maxX, minY, maxY);
    float a = sAptA, b = sAptB, c = sAptC, d = sAptD, tx = sAptTx, ty = sAptTy;
    bool changed = false;
    // A few stage pixels of slack: the front end's paper vignette overlay (main menu, sidekick, options) drifts by up
    // to 2.5 pixels across and 4.75 down and up; with a 2-pixel slack it left the screen's sides for part of the
    // drift and stayed in the 16:9 middle, a lighter band with hard edges at 21:9 (user report).
    const float slack = 8.0f;
    if (wider && minX <= slack && maxX >= kAptScreenWidth - slack)
    {
        const float k = visibleW / kAptScreenWidth, cx = kAptScreenWidth * 0.5f;
        a *= k;
        c *= k;
        tx = cx + (tx - cx) * k;
        changed = true;
    }
    if (taller && minY <= slack && maxY >= kAptScreenHeight - slack)
    {
        const float k = visibleH / kAptScreenHeight, cy = kAptScreenHeight * 0.5f;
        b *= k;
        d *= k;
        ty = cy + (ty - cy) * k;
        changed = true;
    }
    if (!changed)
    {
        return base;
    }
    out.Set(a, b, 0.0f, 0.0f,
            c, d, 0.0f, 0.0f,
            0.0f, 0.0f, 1.0f, 0.0f,
            tx, ty, 0.0f, 1.0f);
    return out;
}

} // namespace
#endif

// 0x841FD8B0: dynamic initializer
/// Colour multiplier of Apt's current colour transform.
xcore::tRGBA AptRenderingIntegration::ColourScale;
// 0x841FD8D8: dynamic initializer
/// Colour offset of Apt's current colour transform.
xcore::tRGBA AptRenderingIntegration::ColourTranslate;
// 0x841FD900: dynamic initializer
/// Apt's current vertex matrix.
rw::math::vpu::Matrix44 AptRenderingIntegration::VertexMatrix = rw::math::vpu::GetMatrix44_Zero();
// 0x841FD928: dynamic initializer
/// Depth of Apt's geometry.
float AptRenderingIntegration::ZDepth = kDepthGeoNormal;
// 0x841FD948: dynamic initializer
/// Background colour of the Apt movie (SetBackgroundColour).
xcore::tRGBA AptRenderingIntegration::BackgroundColour(xcore::tRGBA::kBlack);

/**
  \brief Resets the colour transform and sets up the Apt screens' orthographic camera: the whole 1280x720 stage,
         or its 4:3 middle on a 4:3 screen.
*/
// 0x837B95C0
AptRenderingIntegration::AptRenderingIntegration()
{
    AptRenderingIntegration::ColourScale = xcore::tRGBA::kWhite;
    AptRenderingIntegration::ColourTranslate = xcore::tRGBA::kTransparent;

    Sk8::Render::ViewCamera &aptCamera = Sk8::Render::GfxMan->GetCamera(Sk8::Render::CAMERAIDX_APT_SCREENSCAMERA);
    aptCamera.SetType(Sk8::Render::CAMERA_TYPE_ORTHO);
    aptCamera.SetViewMatrix(rw::math::vpu::GetMatrix44_Identity());

#if !defined(EA_PLATFORM_XENON)
    SetupScreensCameraPC();
    return;
#endif
    if (AptRenderingIntegration::IsWidescreen())
    {
        aptCamera.SetOrthoMatrix(0.0f, kAptScreenWidth, 0.0f, kAptScreenHeight, 0.0f, 1.0f);
    }
    else
    {
        float fourByThreeWidth = kAptScreenHeight * 1.33333337f;
        float left = (kAptScreenWidth - fourByThreeWidth) / 2.0f;
        float right = left + fourByThreeWidth;
        aptCamera.SetOrthoMatrix(left, right, 0.0f, kAptScreenHeight, 0.0f, 1.0f);
    }
}

// 0x837B9758
AptRenderingIntegration::~AptRenderingIntegration()
{
}

/**
  \brief Installs the rendering callbacks in Apt's user functions (no point hit test).
*/
// 0x837B9770
void AptRenderingIntegration::ApplyRenderingCallbacks(AptUserFunctions *pUserFunctions)
{
    pUserFunctions->pfnSetColourTransform = SetColourTransform;
    pUserFunctions->pfnSetVertexMatrix = SetVertexMatrix;
    pUserFunctions->pfnSetBackgroundColour = SetBackgroundColour;
    pUserFunctions->pfnLoadRenderingUnit = LoadRenderingUnit;
    pUserFunctions->pfnFreeRenderingUnit = FreeRenderingUnit;
    pUserFunctions->pfnDrawRenderingUnit = DrawRenderingUnit;
    pUserFunctions->pfnCustomControlRender = CustomControlRender;
    pUserFunctions->pfnCustomControlUpdate = CustomControlUpdate;
    pUserFunctions->pfnDrawString = DrawString;
    pUserFunctions->pfnGetStageHeight = GetStageHeight;
    pUserFunctions->pfnGetStageWidth = GetStageWidth;
    pUserFunctions->pfnPointHitTest = NULL;
}

/**
  \brief Apt's colour transform callback: keeps its scale and translation (Apt's ARGB order) as RGBA colours.
*/
// 0x837B9838
void AptRenderingIntegration::SetColourTransform(AptCXForm *pCXForm)
{
    float scale[4];
    pCXForm->scale.CopyToFloatArray4(scale);
    AptRenderingIntegration::ColourScale = xcore::tRGBA(scale[1], scale[2], scale[3], scale[0]);

    float translate[4];
    pCXForm->translate.CopyToFloatArray4(translate);
    AptRenderingIntegration::ColourTranslate = xcore::tRGBA(translate[1], translate[2], translate[3], translate[0]);
}

/**
  \brief Apt's vertex matrix callback.
*/
// 0x837B98C8
void AptRenderingIntegration::SetVertexMatrix(AptMatrix *pMatrix)
{
    AptIntegration::SetAptMatrix(AptRenderingIntegration::VertexMatrix, pMatrix);
#if !defined(EA_PLATFORM_XENON)
    sAptA = pMatrix->a;
    sAptB = pMatrix->b;
    sAptC = pMatrix->c;
    sAptD = pMatrix->d;
    sAptTx = pMatrix->tx;
    sAptTy = pMatrix->ty;
#endif
}

/**
  \brief Apt's background colour callback.
*/
// 0x837B98F8
void AptRenderingIntegration::SetBackgroundColour(unsigned int colour)
{
    AptRenderingIntegration::BackgroundColour = AptIntegration::ConvertColour(colour);
}

/**
  \brief Apt's callback to load a rendering unit: the geometry shape of the movie.
  \param userData  The movie's AptAnimation.
  \param nID       The shape's number.
  \return          The AptShape.
*/
// 0x837B9938
void *AptRenderingIntegration::LoadRenderingUnit(void *userData, int nID)
{
    AptAnimation *pAnimation = (AptAnimation *)userData;

#line 108
    AptShape *pShape = pAnimation->GetGEO(nID);
    XCORE_ASSERT(pShape->GetType() == eAptShapeType_Geometry);
    return pShape;
}

/**
  \brief Apt's callback to free a rendering unit: the shapes belong to their animation, nothing is freed.
*/
// 0x837B99A8
void AptRenderingIntegration::FreeRenderingUnit(void *renderingUnit)
{
#line 118
    XCORE_ASSERT(renderingUnit);
}

/**
  \brief Apt's callback to draw a shape: normally depth-tested and alpha blended; a mask is written into the depth
         buffer only (depth kDepthMask, so later shapes outside it fail the depth test) and removed by clearing the
         depth buffer.
  \param renderingUnit   The AptShape.
  \param eMaskOperation  Draw, add a mask or remove a mask.
*/
// 0x837B99F0
void AptRenderingIntegration::DrawRenderingUnit(void *renderingUnit, AptMaskRenderOperation eMaskOperation, int nMaskDepth)
{
    // Number of masks in effect (one mask at a time works with the depth buffer).
    static int maskCount = 0;

    if (!kRenderApt)
    {
        return;
    }

#line 133
    XCORE_ASSERT(renderingUnit);
    AptShape *pShape = (AptShape *)renderingUnit;

#if !defined(EA_PLATFORM_XENON)
    rw::math::vpu::Matrix44 stretched;
    const rw::math::vpu::Matrix44 &shapeMatrix = StretchFullScreenShape(pShape, AptRenderingIntegration::VertexMatrix, stretched);
#else
    const rw::math::vpu::Matrix44 &shapeMatrix = AptRenderingIntegration::VertexMatrix;
#endif

    switch (eMaskOperation)
    {
    case AptMaskRenderOperation_None:
#if !defined(EA_PLATFORM_XENON)
        if (ParkedOffScreenPC(pShape))
        {
            break;
        }
#endif
        {
            AutoDepthState currDepthState(States::ZTestEnable_ZWriteDisable);
            AutoBlendState currBlendState(States::CSrcSrcAlpha_CDestInvSrcAlpha_Add);
            pShape->Draw(shapeMatrix, AptRenderingIntegration::ColourScale, AptRenderingIntegration::ColourTranslate, false, 0.0f);
        }
        break;

    case AptMaskRenderOperation_Add:
        maskCount++;

        if (maskCount > 1)
        {
#line 165
            XCORE_PRINT("FE", "NESTED MASK - this likely wont work\n");
        }

        AptRenderingIntegration::clearToDepth(kDepthMask);

        {
            // Depth only: the colour buffer stays as it is.
            AutoDepthState currDepthState(States::ZTestDisable_ZWriteEnable);
            AutoBlendState currBlendState(States::CSrcZero_CDestOne_ASrcZero_ADestOne);
            pShape->Draw(shapeMatrix, AptRenderingIntegration::ColourScale, AptRenderingIntegration::ColourTranslate, false, 0.0f);
        }
        break;

    case AptMaskRenderOperation_Subtract:
        maskCount--;

        if (maskCount < 0)
        {
#line 203
            XCORE_PRINT("FE", "Something broke with masks... talk to Russell\n");
        }

        AptRenderingIntegration::clearToDepth(kDepthMaskClear);
        break;

    default:
#line 213
        XCORE_ASSERT(0);
        break;
    }
}

/**
  \brief Apt's callback to draw a string (depth-tested and written, alpha blended).
  \param string  The SkateAptString.
*/
// 0x837B9C70
void AptRenderingIntegration::DrawString(void *string, AptMaskRenderOperation eMaskOperation, int nMaskDepth)
{
    SkateAptString *pString = (SkateAptString *)string;

    AutoDepthState currDepthState(States::ZTestEnable_ZWriteEnable);
    AutoBlendState currBlendState(States::CSrcSrcAlpha_CDestInvSrcAlpha_Add);
    pString->Draw(AptRenderingIntegration::VertexMatrix, AptRenderingIntegration::ColourScale, AptRenderingIntegration::ColourTranslate, false, 0.0f);
}

/**
  \brief Draws a rectangle over the whole stage.
  \param zDepth  Its depth.
  \param colour  Its colour.
*/
// 0x837B9D08
void AptRenderingIntegration::drawFullScreenRect(float zDepth, xcore::tRGBA colour)
{
#if !defined(EA_PLATFORM_XENON)
    // PC: the whole screen, also where it shows more than the 16:9 stage (the same rectangle at 16:9).
    float l, t, w, h;
    VisibleStagePC(l, t, w, h);
    const bool wider = w > kAptScreenWidth + 1.0f, taller = h > kAptScreenHeight + 1.0f;
    const float x0 = wider ? l : 0.0f, x1 = wider ? l + w : kAptScreenWidth;
    const float y0 = taller ? t : 0.0f, y1 = taller ? t + h : kAptScreenHeight;
    rw::math::vpu::Vector4 verts[4] =
    {
        rw::math::vpu::Vector4(x0, y0, zDepth, 1.0f),
        rw::math::vpu::Vector4(x1, y0, zDepth, 1.0f),
        rw::math::vpu::Vector4(x1, y1, zDepth, 1.0f),

        rw::math::vpu::Vector4(x0, y1, zDepth, 1.0f)
    };
#else
    rw::math::vpu::Vector4 verts[4] =
    {
        rw::math::vpu::Vector4(0.0f, 0.0f, zDepth, 1.0f),
        rw::math::vpu::Vector4(kAptScreenWidth, 0.0f, zDepth, 1.0f),
        rw::math::vpu::Vector4(kAptScreenWidth, kAptScreenHeight, zDepth, 1.0f),

        rw::math::vpu::Vector4(0.0f, kAptScreenHeight, zDepth, 1.0f)
    };
#endif

    Sk8::Render::SimpleDraw::Draw_QuadList(4, verts, colour);
}

/**
  \brief Clears the depth buffer to a depth.
*/
// 0x837B9E30
void AptRenderingIntegration::clearToDepth(float depth)
{
    renderengine::ClearDepthStencilParameters clearDepthStencilParams;
    clearDepthStencilParams.SetDepth(depth);
    renderengine::Device::Clear(clearDepthStencilParams);
}

/**
  \brief Apt's custom control update callback (nothing to do).
  \return  true.
*/
// 0x837B9E70
bool AptRenderingIntegration::CustomControlUpdate(void *renderingUnit)
{
    return true;
}

/**
  \brief Apt's callback to render a custom control: the HUD mini map, the front end picture (szTarget), or the
         create-a-character or trick tutorial scene (rendered with the game camera, then the depth buffer cleared
         for the rest of the screen).
  \param szType    The control's type name.
  \param szTarget  The picture's target (PictureComponent).
*/
// 0x837B9E80
void AptRenderingIntegration::CustomControlRender(char *szType, char *szTarget, void *renderingUnit, const char *szCustomProperties, AptMaskRenderOperation eMaskOperation, int nMaskDepth)
{
    if (strcmp(szType, "MiniMapComponent") == 0)
    {
        // f 0x82403FBC (10/11): FrontEndMiniMap::Render (10/10: the HUD2 MiniMap component's Render).
        TheFrontEndManager::Get().GetMiniMap()->Render(kCustomControlRenderTime, AptRenderingIntegration::VertexMatrix);
    }
    else if (strcmp(szType, "PictureComponent") == 0)
    {
        AutoBlendState currBlendState(States::CSrcSrcAlpha_CDestInvSrcAlpha_Add);
        AutoDepthState currDepthState(States::ZTestDisable_ZWriteDisable);
        TheFrontEndManager::Get().GetPicture()->Render(kCustomControlRenderTime, AptRenderingIntegration::VertexMatrix, szTarget);
    }
    else if (strcmp(szType, "CaCComponent") == 0)
    {
        Sk8::Render::GfxMan->SetCurrentCameraIndex(Sk8::Render::CAMERAIDX_GAMEVIEWPORT1);
        Sk8::Render::RenderMan::Get()->GetRenderView(Sk8::Render::eFESceneView).Render();
        AptRenderingIntegration::clearToDepth(kDepthMaskClear);
        Sk8::Render::GfxMan->SetCurrentCameraIndex(Sk8::Render::CAMERAIDX_APT_SCREENSCAMERA);
    }
    else if (strcmp(szType, "TrickComponent") == 0)
    {
        Sk8::Render::GfxMan->SetCurrentCameraIndex(Sk8::Render::CAMERAIDX_GAMEVIEWPORT1);
        Sk8::Render::RenderMan::Get()->GetRenderView(Sk8::Render::eTrickTutorialView).Render();
        AptRenderingIntegration::clearToDepth(kDepthMaskClear);
        Sk8::Render::GfxMan->SetCurrentCameraIndex(Sk8::Render::CAMERAIDX_APT_SCREENSCAMERA);
    }
}

/**
  \return  The stage height Apt asks for (the binary returns the stage width, 1280).
*/
// 0x837BA090
float AptRenderingIntegration::GetStageHeight()
{
    return kAptScreenWidth;
}

/**
  \return  The stage width Apt asks for (the binary returns the stage height, 720).
*/
// 0x837BA0A0
float AptRenderingIntegration::GetStageWidth()
{
    return kAptScreenHeight;
}

// 0x837BA0B0
bool AptRenderingIntegration::IsWidescreen()
{
    return Sk8::Render::GfxMan->IsWidescreen();
}

// 0x837BA0E0
unsigned int AptRenderingIntegration::GetScreenWidth()
{
    return Sk8::Render::GfxMan->GetScreenWidth();
}

// 0x837BA110
unsigned int AptRenderingIntegration::GetScreenHeight()
{
    return Sk8::Render::GfxMan->GetScreenHeight();
}

/**
  \brief Fills the stage with the movie's background colour.
*/
// 0x837BA140
void AptRenderingIntegration::RenderBackground()
{
    Sk8::Render::GfxMan->SetCurrentCameraIndex(Sk8::Render::CAMERAIDX_APT_SCREENSCAMERA);

    AutoDepthState currDepthState(States::ZTestDisable_ZWriteDisable);
    AutoBlendState currBlendState(States::CSrcSrcAlpha_CDestInvSrcAlpha_Add);
    AutoRasterizerState currRastState(States::RasterizerState_Solid);
    AptRenderingIntegration::drawFullScreenRect(kDepthGeoNormal, AptRenderingIntegration::BackgroundColour);
}

/**
  \brief Draws the title safe border (85% of the screen) in green when kRenderTitleSafe is on.
*/
// 0x837BA1F8
void AptRenderingIntegration::RenderTitleSafeBox()
{
    if (kRenderTitleSafe)
    {
        float titleSafeFactor = TITLE_SAFE_FACTOR;
        float depth = 0.5f;

        float screenWidth = (float)Sk8::Render::GfxMan->GetScreenWidth();
        float screenHeight = (float)Sk8::Render::GfxMan->GetScreenHeight();

        float titleSafeWidth = screenWidth * titleSafeFactor;
        float titleSafeHeight = screenHeight * titleSafeFactor;

        float xOffset = (screenWidth - titleSafeWidth) / 2.0f;
        float yOffset = (screenHeight - titleSafeHeight) / 2.0f;

        rw::math::vpu::Vector4 topLeft(xOffset, yOffset, depth, 1.0f);
        rw::math::vpu::Vector4 topRight(xOffset + titleSafeWidth, yOffset, depth, 1.0f);
        rw::math::vpu::Vector4 botRight(xOffset + titleSafeWidth, yOffset + titleSafeHeight, depth, 1.0f);
        rw::math::vpu::Vector4 botLeft(xOffset, yOffset + titleSafeHeight, depth, 1.0f);

        // The four edges as a line list.
        rw::math::vpu::Vector4 verts[8] =
        {
            topLeft, topRight,
            topRight, botRight,
            botRight, botLeft,
            botLeft, topLeft
        };

        AutoDepthState currDepthState(States::ZTestDisable_ZWriteDisable);
        AutoBlendState currBlendState(States::CSrcSrcAlpha_CDestInvSrcAlpha_Add);

        Sk8::Render::GfxMan->SetCurrentCameraIndex(Sk8::Render::CAMERAIDX_ORTHO_SCREENSPACE);
        Sk8::Render::SimpleDraw::Draw_LineList(8, verts, xcore::tRGBA::kGreen);
    }
}

/**
  \brief Renders the Apt screens (after clearing the depth buffer), then the title safe border.
  \param dT  The time since the last render.
*/
// 0x837BA4A0
void AptRenderingIntegration::Render(unsigned int dT)
{
    PIXBeginNamedEvent(0xFFFFFFFF, "Apt\n");

#if !defined(EA_PLATFORM_XENON)
    // A live render size change (render/pc_resize.cpp): the screens' and the movies' cameras follow.
    {
        static unsigned int seenGeneration = 0;
        const unsigned int generation = Sk8::Render::ViewCamera::RenderSizeGeneration();
        if (generation != seenGeneration)
        {
            seenGeneration = generation;
            SetupScreensCameraPC();
            Sk8::Render::GfxMan->GetCamera(Sk8::Render::CAMERAIDX_APT_MOVIECAMERA).SetOrthoMatrix(
                0.0f, (float)Sk8::Render::GfxMan->GetScreenWidth(), 0.0f, (float)Sk8::Render::GfxMan->GetScreenHeight(), 0.0f, 1.0f);
        }
    }
#endif
    Sk8::Render::GfxMan->SetCurrentCameraIndex(Sk8::Render::CAMERAIDX_APT_SCREENSCAMERA);

    AptRenderingIntegration::clearToDepth(kDepthMaskClear);

    AutoRasterizerState currRastState(States::RasterizerState_Solid);

#if !defined(EA_PLATFORM_XENON)
    // PC: draw the newest frame Apt's update has finished. AptRender advances its render tick by dT and clamps it to
    // the update tick; the PC's render runs at the display rate with whole-millisecond dTs that add up to less than
    // the update's 16 ms steps (measured ~880 ms per second), so the render tick fell behind until the update's
    // 16-frame cap: every menu and HUD change showed ~250 ms late (SK8_FE_INPUT_TRACE). The console's render dT kept
    // up with the update, so it drew the newest frame too.
    {
        const int behind = gnCurrUpdateTick - gnCurrRenderTick;
        AptRender(behind > (int)dT ? (unsigned int)behind : dT, AptAnimLevel_ALL);
    }
#else
    AptRender(dT, AptAnimLevel_ALL);
#endif
#if !defined(EA_PLATFORM_XENON)
    // SK8_FE_INPUT_TRACE: the render side's rate, dT and how far it draws behind Apt's update (fe.cpp).
    if (Sk8PcFeInputTrace())
    {
        static unsigned int calls = 0, sum = 0, start = 0;
        static int gapMax = 0;
        const unsigned int now = (unsigned int)clock();
        if (start == 0)
            start = now;
        ++calls; sum += dT;
        const int gap = gnCurrUpdateTick - gnCurrRenderTick;
        gapMax = gap > gapMax ? gap : gapMax;
        if (now - start >= 1000)
        {
            XCORE_PRINT("Default", "[fe input] Apt renders: %u in %u ms, dT sum %u; update tick - render tick now %d ms, max %d ms\n", calls, now - start, sum, gap, gapMax);
            calls = 0; sum = 0; gapMax = 0; start = now;
        }
    }
#endif

    PIXEndNamedEvent();

    RenderTitleSafeBox();
}

} // namespace FE
} // namespace Sk8
