// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PlasmaSDK's EASTL (namespace plasma_eastl) assertion failure reporting: the replaceable handler
/// that PLASMA_EASTL_ASSERT ends up in, and its default, which writes the message to the debugger
/// output and breaks.

#include "eastl/internal/config.h"

#include <xtl.h>

namespace plasma_eastl {

/// gpAssertionFailureFunction
///
/// Global assertion failure function pointer. Set by SetAssertionFailureFunction.
///
void (*gpAssertionFailureFunction)(const char *, void *) = AssertionFailureFunctionDefault;

/// gpAssertionFailureFunctionContext
///
/// The context passed back to gpAssertionFailureFunction with each failure.
///
void *gpAssertionFailureFunctionContext;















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
// 0x83252180
void SetAssertionFailureFunction(void (*pAssertionFailureFunction)(const char *, void *), void *pContext)
{
    gpAssertionFailureFunction        = pAssertionFailureFunction;
    gpAssertionFailureFunctionContext = pContext;
}


/** \brief The default handler: writes the failed expression to the debugger output and breaks.
    \param pExpression  The failed expression or message. */
// 0x832521C8
void AssertionFailureFunctionDefault(const char *pExpression, void * /*pContext*/)
{

    // We cannot use puts() because it appends a newline.
    // We cannot use printf(pExpression) because pExpression might have formatting statements.
    OutputDebugStringA(pExpression);








    __debugbreak(); // EASTL_DEBUG_BREAK
}

/** \brief Reports a failed assertion to the current handler, if there is one.
    \param pExpression  The failed expression or message. */
// 0x832521F8
void AssertionFailure(const char *pExpression)
{
    if (gpAssertionFailureFunction)
        gpAssertionFailureFunction(pExpression, gpAssertionFailureFunctionContext);
}

} // namespace plasma_eastl
