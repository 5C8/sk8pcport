// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EATest::TextDebugDevice: the default debug device of the unit test framework, which turns the
/// framework's XML-like report into readable text.
///
/// The unit library shipped without debug info, so this header was rebuilt from the binary (class from
/// the Skate 2 PDB, 804 bytes; its destructor is compiler-generated).

#ifndef UNIT_TEXTDEBUGDEVICE_H
#define UNIT_TEXTDEBUGDEVICE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "unit/unit.h"

namespace EATest {

/// Follows the report's tags (suite, test, error, totals) and prints one line per event through
/// the output device; verbose mode also prints passing tests.
class TextDebugDevice : public EATest::IDebugDevice
{
    const char *mCurrentSuite;
    const char *mCurrentTest;
    bool mLookingForSuite;
    bool mLookingForTest;
    bool mLookingForError;
    bool mVerbose;
    bool mLookingForTotalTests;
    bool mLookingForTestsPassed;
    bool mLookingForTestsFailed;
    char mCurrentFilename[256];
    char mCurrentLine[10];
    char mStringBuffer[512];
    EATest::IOutputDevice *pOutput;

public:
    // 0x831B8940
    TextDebugDevice()
    : mLookingForSuite(false)
    , mLookingForTest(false)
    , mLookingForError(false)
    , mVerbose(false)
    , mLookingForTotalTests(false)
    , mLookingForTestsPassed(false)
    , mLookingForTestsFailed(false)
    {
    }

    // 0x831B8970
    virtual void Initialize()
    {
    }

    virtual void Print(const char *);

    virtual void OpenTag(const char *);

    virtual void CloseTag(const char *);

    virtual void AddAttribute(const char *, const char *);

    // 0x831B8978
    virtual void SetVerbose(bool verbose)
    {
        mVerbose = verbose;
    }

    // 0x831B8980
    virtual void SetOutputDevice(EATest::IOutputDevice *od)
    {
        pOutput = od;
    }
};

} // namespace EATest

#endif // UNIT_TEXTDEBUGDEVICE_H
