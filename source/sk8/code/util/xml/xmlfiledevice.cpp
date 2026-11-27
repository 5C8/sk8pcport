// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Xml::WriterOutputFile: the XML writer output that writes to a stdio file.

#include "xmlfiledevice.h"

#include "scaffold/util/fixfilepath.h"
#include "xcore/impl/print.h"

#include <stdio.h>

namespace Sk8 {
namespace Xml {

/**
  \brief Opens a file for writing (binary); warns on the spam channel when it cannot.
  \param filename  The file's path (fixed up with FixFopenPath).
*/
// 0x830B3B68
#line 16
WriterOutputFile::WriterOutputFile(const char *filename)
: mFile(NULL)
{
    Open(filename);

    if (mFile == NULL)
    {
        XCORE_SPAM("[WARNING] Failed to open file '%s' for writing\n", filename);
    }
}

/**
  \brief Closes the file.
*/
// 0x830B3BF0
#line 28
WriterOutputFile::~WriterOutputFile()
{
    Close();
}

/**
  \brief Opens a file for writing (binary).
  \param filename  The file's path (fixed up with FixFopenPath).
  \return          False when a file is already open or the file cannot be created.
*/
// 0x830A3668
#line 33
bool WriterOutputFile::Open(const char *filename)
{
    if (mFile != NULL)
        return false;

    char fixedPath[256];
    FixFopenPath(filename, fixedPath);
    mFile = fopen(fixedPath, "wb");
    return mFile != NULL;
}

/**
  \brief Closes the file, if one is open.
*/
// 0x830A3700
#line 49
void WriterOutputFile::Close()
{
    if (mFile != NULL)
    {
        fclose(mFile);
        mFile = NULL;
    }
}

/**
  \brief Writes text to the file, if one is open.
*/
// 0x830A3750
#line 58
void WriterOutputFile::Output(const char *string, unsigned int length)
{
    if (mFile != NULL)
        fwrite(string, length, 1, mFile);
}

} // namespace Xml
} // namespace Sk8
