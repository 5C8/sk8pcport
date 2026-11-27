// (c) Electronic Arts. All Rights Reserved.

/// \file
/// User_ICERenderer: the game's ICE renderer, and the screenshot flags it sets.

#ifndef ICE_SK8_ICEUSERRENDER_H
#define ICE_SK8_ICEUSERRENDER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ICE/runtime/common/interfaces/iicerender.h"
#include "ice/sk8/iceuserinput.h"
namespace ICE {

struct Matrix4;
struct Vector2;
struct Vector3;
struct Vector4;

} // namespace ICE

/// The game's implementation of the ICE renderer: screen text in the debug font, screen quads and solid debug boxes,
/// positions converted from ICE's 640x480 layout to the game's screen (ConvertToUserScreenSpace); mFontScale scales
/// the text.
class User_ICERenderer : public ICERenderer
{
    float mFontScale;

public:
    User_ICERenderer()
    : mFontScale(1.0)
    {
    }

    virtual ~User_ICERenderer()
    {
    }

    virtual void PlaybackStart(float time);

    virtual void PlaybackStop(float time);

    virtual void StartScreenShot();

    virtual bool IsScreenShotDone();

    virtual void StartTakingScreenshotFrames();

    virtual void StopTakingScreenshotFrames();

    virtual bool IsTakingScreenshotFrames();

    virtual bool IsWidescreen();

    virtual void ScrSetFontScale(float scale);

    virtual float ScrStrLen(const char *str);

    virtual void ScrShadowPrintf(int x, int y, const ICE::Vector4 *ink, const ICE::Vector4 *shadow, const char *fmt, ...);

    virtual void ScrPrintf(int x, int y, const ICE::Vector4 *ink, const char *fmt, ...);

    void ScrPrintfArg(int x, int y, const ICE::Vector4 *pcolor, const char *fmt, char *&argList);

    virtual void RenderPoly(ICE::Poly *pPoly, const ICE::Vector4 *pColor0, const ICE::Vector4 *pColor1, const ICE::Vector4 *pColor2, const ICE::Vector4 *pColor3, int texture, ICE::Matrix4 *pLocalWorld);

    virtual void RenderPoly(ICE::Poly *pPoly, const ICE::Vector4 *pColor0, const ICE::Vector4 *pColor1, int texture, ICE::Matrix4 *pLocalWorld);

    virtual void RenderBox(float size, const ICE::Vector4 *pColor, const ICE::Matrix4 *pLocalWorld);

    virtual void RenderPointer(float size, const ICE::Vector4 *pColor, const ICE::Matrix4 *pLocalWorld);

private:
    void RenderScrPoly(ICE::Poly *poly, const ICE::Vector4 *pColor0, const ICE::Vector4 *pColor1, const ICE::Vector4 *pColor2, const ICE::Vector4 *pColor3, int texture);

    void ConvertToUserScreenSpace(ICE::Vector3 *v, const ICE::Vector2 *screen_center, const ICE::Vector2 *screen_aspect, const ICE::Vector2 *wide_center, const ICE::Vector2 *wide_aspect);
};

extern int TakeSingleScreenshot;
extern bool Tweak_TakeScreenshotFrames;

#endif // ICE_SK8_ICEUSERRENDER_H
