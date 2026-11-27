// (c) Electronic Arts. All Rights Reserved.

/// \file
/// TransactorPacketize: how a Transactor frames the transactions of one connection type.

#ifndef FESL_INTERNAL_TRANSACTORPACKETIZE_H
#define FESL_INTERNAL_TRANSACTORPACKETIZE_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Fesl {

class Service;
class ServiceHubImpl;
class Transaction;

/// Packet format of one connection type for the Transactor (TransactorPacketizeFeslConn, -MessengerConn,
/// -TheaterConn, -Udp): transaction ids, error code and error string, the service a transaction belongs to, the
/// outgoing packet code, whether an incoming transaction is a request, and fragmentation (by default none).
class TransactorPacketize
{
public:
    // 0x8328E908
    virtual ~TransactorPacketize()
    {
    }

    virtual void SetTransactionId(Transaction *ft, int id) = 0;

    virtual int GetTransactionId(Transaction *ft) = 0;

    virtual int GetErrorCode(Transaction *ft) = 0;

    // 0x8328E938
    virtual bool GetErrorString(const Transaction *ft, char *buffer, unsigned int size)
    {
        return false;
    }

    virtual Service *GetService(ServiceHubImpl *shi, Transaction *ft) = 0;

    virtual int GetOutgoingCode(Transaction *ft, bool isRequest, bool isFragment) = 0;

    virtual bool IsIncomingRequest(Transaction *ft) = 0;

    // 0x8328E970
    virtual bool IsFragment(Transaction *ft)
    {
        return false;
    }

    // 0x8328E9A0
    virtual unsigned int GetFragmentSize(Transaction *ft)
    {
        return 0;
    }

    // 0x8328E9D0
    virtual bool ShouldFragment(Transaction *ft)
    {
        return false;
    }
};

/// Flags of a packet code (the Skate 1 PDB's S_CONSTANTs): the code carries flags at all, the packet is a request,
/// a fragment, base64 encoded; the low 24 bits are the transaction id (Fesl connection packets).
const unsigned int TRANSPORT_HAS_FLAGS = 0x80000000;
const unsigned int TRANSPORT_IS_REQUEST = 0x40000000;
const unsigned int TRANSPORT_IS_FRAGMENT = 0x20000000;
const unsigned int TRANSPORT_IS_BASE64 = 0x10000000;
const unsigned int TRANSPORT_TID_MASK = 0x00FFFFFF;

// The packetizer of each connection type (a singleton defined in its transactorpacketize*.cpp, the class with it).
TransactorPacketize *TransactorPacketizeFeslConnInstance();
TransactorPacketize *TransactorPacketizeMessengerConnInstance();
TransactorPacketize *TransactorPacketizeTheaterConnInstance();
TransactorPacketize *TransactorPacketizeUdpInstance();

} // namespace Fesl

#endif // FESL_INTERNAL_TRANSACTORPACKETIZE_H
