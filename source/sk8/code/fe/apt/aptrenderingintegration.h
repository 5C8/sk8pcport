// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::AptRenderingIntegration: the game side of the Apt (UI movie) renderer.

#ifndef FE_APT_APTRENDERINGINTEGRATION_H
#define FE_APT_APTRENDERINGINTEGRATION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/matrix44.h"
#include "xcore/impl/colour.h"
#include "apt.h"  // AptMaskRenderOperation, AptUserFunctions

struct AptCXForm;
struct AptMatrix;

namespace Sk8 {
namespace FE {

/// Game side of the Apt (UI movie) renderer: the callbacks Apt calls to load, free and draw rendering units,
/// draw strings and update or render custom controls, the colour transform, vertex matrix and background colour
/// they use, and the stage and screen size queries (widescreen included); RenderTitleSafeBox draws the title
/// safe area.
class AptRenderingIntegration
{
public:
    static float ZDepth;
private:
    static xcore::tRGBA ColourScale;
    static xcore::tRGBA ColourTranslate;
    static rw::math::vpu::Matrix44 VertexMatrix;
    static xcore::tRGBA BackgroundColour;

public:
    AptRenderingIntegration();

    virtual ~AptRenderingIntegration();

    void ApplyRenderingCallbacks(AptUserFunctions *pUserFunctions);

    void RenderBackground();

    void Render(unsigned int dT);

    static void SetColourTransform(AptCXForm *pCXForm);

    static void SetVertexMatrix(AptMatrix *pMatrix);

    static void SetBackgroundColour(unsigned int colour);

    static void *LoadRenderingUnit(void *userData, int nID);

    static void FreeRenderingUnit(void *renderingUnit);

    static void DrawRenderingUnit(void *renderingUnit, AptMaskRenderOperation eMaskOperation, int nMaskDepth);

    static bool CustomControlUpdate(void *renderingUnit);

    static void CustomControlRender(char *szType, char *szTarget, void *renderingUnit, const char *szCustomProperties, AptMaskRenderOperation eMaskOperation, int nMaskDepth);

    static void DrawString(void *string, AptMaskRenderOperation eMaskOperation, int nMaskDepth);

    static float GetStageHeight();

    static float GetStageWidth();

    static bool IsWidescreen();

    static unsigned int GetScreenWidth();

    static unsigned int GetScreenHeight();

private:
    static void drawFullScreenRect(float zDepth, xcore::tRGBA colour);

    static void clearToDepth(float depth);

    void RenderTitleSafeBox();
};

} // namespace FE
} // namespace Sk8

#endif // FE_APT_APTRENDERINGINTEGRATION_H
