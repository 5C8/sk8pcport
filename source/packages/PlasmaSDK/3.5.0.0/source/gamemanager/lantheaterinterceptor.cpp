// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::LANTheaterInterceptor: sits between the game manager's transactor and the Theater connection
/// and emulates the Theater for LAN games (lobby LAN, id -2) over the LAN broadcast manager: game
/// lists, game data, enter/leave, host migration, and the LAN host's bookkeeping of its players.

#include "fesl/debug.h"
#include "fesl/error.h"
#include "fesl/hubsingle.h"
#include "fesl/threads.h"
#include "fesl/transaction.h"
#include "fesl/communicator/plasmausermanager.h"
#include "fesl/gamemanager/encodable.h"
#include "fesl/internal/allocimpl.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/internal/statemachine.h"
#include "fesl/internal/transactorimpl.h"
#include "fesl/internal/gamemanager/gamemanagergameimpl.h"
#include "fesl/internal/gamemanager/gamemanagerimpl.h"
#include "fesl/internal/gamemanager/gamemanagerplayerimpl.h"
#include "fesl/internal/gamemanager/lantheaterinterceptor.h"

#include <stdio.h>
#include <string.h>

// How the LAN emulation works
//
// The game manager talks to the Theater through its transactor. Tap() puts this interceptor between
// the transactor and the real transport: every packet the transactor sends comes to SendPacket(),
// which passes it on to the Theater (Internet games) or handles it here (games in the LAN lobby, or
// everything when the Theater connection is down: LAN only). Handled requests are answered by
// queueing emulated Theater responses, which Idle() hands to the transactor one per call as if they
// had arrived from the Theater.
//
// The machines on the LAN talk to each other with LAN packets (LANPacketTypes, first byte) through
// the LAN broadcast manager:
//   GLST  game list request (broadcast) -> GLST_RESPONSE from every host with a matching game
//   GDAT  game data request (broadcast) -> GDAT_RESPONSE from the game's host
//   EGAM  enter game request to the host -> the host's game manager decides (EGRQ emulated to it),
//         EGAM_RESPONSE to the joining machine
//   EGRS  the host's player list update after a join, ECNL leave, RGAM game removed
//   HACK  host acknowledge (migration), HACK_RESPONSE, HTSN host transfer, HTFN transfer finished
//
// The host keeps a LANHostedGameInfo per hosted game (its players' LAN ids by player id); every
// machine keeps a LANHostMigrationTracker per game it is in. Requests waiting for LAN answers have a
// TransactionTimer: GLST answers are collected for a while, the others time out with an error.
//
// Lobby id -2 is the LAN lobby; game ids of LAN games are made of the host's LAN id and a counter.

namespace Fesl {

/// The error code of requests a LAN game cannot do (the Theater's error for them on this platform).
enum { kUnsupportedPlatformError = -112 };









































/// Sets the interceptor up for the given Theater service; it does nothing until tapped.
// 0x83324A30
LANTheaterInterceptor::LANTheaterInterceptor(TheaterService *theaterService)
{
    Clear();
    mTapped = false;
    mTheaterService = theaterService;

    // The emulated responses waiting for Idle (4 nodes, growing by 4, held by value).
    mArrivedTransactionQueue.Alloc(4, 4, false, false);
}

// 0x83324B28
LANTheaterInterceptor::~LANTheaterInterceptor()
{
    Untap();

    Clear();

    // The queued responses go too.
    mArrivedTransactionQueue.Dealloc();
}

// 0x83324C40
void LANTheaterInterceptor::Clear()
{
    mTapped = false;
    mLANOnly = false;
    mTheaterService = NULL;
    mTransactor = NULL;
    mInternetTransport = NULL;
    mCurrentGameCounter = 0;
}




/// Puts the interceptor between the transactor and its transport and opens the LAN broadcast socket
/// on broadcastPort's manager (the port comes from the title parameters); true if that worked (or
/// it was tapped already).
// 0x83324CA8
bool LANTheaterInterceptor::Tap(Transactor *t, unsigned short broadcastPort)
{
    // Already tapped.
    if (mTapped)
        return true;

    mTapped = true;
    mTransactor = static_cast<TransactorImpl *>(t);
    mInternetTransport = mTransactor->GetTransport();

    // The transactor now sends through this, and the real transport delivers to this.
    mTransactor->SetTransport(this);
    mInternetTransport->SetListener(this);

    // No Theater connection: LAN only, and the transactor sees a connection at once.
    if (mTransactor->GetStateMachine()->GetState() == 0)
    {
        mLANOnly = true;
        ConnMade();
    }

    // The LAN side.
    mLANBroadcastManager = new LANBroadcastManager();
    bool result = mLANBroadcastManager->Initialize();
    mLANBroadcastManager->AddListener(this);

    return result;
}
/// Gives the transactor its transport back and closes the LAN side.
// 0x83324E70
void LANTheaterInterceptor::Untap()
{
    // Not tapped.
    if (!mTapped)
        return;

    if (mLANBroadcastManager != NULL)
    {
        mLANBroadcastManager->RemoveListener(this);
        mLANBroadcastManager->Shutdown();
        delete mLANBroadcastManager;
        mLANBroadcastManager = NULL;
    }

    mTransactor->SetTransport(mInternetTransport);
    mInternetTransport->SetListener(mTransactor);

    mTapped = false;
}

// 0x83324FD8
void LANTheaterInterceptor::SetListener(AriesTransportListener *acl)
{
    // The listener is always the tapped transactor.
}
// 0x83325000
void LANTheaterInterceptor::ConnMade()
{
    mTransactor->ConnMade();
}

// 0x83325048
void LANTheaterInterceptor::ConnBroken()
{
    mTransactor->ConnBroken();
}

// 0x83325090
void LANTheaterInterceptor::ConnError(int err)
{
    mTransactor->ConnError(err);
}





/// Runs the LAN side, hands one queued emulated response to the transactor, fires the expired
/// timers and idles the real transport.
// 0x833250E0
int LANTheaterInterceptor::Idle(unsigned long curMillis)
{
    // Receive LAN packets and resend the pending ones.
    mLANBroadcastManager->Idle(curMillis);

    // One emulated response per call.
    if (mArrivedTransactionQueue.GetSize() > 0)
    {
        QueuedTransaction *t = mArrivedTransactionQueue.Get(0);
        TransactionArrived(&t->txn);
        mArrivedTransactionQueue.PopHead();
    }

    if (!mTransactionTimerList.empty())
    {
        for (TransactionTimerList::iterator itr = mTransactionTimerList.begin(), itrEnd = mTransactionTimerList.end();
             itr != itrEnd; ++itr)
        {
            if (itr->expires < curMillis)
            {
                // Expired.
                switch (itr->type)
                {
                    case TransactionTimer::TIMER_TYPE_EGAM:
                        // The host never answered the enter-game request.
                        HandleEGAMTimeout(itr->id);

                        break;

                    case TransactionTimer::TIMER_TYPE_GDAT:
                        HandleGDATTimeout(itr->id);

                        break;

                    case TransactionTimer::TIMER_TYPE_GLST:
                        HandleGLSTTimeout(itr->id);

                        break;

                    case TransactionTimer::TIMER_TYPE_HLST:
                    case TransactionTimer::TIMER_TYPE_HTSN:
                        HandleHLSTOrHTSNTimeout(itr->id);
                        break;
                }
                // Binary bug, kept: the loop's ++itr then skips the next timer (and itrEnd is stale).

                itr = mTransactionTimerList.erase(itr);
            }
        }
    }

    // The real Theater connection.
    mInternetTransport->Idle(curMillis);

    return 0;
}









/// Takes a packet the transactor sends to the Theater: requests of LAN games (lobby -2) and all
/// requests when LAN only are answered here; the others go on to the Theater.
// 0x833252B8
int LANTheaterInterceptor::SendPacket(AriesPacket *ap)
{
    Transaction txn;

    txn.SetBuffer(ap->mBody);
    txn.SetSize(ap->mSize);
    txn.SetCode(ap->mCode);
    txn.SetKind(ap->mKind);

    // Lobby -2 is the LAN lobby.
    int lid = txn.GetInt("LID", 0);
    bool lanLobby = lid == -2;

    bool sendTransaction = !mLANOnly && !lanLobby;

    switch (txn.GetKind())
    {
        // Answered with an empty response.
        case 'CONN':
        case 'DISC':
        case 'USER':
            if (!sendTransaction)
            {
                EmulateGenericResponse(&txn, NULL);
            }
            break;

        // Nothing to answer.
        case 'PING':
            break;

        // Not available in LAN games.
        case 'ABUS':
        case 'HGAM':
        case 'HMRQ':
        case 'HOMG':
        case 'KEEP':
        case 'PCNT':
        case 'RESV':
        case 'RLST':

            if (!sendTransaction)
            {
                EmulateUnsupportedPlatformError(&txn);
            }

            break;

        // The lobby list: the LAN lobby is added (and is the only one when LAN only).
        //
        // The game requests below are handled by the LAN emulation: lists and data come from the
        // LAN hosts, enter/leave and host migration go to the game's host or to everyone.
        //
        //
        //
        case 'LLST':
            if (!sendTransaction)
            {
                HandleLobbyList(&txn);
            }

            break;

        case 'GLST':
            // The game list: broadcast to the LAN hosts.
            if (!sendTransaction)
            {
                HandleGameList(&txn);
            }

            break;

        case 'GDAT':
            // One game's data, asked of the LAN hosts.
            //
            if (!sendTransaction)
            {
                HandleGetGameData(&txn);
            }

            break;

        case 'CGAM':
            // A new hosted LAN game.
            //
            if (!sendTransaction)
            {
                HandleCreateGame(&txn);
            }

            break;

        // Game updates: the LAN game manager keeps its games itself.
        case 'UGDE':
        case 'UGAM':
        case 'UPLA':
            break;

        // Bracket updates are just acknowledged.
        //
        case 'UBRA':
            if (!sendTransaction)
            {
                EmulateGenericResponse(&txn, NULL);
            }

            break;

        case 'EGAM':
            // Entering a game: asked of the game's host.
            //
            if (!sendTransaction)
            {
                HandleEnterGame(&txn);
            }

            break;

        case 'EGRS':
            // The host's answer to an enter-game request.
            if (!sendTransaction)
            {
                HandleEnterGameResponse(&txn);
            }

            break;

        case 'PENT':
            // A player has entered the host's game.
            if (!sendTransaction)
            {
                HandlePlayerEntered(&txn);
            }

            break;

        case 'PLVT':
            // A player has left the host's game.
            if (!sendTransaction)
            {
                HandlePlayerExited(&txn);
            }

            break;

        case 'ECNL':
            // Leaving a game (or cancelling an enter).
            if (!sendTransaction)
            {
                HandleLeaveGame(&txn);
            }

            break;

        case 'RGAM':
            // The host removes its game.
            if (!sendTransaction)
            {
                HandleDestroyGame(&txn);
            }

            break;

        // Host migration.
        case 'HLST':
            // The host was lost.
            if (!sendTransaction)
            {
                HandleHostLost(&txn);
            }

            break;

        case 'HACK':
            // A new host acknowledges.
            if (!sendTransaction)
            {
                HandleHostAcknowledge(&txn);
            }

            break;

        case 'HXFR':
            // The host hands the game over.
            if (!sendTransaction)
            {
                HandleHostTransferRequest(&txn);
            }

            break;

        case 'HTRS':
            // The answer to a host transfer.
            if (!sendTransaction)
            {
                HandleHostTransferResponse(&txn);
            }

            break;

        default:
            // Every Theater request is listed above.
            FESL_VERIFY(false && "Theater transaction not handled by emulator!");
            sendTransaction = false;
            break;
    }

    // Everything not handled here goes to the Theater.
    return sendTransaction ? mInternetTransport->SendPacket(ap) : 0;
}


/// A packet from the Theater: lobby lists get the LAN lobby added, the rest goes to the transactor.
// 0x83325978
void LANTheaterInterceptor::PacketArrived(AriesPacket &ap)
{
    // The Theater's lobby list.
    if (ap.mKind == 'LLST')
    {
        // Plus the LAN lobby.
        HandleLobbyListReal(&ap);
    }
    // Anything else goes to the transactor.
    else

        // (as it came)
        mTransactor->PacketArrived(ap);
}
// 0x833259F0
void LANTheaterInterceptor::TransactionArrived(Transaction *res)
{
    AriesPacket ap;
    ap.mKind = res->GetKind();
    ap.mCode = res->GetErrorCode();
    ap.mBody = res->GetBuffer();
    ap.mSize = res->GetSize();

    mTransactor->PacketArrived(ap);
}
/// A LAN packet: its first byte is the packet type (LANPacketTypes).
// 0x83325AA8
void LANTheaterInterceptor::OnReceive(unsigned int from, unsigned int addr, char *data, unsigned int dataSize, bool broadcast)
{
    DecodingBuffer buf(data, dataSize);
    char type;
    buf.DecodeChar(type);

    switch (type)
    {
        case LAN_PACKET_GLST:
            HandleGLSTPacket(from, addr, &buf);
            break;
        case LAN_PACKET_GLST_RESPONSE:
            HandleGLSTResponsePacket(from, addr, &buf);
            break;
        case LAN_PACKET_GDAT_REQUEST:
            HandleGDATRequestPacket(from, addr, &buf);
            break;
        case LAN_PACKET_GDAT_RESPONSE:
            HandleGDATResponsePacket(from, addr, &buf);
            break;
        case LAN_PACKET_EGAM:
            HandleEGAMPacket(from, addr, &buf);
            break;
        case LAN_PACKET_EGAM_RESPONSE:
            HandleEGAMResponsePacket(from, addr, &buf);
            break;
        case LAN_PACKET_EGRS:
            HandleEGRSPacket(from, addr, &buf);
            break;
        case LAN_PACKET_ECNL:
            HandleECNLPacket(from, addr, &buf);
            break;
        case LAN_PACKET_RGAM:
            HandleRGAMPacket(from, addr, &buf);
            break;
        case LAN_PACKET_HACK:
            HandleHACKPacket(from, addr, &buf);
            break;
        case LAN_PACKET_HACK_RESPONSE:
            HandleHACKResponsePacket(from, addr, &buf);
            break;
        case LAN_PACKET_HTSN:
            HandleHTSNPacket(from, addr, &buf);
            break;
        case LAN_PACKET_HTFN:
            HandleHTFNPacket(from, addr, &buf);
            break;
        default:
            Debug::Instance()->Logf(256, "Received unknown LAN packet type %i from 0x%x\n", type, from);
            break;
    }
}







/// Queues an empty response to request (same kind, its TID and ID); response gets it if not NULL.
// 0x83325D38
void LANTheaterInterceptor::EmulateGenericResponse(Transaction *request, Transaction **response)
{
    QueuedTransaction *q = mArrivedTransactionQueue.PushTail(NULL);
    CopyTid(&q->txn, request);
    q->txn.SetKind(request->GetKind());
    if (response != NULL)
        *response = &q->txn;
}
// 0x83325DB8
void LANTheaterInterceptor::EmulateUnsupportedPlatformError(Transaction *req)
{
    QueuedTransaction *q = mArrivedTransactionQueue.PushTail(NULL);
    CopyTid(&q->txn, req);
    q->txn.SetKind(req->GetKind());

    q->txn.SetErrorCode(kUnsupportedPlatformError);
}

/// Copies the TID and ID fields of a request (when it has them) into its response.
// 0x83325E28
void LANTheaterInterceptor::CopyTid(Transaction *res, Transaction *req)
{
    int tid = req->GetInt("TID", -1);
    if (tid != -1)
    {
        res->AddInt("TID", tid);
    }

    int id = req->GetInt("ID", -1);
    if (id != -1)
    {
        res->AddInt("ID", id);
    }
}
// 0x83325ED0
void LANTheaterInterceptor::AddGameInfo(Transaction *res, int gameId)
{
    res->AddInt("LID", -2);
    res->AddInt("GID", gameId);
}







/// A lobby list request when LAN only: one lobby, the LAN lobby.
// 0x83325F20
void LANTheaterInterceptor::HandleLobbyList(Transaction *req)
{
    Transaction *res;

    EmulateGenericResponse(req, &res);
    res->AddInt("NUM-LOBBIES", 1);

    // The LAN lobby follows the list.
    EmulateLANLDAT(req->GetInt("TID", 0));
}
/// The Theater's lobby list: queued with one more lobby, and the LAN lobby queued after it.
// 0x83325FB0
void LANTheaterInterceptor::HandleLobbyListReal(AriesPacket *ap)
{
    QueuedTransaction *t = mArrivedTransactionQueue.PushTail(NULL);

    // A copy of the packet (at most the queued transaction's 512 bytes).
    memcpy(t->buf, ap->mBody, ap->mSize > sizeof(t->buf) ? sizeof(t->buf) : ap->mSize);
    t->txn.SetCode(ap->mCode);
    t->txn.SetKind(ap->mKind);

    int numLobbies = t->txn.GetInt("NUM-LOBBIES", 0) + 1;
    t->txn.AddInt("NUM-LOBBIES", numLobbies);
    int tid = t->txn.GetInt("TID", 0);

    // The LAN lobby's LDAT.
    EmulateLANLDAT(tid);
}
// 0x833260B8
void LANTheaterInterceptor::EmulateLANLDAT(int tid)
{
    QueuedTransaction *q = mArrivedTransactionQueue.PushTail(NULL);
    q->txn.SetKind('LDAT');
    q->txn.AddString("NAME", "LAN");
    q->txn.AddInt("LID", -2);
    q->txn.AddInt("TID", tid);
}








/// A game list request in the LAN lobby: broadcast as a GLST packet (its filters and favorite games);
/// the answers are collected in mGLSTMap until the GLST timer fires.
// 0x83326150
void LANTheaterInterceptor::HandleGameList(Transaction *req)
{
    AllocNamePusher tempMemPusher("LANTheaterInterceptor::HandleGameList");

    // GLST: tid, game type (play group for a "P..." type), not full, not private, minimum size,
    // the favorite game names, the attribute filters.
    // (The buffer is as big as the request.)
    EncodingBuffer buf(req->GetSize());
    buf.EncodeChar(LAN_PACKET_GLST);
    int tid = req->GetInt("TID", 0);
    buf.EncodeUint16((unsigned short)tid);

    int gameType = THEATER_GAME_TYPE_GAME;
    char typeString[16];
    if (req->GetString("TYPE", typeString, sizeof(typeString)) && typeString[0] == 'P')
        gameType = THEATER_GAME_TYPE_PLAYGROUP;

    buf.EncodeChar((char)gameType);
    buf.EncodeBool(req->GetBool("FILTER-NOT-FULL", false));
    buf.EncodeBool(req->GetBool("FILTER-NOT-PRIVATE", false));
    buf.EncodeSint32(req->GetInt("FILTER-MIN-SIZE", 0));

    int favStringSize = req->GetStringLength("FAV-GAME");
    if (favStringSize > 0)
    {
        // A ';' separated list of game names.
        char *favGameString = (char *)AllocatorImpl::InternalInstance()->Alloc(favStringSize + 1, ALLOCATION_TYPE_TEMPORARY_USE);
        req->GetString("FAV-GAME", favGameString, favStringSize + 1);

        // One name more than separators (a trailing ';' does not count).
        int count = 1;
        char *favGameStringPtr = favGameString;
        while (*favGameStringPtr != 0)
        {
            if (*favGameStringPtr == ';' && favGameStringPtr[1] != 0)
            {
                count++;
            }
            favGameStringPtr++;
        }

        buf.EncodeUint16((unsigned short)count);
        if (count > 0)
        {
            favGameStringPtr = strtok(favGameString, ";");
            do
            {
                buf.EncodeString(favGameStringPtr);
            } while ((favGameStringPtr = strtok(NULL, ";")) != NULL);
        }
        AllocatorImpl::InternalInstance()->Free(favGameString, ALLOCATION_TYPE_TEMPORARY_USE);
    }
    else
    {
        buf.EncodeUint16(0);
    }

    EncodeTransactionAttributes(&buf, req, "FILTER-ATTR-U-");

    mLANBroadcastManager->Broadcast(buf.GetData(), buf.GetDataLen(), 100, 10);

    // The list the answers collect in.
    mGLSTMap[tid];

    // Answers come in for 2 seconds.
    AddTimer(TransactionTimer::TIMER_TYPE_GLST, tid, 2000);
}
/// that passes the filters (game type, not full, not closed, minimum size, favorite names, attribute
/// values) is answered with a GLST_RESPONSE carrying its game data.
// 0x83326488
void LANTheaterInterceptor::HandleGLSTPacket(unsigned int from, unsigned int addr, DecodingBuffer *buf)
{
    AllocNamePusher tempMemPusher("LANTheaterInterceptor::HandleGLSTPacket");

    unsigned short tid;
    char gameType;
    bool notFull;
    bool notClosed;
    int minSize;
    unsigned short favStringCount;

    char **favGameStrings = NULL;

    buf->DecodeUint16(tid);
    buf->DecodeChar(gameType);
    buf->DecodeBool(notFull);
    buf->DecodeBool(notClosed);
    buf->DecodeSint32(minSize);

    buf->DecodeUint16(favStringCount);
    if (favStringCount > 0)
    {
        // The favorite game names (up to 127 characters each).
        favGameStrings = (char **)AllocatorImpl::InternalInstance()->Alloc(favStringCount * sizeof(char *), ALLOCATION_TYPE_TEMPORARY_USE);
        for (int counter = 0; counter < favStringCount; counter++)
        {
            favGameStrings[counter] = (char *)AllocatorImpl::InternalInstance()->Alloc(128, ALLOCATION_TYPE_TEMPORARY_USE);
            buf->DecodeString(favGameStrings[counter], 128);
        }
    }

    // The attribute values a game must have.
    AttributeMap *map = DecodeAttributes(buf);

    // This machine's hosted games.
    GameManagerImpl *gm = static_cast<GameManagerImpl *>(HubSingle::Instance()->GetGameManager());
    for (unsigned int counter = 0; counter < gm->GetHostedGameImplCount(); counter++)
    {
        GameManagerHostedGameImpl *game = gm->GetHostedGameImplByIndex(counter);

        // Only active LAN games this machine hosts.
        if (game->GetLobbyRef() == -2 && game->IsHosting() && game->IsActive())
        {
            // Of the type asked for, with room if not full was asked for, not closed if not closed
            // was asked for, and big enough.
            //
            if (game->GetGameType() == gameType && (!notFull || game->GetTotalPlayerCount() < game->GetMaxPlayerCount()) && (!notClosed || game->GetTheaterJoinMode() != THEATER_JOIN_CLOSED) && minSize <= (int)game->GetTotalPlayerCount())
            {
                // With favorite names, the game's name must contain one of them.
                if (favStringCount > 0)
                {
                    const char *gameName = game->GetCreateParams()->GetGameName();
                    int favStringCounter;
                    for (favStringCounter = 0; favStringCounter < favStringCount; favStringCounter++)
                    {
                        if (strstr(gameName, favGameStrings[favStringCounter]) != NULL)
                            break;
                    }

                    if (favStringCounter >= favStringCount)
                        continue;
                }

                // Every attribute asked for must have the same value in the game.
                AttributeMap *gameAttribs = game->GetGameBrowserAttributes();
                if (map->GetAttributeCount() != 0)
                {
                    void *itr = map->GetFirstKeyPos();
                    char key[64];
                    char val[64];
                    char gameVal[64];
                    bool noMatch = false;
                    while (!noMatch && map->GetNextKey(itr, key, sizeof(key)))
                    {
                        map->GetString(key, val, sizeof(val));
                        gameAttribs->GetString(key, gameVal, sizeof(gameVal));
                        noMatch = strcmp(val, gameVal) != 0;
                    }

                    if (noMatch)
                        continue;
                }

                // A match: answer with its game data.
                EncodingBuffer buf(0x10000);
                buf.EncodeChar(LAN_PACKET_GLST_RESPONSE);
                buf.EncodeUint16(tid);
                EncodeGDATPacket(game, &buf);
                mLANBroadcastManager->Send(from, buf.GetData(), buf.GetDataLen(), 100, 10);
            }
        }
    }

    AttributeMap::Destroy(map);

    if (favStringCount > 0)
    {
        for (int counter = 0; counter < favStringCount; counter++)
        {
            AllocatorImpl::InternalInstance()->Free(favGameStrings[counter], ALLOCATION_TYPE_TEMPORARY_USE);
        }
        AllocatorImpl::InternalInstance()->Free(favGameStrings, ALLOCATION_TYPE_TEMPORARY_USE);
    }
}
/// is no longer collected); kept as an emulated GDAT response until the GLST timer fires.
// 0x83326A38
void LANTheaterInterceptor::HandleGLSTResponsePacket(unsigned int from, unsigned int addr, DecodingBuffer *buf)
{
    AllocNamePusher tempMemPusher("LANTheaterInterceptor::HandleGLSTResponsePacket");

    // The game list request's tid.
    unsigned short tid;
    buf->DecodeUint16(tid);

    // Still collecting?
    GLSTMap::iterator itr = mGLSTMap.find(tid);
    if (itr != mGLSTMap.end())
    {
        TransactionList &list = itr->second;
        // The game's data in a transaction of its own (its buffer is freed when it is delivered).
        char *txnbuf = (char *)AllocatorImpl::InternalInstance()->Alloc(0x5000, ALLOCATION_TYPE_LARGE_INBOUND_PACKET);
        Transaction txn(txnbuf, 0x5000);
        txn.AddInt("TID", tid);
        DecodeGDATPacketToTransaction(buf, &txn);

        list.push_front(txn);
    }
}
/// The game list's time is up: the GLST response (the number of games collected) and then each
/// collected game's data go to the transactor.
// 0x83326B70
void LANTheaterInterceptor::HandleGLSTTimeout(unsigned int tid)
{
    // The list response.
    QueuedTransaction res;
    res.txn.SetKind('GLST');
    res.txn.AddUInt("TID", tid);
    res.txn.AddInt("LID", -2);

    unsigned int numGames = 0;
    GLSTMap::iterator itr = mGLSTMap.find(tid);
    if (itr != mGLSTMap.end())
    {
        numGames = itr->second.size();
    }

    res.txn.AddInt("NUM-GAMES", numGames);
    res.txn.AddInt("LOBBY-MAX-GAMES", numGames);
    res.txn.AddInt("LOBBY-NUM-GAMES", numGames);
    TransactionArrived(&res.txn);

    // Then the games, in the order they arrived last first, each one freed when it is
    // delivered.
    if (itr != mGLSTMap.end())
    {
        TransactionList &list = itr->second;
        TransactionList::iterator txnItr = list.begin();
        while (list.begin() != list.end())
        {
            Transaction *txn = &*list.begin();
            TransactionArrived(txn);

            // The buffer HandleGLSTResponsePacket allocated.
            AllocatorImpl::InternalInstance()->Free(txn->GetBuffer(), ALLOCATION_TYPE_LARGE_INBOUND_PACKET);
            list.erase(list.begin());
        }
    }

    // Binary bug, kept: erased even when the list was not found (itr is then end()).
    mGLSTMap.erase(itr);
}





/// A game data request for a LAN game: sent to the game's host (the high 24 bits of the game id
/// are its LAN id), answered by HandleGDATResponsePacket or the GDAT timer. Requests for other
/// lobbies, or without a game id, get the unsupported platform error.
// 0x83326D90
void LANTheaterInterceptor::HandleGetGameData(Transaction *req)
{
    // Only lobby -2, by game id.
    //
    int lid = req->GetInt("LID", -1);
    int gid = req->GetInt("GID", 0);

    // (By name, or another lobby.)
    if (lid != -2 || gid == 0)
    {
        EmulateUnsupportedPlatformError(req);
        return;
    }

    // The host. This machine's own games are not asked for (and get no answer).
    unsigned int destId = (unsigned int)gid >> 8;
    if (destId != GetLANId())
    {
        // GDAT_REQUEST: tid, game id.
        EncodingBuffer buf(512);
        buf.EncodeChar(LAN_PACKET_GDAT_REQUEST);
        buf.EncodeSint32(req->GetInt("TID", 0));
        buf.EncodeSint32(gid);

        // To the host only.
        mLANBroadcastManager->Send(destId, buf.GetData(), buf.GetDataLen(), 100, 10);

        // 5 seconds for the answer.
        AddTimer(TransactionTimer::TIMER_TYPE_GDAT, req->GetUInt("TID", 0), 5000);
    }
}
/// No game data came: the GDAT request fails with "no game".
// 0x83326F08
void LANTheaterInterceptor::HandleGDATTimeout(unsigned int tid)
{
    QueuedTransaction *q = mArrivedTransactionQueue.PushTail(NULL);
    q->txn.SetKind('GDAT');
    q->txn.SetErrorCode(THEATER_ERR_NO_GAME);
    q->txn.AddUInt("TID", tid);
}
/// A GDAT_REQUEST packet for a game this machine hosts: answered with the game data, its detailed
/// attributes and its joined players (ref, user id, name, attributes); a game it does not host
/// (or no longer has active) gets a "not found" answer.
// 0x83326F80
void LANTheaterInterceptor::HandleGDATRequestPacket(unsigned int from, unsigned int addr, DecodingBuffer *buf)
{
    // The request: tid, game id.
    int tid;
    int gid;

    buf->DecodeSint32(tid);
    buf->DecodeSint32(gid);

    // GDAT_RESPONSE: tid, found, then the data.
    EncodingBuffer res(0x10000);
    res.EncodeChar(LAN_PACKET_GDAT_RESPONSE);
    res.EncodeSint32(tid);

    GameManagerHostedGameImpl *game = GetGameObject(gid);
    if (game != NULL && game->IsHosting() && game->IsActive())
    {
        // Found.
        res.EncodeBool(true);

        // The game data as in a game list.
        EncodeGDATPacket(game, &res);

        // The detailed attributes.
        EncodeAttributes(&res, game->GetGameBrowserDetailedAttributes());

        // The joined players.
        res.EncodeUint16((unsigned short)game->GetPlayerCount());
        HeapLinkedList<GameManagerHostedPlayerImpl> *list = game->GetHostedPlayerList();
        void *pos = list->GetHeadPos();
        while (pos != NULL)
        {
            GameManagerHostedPlayerImpl *player = list->GetNext(pos);

            if (player->GetPlayerInternal()->GetPlayerState() == GAMEMANAGER_PLAYER_STATE_JOINED)
            {
                res.EncodeUint16((unsigned short)player->GetPlayerRef());
                res.EncodeSint64(player->GetPlayer()->GetUserId());
                res.EncodeString(player->GetPlayer()->GetName());
                EncodeAttributes(&res, player->GetAttributes());
            }
        }
    }
    else
    {
        // Not found.
        res.EncodeBool(false);
    }

    // To the machine that asked.
    mLANBroadcastManager->Send(from, res.GetData(), res.GetDataLen(), 100, 10);
}
/// A GDAT_RESPONSE packet (the answer to HandleGetGameData): the game data (GDAT), its detailed
/// attributes (GDET) and one PDAT per player go to the transactor, or the "no game" error.
// 0x83327230
void LANTheaterInterceptor::HandleGDATResponsePacket(unsigned int from, unsigned int addr, DecodingBuffer *buf)
{
    // The request's tid, and whether the host has the game.
    //
    int tid = 0;
    bool response = false;

    buf->DecodeSint32(tid);
    buf->DecodeBool(response);

    // Found.
    if (response)
    {
        // The game data, as in a game list.
        char gdatBuf[0x5000];
        Transaction gdat(gdatBuf, 0x5000);
        int gid = DecodeGDATPacketToTransaction(buf, &gdat);
        gdat.AddInt("TID", tid);
        TransactionArrived(&gdat);

        // The detailed attributes.
        char gdetBuf[0x5000];
        Transaction gdet(gdetBuf, 0x5000);
        gdet.SetKind('GDET');
        gdet.AddInt("TID", tid);
        gdet.AddInt("LID", -2);
        gdet.AddInt("GID", gid);
        gdet.AddString("UGID", "NOGUID");
        DecodeTransactionAttributes(buf, &gdet, "D-");
        TransactionArrived(&gdet);

        // The players.
        unsigned short playerCount = 0;
        buf->DecodeUint16(playerCount);
        for (int counter = 0; counter < playerCount; counter++)
        {
            unsigned short pid;
            __int64 userId;
            char name[128];

            buf->DecodeUint16(pid);
            buf->DecodeSint64(userId);
            buf->DecodeString(name, sizeof(name));

            // A PDAT of the player: ref, name, user id, attributes.
            char pdatBuf[0x5000];
            Transaction pdat(pdatBuf, 0x5000);
            pdat.SetKind('PDAT');
            pdat.AddInt("TID", tid);
            pdat.AddInt("LID", -2);
            pdat.AddInt("GID", gid);
            pdat.AddInt("PID", pid);
            pdat.AddString("NAME", name);
            pdat.AddInt64("UID", userId);
            DecodeTransactionAttributes(buf, &pdat, "P-");


            TransactionArrived(&pdat);
        }
    }
    else
    {
        // Not found.
        char buf[0x100];
        Transaction txn(buf, 0x100);

        txn.SetKind('GDAT');
        txn.SetErrorCode(THEATER_ERR_NO_GAME);
        txn.AddInt("TID", tid);
        TransactionArrived(&txn);
    }

    // Answered.
    CancelTimer(TransactionTimer::TIMER_TYPE_GDAT, tid);
}




/// Writes a hosted game's GDAT packet data: ref, name, type, capacity and count per player type, port,
/// player counts, the host (this machine's local user), protocol version, join mode and the game
/// browser attributes.
// 0x83327730
void LANTheaterInterceptor::EncodeGDATPacket(GameManagerHostedGameImpl *game, EncodingBuffer *buf)
{
    PlasmaUser *localUser = HubSingle::Instance()->GetPlasmaUserManager()->GetLocalUser();

    // DecodeGDATPacketToTransaction reads it back.
    buf->EncodeSint32(game->GetGameRef());
    buf->EncodeString(game->GetGameBrowserGameName());
    buf->EncodeChar((char)game->GetGameType());

    // Participants, then observers.
    for (int i = GAME_PLAYER_TYPE_PARTICIPANT; i < GAME_PLAYER_TYPE_COUNT; i++)
    {
        buf->EncodeUint16((unsigned short)game->GetPlayerTypeCapacity((GamePlayerType)i));
        buf->EncodeUint16((unsigned short)game->GetPlayerTypeCount((GamePlayerType)i));
    }

    buf->EncodeUint16(game->GetListenPort());
    buf->EncodeUint16((unsigned short)game->GetPlayerCount());
    buf->EncodeUint16((unsigned short)game->GetPlayerCountInternal());
    buf->EncodeString(localUser->GetUsername());
    buf->EncodeSint64(localUser->GetUserId());
    buf->EncodeString(game->GetCreateParams()->GetGameProtocolVersion());
    buf->EncodeChar((char)game->GetTheaterJoinMode());

    // The attributes game lists filter on.
    EncodeAttributes(buf, game->GetGameBrowserAttributes());
}
// 0x83327978
int LANTheaterInterceptor::DecodeGDATPacketToTransaction(DecodingBuffer *buf, Transaction *res)
{
    int gameid;
    char gameName[128];
    char gamePrototcol[64];
    char hostName[128];
    unsigned short activePlayer = 0, totalPlayer = 0;
    unsigned short listenPort = 0;
    __int64 hostId;
    char joinMode;
    char gameType;
    unsigned short playerTypeCapacity[GAME_PLAYER_TYPE_COUNT], playerTypeCount[GAME_PLAYER_TYPE_COUNT];
    buf->DecodeSint32(gameid);
    buf->DecodeString(gameName, sizeof(gameName));
    buf->DecodeChar(gameType);

    // Capacity and count of participants and observers.


    for (int i = GAME_PLAYER_TYPE_PARTICIPANT; i < GAME_PLAYER_TYPE_COUNT; i++)
    {
        buf->DecodeUint16(playerTypeCapacity[i]);
        buf->DecodeUint16(playerTypeCount[i]);
    }

    buf->DecodeUint16(listenPort);
    buf->DecodeUint16(activePlayer);
    buf->DecodeUint16(totalPlayer);
    buf->DecodeString(hostName, sizeof(hostName));
    buf->DecodeSint64(hostId);
    buf->DecodeString(gamePrototcol, sizeof(gamePrototcol));
    buf->DecodeChar(joinMode);
    DecodeTransactionAttributes(buf, res, "B-U-");

    res->SetKind('GDAT');
    res->AddInt("LID", -2);
    res->AddInt("GID", gameid);

    res->AddString("N", gameName);

    // The game type: G(ame) or P(laygroup).
    switch (gameType)
    {
        case THEATER_GAME_TYPE_GAME:
            res->AddString("TYPE", "G");
            break;

        case THEATER_GAME_TYPE_PLAYGROUP:
            res->AddString("TYPE", "P");
            break;
    }
    // Participants: maximum, active, joining.
    res->AddInt("MP", playerTypeCapacity[GAME_PLAYER_TYPE_PARTICIPANT]);
    res->AddInt("AP", playerTypeCount[GAME_PLAYER_TYPE_PARTICIPANT]);
    res->AddInt("JP", totalPlayer - activePlayer);

    res->AddInt("B-maxObservers", playerTypeCapacity[GAME_PLAYER_TYPE_OBSERVER]);
    res->AddInt("B-numObservers", playerTypeCount[GAME_PLAYER_TYPE_OBSERVER]);

    res->AddString("HN", hostName);
    res->AddInt64("HU", hostId);

    res->AddString("B-version", gamePrototcol);

    // The join mode: W(ait), C(losed) or O(pen).
    switch (joinMode)
    {
        case THEATER_JOIN_WAIT:
            res->AddString("J", "W");
            break;

        case THEATER_JOIN_CLOSED:
            res->AddString("J", "C");
            break;

        default:
            // THEATER_JOIN_OPEN
            res->AddString("J", "O");
            break;
    }

    return gameid;
}



/// A create-game request in the LAN lobby: answered at once with a new game id (this machine's LAN
/// id and a counter) and the game's entry in mLANHostedGameInfoMap; LAN games have no custom queue
/// (QLEN), so asking for one is an error.
// 0x83327CC8
void LANTheaterInterceptor::HandleCreateGame(Transaction *req)
{
    Transaction *res;

    EmulateGenericResponse(req, &res);

    // No queue in LAN games.
    int qlen = req->GetInt("QLEN", 0);
    if (qlen > 0)
    {
        // Not supported.
        res->SetErrorCode(THEATER_ERR_BAD_PARAM);
        return;
    }

    // The game id: LAN id in the high 24 bits, the counter below.
    int gameId = (GetLANId() << 8) + mCurrentGameCounter++;
    AddGameInfo(res, gameId);

    // As asked for.
    int maxplayers = req->GetInt("MAX-PLAYERS", 0);
    res->AddInt("MAX-PLAYERS", maxplayers);

    // The join mode, open unless given.
    char joinModeString[16];
    strcpy(joinModeString, "O");
    req->GetString("JOIN", joinModeString, sizeof(joinModeString));
    res->AddString("JOIN", joinModeString);

    // No secret, guid or encryption key in LAN games.
    res->AddString("SECRET", "NOSECRET");
    res->AddString("UGID", "NOGUID");

    // (Sic.)
    res->AddString("EKEY", "NOENCYRPTIONKEY");

    // The host's bookkeeping of the game.
    mLANHostedGameInfoMap[gameId];
}










/// An enter-game request in the LAN lobby: sent as an EGAM packet to the game's host (answered by
/// HandleEGAMResponsePacket or the EGAM timer); for a game this machine hosts itself, answered at
/// once and emulated to its game manager as the host's enter-game request (EGRQ).
// 0x83327E60
void LANTheaterInterceptor::HandleEnterGame(Transaction *req)
{
    int lid = req->GetInt("LID", -1);
    int gid = req->GetInt("GID", 0);

    // Only lobby -2, by game id.
    if (lid != -2 || gid == 0)
    {
        EmulateUnsupportedPlatformError(req);
        return;
    }

    // Participant ("P") unless an observer ("O").
    int playerType = GAME_PLAYER_TYPE_PARTICIPANT;
    char playerTypeString[2];
    req->GetString("PTYPE", playerTypeString, sizeof(playerTypeString));
    if (playerTypeString[0] == 'O')
    {
        playerType = GAME_PLAYER_TYPE_OBSERVER;
    }
    else
    {
        FESL_ASSERT(playerTypeString[0] == 'P' && "Unknown PTYPE value; using participant.");
    }

    unsigned int destId = (unsigned int)gid >> 8;
    if (destId != GetLANId())
    {
        // Another machine's game: EGAM to its host with tid, game id, the local user and type.
        PlasmaUser *user = HubSingle::Instance()->GetPlasmaUserManager()->GetLocalUser();

        EncodingBuffer buf(0x10000);
        buf.EncodeChar(LAN_PACKET_EGAM);
        buf.EncodeSint32(req->GetInt("TID", 0));
        buf.EncodeSint32(gid);
        buf.EncodeString(user->GetUsername());
        buf.EncodeSint64(user->GetUserId());
        buf.EncodeUint8((unsigned char)playerType);

        // And the joining user's attributes.
        EncodeTransactionAttributes(&buf, req, "R-U-");

        mLANBroadcastManager->Send(destId, buf.GetData(), buf.GetDataLen(), 100, 10);

        // 5 seconds for the host's answer.
        AddTimer(TransactionTimer::TIMER_TYPE_EGAM, req->GetUInt("TID", 0), 5000);
    }
    else
    {
        // This machine's own game (if it still has it).
        GameManagerHostedGameImpl *gmhg = GetGameObject(gid);
        if (gmhg != NULL)
        {
            // Allowed at once; the game manager gets the host's side of the request.
            Transaction *res;
            EmulateGenericResponse(req, &res);
            AddGameInfo(res, gid);

            // (The local user enters its own game.)
            PlasmaUser *user = HubSingle::Instance()->GetPlasmaUserManager()->GetLocalUser();
            EmulateEGRQ(gid, GetLANId(), user->GetUsername(), user->GetUserId(), (GamePlayerType)playerType);
        }
    }
}
// 0x833281E8
void LANTheaterInterceptor::HandleEGAMTimeout(unsigned int tid)
{
    // As if the Theater had answered.
    QueuedTransaction *q = mArrivedTransactionQueue.PushTail(NULL);
    q->txn.SetKind('EGAM');
    q->txn.SetErrorCode(THEATER_ERR_NO_GAME);
    q->txn.AddUInt("TID", tid);
}
// 0x83328260
Transaction *LANTheaterInterceptor::EmulateEGRQ(int gameId, unsigned int lanId, const char *username, __int64 userId, GamePlayerType playerType)
{
    QueuedTransaction *q = mArrivedTransactionQueue.PushTail(NULL);
    q->txn.SetKind('EGRQ');

    AddGameInfo(&q->txn, gameId);
    q->txn.AddString("NAME", username);
    q->txn.AddInt64("UID", userId);

    LANHostedGameInfo &info = mLANHostedGameInfoMap[gameId];
    q->txn.AddUInt("PID", info.AddPlayer(lanId));

    // The ticket the joining machine is known by: its LAN id.
    char ticket[16];
    sprintf(ticket, "0x%x", lanId);
    q->txn.AddString("TICKET", ticket);

    // The player type: P(articipant) or O(bserver).
    const char *playerTypeEncoding = "P";
    switch (playerType)
    {
        case GAME_PLAYER_TYPE_PARTICIPANT:
            break;
        case GAME_PLAYER_TYPE_OBSERVER:
            playerTypeEncoding = "O";
            break;
        default:
            FESL_ASSERT(false && "Unknown player type; using participant.");
            break;
    }
    q->txn.AddString("PTYPE", playerTypeEncoding);

    // Delivered by Idle.
    return &q->txn;
}
// 0x83328430
void LANTheaterInterceptor::HandleEGAMPacket(unsigned int from, unsigned int addr, DecodingBuffer *buf)
{
    // The request: tid, game id, the user and its player type.
    int transactionId;
    int gameId;
    char userName[128];
    __int64 id;
    unsigned char playerTypeInt;

    buf->DecodeSint32(transactionId);
    buf->DecodeSint32(gameId);
    buf->DecodeString(userName, sizeof(userName));
    buf->DecodeSint64(id);
    buf->DecodeUint8(playerTypeInt);

    GamePlayerType playerType = (GamePlayerType)playerTypeInt;

    // Allowed unless one of the checks below fails.
    int response = LAN_EGAM_OK;
    GameManagerHostedGameImpl *game = GetGameObject(gameId);
    if (game == NULL || !game->IsHosting())
    {
        // Not a game this machine hosts.
        response = LAN_EGAM_DNE;
    }
    else
    {
        // An observer can watch anything but a closed game.
        if (playerType == GAME_PLAYER_TYPE_OBSERVER)
        {
            // (No observer capacity check.)
            if (game->GetTheaterJoinMode() == THEATER_JOIN_CLOSED)
            {
                response = LAN_EGAM_CLOSED;
            }

        }
        else
        {
            // A participant needs an open game with room.
            if (game->GetTheaterJoinMode() != THEATER_JOIN_OPEN)
            {
                response = LAN_EGAM_CLOSED;
            }
            else if (game->GetPlayerTypeCount(playerType) >= game->GetPlayerTypeCapacity(playerType))
            {
                response = LAN_EGAM_FULL;
            }
        }
    }

    // Allowed: the host's game manager gets the request, with the joining user's attributes.
    if (response == LAN_EGAM_OK)
    {
        Transaction *res = EmulateEGRQ(gameId, from, userName, id, playerType);

        // (as EncodeTransactionAttributes wrote them)
        DecodeTransactionAttributes(buf, res, "R-U-");
    }

    // EGAM_RESPONSE: tid, the answer, game id.
    EncodingBuffer resbuf(512);
    resbuf.EncodeChar(LAN_PACKET_EGAM_RESPONSE);
    resbuf.EncodeSint32(transactionId);
    resbuf.EncodeChar((char)response);
    resbuf.EncodeSint32(gameId);
    mLANBroadcastManager->Send(from, resbuf.GetData(), resbuf.GetDataLen(), 100, 10);
}
// 0x83328680
void LANTheaterInterceptor::HandleEGAMResponsePacket(unsigned int from, unsigned int addr, DecodingBuffer *buf)
{
    // tid, answer (LANEGAMResponse), game id.
    int transactionId;
    char response;
    int gid;


    buf->DecodeSint32(transactionId);
    buf->DecodeChar(response);
    buf->DecodeSint32(gid);

    // The enter-game response.
    char txnbuf[256];
    Transaction txn(txnbuf, sizeof(txnbuf));
    txn.SetKind('EGAM');
    txn.AddInt("TID", transactionId);
    AddGameInfo(&txn, gid);

    switch (response)
    {
        case LAN_EGAM_DNE:
            txn.SetErrorCode(THEATER_ERR_NO_GAME);
            break;

        case LAN_EGAM_FULL:
            txn.SetErrorCode(THEATER_ERR_JOIN_DENIED);
            txn.AddString("REASON", "f");
            break;

        case LAN_EGAM_CLOSED:
            txn.SetErrorCode(THEATER_ERR_JOIN_DENIED);
            txn.AddString("REASON", "c");
            break;

        // LAN_EGAM_OK: entered.
    }


    TransactionArrived(&txn);

    // Answered.
    CancelTimer(TransactionTimer::TIMER_TYPE_EGAM, transactionId);
}








/// The host's game manager answers an enter-game request (EGRS): sent to the joining machine as an
/// EGRS packet (allowed: the player id, the game's listen port, the host's user id, the session id
/// and key and this machine's address; refused: the reason); for the host's own local user the
/// enter-game response (EGEG) is emulated directly.
// 0x83328800
void LANTheaterInterceptor::HandleEnterGameResponse(Transaction *req)
{
    int gid = req->GetInt("GID", 0);
    unsigned int pid = req->GetUInt("PID", 0);

    // The Theater's answer to the host.
    Transaction *res;
    EmulateGenericResponse(req, &res);

    // The game.
    LANHostedGameInfo *info = GetGameInfo(gid);
    if (info == NULL)
    {
        res->SetErrorCode(THEATER_ERR_NO_GAME);
        FESL_VERIFY(false && "LAN EGRS: Game not found!");
        return;
    }
    // The joining machine, by the player id EmulateEGRQ gave it.
    unsigned int destId = info->GetLANIdFromPlayerId(pid);
    if (destId == 0)
    {
        // Not a player of the game.
        res->SetErrorCode(THEATER_ERR_NOT_FOUND); return;
    } else
    // Another machine: EGRS to it.
    if (destId != GetLANId())
    {
        // EGRS: game id, allowed, then the join data or the reason.
        EncodingBuffer buf(512);
        buf.EncodeChar(LAN_PACKET_EGRS);
        buf.EncodeSint32(gid);

        bool allowed = req->GetBool("ALLOWED", false);
        buf.EncodeBool(allowed);

        // What the joining machine needs to connect: player id, port, host's user id.
        if (allowed)
        {
            buf.EncodeUint32(pid);
            buf.EncodeUint16(HubSingle::Instance()->GetGameManager()->GetListenPort());

            PlasmaUser *user = HubSingle::Instance()->GetPlasmaUserManager()->GetLocalUser();
            buf.EncodeSint64(user->GetUserId());

            // The system link session of the game, and this machine's address.

            GameManagerHostedGameImpl *game = GetGameObject(gid);
            buf.EncodeBinary((const char *)&game->GetXb360Session()->GetSessionId(), sizeof(XNKID));
            buf.EncodeBinary((const char *)&game->GetXb360Session()->GetSystemLinkKey(), sizeof(XNKEY));
            XNADDR localAddr;
            XNetGetTitleXnAddr(&localAddr);
            buf.EncodeBinary((const char *)&localAddr, sizeof(localAddr));

        }
        else
        {
            buf.EncodeSint32(req->GetInt("REASON", 0));
        }

        mLANBroadcastManager->Send(destId, buf.GetData(), buf.GetDataLen(), 100, 10);

        if (!allowed)
        {
            // Refused: the player id goes again.
            info->RemovePlayerByPID(pid);
        }
    }
    else
    {
        // The host's own user entering its game: allowed.
        EmulateEGEG(gid, GetLANId(), true, pid);
    }
}
// 0x83328B70
Transaction *LANTheaterInterceptor::EmulateEGEG(int gameId, unsigned int lanId, bool allowed, unsigned int pid)
{
    QueuedTransaction *q = mArrivedTransactionQueue.PushTail(NULL);
    q->txn.SetKind('EGEG');

    AddGameInfo(&q->txn, gameId);

    if (allowed)
    {
        q->txn.AddUInt("PID", pid);

        char ticket[16];
        sprintf(ticket, "0x%x", lanId);
        q->txn.AddString("TICKET", ticket);

        q->txn.AddString("UGID", "NOGUID");

        q->txn.AddString("EKEY", "NOENCYRPTIONKEY");
    }

    return &q->txn;
}
// 0x83328C88
void LANTheaterInterceptor::HandleEGRSPacket(unsigned int from, unsigned int addr, DecodingBuffer *buf)
{
    int gid = 0;
    unsigned int pid = 0;
    bool allowed = false;
    int reason = 0;
    unsigned short port = 0;
    __int64 hostUserId = 0;
    XNKID sessionId;
    XNKEY sessionKey;
    XNADDR remoteAddr;

    // Game id, allowed, then the join data (player id, the game's port, the host's user id, the
    // session id and key, the host's address) or the reason.


    buf->DecodeSint32(gid);
    buf->DecodeBool(allowed);
    if (allowed)
    {
        buf->DecodeUint32(pid);
        buf->DecodeUint16(port);
        buf->DecodeSint64(hostUserId);

        // The system link session.
        buf->DecodeBinary((char *)&sessionId, sizeof(sessionId));
        buf->DecodeBinary((char *)&sessionKey, sizeof(sessionKey));
        buf->DecodeBinary((char *)&remoteAddr, sizeof(remoteAddr));

    }
    else
    {
        buf->DecodeSint32(reason);
    }

    // The enter-game response.
    Transaction *res = EmulateEGEG(gid, GetLANId(), allowed, pid);
    if (allowed)
    {
        // The host's platform and address (the packet's sender) as the Theater gives them.
        res->AddString("PL", ServiceHubImpl::Instance()->GetPlatform());

        // (internal and external address are the same on a LAN)
        char addrStr[16];
        InternetAddress addrObj;
        addrObj.SetAddress(addr);
        addrObj.IpToString(addrStr, sizeof(addrStr));
        res->AddString("I", addrStr);
        res->AddString("INT-IP", addrStr);
        res->AddInt("P", port);
        res->AddInt("INT-PORT", port);
        res->AddInt64("HUID", hostUserId);

        // The host's XNADDR...

        res->AddBase64Content("XNADDR", &remoteAddr, sizeof(remoteAddr));

        // ...and the session.
        res->AddBase64Content("XNKID", &sessionId, sizeof(sessionId));
        res->AddBase64Content("XNKEY", &sessionKey, sizeof(sessionKey));

    }
    else
    {
        // Refused.
        res->SetErrorCode(THEATER_ERR_JOIN_DENIED);
        res->AddInt("REASON", reason);
    }
}









/// The host reports a player has entered: just answered with the player id.
// 0x83328F08
void LANTheaterInterceptor::HandlePlayerEntered(Transaction *req)
{
    unsigned int pid = req->GetUInt("PID", 0);

    Transaction *res;
    EmulateGenericResponse(req, &res);
    res->AddUInt("PID", pid);
}
// 0x83328F90
void LANTheaterInterceptor::HandlePlayerExited(Transaction *req)
{
    // The player's slot is free again.
    int gid = req->GetInt("GID", 0);
    LANHostedGameInfo *info = GetGameInfo(gid);
    if (info != NULL)
    {
        unsigned int pid = req->GetUInt("PID", 0);
        info->RemovePlayerByPID(pid);
    }

    EmulateGenericResponse(req, NULL);
}










/// Leaving a game (or cancelling the enter): a LAN game's host gets an ECNL packet; this machine
/// forgets the game.
// 0x83329030
void LANTheaterInterceptor::HandleLeaveGame(Transaction *req)
{
    // ECNL: game id, to the host.
    int lid = req->GetInt("LID", 0);
    int gid = req->GetInt("GID", 0);
    if (lid == -2)
    {
        // The host kicks the sender out of the game.
        EncodingBuffer buf(512);
        buf.EncodeChar(LAN_PACKET_ECNL);
        buf.EncodeSint32(gid);

        // The game's host.
        unsigned int dest = (unsigned int)gid >> 8;
        mLANBroadcastManager->Send(dest, buf.GetData(), buf.GetDataLen(), 100, 10);
    }

    RemoveGameInfo(req);
    EmulateGenericResponse(req, NULL);
}
// 0x83329150
void LANTheaterInterceptor::HandleECNLPacket(unsigned int from, unsigned int addr, DecodingBuffer *buf)
{
    // The game id.
    int gid = 0;
    buf->DecodeSint32(gid);

    LANHostedGameInfo *info = GetGameInfo(gid);
    if (info != NULL)
    {
        // The sender's player, if it is still in the game.
        unsigned int pid = info->GetPlayerIdFromLANId(from);
        GameManagerHostedGameImpl *game = GetGameObject(gid);
        int pr = pid;
        if (game != NULL && game->GetPlayerByRefInternal(pr) != NULL)
        {
            EmulateKick(gid, pid);
            info->RemovePlayerByPID(pid);
        }
    }
}
// 0x83329248
void LANTheaterInterceptor::EmulateKick(int gid, unsigned int pid)
{
    QueuedTransaction *q = mArrivedTransactionQueue.PushTail(NULL);
    q->txn.SetKind('KICK');

    AddGameInfo(&q->txn, gid);
    q->txn.AddUInt("PID", pid);
}
// 0x833292C0
void LANTheaterInterceptor::EmulateGREM(int gid)
{
    QueuedTransaction *q = mArrivedTransactionQueue.PushTail(NULL);
    q->txn.SetKind('GREM');

    AddGameInfo(&q->txn, gid);
}



/// The host removes its game: its bookkeeping goes, the request is answered and every machine on
/// the LAN gets an RGAM packet.
// 0x83329320
void LANTheaterInterceptor::HandleDestroyGame(Transaction *req)
{
    // Forget the game.
    int gid = req->GetInt("GID", 0);
    RemoveGameInfo(gid);
    EmulateGenericResponse(req, NULL);

    SendDestroyPacket(gid);
}
// 0x83329390
void LANTheaterInterceptor::SendDestroyPacket(int gid)
{
    // RGAM: game id.
    EncodingBuffer buf(512);
    buf.EncodeChar(LAN_PACKET_RGAM);
    buf.EncodeSint32(gid);
    mLANBroadcastManager->Broadcast(buf.GetData(), buf.GetDataLen(), 100, 10);
}
// 0x83329448
void LANTheaterInterceptor::HandleRGAMPacket(unsigned int from, unsigned int addr, DecodingBuffer *buf)
{
    int gid = 0;
    buf->DecodeSint32(gid);

    // Whether or not this machine is in the game.
    EmulateGREM(gid);
}





/// The host hands its game over (host migration started by the host itself): this machine acts as
/// the arbitrator and picks the new host at once (the requested one if given).
// 0x833294B8
void LANTheaterInterceptor::HandleHostTransferRequest(Transaction *req)
{
    // Answered at once.
    EmulateGenericResponse(req, NULL);

    // The game's migration: this machine arbitrates, and is the host that leaves.
    int gameId = req->GetInt("GID", 0);

    LANHostMigrationTracker &tracker = mLANHostMigrationTrackerMap[gameId];
    GameManagerHostedGameImpl *game = GetGameObject(gameId);
    unsigned int playerId = GetLocalIdFromGame(game);

    tracker.mArbitratorPID = playerId;
    tracker.mHLSTSent = true;
    tracker.mLastHost = playerId;
    tracker.mHostKeepAlive = req->GetBool("HKEEP", false);
    tracker.mRequestedHost = req->GetUInt("PID", 0xFFFFFFFF);

    // As if the host-lost wait were over.
    HandleHLSTOrHTSNTimeout(gameId);
}
// 0x833295D0
void LANTheaterInterceptor::HandleHostLost(Transaction *req)
{
    // Answered at once.
    EmulateGenericResponse(req, NULL);

    // The game, and the lost host's player id.
    int gameId = req->GetInt("GID", 0);
    unsigned int hostId = req->GetUInt("HPID", 0);
    LANHostMigrationTracker &tracker = mLANHostMigrationTrackerMap[gameId];
    tracker.mHLSTSent = true;
    if (tracker.mArbitratorPID == 0)
    {
        // No arbitrator yet: this machine.
        GameManagerHostedGameImpl *game = GetGameObject(gameId);
        unsigned int playerId = GetLocalIdFromGame(game);

        tracker.mArbitratorPID = playerId;
        tracker.mLastHost = hostId;

        // HACK: game id, this machine's player id, to everyone.
        EncodingBuffer buf(512);
        buf.EncodeChar(LAN_PACKET_HACK);
        buf.EncodeSint32(gameId);
        buf.EncodeUint32(playerId);
        mLANBroadcastManager->Broadcast(buf.GetData(), buf.GetDataLen(), 100, 10);

        // 5 seconds for the host (if it still runs) to acknowledge.
        AddTimer(TransactionTimer::TIMER_TYPE_HLST, gameId, 5000);
    }
}
// 0x83329750
void LANTheaterInterceptor::HandleHACKPacket(unsigned int from, unsigned int addr, DecodingBuffer *buf)
{
    // The game, and the claiming machine's player id.
    int gameId;
    unsigned int senderPlayerId;
    buf->DecodeSint32(gameId);
    buf->DecodeUint32(senderPlayerId);

    // Only for games this machine is in.
    GameManagerHostedGameImpl *game = GetGameObject(gameId);
    if (game != NULL)
    {
        // The host (still running): its game manager answers with a host acknowledge.
        if (game->IsHosting())
        {
            QueuedTransaction *q = mArrivedTransactionQueue.PushTail(NULL);
            q->txn.SetKind('HACK');
            AddGameInfo(&q->txn, gameId);
        }
        else
        {
            // Another player.
            LANHostMigrationTracker &tracker = mLANHostMigrationTrackerMap[gameId];

            // The lowest player id arbitrates; once the new host is being told (HTSN), the
            // arbitration does not change any more.
            //
            // A machine that had claimed it itself stops waiting for the host.
            //
            if ((tracker.mArbitratorPID == 0 || senderPlayerId < tracker.mArbitratorPID) && !tracker.mHTSNReceived)
            {
                unsigned int localId = GetLocalIdFromGame(game);
                if (localId != 0 && tracker.mArbitratorPID == localId)
                {
                    // This machine's own claim lost.
                    CancelTimer(TransactionTimer::TIMER_TYPE_HLST, gameId);
                }

                tracker.mArbitratorPID = senderPlayerId;
            }
        }
    }
}
// 0x833298D0
void LANTheaterInterceptor::HandleHostAcknowledge(Transaction *req)
{
    // HACK_RESPONSE: game id.
    EncodingBuffer buf(512);
    buf.EncodeChar(LAN_PACKET_HACK_RESPONSE);

    int gameId = req->GetInt("GID", 0);
    buf.EncodeSint32(gameId);

    mLANBroadcastManager->Broadcast(buf.GetData(), buf.GetDataLen(), 100, 10);
}
// 0x833299A0
void LANTheaterInterceptor::HandleHACKResponsePacket(unsigned int from, unsigned int addr, DecodingBuffer *buf)
{
    int gameId;
    buf->DecodeSint32(gameId);

    // The game and its migration.
    GameManagerHostedGameImpl *game = GetGameObject(gameId);
    LANHostMigrationTrackerMap::iterator itr = mLANHostMigrationTrackerMap.find(gameId);
    if (game != NULL)
    {
        // Only a migration this machine took part in (it sent the host-lost).
        if (itr != mLANHostMigrationTrackerMap.end() && itr->second.mHLSTSent)
        {
            unsigned int playerId = GetLocalIdFromGame(game);

            // The arbitrator's wait is over.
            if (itr->second.mArbitratorPID == playerId)
            {
                CancelTimer(TransactionTimer::TIMER_TYPE_HLST, gameId);
            }

            // The host had lost this machine: it leaves the game.
            EmulateKick(gameId, playerId);
        }
    }

    // The migration is over.
    if (itr != mLANHostMigrationTrackerMap.end())
    {
        mLANHostMigrationTrackerMap.erase(itr);
    }
}
// 0x83329AD0
void LANTheaterInterceptor::HandleHLSTOrHTSNTimeout(int gameId)
{
    // Still in the game?
    GameManagerHostedGameImpl *game = GetGameObject(gameId);
    if (game != NULL)
    {
        LANHostMigrationTracker &tracker = mLANHostMigrationTrackerMap[gameId];

        if (tracker.mHTSNReceived)
        {
            // The new host did not answer: the next one after it (the requested host is tried
            // only once).

            unsigned int lastTry = (tracker.mCurrentNewHost != tracker.mRequestedHost) ? tracker.mCurrentNewHost : 0;

            tracker.mCurrentNewHost = FindNextNewHost(gameId, lastTry, tracker.mLastHost, tracker.mRequestedHost);
        }
        else
        {
            // The host is gone: the requested host, else the first new host.
            tracker.mHTSNReceived = true;
            if (tracker.mRequestedHost != 0xFFFFFFFF)
            {
                // Asked for by the old host.
                tracker.mCurrentNewHost = tracker.mRequestedHost;
            }
            else
            {
                tracker.mCurrentNewHost = FindNextNewHost(gameId, 0, tracker.mLastHost, tracker.mRequestedHost);
            }
        }

        if (tracker.mCurrentNewHost != 0)
        {
            // HTSN: game id, the new host, keep alive, to everyone; this machine's game manager too.
            EncodingBuffer buf(512);
            buf.EncodeChar(LAN_PACKET_HTSN);
            buf.EncodeSint32(gameId);
            buf.EncodeUint32(tracker.mCurrentNewHost);
            buf.EncodeBool(tracker.mHostKeepAlive);

            mLANBroadcastManager->Broadcast(buf.GetData(), buf.GetDataLen(), 100, 10);

            // (The broadcast does not come back to the sender.)
            EmulateHTSN(gameId, tracker.mCurrentNewHost);

            // One second for the new host to take over.
            AddTimer(TransactionTimer::TIMER_TYPE_HTSN, gameId, 1000);
        }
        else
        {
            // Nobody can host: the game is removed, here and on every other machine, and the
            // migration is over.
            EmulateGREM(gameId);

            // Everywhere.
            SendDestroyPacket(gameId);

            // (found through operator[] above)
            LANHostMigrationTrackerMap::iterator itr = mLANHostMigrationTrackerMap.find(gameId);
            mLANHostMigrationTrackerMap.erase(itr);
        }
    }


}
// 0x83329D18
void LANTheaterInterceptor::HandleHTSNPacket(unsigned int from, unsigned int addr, DecodingBuffer *buf)
{
    // Game id, the new host's player id, keep alive.
    int gameId;
    unsigned int hostId;
    bool hostKeepAlive;
    buf->DecodeSint32(gameId);
    buf->DecodeUint32(hostId);
    buf->DecodeBool(hostKeepAlive);

    // Only for games this machine is in.
    GameManagerHostedGameImpl *game = GetGameObject(gameId);
    if (game != NULL)
    {
        LANHostMigrationTracker &tracker = mLANHostMigrationTrackerMap[gameId];
        tracker.mHTSNReceived = true;
        tracker.mHostKeepAlive = hostKeepAlive;

        // The new host (maybe this machine) takes over.
        EmulateHTSN(gameId, hostId);
    }
}
// 0x83329DF0
void LANTheaterInterceptor::EmulateHTSN(int gameId, unsigned int hostId)
{
    QueuedTransaction *q = mArrivedTransactionQueue.PushTail(NULL);
    q->txn.SetKind('HTSN');

    AddGameInfo(&q->txn, gameId);
    q->txn.AddUInt("HPID", hostId);

    q->txn.AddString("SECRET", "NOSECRET");
    q->txn.AddString("UGID", "NOGUID");
}
// 0x83329E98
void LANTheaterInterceptor::HandleHostTransferResponse(Transaction *req)
{
    // Answered at once.
    EmulateGenericResponse(req, NULL);

    int gameId = req->GetInt("GID", 0);
    unsigned short port = (unsigned short)req->GetInt("PORT", 0);

    GameManagerHostedGameImpl *game = GetGameObject(gameId);
    LANHostMigrationTracker &tracker = mLANHostMigrationTrackerMap[gameId];

    // The game's new id, as for a created game.
    int newGameId = (GetLANId() << 8) + mCurrentGameCounter++;
    LANHostedGameInfo &info = mLANHostedGameInfoMap[newGameId];

    // New players get ids above the game's highest.
    int highPid = 0;
    for (unsigned int counter = 0; counter < game->GetPlayerCountInternal(); counter++)
    {
        GameManagerPlayerImpl *player = game->GetPlayerByIndexInternal(counter);
        if (player->GetPlayerRef() > highPid)
            highPid = player->GetPlayerRef();
    }
    info.SetCurrentPlayerRef(highPid + 1);

    // HTFN: old and new game id, port, the new host's user id, then its session and address.
    PlasmaUser *user = HubSingle::Instance()->GetPlasmaUserManager()->GetLocalUser();
    EncodingBuffer buf(512);
    buf.EncodeChar(LAN_PACKET_HTFN);
    buf.EncodeSint32(gameId);
    buf.EncodeSint32(newGameId);
    buf.EncodeUint16(port);
    buf.EncodeSint64(user->GetUserId());

    // The game's system link session (the old host's, taken over) and this machine's address.

    buf.EncodeBinary((const char *)&game->GetXb360Session()->GetSessionId(), sizeof(XNKID));
    buf.EncodeBinary((const char *)&game->GetXb360Session()->GetSystemLinkKey(), sizeof(XNKEY));
    XNADDR localAddr;
    XNetGetTitleXnAddr(&localAddr);
    buf.EncodeBinary((const char *)&localAddr, sizeof(localAddr));

    // To everyone.

    mLANBroadcastManager->Broadcast(buf.GetData(), buf.GetDataLen(), 100, 10);

    // This machine's own game manager too.
    EmulateHTFN(gameId, newGameId, tracker.mHostKeepAlive);

    // The migration is over; the arbitrator (if this machine) stops waiting.
    LANHostMigrationTrackerMap::iterator itr = mLANHostMigrationTrackerMap.find(gameId);
    if (itr->second.mArbitratorPID == GetLocalIdFromGame(game))
    {
        // This machine arbitrated (and named itself).
        CancelTimer(TransactionTimer::TIMER_TYPE_HTSN, gameId);
    }
    mLANHostMigrationTrackerMap.erase(itr);
}
// 0x8332A1D8
void LANTheaterInterceptor::HandleHTFNPacket(unsigned int from, unsigned int addr, DecodingBuffer *buf)
{
    // Old and new game id, the game's port, the new host's user id.
    int gameId, newGameId;
    unsigned short port;
    __int64 hostUserId;
    buf->DecodeSint32(gameId);
    buf->DecodeSint32(newGameId);
    buf->DecodeUint16(port);
    buf->DecodeSint64(hostUserId);

    // The system link session and the new host's address.
    XNKID sessionId;
    XNKEY sessionKey;
    XNADDR remoteAddr;
    buf->DecodeBinary((char *)&sessionId, sizeof(sessionId));
    buf->DecodeBinary((char *)&sessionKey, sizeof(sessionKey));
    buf->DecodeBinary((char *)&remoteAddr, sizeof(remoteAddr));

    // Only for games this machine is in (and keeps).

    GameManagerHostedGameImpl *game = GetGameObject(gameId);
    LANHostMigrationTracker &tracker = mLANHostMigrationTrackerMap[gameId];
    if (game != NULL && !game->IsDestroyPending())
    {
        // The host transfer finish.
        Transaction *res = EmulateHTFN(gameId, newGameId, tracker.mHostKeepAlive);

        // The new host's platform and address (the packet's sender), as in an EGEG.
        res->AddString("PL", ServiceHubImpl::Instance()->GetPlatform());

        // (internal and external address are the same on a LAN)
        char addrStr[16];
        InternetAddress addrObj;
        addrObj.SetAddress(addr);
        addrObj.IpToString(addrStr, sizeof(addrStr));
        res->AddString("I", addrStr);
        res->AddString("INT-IP", addrStr);
        res->AddInt("P", port);
        res->AddInt("INT-PORT", port);
        res->AddInt64("HUID", hostUserId);

        // The new host's XNADDR and the session.

        res->AddBase64Content("XNADDR", &remoteAddr, sizeof(remoteAddr));
        res->AddBase64Content("XNKID", &sessionId, sizeof(sessionId));
        res->AddBase64Content("XNKEY", &sessionKey, sizeof(sessionKey));

    }

    // The migration is over.
    LANHostMigrationTrackerMap::iterator itr = mLANHostMigrationTrackerMap.find(gameId);
    if (itr != mLANHostMigrationTrackerMap.end())
    {
        CancelTimer(TransactionTimer::TIMER_TYPE_HTSN, gameId);
        mLANHostMigrationTrackerMap.erase(itr);
    }
}
// 0x8332A440
Transaction *LANTheaterInterceptor::EmulateHTFN(int gameId, int newGameId, bool hostKeepAlive)
{
    QueuedTransaction *q = mArrivedTransactionQueue.PushTail(NULL);
    q->txn.SetKind('HTFN');

    AddGameInfo(&q->txn, gameId);
    q->txn.AddInt("NGID", newGameId);
    q->txn.AddBool("HKEEP", hostKeepAlive);

    return &q->txn;
}

//
// Lookups
//


/// The game manager's game with the given id in the LAN lobby, or NULL.
// 0x8332A4E0
GameManagerHostedGameImpl *LANTheaterInterceptor::GetGameObject(int gid)
{
    int lr = -2;
    int gr = gid;
    return ServiceHubImpl::Instance()->GetGameManagerImpl()->GetGameByRefInternal(lr, gr);
}
// 0x8332A538
unsigned int LANTheaterInterceptor::GetLocalIdFromGame(GameManagerHostedGameImpl *game)
{
    unsigned int result = 0;
    if (game != NULL && static_cast<GameManagerGame *>(game)->GetLocalPlayer() != NULL)
    {
        result = static_cast<GameManagerGame *>(game)->GetLocalPlayer()->GetPlayerRef();
    }

    return result;
}
// 0x8332A638
unsigned int LANTheaterInterceptor::FindNextNewHost(int gameId, unsigned int startPlayerId, unsigned int lastHost, unsigned int filterHost)
{
    unsigned int result = 0;
    GameManagerHostedGameImpl *game = GetGameObject(gameId);
    if (game != NULL)
    {
        // Every machine runs the same search, so they agree on the new host.
        for (unsigned int counter = 0; counter < game->GetPlayerCountInternal(); counter++)
        {
            GameManagerPlayerImpl *player = game->GetPlayerByIndexInternal(counter);
            unsigned int pid = player->GetPlayerRef();

            // The lowest so far, after the start, not the old host, not filtered out, and not an
            // observer.
            //
            if ((result == 0 || pid < result) && pid > startPlayerId && pid != lastHost && pid != filterHost && player->GetPlayerType() == GAME_PLAYER_TYPE_PARTICIPANT)
            {
                result = pid;
            }
        }
    }

    return result;
}
// 0x8332A790
LANTheaterInterceptor::LANHostedGameInfo *LANTheaterInterceptor::GetGameInfo(int gameId)
{
    LANHostedGameInfo *result = NULL;

    LANHostedGameInfoMap::iterator itr = mLANHostedGameInfoMap.find(gameId);

    if (itr != mLANHostedGameInfoMap.end())
        result = &itr->second;

    return result;
}
// 0x8332A810
void LANTheaterInterceptor::RemoveGameInfo(Transaction *req)
{
    int gid = req->GetInt("GID", 0);
    RemoveGameInfo(gid);
}
// 0x8332A868
void LANTheaterInterceptor::RemoveGameInfo(int gameId)
{

    LANHostedGameInfoMap::iterator itr = mLANHostedGameInfoMap.find(gameId);
    if (itr != mLANHostedGameInfoMap.end())
        mLANHostedGameInfoMap.erase(itr);
}

// LANHostedGameInfo: the players of a hosted LAN game, player id <-> LAN id.

// 0x8332A8D8
LANTheaterInterceptor::LANHostedGameInfo::LANHostedGameInfo() : mGameId(0), mCurrentPlayerRef(0)
{
}
// 0x8332A938
void LANTheaterInterceptor::LANHostedGameInfo::Init(int gameId, unsigned int maxPlayers)
{
    mGameId = gameId;
    mLANIdToPIDMap.reserve(maxPlayers);
    mPIDToLANIdMap.reserve(maxPlayers);
}
// 0x8332A990
unsigned int LANTheaterInterceptor::LANHostedGameInfo::AddPlayer(unsigned int lanId)
{
    unsigned int pid = ++mCurrentPlayerRef;
    mLANIdToPIDMap[lanId] = pid;
    mPIDToLANIdMap[pid] = lanId;

    return pid;
}
// 0x8332AA40
void LANTheaterInterceptor::LANHostedGameInfo::RemovePlayerByPID(unsigned int playerId)
{
    PlayerIdMap::iterator pidItr = mPIDToLANIdMap.find(playerId);
    if (pidItr != mPIDToLANIdMap.end())
    {
        unsigned int id = pidItr->second;
        mPIDToLANIdMap.erase(pidItr);

        PlayerIdMap::iterator lanItr = mLANIdToPIDMap.find(id);
        if (lanItr != mLANIdToPIDMap.end())
        {
            mLANIdToPIDMap.erase(lanItr);
        }
        else
        {
            FESL_VERIFY(false && "Removed PID from map but not LAN Id!");
        }
    }
}
// 0x8332AB68
void LANTheaterInterceptor::LANHostedGameInfo::RemovePlayerByLANId(unsigned int id)
{
    PlayerIdMap::iterator lanItr = mLANIdToPIDMap.find(id);

    if (lanItr != mLANIdToPIDMap.end())
    {
        unsigned int playerId = lanItr->second;
        mLANIdToPIDMap.erase(lanItr);

        PlayerIdMap::iterator pidItr = mPIDToLANIdMap.find(playerId);
        if (pidItr != mPIDToLANIdMap.end())
        {
            mPIDToLANIdMap.erase(pidItr);
        }
        else
        {
            FESL_VERIFY(false && "Removed LAN id from map but not PID id");
        }
    }
}
// 0x8332AC90
unsigned int LANTheaterInterceptor::LANHostedGameInfo::GetPlayerIdFromLANId(unsigned int lanId) const
{
    unsigned int result = 0;

    PlayerIdMap::const_iterator lanItr = mLANIdToPIDMap.find(lanId);
    if (lanItr != mLANIdToPIDMap.end())
        result = lanItr->second;

    return result;
}
// 0x8332AD10
unsigned int LANTheaterInterceptor::LANHostedGameInfo::GetLANIdFromPlayerId(unsigned int playerId) const
{
    unsigned int result = 0;

    PlayerIdMap::const_iterator pidItr = mPIDToLANIdMap.find(playerId);
    if (pidItr != mPIDToLANIdMap.end())
        result = pidItr->second;

    return result;
}

//
// Attributes in LAN packets: a count (char), then key and value strings (at most 63 characters)
//
// A transaction's attributes are its fields with a prefix ("B-U-" game, "D-" detailed game, "P-"
// player, "R-U-" joining user); the prefix is not sent.
//
/// Writes a transaction's attributes with the given prefix.
// 0x8332AD90
void LANTheaterInterceptor::EncodeTransactionAttributes(EncodingBuffer *buf, Transaction *txn, const char *prefix)
{
    TransactionAttributeMap attribs(txn, prefix, "");
    EncodeAttributes(buf, &attribs);

}
// 0x8332AE10
void LANTheaterInterceptor::EncodeAttributes(EncodingBuffer *buf, AttributeMap *map)
{
    buf->EncodeChar((char)map->GetAttributeCount());
    char key[64];
    char value[64];
    void *itr = map->GetFirstKeyPos();
    while (map->GetNextKey(itr, key, sizeof(key)))
    {
        buf->EncodeString(key);

        map->GetString(key, value, sizeof(value));
        buf->EncodeString(value);
    }
}
// 0x8332AF10
AttributeMap *LANTheaterInterceptor::DecodeAttributes(DecodingBuffer *buf)
{
    char attribCount;
    buf->DecodeChar(attribCount);

    // A map with room for all of them.
    AttributeMap *map = StringMapAttributeMapBase::Create(attribCount, 64, 64);

    char key[64];
    char value[64];
    for (int counter = 0; counter < attribCount; counter++)
    {
        buf->DecodeString(key, sizeof(key));
        buf->DecodeString(value, sizeof(value));
        map->SetString(key, value);
    }

    return map;
}
// 0x8332B008
void LANTheaterInterceptor::DecodeTransactionAttributes(DecodingBuffer *buf, Transaction *txn, const char *prefix)
{
    char attribCount;
    buf->DecodeChar(attribCount);

    char key[64];
    char value[64];
    char keyStr[80];
    for (int counter = 0; counter < attribCount; counter++)
    {
        buf->DecodeString(key, sizeof(key));
        buf->DecodeString(value, sizeof(value));

        sprintf(keyStr, "%s%s", prefix, key);
        txn->AddString(keyStr, value);
    }
}

// Timers of the requests waiting for LAN answers.





// 0x8332B0E0
LANTheaterInterceptor::TransactionTimer::TransactionTimer() : id(0), expires(0)
{
}
// 0x8332B128
void LANTheaterInterceptor::AddTimer(LANTheaterInterceptor::TransactionTimer::TimerType type, unsigned int id, unsigned int duration)
{
    mTransactionTimerList.push_back();
    TransactionTimer &timer = mTransactionTimerList.back();
    timer.type = type;
    timer.id = id;
    timer.expires = Threads::Instance()->GetCurMillis() + duration;
}
// 0x8332B1C8
void LANTheaterInterceptor::CancelTimer(LANTheaterInterceptor::TransactionTimer::TimerType type, unsigned int id)
{
    for (TransactionTimerList::iterator itr = mTransactionTimerList.begin(), itrEnd = mTransactionTimerList.end();
         itr != itrEnd; ++itr)
        // (mTransactionTimerList holds at most 4 timers)
        if (itr->type == type && itr->id == id)
        {
            mTransactionTimerList.erase(itr);
            break;
        }

}
} // namespace Fesl
