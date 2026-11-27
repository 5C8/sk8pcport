// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The batched memory copy job: runs a list of copy records one after the other, each with the
/// copy routine its flags pick.

#include "animcmd/batchedmemcpy.h"

#include <string.h>
#include <xtl.h>

/// MemCopyJobRecord::flags bits.
enum
{
    kMemCopyFlag_Memcpy = 1,          ///< Plain memcpy.
    kMemCopyFlag_WriteCombined = 2    ///< XMemCpyStreaming_WriteCombined (destination in write-combined memory).
};

/**
  \brief Runs the copies of a batch. Records with a NULL source or destination or no bytes are
         skipped; the others use memcpy, XMemCpyStreaming_WriteCombined or XMemCpy by their flags.
  \param records     The copy records.
  \param numrecords  Number of records.
*/
// 0x83791198
void BatchedMemCopyJob(MemCopyJobRecord *records, unsigned int numrecords)
{
    // Starts fetching the first records into the cache.
    __dcbt(0, records);

    for (unsigned int i = 0; i < numrecords; i++)
    {
        // Nested tests on records[i]: the binary reloads the source and destination for the call
        // after testing them, which this form gives (a reference to the record does not).
        if (records[i].source != NULL)
        {
            if (records[i].destination != NULL)
            {
                if (records[i].bytes != 0)
                {
                    bool useMemcpy = (records[i].flags & kMemCopyFlag_Memcpy) != 0;
                    bool writeCombined = (records[i].flags & kMemCopyFlag_WriteCombined) != 0;
                    if (useMemcpy)
                        memcpy(records[i].destination, records[i].source, records[i].bytes);
                    else if (writeCombined)
                        XMemCpyStreaming_WriteCombined(records[i].destination, records[i].source, records[i].bytes);
                    else
                        XMemCpy(records[i].destination, records[i].source, records[i].bytes);
                }
            }
        }
    }
}

/**
  \brief Job entry point of BatchedMemCopyJob: the job's parameters are the records' address and
         count.
  \param records_addr  Address of the MemCopyJobRecord array.
  \param numrecords    Number of records.
  \param unused1       Unused job parameter.
  \param unused2       Unused job parameter.
*/
// 0x83791248
void BatchedMemCopyJob_EntryPoint(unsigned int records_addr, unsigned int numrecords, unsigned int unused1, unsigned int unused2)
{
    BatchedMemCopyJob((MemCopyJobRecord *)records_addr, numrecords);
}
