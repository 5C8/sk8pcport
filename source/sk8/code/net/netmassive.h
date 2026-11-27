// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Net::Massive: in-game advertising through MassiveAdClient3 (ad subscribers on the arena
/// textures named by the level's Massive data, impressions, downloaded ad textures).

#ifndef NET_NETMASSIVE_H
#define NET_NETMASSIVE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "massiveadobjectsubscriber.h"
#include "massiveclientcore.h"
#include "EASTL/vector_multimap.h"
#include "assman/assetid.h"
#include "pegasus/massivedata.h"
#include "eventsys/runtime/hermes.h"
#include "interfaces/irenderobject.h"

#include <xboxmath.h>

class cArena;
class cMsgAssetPresDRegCollection;
class cMsgAssetPresRegCollection;
namespace renderengine {

class Texture;

} // namespace renderengine

struct tGameTextureAsset;

namespace Sk8 {
namespace Net {

class MassiveAdSubscriber;

/// Predicate: a subscriber whose Massive id is the given asset id.
struct FindByAssetId
{
private:
    assman::cAssetID mId;

public:
    FindByAssetId(assman::cAssetID id);

    bool operator()(const MassiveAdSubscriber *object) const;
};

/// Predicate: a subscriber whose material id is the given asset id.
struct FindByMaterialId
{
private:
    assman::cAssetID mId;

public:
    FindByMaterialId(assman::cAssetID id);

    bool operator()(const MassiveAdSubscriber *object) const;
};

/// The ad system: registers the Massive data of loaded arenas, creates a subscriber per ad entity,
/// loads and updates them, and draws their debug view.
class Massive : private Sk8::Render::IRenderObject
{
    typedef eastl::vector<MassiveAdSubscriber *,eastl::allocator> SubscriberObjects;
    typedef eastl::vector_multimap<assman::cAssetID,pegasus::tMassiveData::tEntity const *,eastl::less<assman::cAssetID>,eastl::allocator,eastl::vector<eastl::pair<assman::cAssetID,pegasus::tMassiveData::tEntity const *>,eastl::allocator> > MassiveDataAssets;
    Hermes::SmartHandle mRegCollectionHandle;
    Hermes::SmartHandle mDRegCollectionHandle;
    eastl::vector<MassiveAdSubscriber *,eastl::allocator> mObjects;
    eastl::vector<MassiveAdSubscriber *,eastl::allocator> mLoading;
    eastl::vector_multimap<assman::cAssetID,pegasus::tMassiveData::tEntity const *,eastl::less<assman::cAssetID>,eastl::allocator,eastl::vector<eastl::pair<assman::cAssetID,pegasus::tMassiveData::tEntity const *>,eastl::allocator> > mAssets;
    float mUpdateTime;
    bool mInitialized;
    bool mDisabled;
    volatile bool mEnabled;

public:
    Massive();

    virtual ~Massive();

    void Update(float dT);

    void Enable(bool enable)
    {
        mEnabled = enable;
    }

private:
    void DoUpdate();

    void Init();

    void Shutdown();

    void ReceiveRegCollectionMsg(const cMsgAssetPresRegCollection &msg);

    void ReceiveDRegCollectionMsg(const cMsgAssetPresDRegCollection &msg);

    void RegArena(cArena *arena);

    void DRegArena(cArena *arena);

    void RegMassiveData(assman::cAssetID assetId);

    void DRegMassiveData(assman::cAssetID assetId);

    virtual void Draw();

    void UpdateLoading();

    void UpdateSubscribers();
};

/// One ad surface: a Massive ad object on a game texture; computes its impression (screen size,
/// angle, visibility) from the static view-projection and replaces the texture with the downloaded ad.
class MassiveAdSubscriber : public MassiveAdClient3::CMassiveAdObjectSubscriber
{
public:
    static _XMMATRIX sViewProjMatrix;
    static __vector4 sEyePosition;
    static __vector4 sHeading;
private:
    assman::cAssetID mMassiveId;
    const pegasus::tMassiveData::tEntity *mEntity;
    short mScreenWidth;
    short mScreenHeight;
    float mHalfWidth;
    float mHalfHeight;
    __vector4 mScreenScale;
    __vector4 mScreenOffset;
    __vector4 mScreenMax;
    __vector4 mScreenMin;
    __vector4 mScreenBounds;
    rw::math::vpu::Vector4 mScreenCoord[4];
    float mAngle;
    int mLinearSize;
    bool mInView;
    bool mHadUpdate;
    bool mIsDownloading;
    MassiveAdClient3::_MAD_Impression mImpression;

public:
    static void *operator new(unsigned int size, const char *debugName);

    static void operator delete(void *ptr);

    static void operator delete(void *, const char *);

    MassiveAdSubscriber(const char *name, assman::cAssetID massiveId, const pegasus::tMassiveData::tEntity *entity);

    virtual ~MassiveAdSubscriber();

    void DebugDraw();

private:
    virtual int MediaDownload(const unsigned int uAssetID);

    virtual int MediaDownloadComplete(const char *MediaData, const unsigned int uDataLength, const unsigned int uMediaType, const unsigned int uAssetID);

    virtual void Tick();

    void CalculateImpressionData();

    tGameTextureAsset *GetTexture();

    bool LoadMassiveAsset(renderengine::Texture *texture, const char *mediaData, const unsigned int dataLength, const unsigned int mediaType);

public:
    assman::cAssetID GetMassiveId() const;

    assman::cAssetID GetMaterialId() const;

    assman::cAssetID IsDownloading() const;
};

/// Holds a reference on an asset (by id) for its lifetime.
class ScopedAsset
{
    unsigned __int64 mAssetId;

public:
    ScopedAsset(unsigned __int64 assetId);

    ~ScopedAsset();
};

void *MassiveAlloc(unsigned int size);

void MassiveFree(void *ptr);

void GetAdName(char *buffer, unsigned int bufferSize, unsigned __int64 guid);

extern const char *kMassiveSku;
extern const char *kMassiveVersion;
extern const char *kMassiveService;
extern const char *kMassiveZone;
extern const char *kMAD_STATES[23];

} // namespace Net
} // namespace Sk8

#endif // NET_NETMASSIVE_H
