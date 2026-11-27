// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE::User: file and print functions the Sk8 side of the ICE library provides.

#ifndef ICE_SK8_ICEUSERFILE_H
#define ICE_SK8_ICEUSERFILE_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stdio.h>

// Sk8 implementations of the ICE library's file access (FileOpen, FileClose, FilePrintf) and text output
// (Print, StringPrintf, StringPrintfArg).
namespace ICE {
namespace User {

_iobuf *FileOpen(const char *filename, const char *flags);

void FileClose(_iobuf *f);

int FilePrintf(_iobuf *f, const char *fmt, ...);

void Print(const char *fmt, ...);

void StringPrintf(char *buf, const char *fmt, ...);

void StringPrintfArg(char *buf, const char *fmt, char *argList);

} // namespace User
} // namespace ICE

#endif // ICE_SK8_ICEUSERFILE_H
