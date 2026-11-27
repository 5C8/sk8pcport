// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 request builder: base of the objects that create server requests and receive their responses.
/// The library (mac3.lib) shipped without debug info: this header was rebuilt from the binary (layout, member and
/// enumerator names and the file name are reconstructions).

#ifndef REQUESTBUILDER_H
#define REQUESTBUILDER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "MassiveBaseObject.h"
#include "MassiveList.h"

namespace MassiveAdClient3 {

class CRequestObject;

/// Status of a request (CRequestObject::SetStatus) and of a request builder. The values are bit groups: IsPending
/// tests 0xF0, IsComplete 0xF000, CRequestObject::Error and Complete 0xF00000. Names are reconstructed from where
/// the library sets each value.
enum __MASSIVE_ENUM_REQUEST_STATUS
{
    REQUEST_STATUS_NEW = 0x1,           // set by the CRequestObject constructor (and CRequestImpressionUpdate)
    REQUEST_STATUS_CREATED = 0x2,       // set by each CreateRequest; Submit accepts only this status
    REQUEST_STATUS_ACTIVE = 0x10,       // set by CRequestObject::Resume; IsActive; a new builder's status
    REQUEST_STATUS_SUSPENDED = 0x20,    // set by CRequestObject::Suspend
    REQUEST_STATUS_SENDING = 0x100,     // set by CRequestManager::GetNextRequest
    REQUEST_STATUS_SENT = 0x200,        // set by CNetworkManager::Send
    REQUEST_STATUS_RECEIVING = 0x300,   // set by CNetworkManager::Receive; SetStatus starts the download timer
    REQUEST_STATUS_COMPLETE = 0x1000,   // SetStatus logs the download time
    REQUEST_STATUS_ERROR = 0x2000,      // set by CRequestObject::Error and on a failed buffer reallocation
    REQUEST_STATUS_CANCELED = 0x103000, // set by CRequestObject::Cancel: the 0x100000 bit stops the builder callbacks
};

/// Why a request failed, passed to CRequestBuilder::HandleError by CRequestObject::Error. Only these values are
/// passed; the names are reconstructed from the callers.
enum _MASSIVE_ENUM_REQUEST_ERROR_TYPE
{
    REQUEST_ERROR_NETWORK = 2,  // CNetworkManager::Connect, Receive
    REQUEST_ERROR_PARSE = 5,    // CRequestObject::Complete: the subclass's Parse failed
    REQUEST_ERROR_HTTP = 6,     // CTransactionHTTP::ForwardToHTTPData, ProcessResponse: bad HTTP response
};

/// Owner of server requests (40 bytes): keeps the requests it created in a collection, suspends and resumes them, and
/// receives each one's response or error through the pure virtual handlers (CMassiveClientCore, CMassiveZoneManager,
/// CMassiveAsset ...).
class CRequestBuilder : public CMassiveBaseObject
{
public:
    CRequestBuilder(char *szName);

    virtual ~CRequestBuilder();

    virtual void HandleResponse(CRequestObject *pRequest) = 0;

    virtual void HandleError(CRequestObject *pRequest, _MASSIVE_ENUM_REQUEST_ERROR_TYPE eError) = 0;

    __MAD_INTERNAL_ERROR AddToRequestCollection(CRequestObject *pRequest);

    __MAD_INTERNAL_ERROR RemoveFromRequestCollection(CRequestObject *pRequest);

    __MAD_INTERNAL_ERROR Suspend();

    __MAD_INTERNAL_ERROR Resume();

    // 0x834AD3E0
    __MASSIVE_ENUM_REQUEST_STATUS GetStatus()
    {
        return m_eStatus;
    }

protected:
    CMassiveList m_RequestCollection;
    __MASSIVE_ENUM_REQUEST_STATUS m_eStatus;
};

} // namespace MassiveAdClient3

#endif // REQUESTBUILDER_H
