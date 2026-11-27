// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 request builder: the collection of requests an object created, and suspending or resuming them.
/// The library (mac3.lib) shipped without debug info: this file was rebuilt from the binary (layout, names of
/// statics and locals are reconstructions).

#include "RequestBuilder.h"
#include "RequestObject.h"
#include "RequestManager.h"
#include "MassiveListNode.h"
#include "MassivePlatform.h"
#include "Log.h"

namespace MassiveAdClient3 {

/**
  \brief Creates a builder with an empty request collection.
  \param szName  Module name for the log.
*/
// 0x834B1E08
CRequestBuilder::CRequestBuilder(char *szName)
    : CMassiveBaseObject(szName),
      m_eStatus(REQUEST_STATUS_ACTIVE)
{
}

/**
  \brief Cancels and deletes every request still in the collection.
*/
// 0x834B1E60
CRequestBuilder::~CRequestBuilder()
{
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Cleaning up Request Collection");
    if (m_RequestCollection.IsEmpty())
    {
        CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Collection is emtpy");
    }

    m_RequestCollection.GoToStart();
    CRequestObject *pRequest;
    while ((pRequest = (CRequestObject *)m_RequestCollection.GetCurrData()) != NULL)
    {
        pRequest->Cancel();
        delete pRequest;
        m_RequestCollection.GoToNext();
    }
    m_RequestCollection.RemoveAll();
}

/**
  \brief Adds a request this builder created to its collection.
  \param pRequest  The request.
  \return          MAD_INTERNAL_SUCCESS, or MAD_INTERNAL_REQ_BUILDER_CANT_ADD.
*/
// 0x834B1F20
__MAD_INTERNAL_ERROR CRequestBuilder::AddToRequestCollection(CRequestObject *pRequest)
{
    if (m_RequestCollection.Append(new CMassiveListNode(pRequest)))
    {
        return MAD_INTERNAL_SUCCESS;
    }
    return MAD_INTERNAL_REQ_BUILDER_CANT_ADD;
}

/**
  \brief Removes a request from the collection and deletes it.
  \param pRequest  The request.
  \return          MAD_INTERNAL_SUCCESS, or MAD_INTERNAL_REQ_BUILDER_NOT_FOUND when it is not in the collection.
*/
// 0x834B1F90
__MAD_INTERNAL_ERROR CRequestBuilder::RemoveFromRequestCollection(CRequestObject *pRequest)
{
    m_RequestCollection.GoToStart();
    CRequestObject *pCurrent;
    while ((pCurrent = (CRequestObject *)m_RequestCollection.GetCurrData()) != NULL)
    {
        if (pCurrent == pRequest)
        {
            m_RequestCollection.Remove(m_RequestCollection.GetCurr(), 1);
            delete pCurrent;
            return MAD_INTERNAL_SUCCESS;
        }
        m_RequestCollection.GoToNext();
    }
    return MAD_INTERNAL_REQ_BUILDER_NOT_FOUND;
}

/**
  \brief Suspends every pending request of the collection, under the request queue's lock.
  \return MAD_INTERNAL_SUCCESS, MAD_INTERNAL_REQ_BUILDER_EMPTY for an empty collection, or
          MAD_INTERNAL_REQ_MAN_CANT_ACCESS_QUEUE when there is no request manager or its queue is locked.
*/
// 0x834B2018
__MAD_INTERNAL_ERROR CRequestBuilder::Suspend()
{
    if (CRequestManager::Instance() == NULL ||
        !CRequestManager::Instance()->m_csRequestQueue.TryEnter(m_szModuleName))
    {
        return MAD_INTERNAL_REQ_MAN_CANT_ACCESS_QUEUE;
    }

    __MAD_INTERNAL_ERROR eResult;
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Setting all RequestObjects on the queue to inactive");
    if (m_RequestCollection.IsEmpty())
    {
        CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Collection is emtpy");
        eResult = MAD_INTERNAL_REQ_BUILDER_EMPTY;
    }
    else
    {
        m_RequestCollection.GoToStart();
        CRequestObject *pRequest;
        while ((pRequest = (CRequestObject *)m_RequestCollection.GetCurrData()) != NULL)
        {
            if (pRequest->IsPending())
            {
                pRequest->Suspend();
            }
            m_RequestCollection.GoToNext();
        }
        eResult = MAD_INTERNAL_SUCCESS;
    }

    CRequestManager::Instance()->m_csRequestQueue.Exit(m_szModuleName);
    return eResult;
}

/**
  \brief Resumes every pending request of the collection, under the request queue's lock.
  \return MAD_INTERNAL_SUCCESS, MAD_INTERNAL_REQ_BUILDER_EMPTY for an empty collection, or
          MAD_INTERNAL_REQ_MAN_CANT_ACCESS_QUEUE when the queue is locked.
*/
// 0x834B20F0
__MAD_INTERNAL_ERROR CRequestBuilder::Resume()
{
    // Unlike Suspend, the binary does not check that the request manager exists.
    if (!CRequestManager::Instance()->m_csRequestQueue.TryEnter(m_szModuleName))
    {
        return MAD_INTERNAL_REQ_MAN_CANT_ACCESS_QUEUE;
    }

    __MAD_INTERNAL_ERROR eResult;
    CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Setting all RequestObjects on the queue to active");
    if (m_RequestCollection.IsEmpty())
    {
        CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Collection is emtpy");
        eResult = MAD_INTERNAL_REQ_BUILDER_EMPTY;
    }
    else
    {
        m_RequestCollection.GoToStart();
        CRequestObject *pRequest;
        while ((pRequest = (CRequestObject *)m_RequestCollection.GetCurrData()) != NULL)
        {
            if (pRequest->IsPending())
            {
                pRequest->Resume();
            }
            m_RequestCollection.GoToNext();
        }
        eResult = MAD_INTERNAL_SUCCESS;
    }

    CRequestManager::Instance()->m_csRequestQueue.Exit(m_szModuleName);
    return eResult;
}

} // namespace MassiveAdClient3
