// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::AssertHandler: the game's xcore assert callback, which reports failed asserts through Juice.

#include "asserthandler.h"

#include "juice/juiceutils.h"

namespace Sk8 {
namespace AssertHandler {

/**
  \brief The xcore assert callback (set by Sk8AppMan::InitBoot): hands the failed assert to Juice.
  \param data    The callback's user data.
  \param header  The assert header text.
  \param msg     The asserted expression or message.
  \param file    The source file of the assert.
  \param line    The source line of the assert.
*/
// 0x830A2928
void AssertCallback(void *data, const char *header, const char *msg, const char *file, int line)
{
    Juice::JuiceUtils::DbAssertCallback(data, header, msg, file, line);
}

} // namespace AssertHandler
} // namespace Sk8
