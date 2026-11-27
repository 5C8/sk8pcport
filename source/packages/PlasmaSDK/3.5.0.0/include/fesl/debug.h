// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::Debug, PlasmaSDK's log and check reporter (DebugImpl implements it), and the FESL_ASSERT /
/// FESL_VERIFY macros that report failed checks through it.

#ifndef FESL_DEBUG_H
#define FESL_DEBUG_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Fesl {

class Debug
{
public:
    virtual ~Debug();

    static Debug *Instance();

    static void Init();

    static void Destroy();

    virtual void SetLogger(void *data, void (*fl)(void *, const char *)) = 0;

    virtual void SetAsserter(void (*assertFunction)(const char *, const char *, long)) = 0;

    virtual void Log(const char *msg) = 0;

    virtual void Logf(unsigned int maxSize, const char *fmt, ...) = 0;

    virtual int AssertFailed(const char *expr, const char *file, long line) = 0;

    virtual int VerifyFailed(const char *expr, const char *file, long line) = 0;

    virtual int VerifyNoErrCore(int err, const char *expr, const char *file, long line) = 0;

    virtual bool HasLogger() const = 0;
};
// 0x83260060
inline Debug::~Debug() {}

int DebugLogger(void *formal, const char *pText);

} // namespace Fesl

/// FESL_ASSERT, FESL_VERIFY
///
/// Check expr; when it is false, report it with its text, file and line: an assert through
/// AssertFailed (which also calls the installed asserter), a verify through VerifyFailed (logged
/// only). A message rides along in the expression: FESL_VERIFY(false && "Out of space for Idlers").
/// Each is an expression: 1 when expr holds, else the reporter's result (0). This is the form the
/// binary has: the ternary's result goes to a temporary, 1 on the passing path.
#define FESL_ASSERT(expr) ((expr) ? 1 : Fesl::Debug::Instance()->AssertFailed(#expr, __FILE__, __LINE__))
#define FESL_VERIFY(expr) ((expr) ? 1 : Fesl::Debug::Instance()->VerifyFailed(#expr, __FILE__, __LINE__))

#endif // FESL_DEBUG_H
