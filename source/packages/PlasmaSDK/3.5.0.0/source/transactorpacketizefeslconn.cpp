// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::TransactorPacketizeFeslConn: the packet format of the Fesl connection for the Transactor.

#include "fesl/transaction.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/internal/transactorpacketize.h"

// Fields of an answer (error code, localized error message) and of a fragment (size of the decoded whole).
static const char *FESL_CONN_ERROR_CODE_NAME = "errorCode";
static const char *FESL_CONN_ERROR_STRING_NAME = "localizedMessage";
static const char *FESL_CONN_FRAGMENT_SIZE_NAME = "decodedSize";

namespace Fesl {

/// TransactorPacketize of the Fesl connection (all FESL services); the one instance is gInstance.
class TransactorPacketizeFeslConn : private TransactorPacketize
{
    friend TransactorPacketize *TransactorPacketizeFeslConnInstance();
    static TransactorPacketizeFeslConn gInstance;
    TransactorPacketizeFeslConn();
    virtual ~TransactorPacketizeFeslConn();
    virtual void SetTransactionId(Transaction *ft, int id);
    virtual int GetTransactionId(Transaction *ft);
    virtual int GetErrorCode(Transaction *ft);
    virtual bool GetErrorString(const Transaction *ft, char *buffer, unsigned int size);
    virtual Service *GetService(ServiceHubImpl *shi, Transaction *ft);
    virtual int GetOutgoingCode(Transaction *ft, bool isRequest, bool isFragment);
    virtual bool IsIncomingRequest(Transaction *ft);
    virtual bool IsFragment(Transaction *ft);
    virtual unsigned int GetFragmentSize(Transaction *ft);
    virtual bool ShouldFragment(Transaction *ft);
};

// 0x8328DF18
TransactorPacketizeFeslConn::TransactorPacketizeFeslConn()
{
    // Nothing of its own: the packet format is in the virtual functions, and the one object is
    // gInstance.
}

// 0x8328E8D0
TransactorPacketizeFeslConn::~TransactorPacketizeFeslConn()
{
    // gInstance is destroyed at exit.
}

// 0x8328DF60
void TransactorPacketizeFeslConn::SetTransactionId(Transaction *ft, int id)
{
    // The id goes out in the low bits of the packet code (GetOutgoingCode).
    ft->SetId(id);
}
/// The transaction id: the low bits of the packet code.
// 0x8328DF98
int TransactorPacketizeFeslConn::GetTransactionId(Transaction *ft)
{
    int code = ft->GetCode();
    return code & TRANSPORT_TID_MASK;
}
/// The error code of an answer (its "errorCode" field; 0 when there is none).
// 0x8328DFE8
int TransactorPacketizeFeslConn::GetErrorCode(Transaction *ft)
{
    return ft->GetInt(FESL_CONN_ERROR_CODE_NAME, 0);
}
/// The localized error message of an answer (its "localizedMessage" field).
// 0x8328E030
bool TransactorPacketizeFeslConn::GetErrorString(const Transaction *ft, char *buffer, unsigned int size)
{
    return ft->GetString(FESL_CONN_ERROR_STRING_NAME, buffer, size);
}
/// The service a transaction belongs to, by its kind ('fsys' is the connect service); NULL for an unknown kind.
// 0x8328E080
Service *TransactorPacketizeFeslConn::GetService(ServiceHubImpl *shi, Transaction *ft)
{
    switch (ft->GetKind())
    {
        case 'acct':
            return shi->GetAccountServiceBase();
        case 'achi':
            return shi->GetAchievementServiceBase();
        case 'club':
            return shi->GetClubServiceBase();
        case 'fsys':
            return shi->GetConnectServiceBase();
        case 'rank':
            return shi->GetRankingServiceBase();
        case 'recp':
            return shi->GetRecordServiceBase();
        case 'fdbk':
            return shi->GetFeedbackServiceBase();
        case 'subs':
            return shi->GetSubscriptionServiceBase();
        case 'blob':
            return shi->GetBlobServiceBase();
        case 'chnk':
            return shi->GetChunkServiceBase();
        case 'pnow':
            return shi->GetPlayNowServiceBase();
        case 'gsum':
            return shi->GetGameSummaryServiceBase();
        case 'fpla':
            return shi->GetFindPlayerServiceBase();
        case 'filt':
            return shi->GetProfanityFilterServiceBase();
        case 'asso':
            return shi->GetAssociationServiceBase();
        case 'xmsg':
            return shi->GetExtensibleMessageServiceBase();
        case 'pres':
            return shi->GetPresenceServiceBase();
    }
    return NULL;
}
/// The packet code to send: the transaction id with TRANSPORT_HAS_FLAGS and the fragment and request flags.
// 0x8328E678
int TransactorPacketizeFeslConn::GetOutgoingCode(Transaction *ft, bool isRequest, bool isFragment)
{
    unsigned int code = ft->GetId() & TRANSPORT_TID_MASK;
    code |= TRANSPORT_HAS_FLAGS;
    if (isFragment)
    {
        code |= TRANSPORT_IS_FRAGMENT | TRANSPORT_IS_BASE64;
    }
    if (isRequest)
    {
        code |= TRANSPORT_IS_REQUEST;
    }
    return code;
}
/// The server never sends requests on this connection (only answers and notices).
// 0x8328E708
bool TransactorPacketizeFeslConn::IsIncomingRequest(Transaction *)
{
    return false;
}


/// Whether an incoming packet is one fragment of a bigger transaction (TRANSPORT_IS_FRAGMENT in its
/// packet code; GetFragmentSize gives the size of the whole).
// 0x8328E738
bool TransactorPacketizeFeslConn::IsFragment(Transaction *ft)
{
    int code = ft->GetCode();
    return (code & TRANSPORT_IS_FRAGMENT) != 0;
}




/// The size of the whole decoded transaction a fragment belongs to (its "decodedSize" field).
// 0x8328E798
unsigned int TransactorPacketizeFeslConn::GetFragmentSize(Transaction *ft)
{
    return ft->GetInt(FESL_CONN_FRAGMENT_SIZE_NAME, 0);
}


/// Whether an outgoing transaction is larger than the title's packet fragmentation size and must be
/// sent in fragments.
// 0x8328E7E0
bool TransactorPacketizeFeslConn::ShouldFragment(Transaction *ft)
{
    return ft->GetUsed() > ServiceHubImpl::Instance()->GetTitleParameters()->GetFrameworkParameters()->GetPacketFragmentationSize();
}



// The packetizer of the Fesl connection.
TransactorPacketizeFeslConn TransactorPacketizeFeslConn::gInstance;


/// The packetizer of the Fesl connection (the TransactorImpl of that connection).
// 0x8324B688
TransactorPacketize *TransactorPacketizeFeslConnInstance()
{
    return &TransactorPacketizeFeslConn::gInstance;
}

} // namespace Fesl
