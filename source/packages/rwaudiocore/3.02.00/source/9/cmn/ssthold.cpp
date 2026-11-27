// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SNDSTRM_modifyhold: changes the hold time of a request queued on a stream.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists ssthold.cpp; Skate 2 dropped the code);
/// Its position between sreallocbuf.cpp's and svol.cpp's code fits the ALPHA order (UNPROVEN). Names of parameters and locals are reconstructions.

#include "sndcmn.h"
#include "sistream.h"

/**
  \brief Changes the hold time of a stream request (under the sound system's lock).
  \param requestHandle  The stream request.
  \param hold           The new hold time; only its low 16 bits are kept (sign-extended), as in the binary.
  \return               0, or kSndErrorParam for a request that does not exist.
*/
// 0x831677A8
int SNDSTRM_modifyhold(int requestHandle, int hold)
{
    int result = kSndErrorParam;
    rw::audio::core::System::GetInstance()->Lock();
    SNDSTREAMREQUEST *pRequest = SNDSTRMI_getrequestptr(requestHandle);
    if (pRequest)
    {
        result = kSndErrorNone;
        pRequest->holdtime = (short)hold;
    }
    rw::audio::core::System::GetInstance()->Unlock();
    return result;
}
