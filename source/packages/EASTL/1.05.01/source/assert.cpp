// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EASTL assertion failure reporting: the replaceable handler that EASTL_ASSERT and EASTL_FAIL_MSG
/// end up in, and its default, which writes the message to the debugger output and breaks.

#include "EASTL/internal/config.h"
#include <xtl.h>

namespace eastl {

/// gpAssertionFailureFunction
///
/// Global assertion failure function pointer. Set by SetAssertionFailureFunction.
///
EASTL_AssertionFailureFunction gpAssertionFailureFunction        = AssertionFailureFunctionDefault;
void                          *gpAssertionFailureFunctionContext = NULL;


/**
  \brief Sets the function called when an assertion fails. If this function is not called by the
         user, a default function is used. The user may supply a context parameter which is passed
         back to the user in the function call; this is typically used to store a C++ 'this'
         pointer, though other things are possible.

  There is no thread safety here, so the user needs to externally make sure that this function is
  not called in a thread-unsafe way. The easiest way to do this is to just call this on startup
  before any other threads have been created.

  \param pAssertionFailureFunction  The new handler (NULL: assertion failures are ignored).
  \param pContext                   Passed back to the handler with each failure.
*/
// 0x8371C8A8
void SetAssertionFailureFunction(EASTL_AssertionFailureFunction pAssertionFailureFunction, void *pContext)
{
    gpAssertionFailureFunction        = pAssertionFailureFunction;
    gpAssertionFailureFunctionContext = pContext;
}


/**
  \brief The default assertion failure handler: writes the failed expression (or message) to the
         debugger output and breaks into the debugger.
  \param pExpression  The failed expression or message.
  \param pContext     Unused.
*/
// 0x8371C8C0
void AssertionFailureFunctionDefault(const char *pExpression, void * /*pContext*/)
{
    OutputDebugStringA(pExpression);
    __debugbreak(); // EASTL_DEBUG_BREAK
}


/**
  \brief Reports a failed assertion to the current handler, if there is one.
  \param pExpression  The failed expression or message.
*/
// 0x8371C8E8
void AssertionFailure(const char *pExpression)
{
    if (gpAssertionFailureFunction)
        gpAssertionFailureFunction(pExpression, gpAssertionFailureFunctionContext);
}

} // namespace eastl
