// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Net::SyncChecker: compares the simulation checksums of the peers of an online game.

#ifndef NET_IMPL_NETSYNCCHECKER_H
#define NET_IMPL_NETSYNCCHECKER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/deque.h"
#include "EASTL/map.h"
#include "util/synclog.h"

namespace Sk8 {
namespace Net {

/// Checks that the peers of an online game simulate identically: each frame's local checksum
/// (GenerateChecksum, from a pool of free checksum slots) is sent with the frame's commands and
/// compared with the peers' checksums for the same frame (AddChecksum, DoSyncChecking); a mismatch
/// clears mInSync and writes the sync logs.
class SyncChecker
{
    typedef eastl::deque<unsigned int,eastl::allocator,64> ChecksumQueue;
    typedef eastl::map<__int64,eastl::deque<unsigned int,eastl::allocator,64>,eastl::less<__int64>,eastl::allocator> RemoteChecksums;
    typedef eastl::map<unsigned int,Ptr<Sk8::SyncLog>,eastl::less<unsigned int>,eastl::allocator> SyncLogMap;
    Sk8::SyncLog::SyncLevel mSyncLevel;
    const unsigned int mQueueSize;
    eastl::deque<unsigned int,eastl::allocator,64> mFreeChecksums;
    eastl::deque<unsigned int,eastl::allocator,64> mLocalChecksums;
    eastl::map<__int64,eastl::deque<unsigned int,eastl::allocator,64>,eastl::less<__int64>,eastl::allocator> mRemoteChecksums;
    eastl::map<unsigned int,Ptr<Sk8::SyncLog>,eastl::less<unsigned int>,eastl::allocator> mSyncLogs;
    bool mInSync;

public:
    SyncChecker(Sk8::SyncLog::SyncLevel level, unsigned int queueSize);

    // 0x82CD7C30
    unsigned int GetFreeChecksumCount() const { return mFreeChecksums.size(); }
    // 0x82CD7C90
    unsigned int GetLocalChecksumCount() const { return mLocalChecksums.size(); }
    // 0x82CCE7E0
    unsigned int NeedLocalChecksum() const { return mLocalChecksums.empty() && !mFreeChecksums.empty(); }
    // 0x82CC17A0
    bool IsInSync() const { return mInSync; }

    unsigned int GetFreeChecksum();

    void AddPeer(__int64 peerID);

    void RmvPeer(__int64 peerID);

    void AddChecksum(__int64 peerID, unsigned int checksum);

    void DoSyncChecking(unsigned int frame);

    void GenerateChecksum(unsigned int frame);

    void Reset();
};

} // namespace Net
} // namespace Sk8

#endif // NET_IMPL_NETSYNCCHECKER_H
