// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Base class of the animation debug dumpers: indented text output and a stack of dump levels.

#ifndef ANIM_ANIMDEBUGDUMPER_H
#define ANIM_ANIMDEBUGDUMPER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/impl/assert.h"

namespace Anim {

/// Writes debug dumps of animation trees and their nodes as indented text (VDrawText), with a
/// small stack of dump levels and a count of the node types it saw.
class cAnimDebugDumper
{
public:
    /// How much a dump writes.
    enum eAnimDebugDumpLevel
    {
        eAnimDebugDumpLevel_Lite = 0,
        eAnimDebugDumpLevel_Full = 1,
        eAnimDebugDumpLevel_Full_Compact = 2,
    };

    /// Number of animation tree nodes of each type seen by a dump.
    struct TreeSummary
    {
        int adds;
        int blendSpaces;
        int channels;
        int clips;
        int mirrors;
        int phaseBlends;
        int poses;
        int transitionBlends;
        int total;

        // 0x8283D148
        TreeSummary()
        : adds(0),
          blendSpaces(0),
          channels(0),
          clips(0),
          mirrors(0),
          phaseBlends(0),
          poses(0),
          transitionBlends(0),
          total(0)
        {
        }
    };

    /// Depth of the dump level stack.
    enum
    {
        kMaxDumperLevels = 3,
    };

private:
    int ActiveDumpLevel;
    cAnimDebugDumper::eAnimDebugDumpLevel DumpLevels[3];
    cAnimDebugDumper::TreeSummary Summary;

public:
    // 0x82842F38
    cAnimDebugDumper()
    : ActiveDumpLevel(0)
    {
        for (int level = 0; level < kMaxDumperLevels; ++level)
            DumpLevels[level] = eAnimDebugDumpLevel_Full;
    }

    // 0x8283CF98
    virtual ~cAnimDebugDumper()
    {
    }

    /**
      \brief The dump level on top of the stack.
    */
    // 0x8283CFB0
    cAnimDebugDumper::eAnimDebugDumpLevel GetDumpLevel()
    {
        return DumpLevels[ActiveDumpLevel];
    }

    /**
      \brief Pushes a dump level; GetDumpLevel returns it until the matching PopDumpLevel.
      \param dumpLevel  The new dump level.
    */
    // 0x8283CFD0 (the assert reports line 34)
#line 32
    void PushDumpLevel(cAnimDebugDumper::eAnimDebugDumpLevel dumpLevel)
    {
        XCORE_ASSERT(this->ActiveDumpLevel < kMaxDumperLevels);
        DumpLevels[++ActiveDumpLevel] = dumpLevel;
    }

    /**
      \brief Returns to the previous dump level.
    */
    // 0x8283D068 (the assert reports line 40)
#line 38
    void PopDumpLevel()
    {
        XCORE_ASSERT(this->ActiveDumpLevel > 0);
        --ActiveDumpLevel;
    }

    /**
      \brief Writes a printf-style line of text.
      \param indentLevel  Indentation of the line.
      \param fmt          printf format, followed by its arguments.
    */
    // 0x8283D0E0
    virtual void DrawText(int indentLevel, const char *fmt, ...)
    {
        va_list args;
        va_start(args, fmt);
        VDrawText(indentLevel, fmt, args);
        va_end(args);
    }

    /// Writes a line of text from a format and its argument list (the dumper's output).
    virtual void VDrawText(int, const char *, char *) = 0;

    // 0x8283D180
    cAnimDebugDumper::TreeSummary &GetSummary()
    {
        return Summary;
    }

    const cAnimDebugDumper::TreeSummary &GetSummary() const
    {
        return Summary;
    }
};

} // namespace Anim

#endif // ANIM_ANIMDEBUGDUMPER_H
