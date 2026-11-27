// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 asset: one creative (ad media file) of a zone, its download and the records it reports.
/// The library (mac3.lib) shipped without debug info: this header was rebuilt from the binary (layout, member names
/// and the file name are reconstructions).

#ifndef MASSIVEASSET_H
#define MASSIVEASSET_H

#if defined _MSC_VER
    #pragma once
#endif

#include "RequestBuilder.h"

namespace MassiveAdClient3 {

class CMassiveOrder;
class CMassiveRecord;
class CMassiveRecordImpression;

/// One asset of the zone (120 bytes), as the EnterZone response lists it: IDs, media type and size, URL and MD5 hash
/// of the media file, rotation time, expiration and the default impression thresholds of the ad objects showing it.
/// As a request builder it downloads its media (RequestDownloadBinary) and receives the response; it keeps one
/// CMassiveRecord per inventory element and counts the ad objects that reference it.
class CMassiveAsset : public CRequestBuilder
{
    // CMassiveAdObject::Resume walks m_RecordList (access reconstructed).
    friend class CMassiveAdObject;

public:
    CMassiveAsset(unsigned int uID, unsigned int uCrexID, unsigned int uAssetType, unsigned int uSize,
                  unsigned int uTimeRotateDuration, unsigned __int64 uExpiration, unsigned int uReserved,
                  unsigned short usReserved, unsigned short usThresholdSize, float fThresholdAngle,
                  float fThresholdFalloff, char *szURL, signed char *pMD5Hash);

    virtual ~CMassiveAsset();

    void ClearMediaBuffer(int bForce);

    __MAD_INTERNAL_ERROR RequestDownloadBinary();

    int Suspend();

    int Resume();

    CMassiveRecord *RecordCreate(unsigned int uInvElementID);

    CMassiveRecord *RecordFind(unsigned int uInvElementID);

    void SendReport(unsigned int uInvElementID, int bView, CMassiveRecordImpression *pRecord);

    __MAD_INTERNAL_ERROR ReportImpressions();

    // 0x834A8880
    CMassiveOrder *GetOrder()
    {
        return m_pOrder;
    }

    // 0x834B5C60
    void SetOrder(CMassiveOrder *pOrder)
    {
        m_pOrder = pOrder;
    }

    // 0x834A8888
    unsigned int GetID()
    {
        return m_uID;
    }

    // 0x834A8890
    unsigned int GetCrexID()
    {
        return m_uCrexID;
    }

    // 0x834A9D40
    unsigned int GetAssetType()
    {
        return m_uAssetType;
    }

    // 0x834A9D50
    unsigned int GetSize()
    {
        return m_uSize;
    }

    // 0x834A9D48
    unsigned int GetTimeRotateDuration()
    {
        return m_uTimeRotateDuration;
    }

    // 0x834A9D68
    unsigned short GetThresholdSize()
    {
        return m_usThresholdSize;
    }

    // 0x834A9D58
    float GetThresholdAngle()
    {
        return m_fThresholdAngle;
    }

    // 0x834A9D60
    float GetThresholdFalloff()
    {
        return m_fThresholdFalloff;
    }

    // 0x834A9D70
    char *GetURL()
    {
        return m_szURL;
    }

    // 0x834A4918
    signed char *GetMD5Hash()
    {
        return m_pMD5Hash;
    }

    // 0x834A9D78
    char *GetDataBuffer()
    {
        return m_pDataBuffer;
    }

    /**
     \brief Drops one reference of an ad object to the asset.
     \return The references left (0 stays 0).
    */
    // 0x834A9D80
    unsigned int ReferenceRemove()
    {
        m_uReferenceCount = (m_uReferenceCount < 1) ? 0 : --m_uReferenceCount;
        return m_uReferenceCount;
    }

private:
    virtual void HandleResponse(CRequestObject *pRequest);

    virtual void HandleError(CRequestObject *pRequest, _MASSIVE_ENUM_REQUEST_ERROR_TYPE eError);

    CMassiveList m_RecordList;              // 0x28: CMassiveRecord, owned
    CMassiveOrder *m_pOrder;                // 0x38
    unsigned int m_uID;                     // 0x3C
    unsigned int m_uCrexID;                 // 0x40
    unsigned int m_uAssetType;              // 0x44: __MAD_MEDIATYPE
    unsigned int m_uSize;                   // 0x48: media size in bytes
    unsigned int m_uTimeRotateDuration;     // 0x4C: impression time before the ad object may rotate to another asset
    unsigned __int64 m_uExpiration;         // 0x50
    unsigned int m_uReserved;               // 0x58: the only caller (CRequestEnterZone::ReadAssetBlock) passes 0
    unsigned short m_usReserved;            // 0x5C: likewise always 0
    unsigned short m_usThresholdSize;       // 0x5E
    float m_fThresholdAngle;                // 0x60
    float m_fThresholdFalloff;              // 0x64: "distance threshold" in the EnterZone log
    unsigned int m_uReferenceCount;         // 0x68
    char *m_szURL;                          // 0x6C
    signed char *m_pMD5Hash;                // 0x70: 32 bytes
    char *m_pDataBuffer;                    // 0x74: downloaded media
};

} // namespace MassiveAdClient3

#endif // MASSIVEASSET_H
