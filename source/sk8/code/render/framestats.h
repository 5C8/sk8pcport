// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Render debug overlays: memory, allocator, render metric, frame rate and game version text.

#ifndef RENDER_FRAMESTATS_H
#define RENDER_FRAMESTATS_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {
namespace Render {

void DisplayMemAvail(float fStartX, float fStartY, bool bVerbose);

void DisplaySOAStatus(float fStartX, float fStartY, bool bVerbose);

void DisplayCategoryStats(float fStartX, float fStartY, bool bVerbose);

void DisplayRenderMetrics(float fStartX, float fStartY, const unsigned int uiDrawMeshCallsMainWorld, const unsigned int uiDrawMeshCallsMainChar, const unsigned int uiTrisMainWorld, const unsigned int uiTrisMainChar);

void DisplayFPS(float fStartX, float fStartY, const int iFPS);

void DisplayGameVersion(float fCentreX, float fStartY, bool bCentred, bool bVerbose);

} // namespace Render
} // namespace Sk8

#endif // RENDER_FRAMESTATS_H
