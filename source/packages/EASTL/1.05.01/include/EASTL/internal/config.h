// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EASTL configuration: assertions, debug names and the allocation defaults the rest of EASTL
/// uses. Every setting may be predefined by the application; the values here are the ones the
/// game was built with.
///
/// This file was not in the generated tree (it holds only macros). It is restored from the
/// EASTL reference, limited to what the code of this version uses.

#ifndef EASTL_INTERNAL_CONFIG_H
#define EASTL_INTERNAL_CONFIG_H

#if defined _MSC_VER
    #pragma once
#endif

#include <eabase/eabase.h>
#include <stddef.h>

///////////////////////////////////////////////////////////////////////
// EASTL_DEBUG
///////////////////////////////////////////////////////////////////////

/// EASTL_DEBUG: 1 in an EASTL debug build, which this game is (new rbtree nodes get their links
/// cleared, see rbtree::DoCreateNode in internal/red_black_tree.h).
#ifndef EASTL_DEBUG
    #define EASTL_DEBUG 1
#endif

///////////////////////////////////////////////////////////////////////
// Assertions
///////////////////////////////////////////////////////////////////////

/// EASTL_ASSERT_ENABLED: whether EASTL_ASSERT checks anything (on in this build: the asserts are in
/// the binary).
#ifndef EASTL_ASSERT_ENABLED
    #define EASTL_ASSERT_ENABLED 1
#endif

namespace eastl {

/// An assertion failure handler: receives the failed expression (or message) and the context
/// pointer given to SetAssertionFailureFunction.
typedef void (*EASTL_AssertionFailureFunction)(const char *pExpression, void *pContext);

/// Sets the function called when an assertion fails (example: SetAssertionFailureFunction(Assert, this)).
void SetAssertionFailureFunction(EASTL_AssertionFailureFunction pFunction, void *pContext);

/// Reports a failed EASTL_ASSERT or EASTL_FAIL_MSG; the message is the failed expression.
void AssertionFailure(const char *pExpression);

/// The default handler: writes the message to the debugger output and breaks.
void AssertionFailureFunctionDefault(const char *pExpression, void *pContext);

} // namespace eastl

/// EASTL_ASSERT: if expression is false, calls AssertionFailure with the expression as text.
#ifndef EASTL_ASSERT
    #if EASTL_ASSERT_ENABLED
        #define EASTL_ASSERT(expression) (void)((expression) || (eastl::AssertionFailure(#expression), 0))
    #else
        #define EASTL_ASSERT(expression)
    #endif
#endif

/// EASTL_FAIL_MSG: reports message as a failure, unconditionally.
#ifndef EASTL_FAIL_MSG
    #if EASTL_ASSERT_ENABLED
        #define EASTL_FAIL_MSG(message) (eastl::AssertionFailure(message))
    #else
        #define EASTL_FAIL_MSG(message)
    #endif
#endif

///////////////////////////////////////////////////////////////////////
// Debug names
///////////////////////////////////////////////////////////////////////

/// EASTL_NAME_ENABLED: allocators keep a debug name (mpName), passed with each allocation.
#ifndef EASTL_NAME_ENABLED
    #define EASTL_NAME_ENABLED 1
#endif

/// EASTL_NAME, EASTL_NAME_VAL: a parameter name, or a default value, that goes away when names
/// are disabled.
#ifndef EASTL_NAME
    #if EASTL_NAME_ENABLED
        #define EASTL_NAME(x)     x
        #define EASTL_NAME_VAL(x) x
    #else
        #define EASTL_NAME(x)
        #define EASTL_NAME_VAL(x) ((const char *)NULL)
    #endif
#endif

/// EASTL_DEFAULT_NAME_PREFIX: the start of every container's default allocator name.
#ifndef EASTL_DEFAULT_NAME_PREFIX
    #define EASTL_DEFAULT_NAME_PREFIX "EASTL"
#endif

/// EASTL_ALLOCATOR_DEFAULT_NAME: the name of an allocator that is given none.
#ifndef EASTL_ALLOCATOR_DEFAULT_NAME
    #define EASTL_ALLOCATOR_DEFAULT_NAME EASTL_DEFAULT_NAME_PREFIX
#endif

/// EASTLAllocatorType: the allocator containers use when none is given.
#ifndef EASTLAllocatorType
    #define EASTLAllocatorType eastl::allocator
#endif

/// EASTL_ALIGN_OF: the alignment of a type.
#ifndef EASTL_ALIGN_OF
    #define EASTL_ALIGN_OF(type) __alignof(type)
#endif

/// EASTL_DEBUGPARAMS_LEVEL: what allocate() passes to operator new[] besides the size and flags:
/// 0 nothing, 1 the name, 2 the name and the file and line of the request (this build).
#ifndef EASTL_DEBUGPARAMS_LEVEL
    #define EASTL_DEBUGPARAMS_LEVEL 2
#endif

///////////////////////////////////////////////////////////////////////
// EASTL_LIST_SIZE_CACHE
///////////////////////////////////////////////////////////////////////

/// EASTL_LIST_SIZE_CACHE: defined as 0 or 1. If 1, the list container (list.h) keeps the element
/// count in mSize, so size() runs in constant time; if 0, size() walks the list. The game was built
/// with 1 (its lists are 16 bytes). EASTL 1.05's own default was 0 (the newer EASTL changed it to 1
/// in 1.16.01), and the realmemcard packages, built as separate libraries, kept it: their lists are
/// 12 bytes (Rewrite\pkgflags.json gives them EASTL_LIST_SIZE_CACHE=0).
#ifndef EASTL_LIST_SIZE_CACHE
    #define EASTL_LIST_SIZE_CACHE 1
#endif

#endif // EASTL_INTERNAL_CONFIG_H
