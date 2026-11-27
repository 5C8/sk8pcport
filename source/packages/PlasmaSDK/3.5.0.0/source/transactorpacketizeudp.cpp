// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::TransactorPacketizeUdp: the packet format of the UDP connection (Theater game packets) for the
/// Transactor: the transaction id in a "TID" field, the request flag in the packet code.

#include "fesl/debug.h"
#include "fesl/transaction.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/internal/transactorpacketize.h"

namespace Fesl {

/// TransactorPacketize of the UDP connection; the single instance is gInstance (TransactorPacketizeUdpInstance).
class TransactorPacketizeUdp : private TransactorPacketize
{
    friend TransactorPacketize *TransactorPacketizeUdpInstance();

    static TransactorPacketizeUdp gInstance;

    TransactorPacketizeUdp();
    virtual ~TransactorPacketizeUdp();
    virtual void SetTransactionId(Transaction *ft, int id);
    virtual int GetTransactionId(Transaction *ft);
    virtual int GetErrorCode(Transaction *ft);
    virtual Service *GetService(ServiceHubImpl *shi, Transaction *ft);
    virtual int GetOutgoingCode(Transaction *ft, bool isRequest, bool isFragment);
    virtual bool IsIncomingRequest(Transaction *ft);
};

// Name of the field that carries the transaction id.
const char *UDP_TID_NAME = "TID";



// 0x8328EF50
TransactorPacketizeUdp::TransactorPacketizeUdp()
{
    // Nothing of its own: the packet format is in the virtual functions, and the one object is
    // gInstance.
}

// 0x8328F2B0
TransactorPacketizeUdp::~TransactorPacketizeUdp()
{
    // gInstance is destroyed at exit.
}

// 0x8328EF98
void TransactorPacketizeUdp::SetTransactionId(Transaction *ft, int id)
{
    ft->AddInt(UDP_TID_NAME, id);
}

// 0x8328EFD8
int TransactorPacketizeUdp::GetTransactionId(Transaction *ft)
{
    return ft->GetInt(UDP_TID_NAME, 0);
}
/// The error code of an answer (its packet code); a request carries none (0).
// 0x8328F020
int TransactorPacketizeUdp::GetErrorCode(Transaction *ft)
{
    int flags = ft->GetCode();

    if ((flags & TRANSPORT_IS_REQUEST) == 0)
    {
        // An answer: its code is the error code.
        return ft->GetCode();
    }


    return 0;
}
/// UDP transactions belong to the Theater service.
// 0x8328F088
Service *TransactorPacketizeUdp::GetService(ServiceHubImpl *shi, Transaction *)
{
    return shi->GetTheaterServiceBase();
}
/// The packet code to send (see the comments in the body).
// 0x8328F0C0
int TransactorPacketizeUdp::GetOutgoingCode(Transaction *ft, bool isRequest, bool isFragment)
{
    unsigned int packetCode = ft->GetCode();

    if (packetCode != 0)
    {
        // A transaction with a code is an answer to a request from the other side: it goes back with that
        // code, which must not have the request flag, and is not a request itself. A new transaction (code 0)
        // gets TRANSPORT_IS_REQUEST when it is a request.
        FESL_VERIFY(!isRequest);
        FESL_VERIFY(!(packetCode & TRANSPORT_IS_REQUEST));
        return packetCode;
    }

    int flags = 0;
    if (isRequest)
        flags |= TRANSPORT_IS_REQUEST;
    return flags;
}
/// Whether an incoming transaction is a request (its packet code has TRANSPORT_IS_REQUEST).
// 0x8328F200
bool TransactorPacketizeUdp::IsIncomingRequest(Transaction *fap)
{
    int flags = fap->GetCode();
    return (flags & TRANSPORT_IS_REQUEST) != 0;
}




// The packetizer of the UDP connection.
TransactorPacketizeUdp TransactorPacketizeUdp::gInstance;


/// The packetizer of the UDP connection (TransactorImpl of the UDP transport).
// 0x8324B718
TransactorPacketize *TransactorPacketizeUdpInstance()
{
    return &TransactorPacketizeUdp::gInstance;
}

} // namespace Fesl
