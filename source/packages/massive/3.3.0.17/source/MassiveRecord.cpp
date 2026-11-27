// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 record of one inventory element for one asset: creation, reset after a report and cleanup.
/// The library (mac3.lib) shipped without debug info: this file was rebuilt from the binary (layout, names of
/// statics and locals are reconstructions).

#include "MassiveRecord.h"
#include "MassivePlatform.h"

namespace MassiveAdClient3 {

/**
 \brief Deletes the interaction records and empties the list.
*/
// 0x834BA360
void CMassiveRecord::RemoveInteractionRecords()
{
    m_InteractionList.GoToStart();
    while (m_InteractionList.GetCurr())
    {
        CMassiveRecordInteraction *pInteraction = (CMassiveRecordInteraction *)m_InteractionList.GetCurrData();
        if (pInteraction)
        {
            delete pInteraction;
        }

        m_InteractionList.GoToNext();
    }

    m_InteractionList.RemoveAll();
}

/**
 \brief Creates an empty record.
 \param pAsset         The asset the record reports on.
 \param uCrexID        The asset's creative ID.
 \param uInvElementID  The inventory element (ad object) that collects the record.
*/
// 0x834BA4C8
CMassiveRecord::CMassiveRecord(CMassiveAsset *pAsset, unsigned int uCrexID, unsigned int uInvElementID)
    : CMassiveBaseObject("CMassiveRecord"),
      m_uCrexID(uCrexID),
      m_uInvElementID(uInvElementID),
      m_pAsset(pAsset),
      m_ViewRecord(RECORD_TYPE_VIEW),
      m_ImpressionRecord(RECORD_TYPE_IMPRESSION),
      m_pCurrentImpression(0)
{
}

/**
 \brief Destroys the record and its interaction records.
*/
// 0x834BA548
CMassiveRecord::~CMassiveRecord()
{
    RemoveInteractionRecords();
}

/**
 \brief Clears the statistics and interactions after they were reported.
*/
// 0x834BA5A0
void CMassiveRecord::Reset()
{
    m_ViewRecord.Reset(m_ViewRecord.m_eType);
    m_ImpressionRecord.Reset(m_ImpressionRecord.m_eType);
    RemoveInteractionRecords();
}

} // namespace MassiveAdClient3
