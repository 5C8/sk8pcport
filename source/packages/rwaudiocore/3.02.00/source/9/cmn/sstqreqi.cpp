// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SNDSTRM_queuerequestid: queues a request of the rwcore stream a tap reads on a stream.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists sstqreqi.cpp; Skate 2 dropped the code);
/// It sits between sgpwave.cpp's and mtdecf.cpp's code, which fits the ALPHA order (UNPROVEN). Names of parameters and locals are reconstructions.

#include "snd/sndo.h"
#include "sndcmn.h"
#include "sistream.h"

/**
  \brief Queues a request a stream's tap source already has (its rwcore request id) on the stream.
  \param strmHandle  The stream.
  \param hold        Hold time of the request.
  \param requestId   The rwcore request id.
  \return            The request handle or an error (SNDSTRMI_queue).
*/
// 0x83191610
int SNDSTRM_queuerequestid(int strmHandle, int hold, int requestId)
{
    return SNDSTRMI_queue(strmHandle, hold, 0, requestId, 2);
}
