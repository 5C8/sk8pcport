// (c) Electronic Arts. All Rights Reserved.

/// \file
/// User_ICERenderer: the game's ICE renderer: screen text in the debug font, screen-space quads and debug boxes,
/// converted from ICE's 640x480 layout to the game's screen.

#include "iceuserrender.h"

#include "iceuserconversions.h"
#include "debug/debugshapes.h"
#include "ICE/runtime/common/icemath.h"
#include "ICE/runtime/common/ui/widgets/icewidgetcolorpicker.h"
#include "render/debugobjects.h"
#include "render/font/font.h"
#include "render/font/fontmanager.h"
#include "render/materials/gameeffects.h"
#include "render/renderman.h"
#include "render/RenderView.h"
#include "render/simpledraw.h"
#include "ICE/runtime/common/interfaces/iicerender.h"

typedef cStateHandle<cDepthStateDefinition, renderengine::DepthStencilState>::AutoSetAndRestore AutoDepthState;
typedef cStateHandle<cBlendStateDefinition, renderengine::BlendState>::AutoSetAndRestore AutoBlendState;
typedef cStateHandle<cRasterizerStateDefinition, renderengine::RasterizerState>::AutoSetAndRestore AutoRasterizerState;

// Where ICE's 640x480 layout goes on the game's 1280x720 screen: its centre and the scale from it, for 4:3 and
// widescreen (the same here).
static ICE::Vector2 SCREEN_CENTER(640.0f, 360.0f);
static ICE::Vector2 SCREEN_ASPECT(1.4f, 1.4f);
static ICE::Vector2 WIDE_CENTER(640.0f, 360.0f);
static ICE::Vector2 WIDE_ASPECT(1.4f, 1.4f);

/// Set by StartScreenShot: a single screenshot is wanted.
int TakeSingleScreenshot;
/// Set while ICE records screenshot frames.
bool Tweak_TakeScreenshotFrames;

/**
  \brief Playback started: nothing to do.
  \param time  Scene time.
*/
// 0x82A68D28
void User_ICERenderer::PlaybackStart(float time)
{
}

/**
  \brief Playback stopped: nothing to do.
  \param time  Scene time.
*/
// 0x82A68D30
void User_ICERenderer::PlaybackStop(float time)
{
}

/**
  \brief Asks for a single screenshot.
*/
// 0x82A68D38
void User_ICERenderer::StartScreenShot()
{
    TakeSingleScreenshot = 1;
}

/**
  \brief Whether the screenshot asked for is taken.
  \return  Always true.
*/
// 0x82A68D50
bool User_ICERenderer::IsScreenShotDone()
{
    return true;
}

/**
  \brief Starts recording screenshot frames.
*/
// 0x82A68D60
void User_ICERenderer::StartTakingScreenshotFrames()
{
    Tweak_TakeScreenshotFrames = true;
}

/**
  \brief Stops recording screenshot frames.
*/
// 0x82A68D78
void User_ICERenderer::StopTakingScreenshotFrames()
{
    Tweak_TakeScreenshotFrames = false;
}

/**
  \brief Whether screenshot frames are being recorded.
  \return  Tweak_TakeScreenshotFrames.
*/
// 0x82A68D90
bool User_ICERenderer::IsTakingScreenshotFrames()
{
    return Tweak_TakeScreenshotFrames;
}

/**
  \brief Whether the screen is widescreen.
  \return  Always true.
*/
// 0x82A68DA0
bool User_ICERenderer::IsWidescreen()
{
    return true;
}

/**
  \brief Draws a solid debug box of a colour around an ICE matrix (game axes).
  \param size         Edge length.
  \param pColor       Colour, 0-255 per channel.
  \param pLocalWorld  The box's matrix in ICE axes.
*/
// 0x82A78AE0
void User_ICERenderer::RenderBox(float size, const ICE::Vector4 *pColor, const ICE::Matrix4 *pLocalWorld)
{
    const xcore::tRGBA colour(pColor->x / 256.0f, pColor->y / 256.0f, pColor->z / 256.0f, pColor->w / 256.0f);
    ICE::Matrix4 cameraToWorld;
    ICE::User::ConvertMatrix4ToSkate(&cameraToWorld, pLocalWorld);
    rw::math::vpu::Matrix44 mat;
    ICE::User::ConvertMatrix4Type(&mat, &cameraToWorld);
    const float halfSize = size * 0.5f;
    const Sk8::Debug::BoxInfo box(mat, rw::math::vpu::Vector3(halfSize, halfSize, halfSize), colour, colour);

    AutoRasterizerState rasterizerState(States::RasterizerState_Solid);
    AutoDepthState depthState(States::ZTestEnable_ZWriteEnable);
    AutoBlendState blendState(States::CSrcSrcAlpha_CDestInvSrcAlpha_Add);
    Sk8::Debug::Box::Draw(box);
}

/**
  \brief Draws a screen-space quad with a colour per corner (the texture is not used).
  \param poly     The quad, in screen coordinates.
  \param pColor0  Colour of the first corner, 0-255 per channel.
  \param pColor1  Colour of the second corner.
  \param pColor2  Colour of the third corner.
  \param pColor3  Colour of the fourth corner.
  \param texture  Not used.
*/
// 0x82A7A168
void User_ICERenderer::RenderScrPoly(ICE::Poly *poly, const ICE::Vector4 *pColor0, const ICE::Vector4 *pColor1, const ICE::Vector4 *pColor2, const ICE::Vector4 *pColor3, int texture)
{
    xcore::tRGBA c[4] =
    {
        xcore::tRGBA(pColor0->x / 256.0f, pColor0->y / 256.0f, pColor0->z / 256.0f, pColor0->w / 256.0f),
        xcore::tRGBA(pColor1->x / 256.0f, pColor1->y / 256.0f, pColor1->z / 256.0f, pColor1->w / 256.0f),
        xcore::tRGBA(pColor2->x / 256.0f, pColor2->y / 256.0f, pColor2->z / 256.0f, pColor2->w / 256.0f),
        xcore::tRGBA(pColor3->x / 256.0f, pColor3->y / 256.0f, pColor3->z / 256.0f, pColor3->w / 256.0f),
    };
    const rw::math::vpu::Vector4 v[4] =
    {
        rw::math::vpu::Vector4(poly->Vertices[0].x, poly->Vertices[0].y, 1.0f, 1.0f),
        rw::math::vpu::Vector4(poly->Vertices[1].x, poly->Vertices[1].y, 1.0f, 1.0f),
        rw::math::vpu::Vector4(poly->Vertices[2].x, poly->Vertices[2].y, 1.0f, 1.0f),
        rw::math::vpu::Vector4(poly->Vertices[3].x, poly->Vertices[3].y, 1.0f, 1.0f),
    };

    Sk8::Render::GfxMan->SetCurrentCameraIndex(Sk8::Render::CAMERAIDX_ORTHO_SCREENSPACE);
    Sk8::Render::SimpleDraw::Draw_QuadListColoured(4, v, c);
}

/**
  \brief Draws a quad: a screen quad (no matrix) is converted to the game's screen in place and drawn; a quad with a
         matrix is not drawn.
  \param pPoly        The quad (converted in place when screen-space).
  \param pColor0      Colour of the first corner, 0-255 per channel.
  \param pColor1      Colour of the second corner.
  \param pColor2      Colour of the third corner.
  \param pColor3      Colour of the fourth corner.
  \param texture      Not used.
  \param pLocalWorld  The quad's matrix, NULL for a screen quad.
*/
// 0x82A7A3F8
void User_ICERenderer::RenderPoly(ICE::Poly *pPoly, const ICE::Vector4 *pColor0, const ICE::Vector4 *pColor1, const ICE::Vector4 *pColor2, const ICE::Vector4 *pColor3, int texture, ICE::Matrix4 *pLocalWorld)
{
    // A copy of the converted corners is kept but never used (as the binary).
    ICE::Poly poly;
    for (int i = 0; i < 4; ++i)
    {
        if (pLocalWorld == NULL)
            ConvertToUserScreenSpace(&pPoly->Vertices[i], &SCREEN_CENTER, &SCREEN_ASPECT, &WIDE_CENTER, &WIDE_ASPECT);
        ICE::Copy(&poly.Vertices[i], &pPoly->Vertices[i]);
    }

    if (pLocalWorld == NULL)
        RenderScrPoly(pPoly, pColor0, pColor1, pColor2, pColor3, texture);
}

/**
  \brief Draws the 3D pointer: not drawn by the game.
  \param size         Size.
  \param pColor       Colour.
  \param pLocalWorld  Matrix.
*/
// 0x82A68DB8
void User_ICERenderer::RenderPointer(float size, const ICE::Vector4 *pColor, const ICE::Matrix4 *pLocalWorld)
{
}

/**
  \brief Draws a quad with one colour on the first and fourth corners and another on the second and third.
  \param pPoly        The quad.
  \param pColor0      Colour of the first and fourth corners.
  \param pColor1      Colour of the second and third corners.
  \param texture      Not used.
  \param pLocalWorld  The quad's matrix, NULL for a screen quad.
*/
// 0x82A68DC0
void User_ICERenderer::RenderPoly(ICE::Poly *pPoly, const ICE::Vector4 *pColor0, const ICE::Vector4 *pColor1, int texture, ICE::Matrix4 *pLocalWorld)
{
    RenderPoly(pPoly, pColor0, pColor1, pColor1, pColor0, texture, pLocalWorld);
}

/**
  \brief Prints formatted text at an ICE screen position.
  \param x    Left edge, ICE pixels.
  \param y    Top edge, ICE pixels.
  \param ink  Colour, 0-255 per channel.
  \param fmt  printf format.
*/
// 0x82A7A518
void User_ICERenderer::ScrPrintf(int x, int y, const ICE::Vector4 *ink, const char *fmt, ...)
{
    va_list argList;
    va_start(argList, fmt);
    ScrPrintfArg(x, y, ink, fmt, argList);
    va_end(argList);
}

/**
  \brief Sets the scale of screen text.
  \param scale  Text scale.
*/
// 0x82A68DE8
void User_ICERenderer::ScrSetFontScale(float scale)
{
    mFontScale = scale;
}

/**
  \brief Width of a text in the debug font at the current text scale.
  \param str  The text.
  \return     Its width; 8 pixels per character without a debug font.
*/
// 0x82A75820
float User_ICERenderer::ScrStrLen(const char *str)
{
    const int length = strlen(str);
    Sk8::Render::cFont *font = Sk8::Render::GfxMan->fontMan->GetDebugFont();
    if (font == NULL)
        return mFontScale * (float)length * 8.0f;
    return mFontScale * font->TextExtent(str);
}

/**
  \brief Prints formatted text with a shadow one pixel down and right.
  \param x       Left edge, ICE pixels.
  \param y       Top edge, ICE pixels.
  \param ink     Text colour, 0-255 per channel.
  \param shadow  Shadow colour.
  \param fmt     printf format.
*/
// 0x82A7A568
void User_ICERenderer::ScrShadowPrintf(int x, int y, const ICE::Vector4 *ink, const ICE::Vector4 *shadow, const char *fmt, ...)
{
    va_list argList;
    va_start(argList, fmt);
    ScrPrintfArg(x + 1, y + 1, shadow, fmt, argList);
    ScrPrintfArg(x, y, ink, fmt, argList);
    va_end(argList);
}

/**
  \brief Prints formatted text at an ICE screen position in the debug font: the position is converted to the
         game's screen and the text scaled by the text scale and the screen's aspect (the font's scale is restored
         afterwards).
  \param x        Left edge, ICE pixels.
  \param y        Top edge, ICE pixels.
  \param pcolor   Colour, 0-255 per channel.
  \param fmt      printf format.
  \param argList  The arguments (a va_list).
*/
// 0x82A78D20
void User_ICERenderer::ScrPrintfArg(int x, int y, const ICE::Vector4 *pcolor, const char *fmt, char *&argList)
{
    static char buf[4096];

    ICE::Vector3 v((float)x, (float)y, 0.0f);
    ConvertToUserScreenSpace(&v, &SCREEN_CENTER, &SCREEN_ASPECT, &WIDE_CENTER, &WIDE_ASPECT);
    vsprintf(buf, fmt, argList);

    const xcore::tRGBA c(pcolor->x / 256.0f, pcolor->y / 256.0f, pcolor->z / 256.0f, pcolor->w / 256.0f);
    Sk8::Render::cFont *font = Sk8::Render::GfxMan->fontMan->GetDebugFont();
    font->SetColor(c);
    const rw::math::vpu::Vector2 oldScale = font->GetScale();
    if (IsWidescreen())
        font->SetScale(mFontScale * WIDE_ASPECT.x, mFontScale * WIDE_ASPECT.y);
    else
        font->SetScale(mFontScale * SCREEN_ASPECT.x, mFontScale * SCREEN_ASPECT.y);
    // The formatted text is passed as the format string, as the binary does.
    font->Printf(v.x, v.y, buf);
    font->SetScale(oldScale);
}

/**
  \brief Converts a position from ICE's 640x480 layout to the game's screen, about the centre.
  \param v              The position, converted in place (x and y).
  \param screen_center  Centre on a 4:3 screen.
  \param screen_aspect  Scale on a 4:3 screen.
  \param wide_center    Centre on a widescreen.
  \param wide_aspect    Scale on a widescreen.
*/
// 0x82A68DF8
void User_ICERenderer::ConvertToUserScreenSpace(ICE::Vector3 *v, const ICE::Vector2 *screen_center, const ICE::Vector2 *screen_aspect, const ICE::Vector2 *wide_center, const ICE::Vector2 *wide_aspect)
{
    if (IsWidescreen())
    {
        v->x = (v->x - HALF_NTSC_XRES) * wide_aspect->x + wide_center->x;
        v->y = (v->y - HALF_NTSC_YRES) * wide_aspect->y + wide_center->y;
    }
    else
    {
        v->x = (v->x - HALF_NTSC_XRES) * screen_aspect->x + screen_center->x;
        v->y = (v->y - HALF_NTSC_YRES) * screen_aspect->y + screen_center->y;
    }
}
