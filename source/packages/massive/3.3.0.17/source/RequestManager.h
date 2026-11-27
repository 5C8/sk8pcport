// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 request manager: the queue of submitted requests the network manager sends in turn.
/// The library (mac3.lib) shipped without debug info: this header was rebuilt from the binary (layout, member names
/// and the file name are reconstructions).

#ifndef REQUESTMANAGER_H
#define REQUESTMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "MassiveBaseObject.h"
#include "MassiveList.h"
#include "MassiveCriticalSection.h"

namespace MassiveAdClient3 {

class CRequestObject;

/// The library's single request queue (96 bytes, CRequestManager::Instance), guarded by a critical section: requests
/// are appended by CRequestObject::Submit and taken by CNetworkManager::Tick (GetNextRequest, the first active one).
/// SuspendAll stops handing them out; PrepareForShutdown stops accepting new ones and cancels all but the impression
/// update and close session requests.
class CRequestManager : public CMassiveBaseObject
{
    // CRequestBuilder::Suspend and Resume lock m_csRequestQueue directly.
    friend class CRequestBuilder;

public:
    CRequestManager();

    virtual ~CRequestManager();

    // 0x834A5300
    static CRequestManager *Instance()
    {
        return m_pInstance;
    }

    static CRequestManager *Initialize();
    static void Shutdown();
    __MAD_INTERNAL_ERROR PrepareForShutdown();
    __MAD_INTERNAL_ERROR SubmitRequest(CRequestObject *pRequest);
    __MAD_INTERNAL_ERROR ResumeAll();
    __MAD_INTERNAL_ERROR RemoveRequest(CRequestObject *pRequest);
    __MAD_INTERNAL_ERROR SuspendAll();
    CRequestObject *GetNextRequest();

private:
    CMassiveList m_RequestQueue;            // 0x14
    int m_bWritable;                        // 0x24: cleared by PrepareForShutdown
    int m_bSuspended;                       // 0x28
    CMassiveCriticalSection m_csRequestQueue; // 0x2C: named "RequestQueue"

    static CRequestManager *m_pInstance;
};

} // namespace MassiveAdClient3

#endif // REQUESTMANAGER_H
