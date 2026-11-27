// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Render screenshots: capturing the screen to a TGA or JPG file and reading a TGA texture.

#ifndef RENDER_SCREENSHOT_H
#define RENDER_SCREENSHOT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "RenderView.h"
#include "main/simpres/datasysman.h"

namespace renderengine {

class Texture;

} // namespace renderengine

namespace Sk8 {
namespace Render {

// Reads the TGA file directory_name + image_name (together under 128 characters) into a texture: true with *ppTexture set
// on success, false with a null texture otherwise.
bool TextureRead(const char *image_name, const char *directory_name, renderengine::Texture **ppTexture);

// Copies the back buffer (at the full, half, quarter or eighth screen size of eLevel) and writes it to file_name as a TGA or
// JPG; the JPEG quality is the variable kScreenShotJegQuality.
void ScreenShotPlatform(const char *file_name, eSaveImageFormat image_format, ENUM_SCREENSHOT_LEVEL eLevel);

// Takes a screenshot to the file directory_name + image_name (together under 128 characters), logging "Writing screenshot
// to %s": the extension ".jpg" selects JPG, anything else TGA.
void ScreenShot(const char *image_name, const char *directory_name, ENUM_SCREENSHOT_LEVEL eLevel);

} // namespace Render
} // namespace Sk8

#endif // RENDER_SCREENSHOT_H
