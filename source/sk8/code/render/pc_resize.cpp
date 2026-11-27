// PC port: live render size changes (docs/video_settings.md, "Live render size").
//
/// \file
/// The render size (sk8pc::GetRenderSize: the Resolution / Render Scale / Aspect settings, and with Resolution =
/// WINDOW the window's client size) can change while the game runs. RenderMan::Render calls PcRenderSizeCheck at
/// the top of each frame (render thread, nothing recorded yet); once a new size has been stable for a moment
/// (window drags send many) it is applied in place:
///
///   * XBox2GraphicsMan::ResizePC: Device::Reset with the new back buffer size (the core's back buffer and depth
///     buffer are made again; the swap chain follows the window by itself), the screen size the game reads
///     (GetScreenWidth / GetScreenHeight), the widescreen flag, the default viewport and scissor;
///   * PostFX::ResizePC: every screen-sized post effect target (main, bloom 1/4 and 1/16, depth of field 1/2, the
///     device's) takes the new size in place: the RenderTarget / Texture / PixelBuffer objects stay (pointers
///     handed out stay valid: model scopes hold the down-sampled screen texture), their GPU resources are made
///     again on next use (re_pc::TextureResized, PixelBufferDestroyed);
///   * the screen-space ortho cameras; ViewCamera::RenderSizeGeneration() tells the front end (Apt cameras, the HUD's edge
///     offset) to follow.
///
/// Everything else reads the screen size per frame (projection aspect, debug text layout, font scale, movies,
/// splash). Shadow maps have fixed sizes.

#if !defined(EA_PLATFORM_XENON)

#include "re_pc_core.h"
#include "render/font/fontmanager.h"
#include "sk8pc/log.h"
#include "sk8pc/window.h"

namespace renderengine {
namespace postfx {

void Target::ResizePC(unsigned int width, unsigned int height, bool has2x, bool has4x)
{
    if (m_bIsShared)
    {
        return;
    }
    renderengine::Texture *const textures[2] = { m_pTexture, m_pStencilTexture };
    for (int i = 0; i < 2; ++i)
    {
        if (textures[i] != NULL)
        {
            re_pc::TextureResized(textures[i]);
            textures[i]->width = static_cast<uint16_t>(width);
            textures[i]->height = static_cast<uint16_t>(height);
        }
    }
    // The 2x / 4x buffers exist only for MSAA modes with tile rectangles (CreateColor / CreateDepth leave the
    // pointers unset otherwise).
    renderengine::PixelBuffer *const buffers[3] = { m_pPixelBuffer1XMSAA, has2x ? m_pPixelBuffer2XMSAA : NULL,
                                                    has4x ? m_pPixelBuffer4XMSAA : NULL };
    for (int i = 0; i < 3; ++i)
    {
        if (buffers[i] != NULL)
        {
            re_pc::PixelBufferDestroyed(buffers[i]);
            buffers[i]->width = static_cast<uint16_t>(width);
            buffers[i]->height = static_cast<uint16_t>(height);
        }
    }
}

void RenderTarget::ResizePC(unsigned int width, unsigned int height)
{
    m_width = width;
    m_height = height;
    // PC targets have one rectangle per MSAA mode, the whole target (PostFX::SetRects).
    RenderTargetRects *const rects[3] = { &m_Rect1XMSAA, &m_Rect2XMSAA, &m_Rect4XMSAA };
    for (int i = 0; i < 3; ++i)
    {
        if (rects[i]->mNumRects == 1)
        {
            rects[i]->mViewport_Width = width;
            rects[i]->mViewport_Height = height;
            rects[i]->mRects[0].x1 = 0;
            rects[i]->mRects[0].y1 = 0;
            rects[i]->mRects[0].x2 = width;
            rects[i]->mRects[0].y2 = height;
        }
    }
    const bool has2x = m_Rect2XMSAA.mNumRects != 0, has4x = m_Rect4XMSAA.mNumRects != 0;
    if (m_colorMode == eRenderTarget_CREATE)
    {
        m_colorTargets[0].ResizePC(width, height, has2x, has4x);
    }
    if (m_depthStencilMode == eRenderTarget_CREATE)
    {
        m_depthStencilTarget.ResizePC(width, height, has2x, has4x);
    }
}

} // namespace postfx
} // namespace renderengine

namespace Sk8 {
namespace Render {

namespace {

/// Bumped by every applied change (the front end follows it).
volatile unsigned int sRenderSizeGeneration = 0;

/// A size seen but not applied yet (it must stay the same for kSettleMs).
bool sPending = false;
unsigned int sPendingWidth = 0;
unsigned int sPendingHeight = 0;
DWORD sPendingSince = 0;
const DWORD kSettleMs = 150;

} // namespace

unsigned int ViewCamera::RenderSizeGeneration()
{
    return sRenderSizeGeneration;
}

bool XBox2GraphicsMan::ResizePC()
{
    memset(&mVideoMode, 0, sizeof(mVideoMode));
    XGetVideoMode(&mVideoMode);   // sk8pc::GetRenderSize, widescreen from an aspect of 1.5 up
    mIsWidescreen = mVideoMode.fIsWideScreen != 0;

    renderengine::Device::Parameters parameters = mDeviceParameters;
    parameters.SetBackBufferWidth(mVideoMode.dwDisplayWidth);
    parameters.SetBackBufferHeight(mVideoMode.dwDisplayHeight);
    parameters.SetFrontBufferWidth(mVideoMode.dwDisplayWidth);
    parameters.SetFrontBufferHeight(mVideoMode.dwDisplayHeight);
    if (!renderengine::Device::Reset(parameters))
    {
        sk8pc::Logf("[sk8pc] render size: Device::Reset to %ux%u failed\n", (unsigned)mVideoMode.dwDisplayWidth,
                    (unsigned)mVideoMode.dwDisplayHeight);
        return false;
    }
    mDeviceParameters = parameters;

    mScissorRectParams.SetRectangle(0, 0, GetScreenWidth(), GetScreenHeight());
    renderengine::Device::SetScissorRect(mScissorRectParams, renderengine::RenderTargetState::TARGETID_COLOR_ALL);
    mViewportParams.SetRectangle(0, 0, GetScreenWidth(), GetScreenHeight());
    renderengine::Device::SetViewport(mViewportParams, renderengine::RenderTargetState::TARGETID_COLOR_ALL);

    // The screen-space cameras (ViewMan's setup locks them after setting them up: unlocked for the change).
    ViewCamera &screen = GetCamera(CAMERAIDX_ORTHO_SCREENSPACE);
    screen.Unlock();
    screen.SetOrthoMatrixScreenSpace(0.0f, 10000.0f);
    screen.Lock();
    ViewCamera &screen01 = GetCamera(CAMERAIDX_ORTHO_SCREENSPACE_01DEPTH);
    screen01.Unlock();
    screen01.SetOrthoMatrixScreenSpace(0.0f, 1.0f);
    screen01.Lock();

    // The debug font's size follows the screen (cFontManager::ScreenFontScale, applied as its base scale when
    // the font was loaded): debug text and the debug menus keep their size relative to the screen.
    if (fontMan != NULL)
    {
        fontMan->UpdateConfManFontMapping();
    }
    return true;
}

/// Declared by ViewCamera (a camera locked after its setup: ViewMan's screen-space ones).
void ViewCamera::Unlock()
{
    mLocked = false;
}

void PostFX::ResizePC()
{
    m_screenWidth = renderengine::Device::GetBackBuffer()->GetWidth();
    m_screenHeight = renderengine::Device::GetBackBuffer()->GetHeight();
    const unsigned int w = m_screenWidth, h = m_screenHeight;

    renderengine::postfx::RenderTarget *const full[2] = { m_mainRt, m_main2Rt };
    for (int i = 0; i < 2; ++i)
    {
        if (full[i] != NULL)
        {
            full[i]->ResizePC(w, h);
        }
    }
    if (m_bloomRt != NULL)
    {
        m_bloomRt->ResizePC(w / 4, h / 4);
    }
    if (m_bloom2Rt != NULL && m_bloom2Rt != m_bloomRt)
    {
        m_bloom2Rt->ResizePC(w / 4, h / 4);
    }
    if (m_bloomRtLow != NULL)
    {
        m_bloomRtLow->ResizePC(w / 16, h / 16);
    }
    if (m_bloomRt2Low != NULL && m_bloomRt2Low != m_bloomRtLow)
    {
        m_bloomRt2Low->ResizePC(w / 16, h / 16);
    }
    if (m_newDepthOfFieldRt != NULL)
    {
        m_newDepthOfFieldRt->ResizePC(w / 2, h / 2);
    }
    if (m_newDepthOfField2Rt != NULL && m_newDepthOfField2Rt != m_newDepthOfFieldRt)
    {
        m_newDepthOfField2Rt->ResizePC(w / 2, h / 2);
    }
    if (m_deviceRt != NULL)
    {
        m_deviceRt->ResizePC(w, h);   // the device's own back buffer: only its size and rectangles
    }
}

/// RenderMan::Render, top of the frame: applies a new render size once it has settled. True when it did.
bool PcRenderSizeCheck(PostFX &postFX)
{
    unsigned int windowW = 0, windowH = 0;
    sk8pc::GetGameWindowSize(&windowW, &windowH, NULL);
    if (windowW == 0 || windowH == 0)
    {
        return false;   // minimised: keep the size
    }
    unsigned int w = 0, h = 0;
    sk8pc::GetRenderSize(&w, &h);
    if (w == GfxMan->GetScreenWidth() && h == GfxMan->GetScreenHeight())
    {
        sPending = false;
        return false;
    }
    const DWORD now = GetTickCount();
    if (!sPending || w != sPendingWidth || h != sPendingHeight)
    {
        sPending = true;
        sPendingWidth = w;
        sPendingHeight = h;
        sPendingSince = now;
        return false;
    }
    if (now - sPendingSince < kSettleMs)
    {
        return false;
    }
    sPending = false;

    const unsigned int oldW = GfxMan->GetScreenWidth(), oldH = GfxMan->GetScreenHeight();
    if (!static_cast<XBox2GraphicsMan *>(GfxMan)->ResizePC())
    {
        return false;
    }
    postFX.ResizePC();
    ++sRenderSizeGeneration;
    sk8pc::Logf("[sk8pc] render size: %ux%u -> %ux%u (live)\n", oldW, oldH, GfxMan->GetScreenWidth(), GfxMan->GetScreenHeight());
    return true;
}

} // namespace Render
} // namespace Sk8

#endif // !EA_PLATFORM_XENON
