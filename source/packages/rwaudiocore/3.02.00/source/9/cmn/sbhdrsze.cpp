// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SNDbankheadersize: the size of a sound bank (header and sample data).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists sbhdrsze.cpp; Skate 2 dropped the code);
/// It sits between sattrdef.cpp's and sclcptch.cpp's code, which fits the ALPHA order (UNPROVEN). Names of parameters and locals are reconstructions.

#include "sndcmn.h"

/**
  \brief The size of a loaded bank: its header plus its sample data. The bank is not checked.
  \param bank  The bank.
  \return      The size in bytes.
*/
// 0x8312A7B8
int SNDbankheadersize(int bank)
{
    return sndgs.banklist[bank].phdr->spusize + sndgs.banklist[bank].phdr->hdrsize;
}
