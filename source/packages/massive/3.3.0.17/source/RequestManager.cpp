// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 request manager: the single queue of submitted requests, guarded by a critical section, from
/// which the network manager takes the next active request.
/// The library (mac3.lib) shipped without debug info: this file was rebuilt from the binary (layout, names of
/// statics and locals are reconstructions).

#include "RequestManager.h"
#include "RequestObject.h"
#include "MassiveListNode.h"
#include "MassivePlatform.h"
#include "Log.h"

namespace MassiveAdClient3 {

CRequestManager *CRequestManager::m_pInstance;

/**
  \brief Creates an empty, writable, running request queue.
*/
// 0x834AEE68
CRequestManager::CRequestManager()
    : CMassiveBaseObject("CRequestManager"),
      m_bWritable(1),
      m_bSuspended(0),
      m_csRequestQueue("RequestQueue")
{
}

/**
  \brief Destroys the queue (the requests themselves belong to their builders).
*/
// 0x834AEEE0
CRequestManager::~CRequestManager()
{
}

/**
  \brief Creates the request manager instance.
  \return The instance (the existing one, with an error logged, if it was already initialized).
*/
// 0x834AEF30
CRequestManager *CRequestManager::Initialize()
{
    if (m_pInstance == NULL)
    {
        m_pInstance = new CRequestManager();
        CLog::Log(LOG_LEVEL_DEBUG, m_pInstance->m_szModuleName, "RequestManager initialized successfully");
    }
    else
    {
        CLog::Log(LOG_LEVEL_ERROR, m_pInstance->m_szModuleName, "RequestManager was already initialized");
    }
    return m_pInstance;
}

/**
  \brief Clears the request identities (third party ID and service, player and session IDs) and deletes the instance.
*/
// 0x834AEFB0
void CRequestManager::Shutdown()
{
    CRequestObject::ClearThirdPartyID();
    CRequestObject::ClearThirdPartyService();
    CRequestObject::ClearMassivePlayerID();
    CRequestObject::ClearMassiveSessionID();
    delete m_pInstance;
    m_pInstance = NULL;
}

/**
  \brief Stops accepting requests and cancels every queued one except impression updates and close session
         requests, which still have to reach the server.
  \return MAD_INTERNAL_SUCCESS, or MAD_INTERNAL_REQ_MAN_CANT_ACCESS_QUEUE when the queue is locked.
*/
// 0x834AF020
__MAD_INTERNAL_ERROR CRequestManager::PrepareForShutdown()
{
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Preparing for shutdown");
    m_bWritable = 0;
    if (!m_csRequestQueue.TryEnter("CRequestManager::PrepareForShutdown"))
    {
        return MAD_INTERNAL_REQ_MAN_CANT_ACCESS_QUEUE;
    }

    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Cancelling all non-critical requests");
    m_RequestQueue.GoToStart();
    while (m_RequestQueue.GetCurr() != NULL)
    {
        CRequestObject *pRequest = (CRequestObject *)m_RequestQueue.GetCurrData();
        __MASSIVE_ENUM_REQUEST_TYPE eType = pRequest->GetRequestType();
        if (eType != REQUEST_TYPE_IMPRESSION_UPDATE && eType != REQUEST_TYPE_CLOSE_SESSION)
        {
            // Cancelling removes the request from the queue, so walk it again from the start.
            pRequest->Cancel();
            m_RequestQueue.GoToStart();
        }
        else
        {
            m_RequestQueue.GoToNext();
        }
    }

    m_csRequestQueue.Exit("CRequestManager::PrepareForShutdown");
    return MAD_INTERNAL_SUCCESS;
}

/**
  \brief Appends a request to the queue.
  \param pRequest  The request; it must be pending.
  \return          MAD_INTERNAL_SUCCESS, MAD_INTERNAL_REQ_MAN_NOT_WRITABLE after PrepareForShutdown,
                   MAD_INTERNAL_REQ_MAN_BAD_REQ_STATUS for a request that is not pending,
                   MAD_INTERNAL_REQ_MAN_CANT_ACCESS_QUEUE when the queue is locked, or
                   MAD_INTERNAL_REQ_MAN_CANT_ADD_TO_QUEUE.
*/
// 0x834AF0E8
__MAD_INTERNAL_ERROR CRequestManager::SubmitRequest(CRequestObject *pRequest)
{
    if (!m_bWritable)
    {
        return MAD_INTERNAL_REQ_MAN_NOT_WRITABLE;
    }
    if (!pRequest->IsPending())
    {
        return MAD_INTERNAL_REQ_MAN_BAD_REQ_STATUS;
    }
    // The binary enters with PrepareForShutdown's caller name and exits with this function's.
    if (!m_csRequestQueue.TryEnter("CRequestManager::PrepareForShutdown"))
    {
        return MAD_INTERNAL_REQ_MAN_CANT_ACCESS_QUEUE;
    }

    __MAD_INTERNAL_ERROR eResult;
    if (!m_RequestQueue.Append(new CMassiveListNode(pRequest)))
    {
        CLog::Log(LOG_LEVEL_SEVERE, m_szModuleName, "Could Not add request to queue");
        eResult = MAD_INTERNAL_REQ_MAN_CANT_ADD_TO_QUEUE;
    }
    else
    {
        eResult = MAD_INTERNAL_SUCCESS;
    }

    m_csRequestQueue.Exit("CRequestManager::SubmitRequest");
    return eResult;
}

/**
  \brief Lets GetNextRequest hand out requests again.
  \return MAD_INTERNAL_SUCCESS, or MAD_INTERNAL_REQ_MAN_CANT_ACCESS_QUEUE when the queue is locked.
*/
// 0x834AF1C0
__MAD_INTERNAL_ERROR CRequestManager::ResumeAll()
{
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Resumed.");
    if (!m_csRequestQueue.TryEnter("CRequestManager::ResumeAll"))
    {
        return MAD_INTERNAL_REQ_MAN_CANT_ACCESS_QUEUE;
    }
    m_bSuspended = 0;
    m_csRequestQueue.Exit("CRequestManager::ResumeAll");
    return MAD_INTERNAL_SUCCESS;
}

/**
  \brief Removes a request from the queue (the request itself is not deleted).
  \param pRequest  The request.
  \return          MAD_INTERNAL_SUCCESS, MAD_INTERNAL_REQ_MAN_CANT_FIND_REQUEST when it is not queued, or
                   MAD_INTERNAL_REQ_MAN_CANT_ACCESS_QUEUE when the queue is locked.
*/
// 0x834AF230
__MAD_INTERNAL_ERROR CRequestManager::RemoveRequest(CRequestObject *pRequest)
{
    if (!m_csRequestQueue.TryEnter("CRequestManager::RemoveRequest"))
    {
        return MAD_INTERNAL_REQ_MAN_CANT_ACCESS_QUEUE;
    }

    // The request pointer is passed although the message has no format for it.
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Removing Request", pRequest);

    __MAD_INTERNAL_ERROR eResult;
    m_RequestQueue.GoToStart();
    for (;;)
    {
        CRequestObject *pCurrent = (CRequestObject *)m_RequestQueue.GetCurrData();
        if (pCurrent == NULL)
        {
            eResult = MAD_INTERNAL_REQ_MAN_CANT_FIND_REQUEST;
            break;
        }
        if (pCurrent == pRequest)
        {
            m_RequestQueue.Remove(m_RequestQueue.GetCurr(), 1);
            eResult = MAD_INTERNAL_SUCCESS;
            break;
        }
        m_RequestQueue.GoToNext();
    }

    m_csRequestQueue.Exit("CRequestManager::RemoveRequest");
    return eResult;
}

/**
  \brief Stops GetNextRequest from handing out requests (the queue still accepts new ones).
  \return MAD_INTERNAL_SUCCESS, or MAD_INTERNAL_REQ_MAN_CANT_ACCESS_QUEUE when the queue is locked.
*/
// 0x834AF2E8
__MAD_INTERNAL_ERROR CRequestManager::SuspendAll()
{
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Suspended.");
    if (!m_csRequestQueue.TryEnter("CRequestManager::SuspendAll"))
    {
        return MAD_INTERNAL_REQ_MAN_CANT_ACCESS_QUEUE;
    }
    m_bSuspended = 1;
    m_csRequestQueue.Exit("CRequestManager::SuspendAll");
    return MAD_INTERNAL_SUCCESS;
}

/**
  \brief Takes the first active request off the queue and marks it as being sent.
  \return The request, or NULL when none is active, the queue is suspended or locked.
*/
// 0x834AF358
CRequestObject *CRequestManager::GetNextRequest()
{
    // The binary enters with RemoveRequest's caller name and exits with this function's.
    if (!m_csRequestQueue.TryEnter("CRequestManager::RemoveRequest"))
    {
        return NULL;
    }

    CRequestObject *pRequest = NULL;
    if (!m_bSuspended)
    {
        m_RequestQueue.GoToStart();
        CRequestObject *pCurrent;
        while ((pCurrent = (CRequestObject *)m_RequestQueue.GetCurrData()) != NULL)
        {
            if (pCurrent->IsActive())
            {
                m_RequestQueue.Remove(m_RequestQueue.GetCurr(), 1);
                pCurrent->SetStatus(REQUEST_STATUS_SENDING);
                pRequest = pCurrent;
                break;
            }
            m_RequestQueue.GoToNext();
        }
    }

    m_csRequestQueue.Exit("CRequestManager::GetNextRequest");
    return pRequest;
}

} // namespace MassiveAdClient3
