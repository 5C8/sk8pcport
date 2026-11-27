// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 ImpressionUpdate request: the impression and interaction reports of a zone.
/// The library (mac3.lib) shipped without debug info: this header was rebuilt from the binary (layout, member names
/// and the file name are reconstructions).

#ifndef REQUESTIMPRESSIONUPDATE_H
#define REQUESTIMPRESSIONUPDATE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "RequestObject.h"

namespace MassiveAdClient3 {

/// Which statistics a report block carries; the same values as RECORD_TYPE (MassiveRecord.h): CMassiveAsset::SendReport
/// passes REPORT_TYPE_VIEW for a record's view statistics and REPORT_TYPE_IMPRESSION for its impression statistics.
/// Names reconstructed.
enum _MASSIVE_ENUM_REPORT_TYPE
{
    REPORT_TYPE_IMPRESSION = 1,
    REPORT_TYPE_VIEW = 2,
};

/// Impression update request (88 bytes; request type REQUEST_TYPE_IMPRESSION_UPDATE, URL /impsrv/4/activity): the
/// zone manager creates it (CreateRequest writes the player and session IDs), the assets append one report block per
/// record (texture, video, audio, model) and one per interaction, and Finish writes the block counts and the signed
/// block header and marks it ready for Submit.
class CRequestImpressionUpdate : public CRequestObject
{
public:
    CRequestImpressionUpdate();

    virtual ~CRequestImpressionUpdate();

    // 0x834B3B00
    virtual char *GetRequestURL()
    {
        return m_szRequestURL;
    }

    __MAD_INTERNAL_ERROR CreateRequest(CRequestBuilder *pBuilder);

    __MAD_INTERNAL_ERROR AddTextureReport(_MASSIVE_ENUM_REPORT_TYPE eType, unsigned int uInvElementID,
                                          unsigned int uCrexID, unsigned int uDuration, unsigned __int64 uTimeFirst,
                                          unsigned __int64 uTimeLast, unsigned short usSize, float fAngle,
                                          unsigned short usTransitions);

    __MAD_INTERNAL_ERROR AddVideoReport(_MASSIVE_ENUM_REPORT_TYPE eType, unsigned int uInvElementID,
                                        unsigned int uCrexID, unsigned int uDuration, unsigned __int64 uTimeFirst,
                                        unsigned __int64 uTimeLast, unsigned short usSize, float fAngle,
                                        unsigned short usTransitions);

    __MAD_INTERNAL_ERROR AddAudioReport(_MASSIVE_ENUM_REPORT_TYPE eType, unsigned int uInvElementID,
                                        unsigned int uCrexID, unsigned int uDuration, unsigned __int64 uTimeFirst,
                                        unsigned __int64 uTimeLast, float fFalloff, unsigned short usTransitions);

    __MAD_INTERNAL_ERROR AddModelReport(_MASSIVE_ENUM_REPORT_TYPE eType, unsigned int uInvElementID,
                                        unsigned int uCrexID, unsigned int uDuration, unsigned __int64 uTimeFirst,
                                        unsigned __int64 uTimeLast, unsigned short usSize,
                                        unsigned short usTransitions);

    __MAD_INTERNAL_ERROR AddInteractionReport(__MASSIVE_INTERACTION eInteraction, unsigned int uInvElementID,
                                              unsigned int uCrexID, unsigned __int64 uTimeFirst,
                                              unsigned short usCount);

    __MAD_INTERNAL_ERROR Finish();

private:
    virtual int Parse();

    unsigned short m_usReportCount;         // 0x50: impression report blocks written
    unsigned short m_usInteractionCount;    // 0x52: interaction report blocks written

    static char *m_szRequestURL;
};

} // namespace MassiveAdClient3

#endif // REQUESTIMPRESSIONUPDATE_H
