// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SND9 profiling: SNDPROFILE_functions (this build keeps no function profile).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists sprof.cpp; UNPROVEN for
/// 3.02.00), its position checked against the bulk unit's alphabetical emission order. Names of parameters and
/// locals are reconstructions.

#include "snd/sndo.h"
#include "sndcmn.h"

/**
  \brief The function profile of the sound system as text; this build records none, so the text is empty.
  \return  The text (a static buffer).
*/
// 0x8312D1C0
char *SNDPROFILE_functions()
{
    // Size of the buffer unknown (at most 4 bytes of .bss in the binary).
    static char functions[1];
    functions[0] = 0;
    return functions;
}
