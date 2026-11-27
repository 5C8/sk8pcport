// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Render::cFontManager: loads and looks up the game's fonts.

#ifndef RENDER_FONT_FONTMANAGER_H
#define RENDER_FONT_FONTMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "render/RenderView.h"

namespace Sk8 {
namespace Render {

class cFont;

/// Owns the game's seven fonts (eFont) and the debug font. LoadAll and UnloadAll load them as described by
/// the file mapping table (file name, Flash name, scale, offset, line height scale and UV padding, which
/// the FE_Fonts console variables can change, see UpdateConfManFontMapping); GetFont, GetFontID and
/// GetFontByAptName look them up.
class cFontManager
{
    cFont *m_fonts[7];
    static tFontFileMapping m_fileMapping[7];
    cFont *m_debugFont;

public:
    cFontManager();

    ~cFontManager();

    void LoadAll();

    void UnloadAll();

    cFont *GetFont(eFont font);

    eFont GetFontID(const cFont *font);

    cFont *GetFontByAptName(const char *fontName);

    tFontFileMapping *GetFontFileMapping(const cFont *font);

    void UpdateConfManFontMapping();

    cFont *GetDebugFont();

    static float ScreenFontScale();
};

} // namespace Render
} // namespace Sk8

#endif // RENDER_FONT_FONTMANAGER_H
