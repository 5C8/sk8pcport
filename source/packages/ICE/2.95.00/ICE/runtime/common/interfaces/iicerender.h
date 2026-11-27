// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE renderer interface: how the ICE runtime draws its editor UI and controls screenshots through the game.

#ifndef ICE_RUNTIME_COMMON_INTERFACES_IICERENDER_H
#define ICE_RUNTIME_COMMON_INTERFACES_IICERENDER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ICE/runtime/common/icelist.h"
#include "ICE/runtime/common/icemath.h"
#line 14

namespace ICE {

struct Matrix4;
/// A polygon of four vertices (64 bytes), drawn by IICERender::RenderPoly. Its default constructor is
/// the implicit one (PDB: compiler-generated), inline wherever it is used: Vector3() zeroes each vertex
/// (the out-of-line copy 0x82A712F8 is those 16 zero stores).
struct Poly
{
    Vector3 Vertices[4];
};
#line 19
struct Vector4;

} // namespace ICE

// Centre of the 640x480 NTSC screen the ICE 2D layout is in; the game's renderer converts from it
// (User_ICERenderer::ConvertToUserScreenSpace). The PDB has them in ICESource.obj (S_CONSTANT),
// ice_lib.obj and ICEEditor.obj, and their header is one all three include but ICEPlugins.obj does
// not; of those this is the renderer's (icewidgetcolorpicker.h, their former home, is not in
// ICESource.obj).
const float HALF_NTSC_XRES = 320.0f;
const float HALF_NTSC_YRES = 240.0f;

/// Rendering interface the ICE runtime draws through (screen text, polygons, boxes, the pointer) and
/// starts/stops playback and screenshots with; implemented by the game (User_ICERenderer, vtable
/// 0x8220C700).
class ICERenderer
{
public:
    static void *operator new(unsigned int, void *);

    // 0x82F63638
    static void *operator new(unsigned int size)
    {
        return Sk8::UserICEAlloc(size, "ICERenderer");
    }

    static void operator delete(void *, void *);

    // 0x82F63648
    static void operator delete(void *mem, unsigned int)
    {
        Sk8::UserICEFree(mem);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    // 0x82F570A0
    ICERenderer()
    {
    }

    // 0x82F570B8
    virtual ~ICERenderer()
    {
    }

    virtual void PlaybackStart(float) = 0;

    virtual void PlaybackStop(float) = 0;

    virtual void StartScreenShot() = 0;

    virtual bool IsScreenShotDone() = 0;

    virtual void StartTakingScreenshotFrames() = 0;

    virtual void StopTakingScreenshotFrames() = 0;

    virtual bool IsTakingScreenshotFrames() = 0;

    virtual bool IsWidescreen() = 0;

    virtual void ScrSetFontScale(float) = 0;

    virtual float ScrStrLen(const char *) = 0;

    virtual void ScrShadowPrintf(int, int, const ICE::Vector4 *, const ICE::Vector4 *, const char *, ...) = 0;

    virtual void ScrPrintf(int, int, const ICE::Vector4 *, const char *, ...) = 0;

    // Overloads in source order: the compiler puts the last-declared one first in the vtable (the
    // 7-parameter version is slot 13, the 5-parameter version slot 14).
    virtual void RenderPoly(ICE::Poly *, const ICE::Vector4 *, const ICE::Vector4 *, int, ICE::Matrix4 *) = 0;

    virtual void RenderPoly(ICE::Poly *, const ICE::Vector4 *, const ICE::Vector4 *, const ICE::Vector4 *, const ICE::Vector4 *, int, ICE::Matrix4 *) = 0;

    virtual void RenderBox(float, const ICE::Vector4 *, const ICE::Matrix4 *) = 0;

    virtual void RenderPointer(float, const ICE::Vector4 *, const ICE::Matrix4 *) = 0;
};

#endif // ICE_RUNTIME_COMMON_INTERFACES_IICERENDER_H
