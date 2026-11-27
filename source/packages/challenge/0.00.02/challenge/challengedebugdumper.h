// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Debug output interface of the challenge (activity state graph) runtime.

#ifndef CHALLENGE_CHALLENGEDEBUGDUMPER_H
#define CHALLENGE_CHALLENGEDEBUGDUMPER_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stdarg.h>

namespace ChallengeRuntime {

/// Abstract sink for the challenge runtime's debug dumps (cActivity::DebugDump and friends): DrawText formats a line,
/// the game's cActivityManagerDebugDumper implements VDrawText; the verbosity selects how much each dump prints.
class cChallengeDebugDumper
{
public:
    enum eChallengeDebugDumperVerbosityLevel
    {
        eChallengeDebugDumperVerbosityLevel_Minimal = 0,
        eChallengeDebugDumperVerbosityLevel_State = 1,
        eChallengeDebugDumperVerbosityLevel_Full = 2,
    };

private:
    cChallengeDebugDumper::eChallengeDebugDumperVerbosityLevel VerbosityLevel;

public:
    cChallengeDebugDumper(cChallengeDebugDumper::eChallengeDebugDumperVerbosityLevel verbosity)
    : VerbosityLevel(verbosity)
    {
    }

    virtual ~cChallengeDebugDumper()
    {
    }

    /**
      \brief Formats one line of debug output and passes it to VDrawText.
      \param indentLevel  Nesting depth of the line.
      \param fmt          printf-style format, followed by its arguments.
    */
    virtual void DrawText(int indentLevel, const char *fmt, ...)
    {
        va_list args;
        va_start(args, fmt);
        VDrawText(indentLevel, fmt, args);
        va_end(args);
    }

    virtual void VDrawText(int indentLevel, const char *fmt, va_list args) = 0;

    cChallengeDebugDumper::eChallengeDebugDumperVerbosityLevel GetVerbosityLevel() const
    {
        return VerbosityLevel;
    }
};

} // namespace ChallengeRuntime

#endif // CHALLENGE_CHALLENGEDEBUGDUMPER_H
