// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::DebugImpl: the implementation of Fesl::Debug (the SDK's logger and assert/verify reporter).

#ifndef FESL_INTERNAL_DEBUGIMPL_H
#define FESL_INTERNAL_DEBUGIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "heapstore.h"
#include <xtl.h>  // NULL
#include "dirtydefs.h"  // NetCritT
#include "fesl/debug.h"

namespace Fesl {

/// The Fesl::Debug singleton: forwards log text to an installed logger (printf by default) under a critical
/// section, formats Logf text in a growing buffer and reports failed asserts and verifies (log, Juice, asserter).
class DebugImpl : private Debug, private HeapStore
{
    friend class Debug;
    static DebugImpl *gInstance;
    void (*mLogger)(void *, const char *);
    void (*mAsserter)(const char *, const char *, long);
    void *mPrivateData;
    char *mVarArgBuffer;
    unsigned int mVarArgBufferSize;
    NetCritT mLogCrit;
public:
    static void Destroy();
    static void *operator new(unsigned int, void *);
    // 0x8325FF00
    static void *operator new(unsigned int size) { return HeapStore::newObject(size, "Fesl::DebugImpl"); }
    static void *operator new[](unsigned int);

private:
    static void Init();

    DebugImpl();

    virtual ~DebugImpl();

    virtual void SetLogger(void *data, void (*fl)(void *, const char *));

    virtual void SetAsserter(void (*assertFunction)(const char *, const char *, long));

    virtual void Log(const char *msg);

    void AllocVarArgBuffer(unsigned int maxSize);

    virtual void Logf(unsigned int maxSize, const char *fmt, ...);

    virtual int AssertFailed(const char *expr, const char *file, long line);

    virtual int VerifyFailed(const char *expr, const char *file, long line);

    virtual int VerifyNoErrCore(int err, const char *expr, const char *file, long line);
    // 0x8325FF38
    virtual bool HasLogger() const { return mLogger != NULL; }
};

} // namespace Fesl

#endif // FESL_INTERNAL_DEBUGIMPL_H
