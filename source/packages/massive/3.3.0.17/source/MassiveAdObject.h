// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 ad object (MAO): one inventory element (ad placement) of a zone with its assets, subscribers,
/// media download state machine and impression tracking; texture, audio, video and 3D model kinds.
/// The library (mac3.lib) shipped without debug info: this header was rebuilt from the binary (layout, member and
/// enumerator names and the file name are reconstructions).

#ifndef MASSIVEADOBJECT_H
#define MASSIVEADOBJECT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "MassiveBaseObject.h"
#include "MassiveList.h"

namespace MassiveAdClient3 {

class CMassiveZoneManager;
class CMassiveAsset;
class CMassiveRecord;

/// How an inventory element rotates through its assets, as the EnterZone response gives it (the values are bits;
/// names reconstructed from what the library does with each).
enum __MAO_ROTATION_TYPE
{
    MAO_ROTATION_TYPE_STATIC = 0x01,            // never rotates; a failed download is an error, not a rotation
    MAO_ROTATION_TYPE_SWAP_OFFSCREEN = 0x04,    // a downloaded asset replaces the shown one only while no subscriber
                                                // has the element in view
    MAO_ROTATION_TYPE_DYNAMIC = 0x10,           // one slave ad object per subscriber (MassiveAdObjectDynamic.h);
                                                // may rotate on the frequency cap with a single asset
    MAO_ROTATION_TYPE_SWAP_OFFSCREEN_2 = 0x20,  // treated like MAO_ROTATION_TYPE_SWAP_OFFSCREEN
};

/// One inventory element of the zone (96 bytes): its name and ID, the subscribers (game-side
/// CMassiveAdObjectSubscriber handles) that show it, the IDs of the assets it may show, the current and the
/// downloading asset, and the record its impressions are counted in. Tick runs the media state machine (request,
/// download, hand the media to the subscribers, rotate) and collects the subscribers' impressions through the virtual
/// GetBestImpression of each media kind.
class CMassiveAdObject : public CMassiveBaseObject
{
    // CMassiveAdObjectSubscriber::VerifyData reads m_pCurrentAsset and m_pZoneManager (access reconstructed).
    friend class CMassiveAdObjectSubscriber;

public:
    CMassiveAdObject(const char *szName, unsigned int uInvElementID, __MAO_ROTATION_TYPE eRotationType,
                     CMassiveZoneManager *pZoneManager);

    virtual ~CMassiveAdObject();

    virtual void Initialize();

    virtual int SetAssetExpired(unsigned int uAssetID);

    virtual __MAD_INTERNAL_ERROR Tick();

    virtual __MAD_INTERNAL_ERROR ReportImpressions();

    virtual void Suspend();

    virtual void Resume();

    virtual __MAD_INTERNAL_ERROR SubscriberAdd(CMassiveAdObjectSubscriber *pSubscriber);

    void BaseFindPreSubscribers(CMassiveAdObject *pMAO);

    void ClearMediaBuffer();

    unsigned int GetAssetType();

    int AssetIDRemove(unsigned int uAssetID);

    int AssetIDAdd(unsigned int uAssetID);

    unsigned int GetCrexID();

    const char *GetCrexFileName();

    int IsStateValidForFreqCapTest();

    int CheckRotation();

    CMassiveAdObjectSubscriber *SubscriberFind(CMassiveAdObjectSubscriber *pSubscriber);

    __MAD_INTERNAL_ERROR SubscriberRemove(CMassiveAdObjectSubscriber *pSubscriber);

    int InteractionAdd(__MASSIVE_INTERACTION eInteraction);

    __MAD_INTERNAL_ERROR SaveImpressionRecord(_MAD_Impression *pImpression);

    __MAD_INTERNAL_ERROR UpdateImpressions(int bForceOffscreen);

    // 0x834A8858
    const char *GetName()
    {
        return m_pName;
    }

    // 0x834A48F0
    unsigned int GetInvElementID()
    {
        return m_uInvElementID;
    }

    /**
     \brief Tells whether the element has no subscriber (the name says the opposite; the zone manager's MAOClean
            uses it that way).
     \return Nonzero if no subscriber is attached.
    */
    // 0x834A8860
    int IsReferenced()
    {
        return m_SubscriberList.IsEmpty();
    }

    // 0x834A8878
    unsigned int GetAssetCount()
    {
        return m_AssetIDList.GetSize();
    }

    // 0x834A9D00
    void SetViewState(__MAD_VIEW_STATE eViewState)
    {
        m_eViewState = eViewState;
    }

    // 0x834B57B8
    void SetZoneManager(CMassiveZoneManager *pZoneManager)
    {
        m_pZoneManager = pZoneManager;
    }

    // 0x834B57C0
    void SetActiveAssetCount(unsigned short usActiveAssetCount)
    {
        m_usActiveAssetCount = usActiveAssetCount;
    }

    // 0x834BA670
    void SetMaster(CMassiveAdObject *pMaster)
    {
        m_pMaster = pMaster;
    }

protected:
    virtual unsigned int GetNextAssetID();

    // 0x834A9F50
    virtual int GetBestImpression(CMassiveListNode *pNode, _MAD_Impression *pBestImpression)
    {
        return 0;
    }

    __MAD_INTERNAL_ERROR StateInit();
    __MAD_INTERNAL_ERROR StateDownload();
    __MAD_INTERNAL_ERROR StateClearBuffer();
    int SetCurrentRecord(int bDefaultAsset);
    __MAD_INTERNAL_ERROR StateReady();
    __MAD_INTERNAL_ERROR StateRotate();
    void StateError();
    __MAD_INTERNAL_ERROR ChangeViewState(__MAD_VIEW_STATE eViewState);
    float GetScreenRatio(unsigned short usScreenWidth, unsigned short usScreenHeight);
    int MediaDownload(unsigned int uAssetID);
    int MediaDownloadComplete(const char *pData, unsigned int uDataLength, unsigned int uMediaType,
                              unsigned int uAssetID);
    unsigned int CalculatePixel(unsigned int uPixelCount);
    __MAD_INTERNAL_ERROR StateRequestMedia();
    __MAD_INTERNAL_ERROR StateDownloadComplete();

    char *m_pName;                          // 0x14
    CMassiveZoneManager *m_pZoneManager;    // 0x18
    CMassiveList m_SubscriberList;          // 0x1C: CMassiveAdObjectSubscriber, not owned
    CMassiveAsset *m_pCurrentAsset;         // 0x2C: asset whose media the subscribers show
    CMassiveAsset *m_pDownloadAsset;        // 0x30: asset being downloaded
    CMassiveAdObject *m_pMaster;            // 0x34: the dynamic ad object a slave belongs to
    __MAO_ROTATION_TYPE m_eRotationType;    // 0x38
    __MAD_VIEW_STATE m_eViewState;          // 0x3C
    CMassiveRecord *m_pCurrentRecord;       // 0x40: the current asset's record for this element
    bool m_bSuspended;                      // 0x44
    bool m_bMediaDownloaded;                // 0x45: impressions count only for subscribers that have the media
    unsigned int m_uInvElementID;           // 0x48
    unsigned short m_usActiveAssetCount;    // 0x4C: how many of the listed assets take part in the rotation
    CMassiveList m_AssetIDList;             // 0x50: unsigned int asset IDs (InternalMalloc blocks, owned)

    static float m_fScreenRatio;            // 1280 / screen diagonal, cached for m_sScreenWidth
    static unsigned short m_sScreenWidth;
};

/// Texture ad (104 bytes): impression thresholds for size and angle, used while no asset gives its own.
class CMassiveAdObjectTexture : public CMassiveAdObject
{
public:
    /**
     \brief Creates a texture ad object.
     \param szName           Inventory element name.
     \param uInvElementID    Inventory element ID.
     \param usThresholdSize  Minimum impression size.
     \param fThresholdAngle  Minimum impression angle (dot product).
     \param eRotationType    Rotation type.
     \param pZoneManager     Owning zone (NULL: the current zone).
    */
    // 0x834B57C8
    CMassiveAdObjectTexture(const char *szName, unsigned int uInvElementID, unsigned short usThresholdSize,
                            float fThresholdAngle, __MAO_ROTATION_TYPE eRotationType,
                            CMassiveZoneManager *pZoneManager)
        : CMassiveAdObject(szName, uInvElementID, eRotationType, pZoneManager)
    {
        m_fThresholdAngle = fThresholdAngle;
        m_usThresholdSize = usThresholdSize;
    }

    // The destructor is compiler-generated (0x834B5830: a plain jump to the base destructor, no vtable store).

    virtual int GetBestImpression(CMassiveListNode *pNode, _MAD_Impression *pBestImpression);

protected:
    unsigned short m_usThresholdSize;   // 0x60
    float m_fThresholdAngle;            // 0x64
};

/// Audio ad (100 bytes): impression threshold for the falloff (distance), used while no asset gives its own.
class CMassiveAdObjectAudio : public CMassiveAdObject
{
public:
    /**
     \brief Creates an audio ad object.
     \param szName              Inventory element name.
     \param uInvElementID       Inventory element ID.
     \param fThresholdFalloff   Maximum impression falloff.
     \param eRotationType       Rotation type.
     \param pZoneManager        Owning zone (NULL: the current zone).
    */
    // 0x834B5838
    CMassiveAdObjectAudio(const char *szName, unsigned int uInvElementID, float fThresholdFalloff,
                          __MAO_ROTATION_TYPE eRotationType, CMassiveZoneManager *pZoneManager)
        : CMassiveAdObject(szName, uInvElementID, eRotationType, pZoneManager)
    {
        m_fThresholdFalloff = fThresholdFalloff;
    }

    // The destructor is compiler-generated (0x834B5890: a plain jump to the base destructor, no vtable store).

    virtual int GetBestImpression(CMassiveListNode *pNode, _MAD_Impression *pBestImpression);

protected:
    float m_fThresholdFalloff;  // 0x60
};

/// Video ad (108 bytes): impression thresholds for falloff, size and angle, used while no asset gives its own.
class CMassiveAdObjectVideo : public CMassiveAdObject
{
public:
    /**
     \brief Creates a video ad object.
     \param szName              Inventory element name.
     \param uInvElementID       Inventory element ID.
     \param usThresholdSize     Minimum impression size.
     \param fThresholdAngle     Minimum impression angle (dot product).
     \param fThresholdFalloff   Impression falloff threshold (stored; the video impression test does not use it).
     \param eRotationType       Rotation type.
     \param pZoneManager        Owning zone (NULL: the current zone).
    */
    // 0x834B5898
    CMassiveAdObjectVideo(const char *szName, unsigned int uInvElementID, unsigned short usThresholdSize,
                          float fThresholdAngle, float fThresholdFalloff, __MAO_ROTATION_TYPE eRotationType,
                          CMassiveZoneManager *pZoneManager)
        : CMassiveAdObject(szName, uInvElementID, eRotationType, pZoneManager)
    {
        m_fThresholdFalloff = fThresholdFalloff;
        m_fThresholdAngle = fThresholdAngle;
        m_usThresholdSize = usThresholdSize;
    }

    // The destructor is compiler-generated (0x834B5910: a plain jump to the base destructor, no vtable store).

    virtual int GetBestImpression(CMassiveListNode *pNode, _MAD_Impression *pBestImpression);

protected:
    float m_fThresholdFalloff;          // 0x60
    unsigned short m_usThresholdSize;   // 0x64
    float m_fThresholdAngle;            // 0x68
};

/// 3D model ad (100 bytes): impression threshold for the size, used while no asset gives its own.
class CMassiveAdObjectModel : public CMassiveAdObject
{
public:
    /**
     \brief Creates a 3D model ad object.
     \param szName           Inventory element name.
     \param uInvElementID    Inventory element ID.
     \param usThresholdSize  Minimum impression size.
     \param eRotationType    Rotation type.
     \param pZoneManager     Owning zone (NULL: the current zone).
    */
    // 0x834B5918
    CMassiveAdObjectModel(const char *szName, unsigned int uInvElementID, unsigned short usThresholdSize,
                          __MAO_ROTATION_TYPE eRotationType, CMassiveZoneManager *pZoneManager)
        : CMassiveAdObject(szName, uInvElementID, eRotationType, pZoneManager)
    {
        m_uThresholdSize = usThresholdSize;
    }

    // The destructor is compiler-generated (0x834B5970: a plain jump to the base destructor, no vtable store).

    virtual int GetBestImpression(CMassiveListNode *pNode, _MAD_Impression *pBestImpression);

protected:
    unsigned int m_uThresholdSize;  // 0x60
};

} // namespace MassiveAdClient3

#endif // MASSIVEADOBJECT_H
