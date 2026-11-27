// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SkaterDebugDumper, the animation tree debug dumper that draws its lines on the debug overlay.

#ifndef ANIM_SKATERDEBUGDUMPER_H
#define ANIM_SKATERDEBUGDUMPER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "animdebugdumper.h"
#include "debug/debugoverlay.h"
#include "scaffold/util/singletonholder.h"

namespace Sk8 {
namespace Skater {

/// Animation debug dumper of the skater: draws each dumped line as outlined text on the debug
/// overlay, from (kX, kY), one column per kLineLimit lines (the second column kNextPage pixels right).
class SkaterDebugDumper : public Anim::cAnimDebugDumper
{
    static const int kYSpacing = 12;
    static const int kXSpacing = 10;
    static const int kLineLimit = 53;
    static const int kNextPage = 600;
    const int kX;
    const int kY;
    const bool kDisplay;
    int mLine;

public:
    // 0x82846410
    SkaterDebugDumper(int x, int y, bool display)
        : kX(x)
        , kY(y)
        , kDisplay(display)
        , mLine(0)
    {
    }

    // 0x8283E458
    virtual ~SkaterDebugDumper()
    {
    }

    /**
      \brief Formats a dump line and draws it on the debug overlay, indented by indentLevel.
      \param indentLevel  Depth of the node in the tree.
      \param fmt          printf format of the line.
      \param arguments    Its arguments.
    */
    // 0x8284BD08
    virtual void VDrawText(int indentLevel, const char *fmt, char *arguments)
    {
        if (kDisplay)
        {
            char text[128];
            vsnprintf(text, sizeof(text), fmt, arguments);

            // Lines past the limit wrap into a second column.
            const int pageOffset = (mLine < kLineLimit) ? 0 : kNextPage;

            SingletonHolder<Sk8::Debug::DebugOverlay,DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay>>::Get().DrawText2DOutlined(
                kXSpacing * indentLevel + kX + pageOffset,
                kYSpacing * (mLine % kLineLimit) + kY,
                xcore::tRGBA::kBlack,
                xcore::tRGBA::kWhite,
                "%s",
                text);
            ++mLine;
        }
    }
};

} // namespace Skater
} // namespace Sk8

#endif // ANIM_SKATERDEBUGDUMPER_H
