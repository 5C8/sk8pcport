// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::core::debug::Formatter, the default formatter of debug messages.

#ifndef RW_CORE_DEBUG_FORMATTER_H
#define RW_CORE_DEBUG_FORMATTER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "manager.h"

namespace rw {
namespace core {
namespace debug {

class Channel;

/// The default IFormatter implementation: writes the parts of a message that the channel's print
/// options select (channel name, file, line, ...) separated by commas, then the text.
class Formatter : public IFormatter
{
public:
    // 0x833BAE88
    Formatter()
    {
    }

    // 0x833BAE98
    virtual ~Formatter()
    {
    }

    virtual bool Format(char *buffer, unsigned int bufLen, Channel *channel, const char *format, va_list args);
};

} // namespace debug
} // namespace core
} // namespace rw

#endif // RW_CORE_DEBUG_FORMATTER_H
