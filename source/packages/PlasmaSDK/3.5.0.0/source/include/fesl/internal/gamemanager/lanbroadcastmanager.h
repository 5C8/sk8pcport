// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::LANBroadcastManager and its listener: the UDP broadcast socket of the LAN game manager.

#ifndef FESL_INTERNAL_GAMEMANAGER_LANBROADCASTMANAGER_H
#define FESL_INTERNAL_GAMEMANAGER_LANBROADCASTMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "dirtynet.h"
#include "eastl/fixed_list.h"
#include "eastl/vector_map.h"
#include "fesl/internal/dispatcher.h"
#include "fesl/internal/heapstore.h"
#include "fesl/internal/theaterservice.h"

namespace Fesl {
/// Gets the received LAN packets: sender LAN id and address, payload, its size, sent to everyone or not.
class LANBroadcastManagerListener
{
public:
    virtual ~LANBroadcastManagerListener() {}  // 0x83339868

    virtual void OnReceive(unsigned int, unsigned int, char *, unsigned int, bool) = 0;
};

/// The UDP broadcast socket of the LAN game manager: packets sent repeatedly to one LAN id or to everyone
/// (split into 512-byte fragments), received ones filtered by title and sequence id, reassembled and
/// passed to the listeners.
class LANBroadcastManager : public HeapStore
{
    typedef plasma_eastl::fixed_list<LANSendRequest,32,1> SendListType;
    typedef plasma_eastl::fixed_list<unsigned int,32,0> SequenceWindow;
    typedef plasma_eastl::vector_map<unsigned int,plasma_eastl::fixed_list<unsigned int,32,0>,plasma_eastl::less<unsigned int>,plasma_eastl::allocator,plasma_eastl::vector<plasma_eastl::pair<unsigned int,plasma_eastl::fixed_list<unsigned int,32,0> >,plasma_eastl::allocator> > SequenceMap;

public:
    LANBroadcastManager();

    virtual ~LANBroadcastManager();

    /// Opens and binds the socket; false if that fails.
    bool Initialize();

    /// Closes the socket and drops the receive state.
    void Shutdown();


















    void AddListener(LANBroadcastManagerListener *listener) { mDispatcher.AddListener(listener); }  // 0x833399F8
    void RemoveListener(LANBroadcastManagerListener *listener) { mDispatcher.RemoveListener(listener); }  // 0x83339A30

    void Idle(unsigned long millis);
    int Send(unsigned int destination, const void *data, unsigned int dataSize, unsigned long sendFrequencyMs, unsigned int sendCount);
    int Broadcast(const void *data, unsigned int dataSize, unsigned long sendFrequencyMs, unsigned int sendCount);


    unsigned int GetLANId() const { return mLANId; }  // 0x832C81D0

private:
    void Clear();

    void SendBroadcastPacket(LANSendRequest *request);

    void HandleReceivedFragment(LANBroadcastPacket *fragment, unsigned int dataLen, unsigned int addr);

public:
    /// A packet being reassembled from its fragments: fragments and bytes in so far, and the buffer.
    struct FragmentedPacket
    {
        unsigned int fragmentCount;
        unsigned int dataSize;
        char *data;













        FragmentedPacket() : fragmentCount(0), dataSize(0), data(NULL) {}  // 0x8334A520
    };

    typedef plasma_eastl::vector_map<unsigned int,LANBroadcastManager::FragmentedPacket,plasma_eastl::less<unsigned int>,plasma_eastl::allocator,plasma_eastl::vector<plasma_eastl::pair<unsigned int,LANBroadcastManager::FragmentedPacket>,plasma_eastl::allocator> > FragmentMap;

private:
    Dispatcher<LANBroadcastManagerListener,8> mDispatcher;
    SocketT *mBroadcastSocket;
    unsigned int mLANId;
    unsigned short mSessionNonce;
    unsigned int mCurrentSequenceId;
    char mClientString[8];
    static const unsigned int MAX_SIMULTANEOUS_MESSAGES = 32;   // pending sends, fragments of one packet, ids per sequence window
    plasma_eastl::fixed_list<LANSendRequest,32,1> mSendList;
    plasma_eastl::vector_map<unsigned int,plasma_eastl::fixed_list<unsigned int,32,0>,plasma_eastl::less<unsigned int>,plasma_eastl::allocator,plasma_eastl::vector<plasma_eastl::pair<unsigned int,plasma_eastl::fixed_list<unsigned int,32,0> >,plasma_eastl::allocator> > mSequenceWindows;
    plasma_eastl::vector_map<unsigned int,LANBroadcastManager::FragmentedPacket,plasma_eastl::less<unsigned int>,plasma_eastl::allocator,plasma_eastl::vector<plasma_eastl::pair<unsigned int,LANBroadcastManager::FragmentedPacket>,plasma_eastl::allocator> > mReceivedFragments;
};

} // namespace Fesl

#endif // FESL_INTERNAL_GAMEMANAGER_LANBROADCASTMANAGER_H
