// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Render::XBox2GraphicsMan: the Xbox 360 graphics manager (device setup, frames, mesh rendering, gamma ramp).

#ifndef RENDER_XBOX2GRAPHICSMAN_H
#define RENDER_XBOX2GRAPHICSMAN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "graphicsman.h"

#include <xbox.h>

namespace Sk8 {
namespace Render {

struct MeshContext;
struct tGraphicsManParameters;

/// Graphics manager of the Xbox 360 (55632 bytes: GraphicsMan<XBox2GraphicsMan> and the video mode). ApplyGammaRamp builds
/// the display gamma ramp from the video standard (HD, NTSC, NTSC-J or PAL60 base ramp), contrast and brightness.
class XBox2GraphicsMan : public GraphicsMan<XBox2GraphicsMan>
{
    // GraphicsMan calls the private platform implementation (Init, Purge, BeginFrame, EndFrame,
    // SetDefaultState, RenderMesh).
    friend class GraphicsMan<XBox2GraphicsMan>;

    _XVIDEO_MODE mVideoMode;

public:
    XBox2GraphicsMan(tGraphicsManParameters &params);

    virtual ~XBox2GraphicsMan();

#if !defined(EA_PLATFORM_XENON)
    /// PC: a new render size (sk8pc::GetRenderSize) while running: the device's back buffer and depth buffer
    /// are made again (Device::Reset), the screen size, widescreen flag, viewport and scissor follow
    /// (pc_resize.cpp). Render thread, between frames.
    bool ResizePC();
#endif

private:
    bool Init();

    void Purge();

    void BeginFrame(bool clear);

    void EndFrame();

    void Clear(bool depthOnly);

    void SetDefaultState();

    void RenderMesh(MeshContext *pMeshCntxt);

    void RenderMeshList(unsigned int nMeshCount, MeshContext **MshCntxtList);

    void ApplyGammaRamp(float contrast, float brightness);
};

/// Creates the XBox2GraphicsMan singleton; GraphicsManDestroy deletes it.
bool GraphicsManCreate(tGraphicsManParameters &params);

void GraphicsManDestroy();

} // namespace Render
} // namespace Sk8

#endif // RENDER_XBOX2GRAPHICSMAN_H
