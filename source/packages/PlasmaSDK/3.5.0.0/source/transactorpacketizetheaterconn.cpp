// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::TransactorPacketizeTheaterConn: the packet format of the Theater connection for the Transactor: the transaction id
/// in an "TID" field, the request flag in the packet code, every transaction belongs to the Theater service.

#include "fesl/transaction.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/internal/transactorpacketize.h"

namespace Fesl {

/// TransactorPacketize of the Theater connection; the single instance is gInstance
/// (TransactorPacketizeTheaterConnInstance).
class TransactorPacketizeTheaterConn : private TransactorPacketize
{
    friend TransactorPacketize *TransactorPacketizeTheaterConnInstance();

    static TransactorPacketizeTheaterConn gInstance;

    TransactorPacketizeTheaterConn();
    virtual ~TransactorPacketizeTheaterConn();
    virtual void SetTransactionId(Transaction *ft, int id);
    virtual int GetTransactionId(Transaction *ft);
    virtual int GetErrorCode(Transaction *ft);
    virtual Service *GetService(ServiceHubImpl *shi, Transaction *ft);
    virtual int GetOutgoingCode(Transaction *ft, bool isRequest, bool isFragment);
    virtual bool IsIncomingRequest(Transaction *ft);
};

// Name of the field that carries the transaction id.
const char *THEATER_CONN_TID_NAME = "TID";



// 0x8328ECF0
TransactorPacketizeTheaterConn::TransactorPacketizeTheaterConn()
{
    // Nothing of its own: the packet format is in the virtual functions, and the one object is
    // gInstance.
}

// 0x8328EF18
TransactorPacketizeTheaterConn::~TransactorPacketizeTheaterConn()
{
    // gInstance is destroyed at exit.
}

// 0x8328ED38
void TransactorPacketizeTheaterConn::SetTransactionId(Transaction *ft, int id)
{
    ft->AddInt(THEATER_CONN_TID_NAME, id);
}

// 0x8328ED78
int TransactorPacketizeTheaterConn::GetTransactionId(Transaction *ft)
{
    return ft->GetInt(THEATER_CONN_TID_NAME, 0);
}

// 0x8328EDC0
int TransactorPacketizeTheaterConn::GetErrorCode(Transaction *ft)
{
    return ft->GetCode();
}

// 0x8328EDF8
Service *TransactorPacketizeTheaterConn::GetService(ServiceHubImpl *shi, Transaction *)
{
    return shi->GetTheaterServiceBase();
}
/// The packet code to send: TRANSPORT_IS_REQUEST for a request, else 0.
// 0x8328EE30
int TransactorPacketizeTheaterConn::GetOutgoingCode(Transaction *ft, bool isRequest, bool isFragment)
{
    int code = 0;
    if (isRequest)
    {
        code |= TRANSPORT_IS_REQUEST;
    }
    return code;
}
/// The other side never sends requests on this connection (only answers and notices).
// 0x8328EE98
bool TransactorPacketizeTheaterConn::IsIncomingRequest(Transaction *)
{
    return false;
}




// The packetizer of the Theater connection.
TransactorPacketizeTheaterConn TransactorPacketizeTheaterConn::gInstance;


/// The packetizer of the Theater connection (the TransactorImpl of that connection).
// 0x8324B6E8
TransactorPacketize *TransactorPacketizeTheaterConnInstance()
{
    return &TransactorPacketizeTheaterConn::gInstance;
}

} // namespace Fesl
