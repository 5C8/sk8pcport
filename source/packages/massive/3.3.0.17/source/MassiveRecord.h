// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 records: the view and impression statistics and the interactions one inventory element collects
/// for one asset, sent to the server by the impression updates.
/// The library (mac3.lib) shipped without debug info: this header was rebuilt from the binary (layout, member and
/// enumerator names and the file name are reconstructions).

#ifndef MASSIVERECORD_H
#define MASSIVERECORD_H

#if defined _MSC_VER
    #pragma once
#endif

#include "MassiveBaseObject.h"
#include "MassiveList.h"

namespace MassiveAdClient3 {

class CMassiveAsset;

/// Which statistics a CMassiveRecordImpression collects: the time the element was an impression (seen big and
/// straight enough) or only in view. The log prints them as "IMPR" and "VIEW".
enum RECORD_TYPE
{
    RECORD_TYPE_IMPRESSION = 1,
    RECORD_TYPE_VIEW = 2,
};

/// Count of one interaction type with an inventory element (40 bytes), kept in CMassiveRecord::m_InteractionList.
class CMassiveRecordInteraction : public CMassiveBaseObject
{
public:
    /**
     \brief Records the first interaction of a type.
     \param eInteraction  The interaction.
     \param uTime         Client time of the interaction.
    */
    // 0x834A9C98
    CMassiveRecordInteraction(__MASSIVE_INTERACTION eInteraction, unsigned __int64 uTime)
        : CMassiveBaseObject("CMassiveRecordInteraction")
    {
        m_eInteraction = eInteraction;
        m_uTime = uTime;
        m_usCount = 1;
    }

    // The destructor is compiler-generated (0x834A9CF8: a plain jump to the base destructor, no vtable store).

    // 0x834A9CE8
    void Increment()
    {
        ++m_usCount;
    }

    __MASSIVE_INTERACTION m_eInteraction;   // 0x14
    unsigned __int64 m_uTime;               // 0x18
    unsigned short m_usCount;               // 0x20
};

/// Statistics of one record type (96 bytes): sums and sample counts of the impression size, angle and falloff the
/// subscribers report, the time spent in the state (since the last report, in total and in the session), the client
/// times of the first and last sample and of the last tick, and how often the state was entered.
class CMassiveRecordImpression : public CMassiveBaseObject
{
public:
    /**
     \brief Creates empty statistics.
     \param eType  Which state the record collects.
    */
    // 0x834BA3E0
    CMassiveRecordImpression(RECORD_TYPE eType)
        : CMassiveBaseObject("CMassiveRecordImpression")
    {
        m_eType = eType;
        m_uSizeSum = 0;
        m_usSizeSamples = 0;
        m_fAngleSum = 0.0f;
        m_usAngleSamples = 0;
        m_fFalloffSum = 0.0f;
        m_usFalloffSamples = 0;
        m_uDurationCurrent = 0;
        m_uDurationTotal = 0;
        m_uDurationSession = 0;
        m_uTimeFirst = 0;
        m_uTimeLast = 0;
        m_uTimeTickLast = 0;
        m_usTransitions = 0;
    }

    // The destructor is compiler-generated (0x834BA358: a plain jump to the base destructor, no vtable store).

    /**
     \brief Clears the statistics after a report; the session duration is kept.
     \param eType  Which state the record collects.
    */
    // 0x834BA310
    void Reset(RECORD_TYPE eType)
    {
        m_eType = eType;
        m_uSizeSum = 0;
        m_usSizeSamples = 0;
        m_fAngleSum = 0.0f;
        m_usAngleSamples = 0;
        m_fFalloffSum = 0.0f;
        m_usFalloffSamples = 0;
        m_uDurationCurrent = 0;
        m_uDurationTotal = 0;
        m_uTimeFirst = 0;
        m_uTimeLast = 0;
        m_uTimeTickLast = 0;
        m_usTransitions = 0;
    }

    RECORD_TYPE m_eType;                // 0x14
    unsigned int m_uSizeSum;            // 0x18
    unsigned short m_usSizeSamples;     // 0x1C
    float m_fAngleSum;                  // 0x20
    unsigned short m_usAngleSamples;    // 0x24
    float m_fFalloffSum;                // 0x28
    unsigned short m_usFalloffSamples;  // 0x2C
    unsigned int m_uDurationCurrent;    // 0x30
    unsigned int m_uDurationTotal;      // 0x34
    unsigned int m_uDurationSession;    // 0x38
    unsigned __int64 m_uTimeFirst;      // 0x40
    unsigned __int64 m_uTimeLast;       // 0x48
    unsigned __int64 m_uTimeTickLast;   // 0x50: tick time of the last sample (0: the next sample adds no time)
    unsigned short m_usTransitions;     // 0x58: times the ad object changed into this state
};

/// What one inventory element collected for one asset (248 bytes): view and impression statistics, the one the
/// element's current view state adds to, and its interactions. CMassiveAsset keeps one per inventory element.
class CMassiveRecord : public CMassiveBaseObject
{
public:
    CMassiveRecord(CMassiveAsset *pAsset, unsigned int uCrexID, unsigned int uInvElementID);

    virtual ~CMassiveRecord();

    void Reset();

    void RemoveInteractionRecords();

    unsigned int m_uCrexID;                         // 0x14
    unsigned int m_uInvElementID;                   // 0x18
    CMassiveAsset *m_pAsset;                        // 0x1C
    CMassiveRecordImpression m_ViewRecord;          // 0x20
    CMassiveRecordImpression m_ImpressionRecord;    // 0x80
    CMassiveRecordImpression *m_pCurrentImpression; // 0xE0: m_ViewRecord, m_ImpressionRecord or NULL (off screen)
    CMassiveList m_InteractionList;                 // 0xE4: CMassiveRecordInteraction, owned
};

} // namespace MassiveAdClient3

#endif // MASSIVERECORD_H
