// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::LANTheaterInterceptor: the Theater emulation of LAN games (lantheaterinterceptor.cpp has the
/// protocol). Inline members on their PDB lines.

#ifndef FESL_INTERNAL_GAMEMANAGER_LANTHEATERINTERCEPTOR_H
#define FESL_INTERNAL_GAMEMANAGER_LANTHEATERINTERCEPTOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "lanbroadcastmanager.h"
#include "fesl/internal/ariestransport.h"

namespace Fesl {

class AttributeMap;
class DecodingBuffer;
class EncodingBuffer;
class GameManagerHostedGameImpl;
class Transactor;
class TransactorImpl;

/// Sits between the game manager's transactor and its Theater transport: Theater requests of LAN
/// games are answered here (emulated responses) from LAN packets exchanged with the other machines
/// through a LANBroadcastManager; everything else goes on to the Theater.
class LANTheaterInterceptor : public AriesTransport, private AriesTransportListener, public HeapStore, private LANBroadcastManagerListener
{
public:
    LANTheaterInterceptor(TheaterService *theaterService);

    virtual ~LANTheaterInterceptor();

    /// Puts the interceptor between t and its transport and opens the LAN side.
    bool Tap(Transactor *t, unsigned short broadcastPort);

    /// Gives the transactor its transport back and closes the LAN side.
    void Untap();

    /// This machine's LAN id (the LAN broadcast manager's).




    unsigned int GetLANId() const { return mLANBroadcastManager->GetLANId(); }  // 0x832C8198

    // AriesTransport
    virtual void SetListener(AriesTransportListener *acl);

    virtual int Idle(unsigned long curMillis);

    virtual int SendPacket(AriesPacket *ap);

    // AriesTransportListener (the real transport's events)
    virtual void ConnMade();

    virtual void ConnBroken();

    virtual void ConnError(int err);

    virtual void PacketArrived(AriesPacket &ap);

    /// The LAN packets: the first byte of each.
    enum LANPacketTypes
    {
        LAN_PACKET_GLST = 0,
        LAN_PACKET_GLST_RESPONSE = 1,
        LAN_PACKET_GDAT_REQUEST = 2,
        LAN_PACKET_GDAT_RESPONSE = 3,
        LAN_PACKET_EGAM = 4,
        LAN_PACKET_EGAM_RESPONSE = 5,
        LAN_PACKET_EGRS = 6,
        LAN_PACKET_ECNL = 7,
        LAN_PACKET_RGAM = 8,
        LAN_PACKET_HACK = 9,
        LAN_PACKET_HACK_RESPONSE = 10,
        LAN_PACKET_HTSN = 11,
        LAN_PACKET_HTFN = 12,
    };

    /// The host's answer to an EGAM packet.
    enum LANEGAMResponse
    {
        LAN_EGAM_OK = 0,
        LAN_EGAM_DNE = 1,
        LAN_EGAM_FULL = 2,
        LAN_EGAM_CLOSED = 3,
    };

    class LANHostedGameInfo;

private:
    void Clear();
    static void CopyTid(Transaction *res, Transaction *req);
    static void AddGameInfo(Transaction *res, int gameId);
    void TransactionArrived(Transaction *res);
    void EmulateLANLDAT(int tid);
    void EmulateGenericResponse(Transaction *request, Transaction **response);
    void EmulateUnsupportedPlatformError(Transaction *req);
    Transaction *EmulateEGRQ(int gameId, unsigned int lanId, const char *username, __int64 userId, GamePlayerType playerType);
    Transaction *EmulateEGEG(int gameId, unsigned int lanId, bool allowed, unsigned int pid);
    void EmulateKick(int gid, unsigned int pid);
    void EmulateGREM(int gid);
    void EmulateHTSN(int gameId, unsigned int hostId);
    Transaction *EmulateHTFN(int gameId, int newGameId, bool hostKeepAlive);
    void HandleLobbyList(Transaction *req);
    void HandleLobbyListReal(AriesPacket *ap);
    void HandleGameList(Transaction *req);
    void HandleGetGameData(Transaction *req);
    void HandleCreateGame(Transaction *req);
    void HandleEnterGame(Transaction *req);
    void HandleEnterGameResponse(Transaction *req);
    void HandlePlayerEntered(Transaction *req);
    void HandlePlayerExited(Transaction *req);
    void HandleLeaveGame(Transaction *req);
    void HandleDestroyGame(Transaction *req);
    void HandleHostTransferRequest(Transaction *req);
    void HandleHostLost(Transaction *req);
    void HandleHostAcknowledge(Transaction *req);
    void HandleHostTransferResponse(Transaction *req);
    void HandleEGAMTimeout(unsigned int tid);
    void HandleGDATTimeout(unsigned int tid);
    void HandleHLSTOrHTSNTimeout(int gameId);
    void HandleGLSTTimeout(unsigned int tid);
    virtual void OnReceive(unsigned int from, unsigned int addr, char *data, unsigned int dataSize, bool broadcast);

    void HandleGLSTPacket(unsigned int from, unsigned int addr, DecodingBuffer *buf);
    void HandleGLSTResponsePacket(unsigned int from, unsigned int addr, DecodingBuffer *buf);
    void HandleGDATRequestPacket(unsigned int from, unsigned int addr, DecodingBuffer *buf);
    void HandleGDATResponsePacket(unsigned int from, unsigned int addr, DecodingBuffer *buf);
    void HandleEGAMPacket(unsigned int from, unsigned int addr, DecodingBuffer *buf);
    void HandleEGAMResponsePacket(unsigned int from, unsigned int addr, DecodingBuffer *buf);
    void HandleEGRSPacket(unsigned int from, unsigned int addr, DecodingBuffer *buf);
    void HandleECNLPacket(unsigned int from, unsigned int addr, DecodingBuffer *buf);
    void HandleRGAMPacket(unsigned int from, unsigned int addr, DecodingBuffer *buf);
    void HandleHACKPacket(unsigned int from, unsigned int addr, DecodingBuffer *buf);
    void HandleHACKResponsePacket(unsigned int from, unsigned int addr, DecodingBuffer *buf);
    void HandleHTSNPacket(unsigned int from, unsigned int addr, DecodingBuffer *buf);
    void HandleHTFNPacket(unsigned int from, unsigned int addr, DecodingBuffer *buf);

    void EncodeGDATPacket(GameManagerHostedGameImpl *game, EncodingBuffer *buf);
    int DecodeGDATPacketToTransaction(DecodingBuffer *buf, Transaction *res);
    void SendDestroyPacket(int gid);

    static void EncodeTransactionAttributes(EncodingBuffer *buf, Transaction *txn, const char *prefix);
    static void EncodeAttributes(EncodingBuffer *buf, AttributeMap *map);
    static void DecodeTransactionAttributes(DecodingBuffer *buf, Transaction *txn, const char *prefix);
    AttributeMap *DecodeAttributes(DecodingBuffer *buf);

    LANTheaterInterceptor::LANHostedGameInfo *GetGameInfo(int gameId);
    void RemoveGameInfo(int gameId);
    void RemoveGameInfo(Transaction *req);

    GameManagerHostedGameImpl *GetGameObject(int gid);
    unsigned int GetLocalIdFromGame(GameManagerHostedGameImpl *game);
    unsigned int FindNextNewHost(int gameId, unsigned int startPlayerId, unsigned int lastHost, unsigned int filterHost);

public:
    /// An emulated Theater response waiting in mArrivedTransactionQueue, with its own buffer.
    struct QueuedTransaction
    {
        Transaction txn;
        char buf[512];













        QueuedTransaction() : txn(buf, sizeof(buf)) {}  // 0x83339AC8
    };

    /// A request waiting for a LAN answer: what it waits for, its id and when it expires.
    struct TransactionTimer
    {
        enum TimerType
        {
            TIMER_TYPE_GLST = 0,
            TIMER_TYPE_GDAT = 1,
            TIMER_TYPE_EGAM = 2,
            TIMER_TYPE_HLST = 3,
            TIMER_TYPE_HTSN = 4,
        };

        LANTheaterInterceptor::TransactionTimer::TimerType type;
        unsigned int id;
        unsigned int expires;

        TransactionTimer();
    };

    typedef plasma_eastl::fixed_vector<LANTheaterInterceptor::TransactionTimer,4,1> TransactionTimerList;
    typedef plasma_eastl::fixed_list<Transaction,16,1> TransactionList;
    typedef plasma_eastl::vector_map<int,plasma_eastl::fixed_list<Transaction,16,1>,plasma_eastl::less<int>,plasma_eastl::allocator,plasma_eastl::vector<plasma_eastl::pair<int,plasma_eastl::fixed_list<Transaction,16,1> >,plasma_eastl::allocator> > GLSTMap;

    /// A game this machine hosts: its id and its players' ids by LAN id (and back); new players get
    /// the ids after mCurrentPlayerRef.
    class LANHostedGameInfo
    {
        int mGameId;
        unsigned int mCurrentPlayerRef;
        plasma_eastl::vector_map<unsigned int,unsigned int,plasma_eastl::less<unsigned int>,plasma_eastl::allocator,plasma_eastl::vector<plasma_eastl::pair<unsigned int,unsigned int>,plasma_eastl::allocator> > mPIDToLANIdMap;
        plasma_eastl::vector_map<unsigned int,unsigned int,plasma_eastl::less<unsigned int>,plasma_eastl::allocator,plasma_eastl::vector<plasma_eastl::pair<unsigned int,unsigned int>,plasma_eastl::allocator> > mLANIdToPIDMap;

    public:
        typedef plasma_eastl::vector_map<unsigned int,unsigned int,plasma_eastl::less<unsigned int>,plasma_eastl::allocator,plasma_eastl::vector<plasma_eastl::pair<unsigned int,unsigned int>,plasma_eastl::allocator> > PlayerIdMap;

        LANHostedGameInfo();

        void Init(int gameId, unsigned int maxPlayers);

        unsigned int AddPlayer(unsigned int lanId);

        void RemovePlayerByPID(unsigned int playerId);

        void RemovePlayerByLANId(unsigned int id);

        unsigned int GetPlayerIdFromLANId(unsigned int lanId) const;

        unsigned int GetLANIdFromPlayerId(unsigned int playerId) const;

        unsigned int GetCurrentPlayerRef();





        void SetCurrentPlayerRef(unsigned int ref) { mCurrentPlayerRef = ref; }  // 0x83339BC8
    };

    /// The host migration of a game this machine is in: the arbitrator (lowest player id), the new
    /// host being tried, the lost host, the host asked for, and how far it has got.
    struct LANHostMigrationTracker
    {
        unsigned int mArbitratorPID;
        unsigned int mCurrentNewHost;
        unsigned int mLastHost;
        unsigned int mRequestedHost;
        bool mHLSTSent;
        bool mHTSNReceived;
        bool mHostKeepAlive;

        LANHostMigrationTracker() : mArbitratorPID(0), mCurrentNewHost(0), mLastHost(0), mRequestedHost(0xFFFFFFFF), mHLSTSent(false), mHTSNReceived(false), mHostKeepAlive(false) {}  // 0x8334B768
    };

    typedef plasma_eastl::vector_map<int,LANTheaterInterceptor::LANHostMigrationTracker,plasma_eastl::less<int>,plasma_eastl::allocator,plasma_eastl::vector<plasma_eastl::pair<int,LANTheaterInterceptor::LANHostMigrationTracker>,plasma_eastl::allocator> > LANHostMigrationTrackerMap;
    typedef plasma_eastl::vector_map<int,LANTheaterInterceptor::LANHostedGameInfo,plasma_eastl::less<int>,plasma_eastl::allocator,plasma_eastl::vector<plasma_eastl::pair<int,LANTheaterInterceptor::LANHostedGameInfo>,plasma_eastl::allocator> > LANHostedGameInfoMap;

private:
    void AddTimer(LANTheaterInterceptor::TransactionTimer::TimerType type, unsigned int id, unsigned int duration);

    void CancelTimer(LANTheaterInterceptor::TransactionTimer::TimerType type, unsigned int id);

    HeapLinkedList<LANTheaterInterceptor::QueuedTransaction> mArrivedTransactionQueue;
    plasma_eastl::fixed_vector<LANTheaterInterceptor::TransactionTimer,4,1> mTransactionTimerList;
    plasma_eastl::vector_map<int,plasma_eastl::fixed_list<Transaction,16,1>,plasma_eastl::less<int>,plasma_eastl::allocator,plasma_eastl::vector<plasma_eastl::pair<int,plasma_eastl::fixed_list<Transaction,16,1> >,plasma_eastl::allocator> > mGLSTMap;
    bool mTapped;
    bool mLANOnly;
    TheaterService *mTheaterService;
    TransactorImpl *mTransactor;
    AriesTransport *mInternetTransport;
    plasma_eastl::vector_map<int,LANTheaterInterceptor::LANHostedGameInfo,plasma_eastl::less<int>,plasma_eastl::allocator,plasma_eastl::vector<plasma_eastl::pair<int,LANTheaterInterceptor::LANHostedGameInfo>,plasma_eastl::allocator> > mLANHostedGameInfoMap;
    unsigned char mCurrentGameCounter;
    plasma_eastl::vector_map<int,LANTheaterInterceptor::LANHostMigrationTracker,plasma_eastl::less<int>,plasma_eastl::allocator,plasma_eastl::vector<plasma_eastl::pair<int,LANTheaterInterceptor::LANHostMigrationTracker>,plasma_eastl::allocator> > mLANHostMigrationTrackerMap;
    LANBroadcastManager *mLANBroadcastManager;
};

} // namespace Fesl

#endif // FESL_INTERNAL_GAMEMANAGER_LANTHEATERINTERCEPTOR_H
