// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 transaction interface: how the network manager hands a request to a transport protocol and feeds
/// it the bytes received.
/// The library (mac3.lib) shipped without debug info: this header was rebuilt from the binary (layout, member names
/// and the file name are reconstructions).

#ifndef TRANSACTION_H
#define TRANSACTION_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stddef.h>

#include "massiveadobjectsubscriber.h"

namespace MassiveAdClient3 {

class CRequestObject;

/// Transport protocol interface (12 bytes: vtable, the request in progress, a response-received flag; three pure
/// virtuals, non-virtual destructor). CTransactionHTTP is the only implementation.
class CTransaction
{
public:
    // 0x834B8E38
    CTransaction()
    {
        m_pRequest = NULL;
        m_bResponseReceived = 0;
    }

    // 0x834B8E58
    ~CTransaction()
    {
    }

    virtual __MAD_INTERNAL_ERROR SetRequest(CRequestObject *pRequest) = 0;
    virtual __MAD_INTERNAL_ERROR ProcessRequest() = 0;
    virtual int ProcessResponse(char *pData, int iLength) = 0;

protected:
    CRequestObject *m_pRequest;     // 0x04: request being sent or received
    int m_bResponseReceived;        // 0x08: set when the response status line was read and when the connection closed
};

} // namespace MassiveAdClient3

#endif // TRANSACTION_H
