// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::TransactorPacketizeMessengerConn: the packet format of the Messenger connection for the Transactor: the transaction id
/// in an "ID" field, the request flag in the packet code, every transaction belongs to the Messenger service.

#include "fesl/transaction.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/internal/transactorpacketize.h"

namespace Fesl {

/// TransactorPacketize of the Messenger connection; the single instance is gInstance
/// (TransactorPacketizeMessengerConnInstance).
class TransactorPacketizeMessengerConn : private TransactorPacketize
{
    friend TransactorPacketize *TransactorPacketizeMessengerConnInstance();

    static TransactorPacketizeMessengerConn gInstance;

    TransactorPacketizeMessengerConn();
    virtual ~TransactorPacketizeMessengerConn();
    virtual void SetTransactionId(Transaction *ft, int id);
    virtual int GetTransactionId(Transaction *ft);
    virtual int GetErrorCode(Transaction *ft);
    virtual Service *GetService(ServiceHubImpl *shi, Transaction *ft);
    virtual int GetOutgoingCode(Transaction *ft, bool isRequest, bool isFragment);
    virtual bool IsIncomingRequest(Transaction *ft);
};

// Name of the field that carries the transaction id.
const char *MESSENGER_CONN_TID_NAME = "ID";



// 0x8328EA90
TransactorPacketizeMessengerConn::TransactorPacketizeMessengerConn()
{
    // Nothing of its own: the packet format is in the virtual functions, and the one object is
    // gInstance.
}

// 0x8328ECB8
TransactorPacketizeMessengerConn::~TransactorPacketizeMessengerConn()
{
    // gInstance is destroyed at exit.
}

// 0x8328EAD8
void TransactorPacketizeMessengerConn::SetTransactionId(Transaction *ft, int id)
{
    ft->AddInt(MESSENGER_CONN_TID_NAME, id);
}

// 0x8328EB18
int TransactorPacketizeMessengerConn::GetTransactionId(Transaction *ft)
{
    return ft->GetInt(MESSENGER_CONN_TID_NAME, 0);
}

// 0x8328EB60
int TransactorPacketizeMessengerConn::GetErrorCode(Transaction *ft)
{
    return ft->GetCode();
}

// 0x8328EB98
Service *TransactorPacketizeMessengerConn::GetService(ServiceHubImpl *shi, Transaction *)
{
    return shi->GetMessengerServiceBase();
}
/// The packet code to send: TRANSPORT_IS_REQUEST for a request, else 0.
// 0x8328EBD0
int TransactorPacketizeMessengerConn::GetOutgoingCode(Transaction *ft, bool isRequest, bool isFragment)
{
    int code = 0;
    if (isRequest)
    {
        code |= TRANSPORT_IS_REQUEST;
    }
    return code;
}
/// The other side never sends requests on this connection (only answers and notices).
// 0x8328EC38
bool TransactorPacketizeMessengerConn::IsIncomingRequest(Transaction *)
{
    return false;
}



// The packetizer of the Messenger connection.
TransactorPacketizeMessengerConn TransactorPacketizeMessengerConn::gInstance;


/// The packetizer of the Messenger connection (the TransactorImpl of that connection).
// 0x8324B6B8
TransactorPacketize *TransactorPacketizeMessengerConnInstance()
{
    return &TransactorPacketizeMessengerConn::gInstance;
}

} // namespace Fesl
