// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptVersion: the library's version string (the build updates the date in it).
/// Apt.lib shipped without debug info: this file was rebuilt from the binary and Apt 3.02.02
/// AptVersion.cpp. Skate 2's Apt 2.07.01 lists aptversion.cpp, and the binary emits the function
/// between AptValueHelper.cpp's and DogmaAllocator.cpp's in the bulk unit (file name order).

#include "_Apt.h"

/**
  \brief The library's version and build date.
  \return  The string.
*/
// 0x839F09F8
const char *AptDebugVersionString()
{
    return
        "Apt-2.03.00" // version
        " built on "
        "Fri Apr 20 16:34:48 2007" // date
        ;
}
