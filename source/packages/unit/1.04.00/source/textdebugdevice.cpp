// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EATest::TextDebugDevice: turns the unit test framework's XML-like report into readable text.
///
/// The unit library shipped without debug info, so this file was rebuilt from the binary (names of
/// parameters from the Skate 2 PDB; the layout is a reconstruction).

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "unit/unit.h"
#include "textdebugdevice.h"

namespace EATest {

/**
  \brief Prints text the report puts inside the element being followed: an error message, or one
         of the summary counts.
  \param string  The text.
*/
// 0x831B9D98
void TextDebugDevice::Print(const char *string)
{
    if (mLookingForError)
    {
        if (mVerbose)
        {
            sprintf(mStringBuffer, "FAILED - in %s (%s) - %s ", mCurrentFilename, mCurrentLine, string);
        }
        else
        {
            sprintf(mStringBuffer, "\nError: suite \"%s\", test \"%s\", Message \"%s\"\n", mCurrentSuite, mCurrentTest,
                    string);
        }
        pOutput->Print(mStringBuffer);
    }

    if (mLookingForTotalTests)
    {
        mLookingForTotalTests = false;
        if (mVerbose)
        {
            sprintf(mStringBuffer, "%s Tests, ", string);
            pOutput->Print(mStringBuffer);
        }
    }

    if (mLookingForTestsPassed)
    {
        mLookingForTestsPassed = false;
        if (mVerbose)
        {
            sprintf(mStringBuffer, "%s Passed, ", string);
            pOutput->Print(mStringBuffer);
        }
    }

    if (mLookingForTestsFailed)
    {
        mLookingForTestsFailed = false;
        if (mVerbose)
        {
            sprintf(mStringBuffer, "%s Failed\n", string);
            pOutput->Print(mStringBuffer);
        }
    }
}

/**
  \brief Notes which element starts (suite, test, error, the summary counts).
  \param string  The tag name.
*/
// 0x831B9EF8
void TextDebugDevice::OpenTag(const char *string)
{
    if (strcmp(string, "unit:suite") == 0)
    {
        mLookingForSuite = true;
    }
    else if (strcmp(string, "unit:test") == 0)
    {
        mLookingForTest = true;
    }
    else if (strcmp(string, "unit:error") == 0)
    {
        mLookingForError = true;
    }
    else if (strcmp(string, "unit:summary") == 0)
    {
        if (mVerbose)
        {
            pOutput->Print("\nSummary: ");
        }
    }
    else if (strcmp(string, "unit:totaltests") == 0)
    {
        mLookingForTotalTests = true;
    }
    else if (strcmp(string, "unit:testspassed") == 0)
    {
        mLookingForTestsPassed = true;
    }
    else if (strcmp(string, "unit:testsfailed") == 0)
    {
        mLookingForTestsFailed = true;
    }
}

/**
  \brief Ends a test: in verbose mode its line ends ("PASSED" unless an error was printed).
  \param string  The tag name.
*/
// 0x831BA0D8
void TextDebugDevice::CloseTag(const char *string)
{
    if (strcmp(string, "unit:test") == 0)
    {
        if (mVerbose)
        {
            if (mLookingForError)
            {
                pOutput->Print("\n");
            }
            else
            {
                pOutput->Print("PASSED\n");
            }
        }
        mLookingForError = false;
    }
}

/**
  \brief Takes the attributes of the element being followed: suite and test names, the test
         description, and the file and line of an error.
  \param attribute  The attribute name.
  \param value      Its value.
*/
// 0x831BA178
void TextDebugDevice::AddAttribute(const char *attribute, const char *value)
{
    if (mLookingForSuite && strcmp(attribute, "name") == 0)
    {
        mCurrentSuite = value;
        mLookingForSuite = false;
        if (mVerbose)
        {
            sprintf(mStringBuffer, "Suite %s\n", value);
            pOutput->Print(mStringBuffer);
        }
    }

    if (mLookingForTest && strcmp(attribute, "name") == 0)
    {
        mCurrentTest = value;
        if (mVerbose)
        {
            sprintf(mStringBuffer, "\t%s ", value);
            pOutput->Print(mStringBuffer);
        }
    }

    if (mLookingForTest && strcmp(attribute, "description") == 0)
    {
        mLookingForTest = false;
        if (mVerbose)
        {
            sprintf(mStringBuffer, "- %s - ", value);
            pOutput->Print(mStringBuffer);
        }
    }

    if (mLookingForError && strcmp(attribute, "filename") == 0)
    {
        strncpy(mCurrentFilename, value, sizeof(mCurrentFilename));
    }

    if (mLookingForError && strcmp(attribute, "line") == 0)
    {
        strncpy(mCurrentLine, value, sizeof(mCurrentLine));
    }
}

} // namespace EATest
