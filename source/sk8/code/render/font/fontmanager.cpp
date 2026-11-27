// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Render::cFontManager: the game's fonts, their file mapping and the FE_Fonts console variables that tune it.

#include "fontmanager.h"

#include "font.h"
#include "render/RenderView.h"
#include "rw/core/stdc/string.h"
#include "scaffold/core/confman/consolevar.h"
#include "xcore/impl/print.h"

namespace Sk8 {
namespace Render {

/// File name, Flash (Apt) font name, base scale, offset, line height scale and UV padding of each eFont.
tFontFileMapping cFontManager::m_fileMapping[7] =
{
    { "bitkitbold", "Bit KitBold", 0.0258f, 0.0258f, 0.0f, 0.0f, 5.64f, 0.4f },
    { "indytype", "NewCourierBlot", 0.0253f, 0.0253f, -0.0095f, 0.2607f, 3.5853f, 0.4f },
    { "indytype_stroke", "NewCourierBlotStroke", 0.0253f, 0.0253f, -0.0138f, -1.0784f, 3.081f, 0.4f },
    { "tradebldstroke", "TradeBld Stroke", 0.0253f, 0.0253f, 0.0f, 0.0f, 3.51f, 0.4f },
    { "tradebld", "TradeBld", 0.0253f, 0.0253f, 0.0f, 0.0f, 4.52f, 0.4f },
    { "skatemonospaced", "Skate Monospaced Numbers", 0.0253f, 0.0253f, 0.0f, 0.0f, 0.0f, 0.4f },
    { "debug", "NOT FOR USE IN APT", 0.8f, 0.8f, 0.0f, 0.0f, 0.0f, 0.4f },
};

// Every font has six FE_Fonts_<name> console variables that override its file mapping
// (UpdateConfManFontMapping): X(eFont, name, default scale, offset X, offset Y, line height scale).
#define SK8_FONT_LIST(X) \
    X(eFont_BitKitBold, BitKitBold, 0.0258f, 0.0f, 0.0f, 5.64f) \
    X(eFont_CourierBlot, CourierBlot, 0.0253f, -0.0095f, 0.2607f, 3.5853f) \
    X(eFont_CourierBlotStroke, CourierBlotStroke, 0.0253f, -0.0138f, -1.0784f, 3.081f) \
    X(eFont_TradeStroke, TradeStroke, 0.0253f, 0.0f, 0.0f, 3.51f) \
    X(eFont_Trade, Trade, 0.0253f, 0.0f, 0.0f, 4.52f) \
    X(eFont_SkateMonospaced, SkateMonospaced, 0.0253f, 0.0f, 0.0f, 0.0f) \
    X(eFont_DEBUG, DEBUG, 0.8f, 0.0f, 0.0f, 0.0f)

#define SK8_FONT_CVARS(id, name, defaultScale, defaultOffsetX, defaultOffsetY, defaultLineHeightScale) \
    static cVarFloatRef kFont##name##ScaleX("FE_Fonts_" #name, "kFont" #name "ScaleX", "Scale X", defaultScale, 0.0f, 4.0f, NULL); \
    static cVarFloatRef kFont##name##ScaleY("FE_Fonts_" #name, "kFont" #name "ScaleY", "Scale Y", defaultScale, 0.0f, 4.0f, NULL); \
    static cVarFloatRef kFont##name##OffsetX("FE_Fonts_" #name, "kFont" #name "OffsetX", "Offset X", defaultOffsetX, -50.0f, 50.0f, NULL); \
    static cVarFloatRef kFont##name##OffsetY("FE_Fonts_" #name, "kFont" #name "OffsetY", "Offset Y", defaultOffsetY, -50.0f, 50.0f, NULL); \
    static cVarFloatRef kFont##name##LineHeightScale("FE_Fonts_" #name, "kFont" #name "LineHeightScale", "Line Height Scale", defaultLineHeightScale, 0.0f, 10.0f, NULL); \
    static cVarFloatRef kFont##name##UVPadding("FE_Fonts_" #name, "kFont" #name "UVPadding", "UV Padding", 0.4f, 0.0f, 10.0f, NULL);

#line 27
SK8_FONT_LIST(SK8_FONT_CVARS)

/**
  \brief No fonts loaded yet but the debug font.
*/
// 0x82F47DB0
cFontManager::cFontManager()
{
    for (int i = 0; i < eFont_Count; ++i)
        m_fonts[i] = NULL;

    m_debugFont = GetFont(eFont_DEBUG);
}

/**
  \brief Unloads the fonts (UnloadAll).
*/
// 0x82F47E28
cFontManager::~cFontManager()
{
    UnloadAll();
}

/**
  \brief Loads every font.
*/
// 0x82F47E30
void cFontManager::LoadAll()
{
    GetFont(eFont_BitKitBold);
    GetFont(eFont_CourierBlot);
    GetFont(eFont_CourierBlotStroke);
    GetFont(eFont_TradeStroke);
    GetFont(eFont_Trade);
    GetFont(eFont_SkateMonospaced);
    GetFont(eFont_DEBUG);
}

/**
  \brief Deletes the loaded fonts.
*/
// 0x82F45A28
void cFontManager::UnloadAll()
{
    for (int i = 0; i < eFont_Count; ++i)
    {
        if (m_fonts[i] != NULL)
        {
            delete m_fonts[i];
            m_fonts[i] = NULL;
        }
    }
}

/**
  \brief The debug font's scale for the render size: its screen-space text (debug overlays, statistics)
  was laid out for the console's 1280x720; on PC it keeps that size relative to the screen (its height,
  or its width when narrower than 16:9). The other fonts draw Apt's text in stage units (the Apt camera
  scales them). 1 on the console.
*/
float cFontManager::ScreenFontScale()
{
#if !defined(EA_PLATFORM_XENON)
    if (GfxMan != NULL && GfxMan->GetScreenWidth() != 0 && GfxMan->GetScreenHeight() != 0)
    {
        const float w = (float)GfxMan->GetScreenWidth();
        const float h = (float)GfxMan->GetScreenHeight();
        return w * 720.0f >= h * 1280.0f ? h / 720.0f : w / 1280.0f;
    }
#endif
    return 1.0f;
}

/**
  \brief A font, loaded (from its mapping's file, at its mapping's base scale) when first asked for.
  \param font  The font.
  \return      The font.
*/
// 0x82F45A90
cFont *cFontManager::GetFont(eFont font)
{
    if (m_fonts[font] == NULL)
    {
        m_fonts[font] = new (kMemCategory_FE, "cFont", EA::Allocator::MEM_PERM) cFont();
        m_fonts[font]->LoadFont(m_fileMapping[font].fileName, 0.0f);
        m_fonts[font]->SetBaseScale(rw::math::vpu::Vector2(m_fileMapping[font].scaleX, m_fileMapping[font].scaleY) * (font == eFont_DEBUG ? ScreenFontScale() : 1.0f));
    }

    return m_fonts[font];
}

/**
  \brief The font Apt asks for by its Flash font name (case-insensitive); an unknown name prints a
         warning and gives the BitKitBold font.
  \param fontName  The Flash font name.
  \return          The font.
*/
// 0x82F45BA8
cFont *cFontManager::GetFontByAptName(const char *fontName)
{
    static const char *m_aptFontNames[eFont_Count] =
    {
        "Bit KitBold",
        "NewCourierBlot",
        "NewCourierBlotStroke",
        "TradeBld Stroke",
        "TradeBld",
        "Skate Monospaced Numbers",
        "NOT FOR USE IN APT",
    };

    for (int i = 0; i < eFont_Count; ++i)
    {
        if (rw::core::stdc::StringNoCaseCompare(m_aptFontNames[i], fontName) == 0)
            return GetFont((eFont)i);
    }

#line 103
    XCORE_PRINT("FE", "Apt requested a font we couldn't find: %s\n", fontName);
    return GetFont(eFont_BitKitBold);
}

/**
  \brief Which eFont a font is (asserts when it is none of the loaded ones).
  \param font  The font.
  \return      Its eFont (eFont_BitKitBold when not found).
*/
// 0x82EE9910
eFont cFontManager::GetFontID(const cFont *font)
{
    for (int i = 0; i < eFont_Count; ++i)
    {
        if (m_fonts[i] == font)
            return (eFont)i;
    }

#line 119
    XCORE_ASSERT(0);
    return eFont_BitKitBold;
}

/**
  \brief The file mapping of a font (GetFontID).
  \param font  The font.
  \return      Its mapping.
*/
// 0x82EE99A0
tFontFileMapping *cFontManager::GetFontFileMapping(const cFont *font)
{
    return &m_fileMapping[GetFontID(font)];
}

// 0x82EE99E0
cFont *cFontManager::GetDebugFont()
{
    return m_debugFont;
}

/**
  \brief Copies the FE_Fonts console variables into the file mapping and gives each loaded font its new
         base scale.
*/
// 0x82F0E5F0
void cFontManager::UpdateConfManFontMapping()
{
#define SK8_FONT_UPDATE(id, name, defaultScale, defaultOffsetX, defaultOffsetY, defaultLineHeightScale) \
    m_fileMapping[id].scaleX = kFont##name##ScaleX; \
    m_fileMapping[id].scaleY = kFont##name##ScaleY; \
    m_fileMapping[id].offsetX = kFont##name##OffsetX; \
    m_fileMapping[id].offsetY = kFont##name##OffsetY; \
    m_fileMapping[id].scaleLineHeight = kFont##name##LineHeightScale; \
    m_fileMapping[id].uvPadding = kFont##name##UVPadding; \
    if (m_fonts[id] != NULL) \
        m_fonts[id]->SetBaseScale(rw::math::vpu::Vector2(m_fileMapping[id].scaleX, m_fileMapping[id].scaleY) * (id == eFont_DEBUG ? ScreenFontScale() : 1.0f));

    SK8_FONT_LIST(SK8_FONT_UPDATE)

#undef SK8_FONT_UPDATE
}

#undef SK8_FONT_CVARS
#undef SK8_FONT_LIST

} // namespace Render
} // namespace Sk8
