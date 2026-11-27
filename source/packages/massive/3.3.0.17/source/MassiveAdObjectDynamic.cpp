// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 dynamic ad objects: slave creation per subscriber, asset rotation across the slaves, and the
/// forwarding of ticks, reports, suspend and resume to the slaves.
/// The library (mac3.lib) shipped without debug info: this file was rebuilt from the binary (layout, names of
/// statics and locals are reconstructions).

#include <string.h>

#include "MassiveAdObjectDynamic.h"
#include "MassiveZoneManager.h"
#include "massiveclientcore.h"
#include "MassivePlatform.h"
#include "Log.h"

namespace MassiveAdClient3 {

// The slave at a slave list's cursor.
#define CURRENT_SLAVE() ((CMassiveAdObject *)m_SlaveList.GetCurrData())

/**
 \brief Destroys the dynamic texture ad object and its slaves.
*/
// 0x834BA678
CMassiveAdObjectTextureDynamic::~CMassiveAdObjectTextureDynamic()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    m_SlaveList.GoToStart();
    while (m_SlaveList.GetCurr())
    {
        CMassiveAdObject *pSlave = CURRENT_SLAVE();
        if (pSlave)
        {
            delete pSlave;
        }

        m_SlaveList.GoToNext();
    }

    m_SlaveList.RemoveAll();
}

/**
 \brief Creates a slave CMassiveAdObjectTexture with this element's name, ID, thresholds and rotation type, starting at the next
        asset, and attaches a subscriber to it.
 \param pSubscriber  The subscriber (may be NULL).
 \return             The slave, NULL when the allocation fails.
*/
// 0x834BA730
CMassiveAdObject *CMassiveAdObjectTextureDynamic::CreateSlaveMAO(CMassiveAdObjectSubscriber *pSubscriber)
{
    CMassiveAdObjectTexture *pSlave = new CMassiveAdObjectTexture(m_pName, m_uInvElementID, m_usThresholdSize, m_fThresholdAngle, m_eRotationType, 0);
    if (!pSlave)
    {
        CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, "ALLOCATION Failed for CMassiveAdObjectTexture.  MAO: %s", m_pName);
        SetState(STATE_ERROR);
        return 0;
    }

    pSlave->SetMaster(this);
    m_uCurrentAssetID = GetNextAssetID();
    pSlave->AssetIDAdd(m_uCurrentAssetID);
    if (pSubscriber)
    {
        pSlave->SubscriberAdd(pSubscriber);
    }

    m_SlaveList.Append(new CMassiveListNode(pSlave));
    return pSlave;
}

/**
 \brief Picks the asset the next slave starts with: the one after m_uCurrentAssetID among the first
        m_usActiveAssetCount listed, wrapping to the first.
 \return The asset ID, 0 if the element has no assets.
*/
// 0x834BA830
unsigned int CMassiveAdObjectTextureDynamic::GetNextAssetID()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    if (!m_usActiveAssetCount || !m_AssetIDList.GetSize())
    {
        return 0;
    }

    m_AssetIDList.GoToStart();
    if (m_uCurrentAssetID && m_usActiveAssetCount >= 2)
    {
        unsigned short usCount = 1;
        while (m_AssetIDList.GetCurr())
        {
            if (usCount++ >= m_usActiveAssetCount)
            {
                break;
            }

            if (*(unsigned int *)m_AssetIDList.GetCurrData() == m_uCurrentAssetID)
            {
                m_AssetIDList.GoToNext();
                ++m_usRotationIndex;
                if (m_AssetIDList.GetCurr())
                {
                    m_uCurrentAssetID = *(unsigned int *)m_AssetIDList.GetCurrData();
                    return m_uCurrentAssetID;
                }
                break;
            }

            m_AssetIDList.GoToNext();
        }

        // Past the active assets or the end of the list: start over.
        m_AssetIDList.GoToStart();
        m_usRotationIndex = 0;
    }
    m_uCurrentAssetID = *(unsigned int *)m_AssetIDList.GetCurrData();
    return m_uCurrentAssetID;
}

/**
 \brief Removes an expired asset from the rotation and keeps the rotation position in step.
 \param uAssetID  The asset.
 \return          1 if it was removed, else 0.
*/
// 0x834BA938
int CMassiveAdObjectTextureDynamic::SetAssetExpired(unsigned int uAssetID)
{
    if (CMassiveAdObject::SetAssetExpired(uAssetID))
    {
        if (m_usRotationIndex)
        {
            --m_usRotationIndex;
        }
        else
        {
            m_usRotationIndex = 0;
        }

        if (m_uCurrentAssetID == uAssetID)
        {
            m_uCurrentAssetID = 0;
        }

        return 1;
    }

    return 0;
}

/**
 \brief Ticks the slaves.
 \return MAD_INTERNAL_SUCCESS, or the first error a slave returns (the remaining slaves are not ticked).
*/
// 0x834BA9B8
__MAD_INTERNAL_ERROR CMassiveAdObjectTextureDynamic::Tick()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    m_SlaveList.GoToStart();
    while (m_SlaveList.GetCurr())
    {
        __MAD_INTERNAL_ERROR eError = CURRENT_SLAVE()->Tick();
        if (eError != MAD_INTERNAL_SUCCESS)
        {
            return eError;
        }

        m_SlaveList.GoToNext();
    }

    return MAD_INTERNAL_SUCCESS;
}

/**
 \brief Ends the slaves' current view states for the impression report.
 \return MAD_INTERNAL_SUCCESS, or the first error a slave returns.
*/
// 0x834BAA50
__MAD_INTERNAL_ERROR CMassiveAdObjectTextureDynamic::ReportImpressions()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    m_SlaveList.GoToStart();
    while (m_SlaveList.GetCurr())
    {
        __MAD_INTERNAL_ERROR eError = CURRENT_SLAVE()->ReportImpressions();
        if (eError != MAD_INTERNAL_SUCCESS)
        {
            return eError;
        }

        m_SlaveList.GoToNext();
    }

    return MAD_INTERNAL_SUCCESS;
}

/**
 \brief Suspends the slaves.
*/
// 0x834BAAE8
void CMassiveAdObjectTextureDynamic::Suspend()
{
    m_SlaveList.GoToStart();
    while (m_SlaveList.GetCurr())
    {
        CURRENT_SLAVE()->Suspend();
        m_SlaveList.GoToNext();
    }
}

/**
 \brief Resumes the slaves.
*/
// 0x834BAB58
void CMassiveAdObjectTextureDynamic::Resume()
{
    m_SlaveList.GoToStart();
    while (m_SlaveList.GetCurr())
    {
        CURRENT_SLAVE()->Resume();
        m_SlaveList.GoToNext();
    }
}

/**
 \brief Gives a new subscriber its own slave.
 \param pSubscriber  The subscriber.
 \return             MAD_INTERNAL_SUCCESS, or MAD_INTERNAL_MAOSUB_INVALID_NAME for NULL.
*/
// 0x834BABC8
__MAD_INTERNAL_ERROR CMassiveAdObjectTextureDynamic::SubscriberAdd(CMassiveAdObjectSubscriber *pSubscriber)
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    if (!pSubscriber)
    {
        return SetLastError(MAD_INTERNAL_MAOSUB_INVALID_NAME);
    }

    CreateSlaveMAO(pSubscriber);
    return MAD_INTERNAL_SUCCESS;
}

/**
 \brief Destroys the dynamic audio ad object and its slaves.
*/
// 0x834BAC48
CMassiveAdObjectAudioDynamic::~CMassiveAdObjectAudioDynamic()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    m_SlaveList.GoToStart();
    while (m_SlaveList.GetCurr())
    {
        CMassiveAdObject *pSlave = CURRENT_SLAVE();
        if (pSlave)
        {
            delete pSlave;
        }

        m_SlaveList.GoToNext();
    }

    m_SlaveList.RemoveAll();
}

/**
 \brief Creates a slave CMassiveAdObjectAudio with this element's name, ID, thresholds and rotation type, starting at the next
        asset, and attaches a subscriber to it.
 \param pSubscriber  The subscriber (may be NULL).
 \return             The slave, NULL when the allocation fails.
*/
// 0x834BAD00
CMassiveAdObject *CMassiveAdObjectAudioDynamic::CreateSlaveMAO(CMassiveAdObjectSubscriber *pSubscriber)
{
    CMassiveAdObjectAudio *pSlave = new CMassiveAdObjectAudio(m_pName, m_uInvElementID, m_fThresholdFalloff, m_eRotationType, 0);
    if (!pSlave)
    {
        CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, "ALLOCATION Failed for CMassiveAdObjectAudio.  MAO: %s", m_pName);
        SetState(STATE_ERROR);
        return 0;
    }

    pSlave->SetMaster(this);
    m_uCurrentAssetID = GetNextAssetID();
    pSlave->AssetIDAdd(m_uCurrentAssetID);
    if (pSubscriber)
    {
        pSlave->SubscriberAdd(pSubscriber);
    }

    m_SlaveList.Append(new CMassiveListNode(pSlave));
    return pSlave;
}

/**
 \brief Picks the asset the next slave starts with: the one after m_uCurrentAssetID among the first
        m_usActiveAssetCount listed, wrapping to the first.
 \return The asset ID, 0 if the element has no assets.
*/
// 0x834BAE10
unsigned int CMassiveAdObjectAudioDynamic::GetNextAssetID()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    if (!m_usActiveAssetCount || !m_AssetIDList.GetSize())
    {
        return 0;
    }

    m_AssetIDList.GoToStart();
    if (m_uCurrentAssetID && m_usActiveAssetCount >= 2)
    {
        unsigned short usCount = 1;
        while (m_AssetIDList.GetCurr())
        {
            if (usCount++ >= m_usActiveAssetCount)
            {
                break;
            }

            if (*(unsigned int *)m_AssetIDList.GetCurrData() == m_uCurrentAssetID)
            {
                m_AssetIDList.GoToNext();
                ++m_usRotationIndex;
                if (m_AssetIDList.GetCurr())
                {
                    m_uCurrentAssetID = *(unsigned int *)m_AssetIDList.GetCurrData();
                    return m_uCurrentAssetID;
                }
                break;
            }

            m_AssetIDList.GoToNext();
        }

        // Past the active assets or the end of the list: start over.
        m_AssetIDList.GoToStart();
        m_usRotationIndex = 0;
    }
    m_uCurrentAssetID = *(unsigned int *)m_AssetIDList.GetCurrData();
    return m_uCurrentAssetID;
}

/**
 \brief Removes an expired asset from the rotation and keeps the rotation position in step.
 \param uAssetID  The asset.
 \return          1 if it was removed, else 0.
*/
// 0x834BAF18
int CMassiveAdObjectAudioDynamic::SetAssetExpired(unsigned int uAssetID)
{
    if (CMassiveAdObject::SetAssetExpired(uAssetID))
    {
        if (m_usRotationIndex)
        {
            --m_usRotationIndex;
        }
        else
        {
            m_usRotationIndex = 0;
        }

        if (m_uCurrentAssetID == uAssetID)
        {
            m_uCurrentAssetID = 0;
        }

        return 1;
    }

    return 0;
}

/**
 \brief Ticks the slaves.
 \return MAD_INTERNAL_SUCCESS, or the first error a slave returns (the remaining slaves are not ticked).
*/
// 0x834BAF98
__MAD_INTERNAL_ERROR CMassiveAdObjectAudioDynamic::Tick()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    m_SlaveList.GoToStart();
    while (m_SlaveList.GetCurr())
    {
        __MAD_INTERNAL_ERROR eError = CURRENT_SLAVE()->Tick();
        if (eError != MAD_INTERNAL_SUCCESS)
        {
            return eError;
        }

        m_SlaveList.GoToNext();
    }

    return MAD_INTERNAL_SUCCESS;
}

/**
 \brief Ends the slaves' current view states for the impression report.
 \return MAD_INTERNAL_SUCCESS, or the first error a slave returns.
*/
// 0x834BB030
__MAD_INTERNAL_ERROR CMassiveAdObjectAudioDynamic::ReportImpressions()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    m_SlaveList.GoToStart();
    while (m_SlaveList.GetCurr())
    {
        __MAD_INTERNAL_ERROR eError = CURRENT_SLAVE()->ReportImpressions();
        if (eError != MAD_INTERNAL_SUCCESS)
        {
            return eError;
        }

        m_SlaveList.GoToNext();
    }

    return MAD_INTERNAL_SUCCESS;
}

/**
 \brief Suspends the slaves.
*/
// 0x834BB0C8
void CMassiveAdObjectAudioDynamic::Suspend()
{
    m_SlaveList.GoToStart();
    while (m_SlaveList.GetCurr())
    {
        CURRENT_SLAVE()->Suspend();
        m_SlaveList.GoToNext();
    }
}

/**
 \brief Resumes the slaves.
*/
// 0x834BB138
void CMassiveAdObjectAudioDynamic::Resume()
{
    m_SlaveList.GoToStart();
    while (m_SlaveList.GetCurr())
    {
        CURRENT_SLAVE()->Resume();
        m_SlaveList.GoToNext();
    }
}

/**
 \brief Gives a new subscriber its own slave.
 \param pSubscriber  The subscriber.
 \return             MAD_INTERNAL_SUCCESS, or MAD_INTERNAL_MAOSUB_INVALID_NAME for NULL.
*/
// 0x834BB1A8
__MAD_INTERNAL_ERROR CMassiveAdObjectAudioDynamic::SubscriberAdd(CMassiveAdObjectSubscriber *pSubscriber)
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    if (!pSubscriber)
    {
        return SetLastError(MAD_INTERNAL_MAOSUB_INVALID_NAME);
    }

    CreateSlaveMAO(pSubscriber);
    return MAD_INTERNAL_SUCCESS;
}

/**
 \brief Destroys the dynamic video ad object and its slaves.
*/
// 0x834BB228
CMassiveAdObjectVideoDynamic::~CMassiveAdObjectVideoDynamic()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    m_SlaveList.GoToStart();
    while (m_SlaveList.GetCurr())
    {
        CMassiveAdObject *pSlave = CURRENT_SLAVE();
        if (pSlave)
        {
            delete pSlave;
        }

        m_SlaveList.GoToNext();
    }

    m_SlaveList.RemoveAll();
}

/**
 \brief Creates a slave CMassiveAdObjectVideo with this element's name, ID, thresholds and rotation type, starting at the next
        asset, and attaches a subscriber to it.
 \param pSubscriber  The subscriber (may be NULL).
 \return             The slave, NULL when the allocation fails.
*/
// 0x834BB2E0
CMassiveAdObject *CMassiveAdObjectVideoDynamic::CreateSlaveMAO(CMassiveAdObjectSubscriber *pSubscriber)
{
    CMassiveAdObjectVideo *pSlave = new CMassiveAdObjectVideo(m_pName, m_uInvElementID, m_usThresholdSize, m_fThresholdAngle, m_fThresholdFalloff, m_eRotationType, 0);
    if (!pSlave)
    {
        CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, "ALLOCATION Failed for CMassiveAdObjectVideo.  MAO: %s", m_pName);
        SetState(STATE_ERROR);
        return 0;
    }

    pSlave->SetMaster(this);
    m_uCurrentAssetID = GetNextAssetID();
    pSlave->AssetIDAdd(m_uCurrentAssetID);
    if (pSubscriber)
    {
        pSlave->SubscriberAdd(pSubscriber);
    }

    m_SlaveList.Append(new CMassiveListNode(pSlave));
    return pSlave;
}

/**
 \brief Picks the asset the next slave starts with: the one after m_uCurrentAssetID among the first
        m_usActiveAssetCount listed, wrapping to the first.
 \return The asset ID, 0 if the element has no assets.
*/
// 0x834BB3E0
unsigned int CMassiveAdObjectVideoDynamic::GetNextAssetID()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    if (!m_usActiveAssetCount || !m_AssetIDList.GetSize())
    {
        return 0;
    }

    m_AssetIDList.GoToStart();
    if (m_uCurrentAssetID && m_usActiveAssetCount >= 2)
    {
        unsigned short usCount = 1;
        while (m_AssetIDList.GetCurr())
        {
            if (usCount++ >= m_usActiveAssetCount)
            {
                break;
            }

            if (*(unsigned int *)m_AssetIDList.GetCurrData() == m_uCurrentAssetID)
            {
                m_AssetIDList.GoToNext();
                ++m_usRotationIndex;
                if (m_AssetIDList.GetCurr())
                {
                    m_uCurrentAssetID = *(unsigned int *)m_AssetIDList.GetCurrData();
                    return m_uCurrentAssetID;
                }
                break;
            }

            m_AssetIDList.GoToNext();
        }

        // Past the active assets or the end of the list: start over.
        m_AssetIDList.GoToStart();
        m_usRotationIndex = 0;
    }
    m_uCurrentAssetID = *(unsigned int *)m_AssetIDList.GetCurrData();
    return m_uCurrentAssetID;
}

/**
 \brief Removes an expired asset from the rotation and keeps the rotation position in step.
 \param uAssetID  The asset.
 \return          1 if it was removed, else 0.
*/
// 0x834BB4E8
int CMassiveAdObjectVideoDynamic::SetAssetExpired(unsigned int uAssetID)
{
    if (CMassiveAdObject::SetAssetExpired(uAssetID))
    {
        if (m_usRotationIndex)
        {
            --m_usRotationIndex;
        }
        else
        {
            m_usRotationIndex = 0;
        }

        if (m_uCurrentAssetID == uAssetID)
        {
            m_uCurrentAssetID = 0;
        }

        return 1;
    }

    return 0;
}

/**
 \brief Ticks the slaves.
 \return MAD_INTERNAL_SUCCESS, or the first error a slave returns (the remaining slaves are not ticked).
*/
// 0x834BB568
__MAD_INTERNAL_ERROR CMassiveAdObjectVideoDynamic::Tick()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    m_SlaveList.GoToStart();
    while (m_SlaveList.GetCurr())
    {
        __MAD_INTERNAL_ERROR eError = CURRENT_SLAVE()->Tick();
        if (eError != MAD_INTERNAL_SUCCESS)
        {
            return eError;
        }

        m_SlaveList.GoToNext();
    }

    return MAD_INTERNAL_SUCCESS;
}

/**
 \brief Ends the slaves' current view states for the impression report.
 \return MAD_INTERNAL_SUCCESS, or the first error a slave returns.
*/
// 0x834BB600
__MAD_INTERNAL_ERROR CMassiveAdObjectVideoDynamic::ReportImpressions()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    m_SlaveList.GoToStart();
    while (m_SlaveList.GetCurr())
    {
        __MAD_INTERNAL_ERROR eError = CURRENT_SLAVE()->ReportImpressions();
        if (eError != MAD_INTERNAL_SUCCESS)
        {
            return eError;
        }

        m_SlaveList.GoToNext();
    }

    return MAD_INTERNAL_SUCCESS;
}

/**
 \brief Suspends the slaves.
*/
// 0x834BB698
void CMassiveAdObjectVideoDynamic::Suspend()
{
    m_SlaveList.GoToStart();
    while (m_SlaveList.GetCurr())
    {
        CURRENT_SLAVE()->Suspend();
        m_SlaveList.GoToNext();
    }
}

/**
 \brief Resumes the slaves.
*/
// 0x834BB708
void CMassiveAdObjectVideoDynamic::Resume()
{
    m_SlaveList.GoToStart();
    while (m_SlaveList.GetCurr())
    {
        CURRENT_SLAVE()->Resume();
        m_SlaveList.GoToNext();
    }
}

/**
 \brief Gives a new subscriber its own slave.
 \param pSubscriber  The subscriber.
 \return             MAD_INTERNAL_SUCCESS, or MAD_INTERNAL_MAOSUB_INVALID_NAME for NULL.
*/
// 0x834BB778
__MAD_INTERNAL_ERROR CMassiveAdObjectVideoDynamic::SubscriberAdd(CMassiveAdObjectSubscriber *pSubscriber)
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    if (!pSubscriber)
    {
        return SetLastError(MAD_INTERNAL_MAOSUB_INVALID_NAME);
    }

    CreateSlaveMAO(pSubscriber);
    return MAD_INTERNAL_SUCCESS;
}

/**
 \brief Destroys the dynamic 3D model ad object and its slaves.
*/
// 0x834BB7F8
CMassiveAdObjectModelDynamic::~CMassiveAdObjectModelDynamic()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    m_SlaveList.GoToStart();
    while (m_SlaveList.GetCurr())
    {
        CMassiveAdObject *pSlave = CURRENT_SLAVE();
        if (pSlave)
        {
            delete pSlave;
        }

        m_SlaveList.GoToNext();
    }

    m_SlaveList.RemoveAll();
}

/**
 \brief Creates a slave CMassiveAdObjectModel with this element's name, ID, thresholds and rotation type, starting at the next
        asset, and attaches a subscriber to it.
 \param pSubscriber  The subscriber (may be NULL).
 \return             The slave, NULL when the allocation fails.
*/
// 0x834BB8B0
CMassiveAdObject *CMassiveAdObjectModelDynamic::CreateSlaveMAO(CMassiveAdObjectSubscriber *pSubscriber)
{
    CMassiveAdObjectModel *pSlave = new CMassiveAdObjectModel(m_pName, m_uInvElementID, (unsigned short)m_uThresholdSize, m_eRotationType, 0);
    if (!pSlave)
    {
        CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, "ALLOCATION Failed for CMassiveAdObjectModel.  MAO: %s", m_pName);
        SetState(STATE_ERROR);
        return 0;
    }

    pSlave->SetMaster(this);
    m_uCurrentAssetID = GetNextAssetID();
    pSlave->AssetIDAdd(m_uCurrentAssetID);
    if (pSubscriber)
    {
        pSlave->SubscriberAdd(pSubscriber);
    }

    m_SlaveList.Append(new CMassiveListNode(pSlave));
    return pSlave;
}

/**
 \brief Picks the asset the next slave starts with: the one after m_uCurrentAssetID among the first
        m_usActiveAssetCount listed, wrapping to the first.
 \return The asset ID, 0 if the element has no assets.
*/
// 0x834BB9C0
unsigned int CMassiveAdObjectModelDynamic::GetNextAssetID()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    if (!m_usActiveAssetCount)
    {
        return 0;
    }

    m_AssetIDList.GoToStart();
    if (m_uCurrentAssetID && m_usActiveAssetCount >= 2)
    {
        unsigned short usCount = 1;
        int bFound = 0;
        while (m_AssetIDList.GetCurr())
        {
            if (usCount++ >= m_usActiveAssetCount)
            {
                break;
            }

            if (*(unsigned int *)m_AssetIDList.GetCurrData() == m_uCurrentAssetID)
            {
                bFound = 1;
                m_AssetIDList.GoToNext();
                ++m_usRotationIndex;
                if (!m_AssetIDList.GetCurr())
                {
                    m_AssetIDList.GoToStart();
                    m_usRotationIndex = 0;
                }
                break;
            }

            m_AssetIDList.GoToNext();
        }

        // Unlike the other three kinds, the rotation index is not reset here.
        if (!bFound)
        {
            m_AssetIDList.GoToStart();
        }
    }
    else if (!m_AssetIDList.GetSize())
    {
        return 0;
    }
    m_uCurrentAssetID = *(unsigned int *)m_AssetIDList.GetCurrData();
    return m_uCurrentAssetID;
}

/**
 \brief Removes an expired asset from the rotation and keeps the rotation position in step.
 \param uAssetID  The asset.
 \return          1 if it was removed, else 0.
*/
// 0x834BBAD0
int CMassiveAdObjectModelDynamic::SetAssetExpired(unsigned int uAssetID)
{
    if (CMassiveAdObject::SetAssetExpired(uAssetID))
    {
        if (m_usRotationIndex)
        {
            --m_usRotationIndex;
        }
        else
        {
            m_usRotationIndex = 0;
        }

        if (m_uCurrentAssetID == uAssetID)
        {
            m_uCurrentAssetID = 0;
        }

        return 1;
    }

    return 0;
}

/**
 \brief Ticks the slaves.
 \return MAD_INTERNAL_SUCCESS, or the first error a slave returns (the remaining slaves are not ticked).
*/
// 0x834BBB50
__MAD_INTERNAL_ERROR CMassiveAdObjectModelDynamic::Tick()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    m_SlaveList.GoToStart();
    while (m_SlaveList.GetCurr())
    {
        __MAD_INTERNAL_ERROR eError = CURRENT_SLAVE()->Tick();
        if (eError != MAD_INTERNAL_SUCCESS)
        {
            return eError;
        }

        m_SlaveList.GoToNext();
    }

    return MAD_INTERNAL_SUCCESS;
}

/**
 \brief Ends the slaves' current view states for the impression report.
 \return MAD_INTERNAL_SUCCESS, or the first error a slave returns.
*/
// 0x834BBBE8
__MAD_INTERNAL_ERROR CMassiveAdObjectModelDynamic::ReportImpressions()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    m_SlaveList.GoToStart();
    while (m_SlaveList.GetCurr())
    {
        __MAD_INTERNAL_ERROR eError = CURRENT_SLAVE()->ReportImpressions();
        if (eError != MAD_INTERNAL_SUCCESS)
        {
            return eError;
        }

        m_SlaveList.GoToNext();
    }

    return MAD_INTERNAL_SUCCESS;
}

/**
 \brief Suspends the slaves.
*/
// 0x834BBC80
void CMassiveAdObjectModelDynamic::Suspend()
{
    m_SlaveList.GoToStart();
    while (m_SlaveList.GetCurr())
    {
        CURRENT_SLAVE()->Suspend();
        m_SlaveList.GoToNext();
    }
}

/**
 \brief Resumes the slaves.
*/
// 0x834BBCF0
void CMassiveAdObjectModelDynamic::Resume()
{
    m_SlaveList.GoToStart();
    while (m_SlaveList.GetCurr())
    {
        CURRENT_SLAVE()->Resume();
        m_SlaveList.GoToNext();
    }
}

/**
 \brief Gives a new subscriber its own slave.
 \param pSubscriber  The subscriber.
 \return             MAD_INTERNAL_SUCCESS, or MAD_INTERNAL_MAOSUB_INVALID_NAME for NULL.
*/
// 0x834BBD60
__MAD_INTERNAL_ERROR CMassiveAdObjectModelDynamic::SubscriberAdd(CMassiveAdObjectSubscriber *pSubscriber)
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    if (!pSubscriber)
    {
        return SetLastError(MAD_INTERNAL_MAOSUB_INVALID_NAME);
    }

    CreateSlaveMAO(pSubscriber);
    return MAD_INTERNAL_SUCCESS;
}

/**
 \brief Called once the zone has created the element: creates a slave for each of the current zone's
        pre-subscribers with this element's name, then becomes ready.
*/
// 0x834BBDE0
void CMassiveAdObjectTextureDynamic::Initialize()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    m_pZoneManager = CMassiveClientCore::Instance()->GetCurrentZone();
    if (m_pZoneManager)
    {
        m_pZoneManager->GetPreSubscriberList()->GoToStart();

        // The binary computes the name's length and never uses it.
        unsigned int uNameLength = strlen(m_pName);
        (void)uNameLength;

        while (m_pZoneManager->GetPreSubscriberList()->GetCurr())
        {
            CMassiveAdObjectSubscriber *pSubscriber =
                (CMassiveAdObjectSubscriber *)m_pZoneManager->GetPreSubscriberList()->GetCurrData();
            if (CompareStrings(m_pName, pSubscriber->GetName()) == 0)
            {
                CreateSlaveMAO(pSubscriber);
            }

            m_pZoneManager->GetPreSubscriberList()->GoToNext();
        }
    }

    SetState(STATE_READY);
}

/**
 \brief Called once the zone has created the element: creates a slave for each of the current zone's
        pre-subscribers with this element's name, then becomes ready.
*/
// 0x834BBEA8
void CMassiveAdObjectAudioDynamic::Initialize()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    m_pZoneManager = CMassiveClientCore::Instance()->GetCurrentZone();
    if (m_pZoneManager)
    {
        m_pZoneManager->GetPreSubscriberList()->GoToStart();

        // The binary computes the name's length and never uses it.
        unsigned int uNameLength = strlen(m_pName);
        (void)uNameLength;

        while (m_pZoneManager->GetPreSubscriberList()->GetCurr())
        {
            CMassiveAdObjectSubscriber *pSubscriber =
                (CMassiveAdObjectSubscriber *)m_pZoneManager->GetPreSubscriberList()->GetCurrData();
            if (CompareStrings(m_pName, pSubscriber->GetName()) == 0)
            {
                CreateSlaveMAO(pSubscriber);
            }

            m_pZoneManager->GetPreSubscriberList()->GoToNext();
        }
    }

    SetState(STATE_READY);
}

/**
 \brief Called once the zone has created the element: creates a slave for each of the current zone's
        pre-subscribers with this element's name, then becomes ready.
*/
// 0x834BBF70
void CMassiveAdObjectVideoDynamic::Initialize()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    m_pZoneManager = CMassiveClientCore::Instance()->GetCurrentZone();
    if (m_pZoneManager)
    {
        m_pZoneManager->GetPreSubscriberList()->GoToStart();

        // The binary computes the name's length and never uses it.
        unsigned int uNameLength = strlen(m_pName);
        (void)uNameLength;

        while (m_pZoneManager->GetPreSubscriberList()->GetCurr())
        {
            CMassiveAdObjectSubscriber *pSubscriber =
                (CMassiveAdObjectSubscriber *)m_pZoneManager->GetPreSubscriberList()->GetCurrData();
            if (CompareStrings(m_pName, pSubscriber->GetName()) == 0)
            {
                CreateSlaveMAO(pSubscriber);
            }

            m_pZoneManager->GetPreSubscriberList()->GoToNext();
        }
    }

    SetState(STATE_READY);
}

/**
 \brief Called once the zone has created the element: creates a slave for each of the current zone's
        pre-subscribers with this element's name, then becomes ready.
*/
// 0x834BC038
void CMassiveAdObjectModelDynamic::Initialize()
{
    CLog::Log(LOG_LEVEL_TRACE, m_szModuleName, "FUNCTION TRACE: %s", __FUNCTION__);
    m_pZoneManager = CMassiveClientCore::Instance()->GetCurrentZone();
    if (m_pZoneManager)
    {
        m_pZoneManager->GetPreSubscriberList()->GoToStart();

        // The binary computes the name's length and never uses it.
        unsigned int uNameLength = strlen(m_pName);
        (void)uNameLength;

        while (m_pZoneManager->GetPreSubscriberList()->GetCurr())
        {
            CMassiveAdObjectSubscriber *pSubscriber =
                (CMassiveAdObjectSubscriber *)m_pZoneManager->GetPreSubscriberList()->GetCurrData();
            if (CompareStrings(m_pName, pSubscriber->GetName()) == 0)
            {
                CreateSlaveMAO(pSubscriber);
            }

            m_pZoneManager->GetPreSubscriberList()->GoToNext();
        }
    }

    SetState(STATE_READY);
}

} // namespace MassiveAdClient3
