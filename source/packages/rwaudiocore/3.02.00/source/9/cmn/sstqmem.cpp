// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SNDSTRM_queuemem: queues a block of memory on a stream.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists sstqmem.cpp; Skate 2 dropped the code);
/// It sits between sgpwave.cpp's and mtdecf.cpp's code, which fits the ALPHA order (UNPROVEN). Names of parameters and locals are reconstructions.

#include "snd/sndo.h"
#include "sndcmn.h"
#include "sistream.h"

/**
  \brief Queues stream data in memory on a stream.
  \param strmHandle  The stream.
  \param hold        Hold time of the request.
  \param pData       The memory.
  \param size        Size of the data.
  \param offset      Offset of the data in the memory.
  \return            The request handle or an error (SNDSTRMI_queue).
*/
// 0x83191600
int SNDSTRM_queuemem(int strmHandle, int hold, void *pData, int size, int offset)
{
    return SNDSTRMI_queue(strmHandle, hold, (char *)pData + offset, size, 1);
}
