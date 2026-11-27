// (c) Electronic Arts. All Rights Reserved.

/// \file
/// FixFopenPath: turns a file name into the full path fopen needs on the Xbox 360.

#include "fixfilepath.h"

#include "rw/core/stdc/string.h"
#include "xcore/impl/fileloader.h"

#if !defined(EA_PLATFORM_XENON)
#include "sk8pc/log.h"
#include "sk8pc/paths.h"
#endif

/**
  \brief Converts the slashes of filename to backslashes and writes the full path to szFullPath:
         the device prefix, a backslash and the path (a prefix filename already has is not
         repeated).
  \param filename    The file name.
  \param szFullPath  Receives the full path.
*/
// 0x83733AA0
void FixFopenPath(const char *filename, char *szFullPath)
{
#if !defined(EA_PLATFORM_XENON)
    // PC: the "d:" device is the data root of the platform layer (sk8pc/paths.h).  A name on an
    // unmapped device, or one whose host path does not fit the callers' 256-character buffers,
    // becomes "" so that fopen fails (the console's "d:\..." form would name the host's D:
    // drive).
    {
        char hostPath[1024];
        if (sk8pc::MapGamePath(filename, hostPath, sizeof(hostPath)) && rw::core::stdc::StringLength(hostPath) < 256)
        {
            rw::core::stdc::StringCopy(szFullPath, hostPath);
        }
        else
        {
            sk8pc::Logf("[sk8pc] FixFopenPath: %s has no host path\n", filename);
            szFullPath[0] = '\0';
        }
        return;
    }
#endif
    char fixedName[256];
    xcore::ConvertSlashes(filename, fixedName);

    // Two separate prefix strings, both "d:": a name may start with the root, which is stripped,
    // or with the device, which is then not added again.
    const char *root = "d:";
    const char *device = "d:";

    const char *path = fixedName;
    szFullPath[0] = '\0';
    if (rw::core::stdc::StringnCompare(fixedName, root, rw::core::stdc::StringLength(root)) == 0)
    {
        path = fixedName + rw::core::stdc::StringLength(root);
        rw::core::stdc::StringCopy(szFullPath, device);
    }
    else if (rw::core::stdc::StringnCompare(fixedName, device, rw::core::stdc::StringLength(device)) != 0)
    {
        rw::core::stdc::StringCopy(szFullPath, device);
    }

    if (*path != '\\')
    {
        rw::core::stdc::StringCat(szFullPath, "\\");
    }
    rw::core::stdc::StringCat(szFullPath, path);
}

#if !defined(EA_PLATFORM_XENON)
/**
  \brief PC port (FIXFOPEN_PATH): the host path for a path console code passes to fopen /
         CreateFile directly.
  \param filename  The console path.
  \return          The host path in a per-thread buffer ("" for an unmapped device).
*/
const char *FixFopenPathPC(const char *filename)
{
    static __declspec(thread) char sHostPath[1024];
    return sk8pc::MapFopenPath(filename, sHostPath, sizeof(sHostPath));
}
#endif
