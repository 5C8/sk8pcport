// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ErrorManager: the Juice manager that reports asserts, errors and crashes (with call stacks) to
/// the Juice server.

#ifndef ERROR_JUICEERRORMANAGER_H
#define ERROR_JUICEERRORMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "juicecore/juiceprocessor.h"

namespace Juice {

class cJuiceCom;

} // namespace Juice

/// Debug print switch (JuiceHook::SetEnableDebugPrint writes it). Being static, every file that
/// includes this header has its own copy (the binary has two).
static volatile bool gIsPrintEnabled = true;

namespace Juice {

/// The singleton manager of asserts, errors and crashes (Activate is InstanceFunction by
/// default; JuiceHook calls it when it sets the managers up).
class ErrorManager : public Processor
{
public:
    static ErrorManager *(*Activate)();
private:
    int mMaxAsserts;
    int mCurrentNumAsserts;
    bool mSentOutOfAssertsMessage;
    bool mCrashDump;

public:
    static ErrorManager *InstanceFunction();

    virtual void Initialize(cJuiceCom *communicator);

    void LogJuiceSystemError(const char *message);

    void AssertLog(int lineNumber, const char *functionName, const char *fileName, const char *condition, const char *message);

    void HandleCrash(const char *errorType, unsigned int count, unsigned int *stackValues);

    void ErrorLog(const char *errorType, unsigned int count, unsigned int *stackValues);

    void VerifyFunction(int funcAddress, const char *functionName);

    void SendPreCrashMsg();

    void SendPostCrashMsg();

    void CrashDump();

    static unsigned int GetMapfileOffset(const char *moduleName, unsigned int preferedLoadAddress);

    static unsigned int GetMapfileOffset();

    static unsigned int GetCallStack(unsigned int *pAddressArray, unsigned int nAddressArrayLength, unsigned int addressOffset);

    static unsigned int CleanStack(unsigned int count, unsigned int lowCrop, unsigned int *pArrayIn, unsigned int *pArrayOut, unsigned int addressOffset);

    static unsigned int CleanStack(unsigned int count, unsigned int lowCrop, unsigned int *pArrayIn, unsigned int *pArrayOut);

    virtual void ProcessMessage(const int message);

    virtual void Update();

    virtual void Disable();

private:
    ErrorManager();

    // 0x8371C400
    virtual ~ErrorManager()
    {
    }
};

} // namespace Juice

#endif // ERROR_JUICEERRORMANAGER_H
