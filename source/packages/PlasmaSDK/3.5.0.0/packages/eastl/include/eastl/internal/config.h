// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PlasmaSDK's EASTL (namespace plasma_eastl): configuration and the assertion failure hooks
/// (defined in assert.cpp).

#ifndef PLASMA_EASTL_INTERNAL_CONFIG_H
#define PLASMA_EASTL_INTERNAL_CONFIG_H

#if defined _MSC_VER
    #pragma once
#endif

/// EASTL_ALIGN_OF: the alignment of a type (the same definition as the game's EASTL config.h).
#ifndef EASTL_ALIGN_OF
    #define EASTL_ALIGN_OF(type) __alignof(type)
#endif

/// PLASMA_EASTL_DEBUG: debug code on, as in this build (rbtree::DoCreateNode clears the new
/// node's links and colors it black).
#ifndef PLASMA_EASTL_DEBUG
    #define PLASMA_EASTL_DEBUG 1
#endif

namespace plasma_eastl {

void SetAssertionFailureFunction(void (*pAssertionFailureFunction)(const char *, void *), void *pContext);

void AssertionFailureFunctionDefault(const char *pExpression, void *formal);

void AssertionFailure(const char *pExpression);

} // namespace plasma_eastl

/// PLASMA_EASTL_ASSERT: if expression is false, calls plasma_eastl::AssertionFailure with the
/// expression as text (assertions are compiled into PlasmaSDK; the || form is the binary's code).
#ifndef PLASMA_EASTL_ASSERT
    #define PLASMA_EASTL_ASSERT(expression) (void)((expression) || (plasma_eastl::AssertionFailure(#expression), 0))
#endif

#endif // PLASMA_EASTL_INTERNAL_CONFIG_H
