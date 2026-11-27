// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Challenge::cActivityManagerDebugDumper: activity manager dump drawn on the debug overlay.

#ifndef CHALLENGE_ACTIVITYMANAGERDEBUGDUMPER_H
#define CHALLENGE_ACTIVITYMANAGERDEBUGDUMPER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "challenge/challengedebugdumper.h"
#include "debug/debugoverlay.h"
#include "scaffold/util/singletonholder.h"

namespace Sk8 {
namespace Challenge {

/// Challenge debug dumper that prints the activity manager dump as scaled text lines on the debug overlay.
class cActivityManagerDebugDumper : public ChallengeRuntime::cChallengeDebugDumper
{
public:
    int StartX;
    int StartY;
    int LineCount;
    float Scale;

    // 0x829B2BE0
    cActivityManagerDebugDumper(int x, int y, float scale)
        : ChallengeRuntime::cChallengeDebugDumper(eChallengeDebugDumperVerbosityLevel_Minimal)
        , StartX(x)
        , StartY(y)
        , LineCount(0)
        , Scale(scale)
    {
    }

    // 0x829B2C18
    virtual ~cActivityManagerDebugDumper()
    {
    }

    /**
      \brief Draws one dump line on the debug overlay, indented 20 pixels per level, below the previous line.
      \param indentLevel  Nesting depth of the line.
      \param fmt          printf format.
      \param arguments    Its arguments (va_list).
    */
    // 0x829BEC30
    virtual void VDrawText(int indentLevel, const char *fmt, char *arguments)
    {
        // Keep the text readable: the scale is clamped to [0.7, 1.5], and a line is 13 pixels high at scale 1.
        float scale = (0.7f - Scale >= 0.0f) ? 0.7f : Scale;
        scale = (1.5f - scale >= 0.0f) ? scale : 1.5f;
        const unsigned int scaledOffset = static_cast<unsigned int>(scale * 13.0f);

        SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> >::Get().VDrawScaledText2D(
            StartX + 20 * indentLevel, StartY + LineCount * scaledOffset, xcore::tRGBA(0.5f, 0.5f, 0.0f, 1.0f), true, scale, fmt, arguments);
        ++LineCount;
    }
};

} // namespace Challenge
} // namespace Sk8

#endif // CHALLENGE_ACTIVITYMANAGERDEBUGDUMPER_H
