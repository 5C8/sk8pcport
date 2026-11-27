// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Net::SyncChecker: generates each frame's simulation checksum and compares it with the
/// peers' checksums for the same frame, writing the sync log of the first mismatching frame.

#include "netsyncchecker.h"

#include "net/NetUtil.h"
#include "rw/core/stdc/string.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include "sim/sim.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/print.h"
#include "EASTL/utility.h"

namespace {

/// Where the sync error logs are written (the root of the console's drive).
const char *kLogPath = "d:\\";

} // namespace

namespace Sk8 {
namespace Net {

/**
  \brief Creates a checker with mQueueSize free checksum slots and no peers.
  \param level      The sync level the checksums are generated at (SL_None: all checksums 0).
  \param queueSize  The number of frames a checksum is kept before it is compared.
*/
// 0x82CFC968
SyncChecker::SyncChecker(Sk8::SyncLog::SyncLevel level, unsigned int queueSize)
    : mSyncLevel(level),
      mQueueSize(queueSize),
      mInSync(true)
{
    Reset();
}

/**
  \brief Takes a free checksum slot and queues it as a local checksum.
  \return The slot's checksum.
*/
// 0x82CE9F08
unsigned int SyncChecker::GetFreeChecksum()
{
#line 36
    XCORE_ASSERT(!mFreeChecksums.empty());
    unsigned int top = mFreeChecksums.front();
    mFreeChecksums.pop_front();
    mLocalChecksums.push_back(top);
    return top;
}

/**
  \brief Starts collecting the checksums of a peer (an empty queue; a queue the peer already had
         is dropped).
  \param peerID  The peer's ID.
*/
// 0x82D009B0
void SyncChecker::AddPeer(__int64 peerID)
{
    RmvPeer(peerID);
    ChecksumQueue remoteQueue;
    mRemoteChecksums.insert(eastl::make_pair(peerID, remoteQueue));
}

/**
  \brief Stops collecting the checksums of a peer.
  \param peerID  The peer's ID.
*/
// 0x82CF5040
void SyncChecker::RmvPeer(__int64 peerID)
{
    RemoteChecksums::iterator it = mRemoteChecksums.find(peerID);
    if (it != mRemoteChecksums.end())
    {
        mRemoteChecksums.erase(it);
    }
}

/**
  \brief Queues a checksum a peer sent (ignored for an unknown peer).
  \param peerID    The peer's ID.
  \param checksum  The peer's checksum of its next frame.
*/
// 0x82CE9FE0
void SyncChecker::AddChecksum(__int64 peerID, unsigned int checksum)
{
    RemoteChecksums::iterator it = mRemoteChecksums.find(peerID);
    if (it != mRemoteChecksums.end())
    {
        it->second.push_back(checksum);
    }
}

/**
  \brief Compares the oldest local checksum with each peer's oldest checksum (the frame mQueueSize
         frames back). The first mismatch clears mInSync; when the checker was still in sync, the
         frame's sync log is written to a file. The frame's sync log is then dropped.
  \param frame  The current frame.
*/
// 0x82CEA098
void SyncChecker::DoSyncChecking(unsigned int frame)
{
#line 79
    PROFILE_FUNCTION();

#line 81
    XCORE_ASSERT(!mLocalChecksums.empty());
    const unsigned int localChecksum = mLocalChecksums.front();
    mLocalChecksums.pop_front();

    const unsigned int syncFrame = frame - mQueueSize;
    bool syncError = false;
    SyncLogMap::iterator syncIt = mSyncLogs.find(syncFrame);

    for (RemoteChecksums::iterator it = mRemoteChecksums.begin(); it != mRemoteChecksums.end() && !syncError; ++it)
    {
        ChecksumQueue &remoteQueue = it->second;
        if (!remoteQueue.empty())
        {
            const unsigned int remoteChecksum = remoteQueue.front();
            remoteQueue.pop_front();

            if (remoteChecksum != localChecksum)
            {
                syncError = true;
#line 105
                XCORE_SPAM("Sync Error Detected for frame %d [%d != %d]\n", syncFrame, localChecksum, remoteChecksum);

                // Only the first error after being in sync writes its log.
                if (syncIt != mSyncLogs.end() && mInSync)
                {
                    Ptr<Sk8::SyncLog> log = syncIt->second;
                    char fileName[256];
                    rw::core::stdc::Snprintf(fileName, sizeof(fileName), "%ssyncerror-frame%d-%s.log", kLogPath, syncFrame, GetLocalUser()->GetUsername());
                    log->PrintToFile(fileName);
                }
            }
        }
    }

    mInSync = !syncError;

    if (syncIt != mSyncLogs.end())
    {
        mSyncLogs.erase(syncIt);
    }
}

/**
  \brief Computes the simulation's checksum for a frame at mSyncLevel, keeps the frame's sync log
         for DoSyncChecking and queues the checksum as a free checksum slot (0 at SL_None).
  \param frame  The frame the checksum is for.
*/
// 0x82CEA3F0
void SyncChecker::GenerateChecksum(unsigned int frame)
{
#line 137
    PROFILE_FUNCTION();
    unsigned int checksum = 0;

    if (mSyncLevel != Sk8::SyncLog::SL_None)
    {
        Ptr<Sk8::SyncLog> log = new ("SyncChecker") Sk8::SyncLog(mSyncLevel, Sk8::SyncLog::SS_World);
        TheSimulation::Get().GetSyncLog(*log);
        checksum = log->GetCheckSum();
        mSyncLogs.insert(eastl::make_pair(frame, log));
    }

    mFreeChecksums.push_back(checksum);
}

/**
  \brief Refills the free checksum slots (mQueueSize zeros) and drops the local and peer
         checksums and the sync logs; the checker is in sync again.
*/
// 0x82CFB5F0
void SyncChecker::Reset()
{
    mFreeChecksums.clear();
    mFreeChecksums.resize(mQueueSize, 0);
    mLocalChecksums.clear();
    mRemoteChecksums.clear();
    mSyncLogs.clear();
    mInSync = true;
}

} // namespace Net
} // namespace Sk8
