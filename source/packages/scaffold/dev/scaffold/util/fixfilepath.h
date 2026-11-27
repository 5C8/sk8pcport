// (c) Electronic Arts. All Rights Reserved.

/// \file
/// FixFopenPath: turns a file name into the full path fopen needs on the Xbox 360 (C linkage).

#ifndef SCAFFOLD_UTIL_FIXFILEPATH_H
#define SCAFFOLD_UTIL_FIXFILEPATH_H

#if defined _MSC_VER
    #pragma once
#endif

/// Converts the slashes of filename to backslashes and writes the full path to szFullPath: the "d:"
/// device prefix (added when missing) followed by a backslash and the path.
extern "C" void FixFopenPath(const char *filename, char *szFullPath);

/// PC port: FIXFOPEN_PATH(path) is the path to hand to fopen / CreateFile for a path the console
/// code passes them directly ("d:\\ots_stats.xml", "d:\\" + name, relative names, which the console
/// resolved against d:): the host path from the platform layer's mapping (sk8pc::MapFopenPath; ""
/// for an unmapped device, so the open fails).  Returns a per-thread buffer, valid until the
/// thread's next call.  On the console it is the path itself.
#if defined(EA_PLATFORM_XENON)
    #define FIXFOPEN_PATH(path) (path)
#else
extern "C" const char *FixFopenPathPC(const char *filename);
    #define FIXFOPEN_PATH(path) FixFopenPathPC(path)
#endif

#endif // SCAFFOLD_UTIL_FIXFILEPATH_H
