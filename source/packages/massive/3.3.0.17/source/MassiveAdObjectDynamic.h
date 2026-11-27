// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 dynamic ad objects: inventory elements of rotation type MAO_ROTATION_TYPE_DYNAMIC, which give
/// each subscriber its own slave ad object and rotate the slaves through the element's assets.
/// The library (mac3.lib) shipped without debug info: this header was rebuilt from the binary (layout, member names
/// and the file name are reconstructions).

#ifndef MASSIVEADOBJECTDYNAMIC_H
#define MASSIVEADOBJECTDYNAMIC_H

#if defined _MSC_VER
    #pragma once
#endif

#include "MassiveAdObject.h"

namespace MassiveAdClient3 {

// The four classes are the same code for each media kind. Their constructors pass the base class its own,
// not yet initialized threshold members instead of the threshold parameters (as the binary does; only the video
// falloff is passed on): the master's thresholds are undefined, and the slaves it creates copy them.

/// Dynamic texture ad (128 bytes): a master that shows nothing itself; every subscriber gets a slave
/// CMassiveAdObjectTexture, and each new slave starts at the next of the master's assets.
class CMassiveAdObjectTextureDynamic : public CMassiveAdObjectTexture
{
public:
    // 0x834B5978
    CMassiveAdObjectTextureDynamic(const char *szName, unsigned int uInvElementID, unsigned short usThresholdSize,
                                   float fThresholdAngle, __MAO_ROTATION_TYPE eRotationType,
                                   CMassiveZoneManager *pZoneManager)
        : CMassiveAdObjectTexture(szName, uInvElementID, m_usThresholdSize, m_fThresholdAngle, eRotationType,
                                  pZoneManager),
          m_uCurrentAssetID(0),
          m_usRotationIndex(0)
    {
    }

    virtual ~CMassiveAdObjectTextureDynamic();

    CMassiveAdObject *CreateSlaveMAO(CMassiveAdObjectSubscriber *pSubscriber);

    virtual unsigned int GetNextAssetID();

    virtual int SetAssetExpired(unsigned int uAssetID);

    virtual __MAD_INTERNAL_ERROR Tick();

    virtual __MAD_INTERNAL_ERROR ReportImpressions();

    virtual void Suspend();

    virtual void Resume();

    virtual __MAD_INTERNAL_ERROR SubscriberAdd(CMassiveAdObjectSubscriber *pSubscriber);

    virtual void Initialize();

private:
    unsigned int m_uCurrentAssetID;     // 0x68: asset the last slave started with
    unsigned short m_usRotationIndex;   // 0x6C: position of m_uCurrentAssetID in the rotation
    CMassiveList m_SlaveList;           // 0x70: CMassiveAdObjectTexture, owned
};

/// Dynamic audio ad (124 bytes): as CMassiveAdObjectTextureDynamic, with CMassiveAdObjectAudio slaves.
class CMassiveAdObjectAudioDynamic : public CMassiveAdObjectAudio
{
public:
    // 0x834B5A28
    CMassiveAdObjectAudioDynamic(const char *szName, unsigned int uInvElementID, float fThresholdFalloff,
                                 __MAO_ROTATION_TYPE eRotationType, CMassiveZoneManager *pZoneManager)
        : CMassiveAdObjectAudio(szName, uInvElementID, m_fThresholdFalloff, eRotationType, pZoneManager),
          m_uCurrentAssetID(0),
          m_usRotationIndex(0)
    {
    }

    virtual ~CMassiveAdObjectAudioDynamic();

    CMassiveAdObject *CreateSlaveMAO(CMassiveAdObjectSubscriber *pSubscriber);

    virtual unsigned int GetNextAssetID();

    virtual int SetAssetExpired(unsigned int uAssetID);

    virtual __MAD_INTERNAL_ERROR Tick();

    virtual __MAD_INTERNAL_ERROR ReportImpressions();

    virtual void Suspend();

    virtual void Resume();

    virtual __MAD_INTERNAL_ERROR SubscriberAdd(CMassiveAdObjectSubscriber *pSubscriber);

    virtual void Initialize();

private:
    unsigned int m_uCurrentAssetID;     // 0x64
    unsigned short m_usRotationIndex;   // 0x68
    CMassiveList m_SlaveList;           // 0x6C: CMassiveAdObjectAudio, owned
};

/// Dynamic video ad (132 bytes): as CMassiveAdObjectTextureDynamic, with CMassiveAdObjectVideo slaves.
class CMassiveAdObjectVideoDynamic : public CMassiveAdObjectVideo
{
public:
    // 0x834B5AE8
    CMassiveAdObjectVideoDynamic(const char *szName, unsigned int uInvElementID, unsigned short usThresholdSize,
                                 float fThresholdAngle, float fThresholdFalloff, __MAO_ROTATION_TYPE eRotationType,
                                 CMassiveZoneManager *pZoneManager)
        : CMassiveAdObjectVideo(szName, uInvElementID, m_usThresholdSize, m_fThresholdAngle, fThresholdFalloff,
                                eRotationType, pZoneManager),
          m_uCurrentAssetID(0),
          m_usRotationIndex(0)
    {
    }

    virtual ~CMassiveAdObjectVideoDynamic();

    CMassiveAdObject *CreateSlaveMAO(CMassiveAdObjectSubscriber *pSubscriber);

    virtual unsigned int GetNextAssetID();

    virtual int SetAssetExpired(unsigned int uAssetID);

    virtual __MAD_INTERNAL_ERROR Tick();

    virtual __MAD_INTERNAL_ERROR ReportImpressions();

    virtual void Suspend();

    virtual void Resume();

    virtual __MAD_INTERNAL_ERROR SubscriberAdd(CMassiveAdObjectSubscriber *pSubscriber);

    virtual void Initialize();

private:
    unsigned int m_uCurrentAssetID;     // 0x6C
    unsigned short m_usRotationIndex;   // 0x70
    CMassiveList m_SlaveList;           // 0x74: CMassiveAdObjectVideo, owned
};

/// Dynamic 3D model ad (124 bytes): as CMassiveAdObjectTextureDynamic, with CMassiveAdObjectModel slaves.
class CMassiveAdObjectModelDynamic : public CMassiveAdObjectModel
{
public:
    // 0x834B5B98
    CMassiveAdObjectModelDynamic(const char *szName, unsigned int uInvElementID, unsigned short usThresholdSize,
                                 __MAO_ROTATION_TYPE eRotationType, CMassiveZoneManager *pZoneManager)
        : CMassiveAdObjectModel(szName, uInvElementID, (unsigned short)m_uThresholdSize, eRotationType,
                                pZoneManager),
          m_uCurrentAssetID(0),
          m_usRotationIndex(0)
    {
    }

    virtual ~CMassiveAdObjectModelDynamic();

    CMassiveAdObject *CreateSlaveMAO(CMassiveAdObjectSubscriber *pSubscriber);

    virtual unsigned int GetNextAssetID();

    virtual int SetAssetExpired(unsigned int uAssetID);

    virtual __MAD_INTERNAL_ERROR Tick();

    virtual __MAD_INTERNAL_ERROR ReportImpressions();

    virtual void Suspend();

    virtual void Resume();

    virtual __MAD_INTERNAL_ERROR SubscriberAdd(CMassiveAdObjectSubscriber *pSubscriber);

    virtual void Initialize();

private:
    unsigned int m_uCurrentAssetID;     // 0x64
    unsigned short m_usRotationIndex;   // 0x68
    CMassiveList m_SlaveList;           // 0x6C: CMassiveAdObjectModel, owned
};

} // namespace MassiveAdClient3

#endif // MASSIVEADOBJECTDYNAMIC_H
