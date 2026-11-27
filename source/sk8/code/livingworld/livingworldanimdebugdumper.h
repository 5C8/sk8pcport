// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Debug text output of the living world: an animation tree dumper that writes its lines as 3D text
/// above an entity, and a 3D text renderer that draws through the debug overlay.

#ifndef LIVINGWORLD_LIVINGWORLDANIMDEBUGDUMPER_H
#define LIVINGWORLD_LIVINGWORLDANIMDEBUGDUMPER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "anim/animdebugdumper.h"
#include "debug/debugoverlay.h"
#include "render/debugdraw.h"

namespace Sk8 {
namespace LivingWorld {

/// A 3D text renderer that hands its text to a debug overlay.
class cLivingWorldDebugOverlayRender : public Sk8::Render::Debug::I3DTextRenderer
{
    Sk8::Debug::DebugOverlay &DebugOverlay;

public:
    // 0x82A3C958
    cLivingWorldDebugOverlayRender(Sk8::Debug::DebugOverlay &debugOverlay)
        : DebugOverlay(debugOverlay)
    {
    }

    // 0x82A41798
    virtual void VDrawText3D(const rw::math::vpu::Vector3 &pos, float cullDist, xcore::tRGBA rgba, const char *fmt, char *arguments) const
    {
        DebugOverlay.VDrawText3D(pos, cullDist, rgba, fmt, arguments);
    }
};

/// An animation tree dumper that draws each line as orange 3D text through a text renderer, from
/// StartPos down by 0.12 per line.
class cLivingWorldAnimDebugDumper : public Anim::cAnimDebugDumper
{
    rw::math::vpu::Vector3 StartPos;
    int LineCount;
    Sk8::Render::Debug::I3DTextRenderer &TextRenderer;

public:
    // 0x82A41840
    cLivingWorldAnimDebugDumper(const rw::math::vpu::Vector3 &pos, Sk8::Render::Debug::I3DTextRenderer &textRenderer)
        : StartPos(pos)
        , LineCount(0)
        , TextRenderer(textRenderer)
    {
    }

    // 0x82A3C990
    virtual ~cLivingWorldAnimDebugDumper()
    {
    }

    /**
      \brief Draws one formatted line, indented by three spaces per level.
      \param indentLevel  The indentation level.
      \param fmt          printf format.
      \param arguments    Its arguments.
    */
    // 0x82A41918
    virtual void VDrawText(int indentLevel, const char *fmt, char *arguments)
#line 47
    {
        char text[Sk8::Debug::kMaxTextLength];
        vsnprintf(text, Sk8::Debug::kMaxTextLength, fmt, arguments);




        // The indent and its terminator must fit the indent buffer.
        XCORE_ASSERT((unsigned int)( indentLevel * 3 ) < Sk8::Debug::kMaxTextLength);

        char indent[Sk8::Debug::kMaxTextLength];
        for (int level = 0; level < indentLevel; ++level)
        {
            indent[level * 3 + 0] = ' ';
            indent[level * 3 + 1] = ' ';
            indent[level * 3 + 2] = ' ';
        }
        indent[indentLevel * 3] = '\0';

        const rw::math::vpu::Vector3 linePos = StartPos + rw::math::vpu::GetVector3_YAxis() * (LineCount * -0.12f);
        TextRenderer.DrawText3D(linePos, 30.0f, xcore::tRGBA::kOrange, "%s%s", indent, text);
        ++LineCount;
    }
};

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_LIVINGWORLDANIMDEBUGDUMPER_H
