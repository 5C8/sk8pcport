// (c) Electronic Arts. All Rights Reserved.

/// \file
/// In-game advertising through MassiveAdClient3: the ad system (Massive), which keeps the Massive
/// data of the loaded arenas and creates a subscriber per ad placement, and the subscribers, which
/// report impressions and put the downloaded ads on the game textures.

#include "netmassive.h"

#include "NetUtil.h"
#include "assets/gameassetmanager.h"
#include "assets/gameassets.h"
#include "fe/systemhud.hpp"
#include "generated/eventsys/messages/cmsgassetpresdregcollection.h"
#include "generated/eventsys/messages/cmsgassetpresregcollection.h"
#include "main/modules/gamemodule.h"
#include "main/simpres/presthreadbroadcaster.h"
#include "main/sk8appman.h"
#include "presentation/presentation.h"
#include "render/font/font.h"
#include "render/font/fontmanager.h"
#include "render/graphicsman.h"
#include "render/jpeg.h"
#include "render/renderman.h"
#include "render/simpledraw.h"
#include "renderengine/texture.h"
#include "rw/core/filesys/async.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include "scaffold/singletons/thexallocator.h"
#include "EASTL/algorithm.h"
#include "EASTL/functional.h"

#include <d3d9.h>
#if !defined(EA_PLATFORM_XENON)
#include "sk8pc/stub.h"
#endif
#include <stdio.h>
#include <string.h>
#include <xbox.h>
#include <xboxmath.h>
#include <xtl.h>

namespace Sk8 {
namespace Net {

const char *kMassiveSku = "EA_Skate_x360";
const char *kMassiveVersion = "0.0";
const char *kMassiveService = "Xbox Live";
const char *kMassiveZone = "Skate_Zone";

/// Names of the MassiveAdClient3 states (__MAD_STATE), for the debug output.
const char *kMAD_STATES[23] = {
    "STATE_ERROR",
    "STATE_INITIALIZING",
    "STATE_READY",
    "STATE_PAUSED",
    "STATE_SHUTDOWN",
    "STATE_NOT_CONNECTED",
    "STATE_LOCATE_SERVICE",
    "STATE_LOCATE_SERVICE_REQUEST",
    "STATE_OPEN_SESSION",
    "STATE_OPEN_SESSION_REQUEST",
    "STATE_CONNECTED",
    "STATE_ENTERZONE",
    "STATE_ENTERZONE_REQUEST",
    "STATE_EXITZONE",
    "STATE_EXITZONE_REQUEST",
    "STATE_MEDIA_REQUEST",
    "STATE_MEDIA_DOWNLOAD",
    "STATE_MEDIA_DOWNLOAD_COMPLETE",
    "STATE_MEDIA_CLEAR_BUFFER",
    "STATE_MEDIA_IDLE",
    "STATE_MEDIA_ERROR",
    "STATE_ROTATE_ASSET",
    "STATE_MAX"
};

} // namespace Net
} // namespace Sk8

/// Seconds between two updates of the ad client (one frame at 60 Hz).
static const float kMassiveUpdateTime = 0.0166666675f;

namespace Sk8 {
namespace Net {

typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > TheGameAssetManager;

enum
{
    kMassiveTextureHeaderSize = 52,     ///< Header before the pixel data of an Xbox 360 DXT ad (MAD_MEDIA_IMAGE_DXT*_360).
    kDebugTextLineHeight = 20           ///< Pixels between two lines of the debug text.
};

// The console variables and kDefaultUVs keep the original file's line numbers.
#line 73
static cVarBoolRef kbMassiveEnable("Massive", "kbMassiveEnable", "Massive Enable", true, NULL);
static cVarBoolRef kbMassiveDebug("Massive", "kbMassiveDebug", "Massive Debug", false, NULL);
static cVarBoolRef kbMassiveDebugText("Massive", "kbMassiveDebugText", "Massive Debug Text", false, NULL);
static cVarBoolRef kbMassiveEnableDownloads("Massive", "kbMassiveEnableDownloads", "Enable Downloads", true, NULL);
static cVarBoolRef kbMassiveDumpCSV("Massive", "kbMassiveDumpCSV", "Dump CSV File", false, NULL);
static cVarFloatRef kMassiveEnterZoneTimeHack("Massive", "kMassiveEnterZoneTimeHack", "Wait Time to create subscribers", 10.0f, 0.0f, 10000.0f, NULL);

/// Texture coordinates of the corners of an ad (unused).











































static const rw::math::vpu::Vector2 kDefaultUVs[4] = {
    rw::math::vpu::Vector2(0.0f, 0.0f),
    rw::math::vpu::Vector2(0.0f, 1.0f),
    rw::math::vpu::Vector2(1.0f, 1.0f),
    rw::math::vpu::Vector2(1.0f, 0.0f)
};

/**
  \brief The ad client's allocator (CMassiveClientCore::SetCustomMemoryFunctions): online memory.
  \param size  Bytes to allocate.
  \return      The memory.
*/
// 0x82CD8568
void *MassiveAlloc(unsigned int size)
{
    return TheXAllocator::Get().GetCoreAllocator(kMemCategory_Online).Alloc(size, "Massive", 1);
}

/**
  \brief Frees memory of MassiveAlloc.
  \param ptr  The memory.
*/
// 0x82CD8618
void MassiveFree(void *ptr)
{
    TheXAllocator::Get().GetCoreAllocator(kMemCategory_Online).Free(ptr, 0);
}

/**
  \brief Writes the name of an ad, its GUID as 16 hex digits.
  \param buffer      Destination.
  \param bufferSize  Size of buffer.
  \param guid        The ad's GUID.
*/
// 0x82CC1ED8
void GetAdName(char *buffer, unsigned int bufferSize, unsigned __int64 guid)
{
    _snprintf(buffer, bufferSize, "0x%08x%08x", static_cast<unsigned int>(guid >> 32), static_cast<unsigned int>(guid));
}

/**
  \brief Takes a reference on the asset assetId (the game asset manager's loaded count).
  \param assetId  The asset.
*/
// 0x82CD86C0
ScopedAsset::ScopedAsset(unsigned __int64 assetId)
    : mAssetId(assetId)
{
    TheGameAssetManager::Get().UpLoadedCount(assetId);
}

/**
  \brief Releases the reference on the asset.
*/
// 0x82CD8738
ScopedAsset::~ScopedAsset()
{
    TheGameAssetManager::Get().DownLoadedCount(mAssetId);
}

/**
  \brief Allocates a subscriber from online memory.
  \param size       Bytes to allocate.
  \param debugName  Allocation name.
  \return           The memory.
*/
// 0x82CC1F00
void *MassiveAdSubscriber::operator new(unsigned int size, const char *debugName)
{
    return OnlineAlloc(size, debugName);
}

/**
  \brief Frees a subscriber's memory.
  \param ptr  The memory.
*/
// 0x82CCF190
void MassiveAdSubscriber::operator delete(void *ptr)
{
    OnlineFree(ptr);
}

/**
  \brief Subscribes to the ad placement name, the entity of the Massive data massiveId; the screen
         transforms come from the front buffer's size.
  \param name       Name of the placement (its GUID, GetAdName).
  \param massiveId  The Massive data asset holding the entity.
  \param entity     The placement: the four corners, centroid and normal of the ad surface.
*/
// 0x82CCEBB0
MassiveAdSubscriber::MassiveAdSubscriber(const char *name, assman::cAssetID massiveId, const pegasus::tMassiveData::tEntity *entity)
    : MassiveAdClient3::CMassiveAdObjectSubscriber(name)
    , mMassiveId(massiveId)
    , mEntity(entity)
    , mScreenWidth(static_cast<short>(Sk8::Render::GfxMan->GetScreenWidth()))
    , mScreenHeight(static_cast<short>(Sk8::Render::GfxMan->GetScreenHeight()))
    , mHalfWidth(mScreenWidth * 0.5f)
    , mHalfHeight(mScreenHeight * 0.5f)
    , mHadUpdate(false)
    , mIsDownloading(false)
{
    // Projected coordinates (-1..1, y up) to pixels (y down), clamped to the screen.
    mScreenScale = XMVectorSet(mHalfWidth, -mHalfHeight, 1.0f, 1.0f);
    mScreenOffset = XMVectorSet(mHalfWidth, mHalfHeight, 0.0f, 0.0f);
    mScreenMax = XMVectorSet(mScreenWidth, mScreenHeight, 0.0f, 1.0f);
    mScreenMin = XMVectorZero();
    // An ad is in view while its projected centroid lies within -1..1.
    mScreenBounds = XMVectorReplicate(1.0f);
    mInView = false;
    mAngle = -1.0f;
    mLinearSize = 0;

    memset(&mImpression, 0, sizeof(mImpression));
    mImpression.reportSize = MassiveAdClient3::SIZE_LINEAR;
    mImpression.reportAngle = MassiveAdClient3::ANGLE_DOTPRODUCT;
    mImpression.siScreenHeight = mScreenHeight;
    mImpression.siScreenWidth = mScreenWidth;
}

// 0x82CCF198
MassiveAdSubscriber::~MassiveAdSubscriber()
{
}

/**
  \brief Draws the debug view of the placement while it is in view: its name, view state, size and
         angle (kbMassiveDebugText) and its outline, purple before the first update, red without a
         downloaded ad, green facing the camera, white facing away.
*/
// 0x82CE5CC8
void MassiveAdSubscriber::DebugDraw()
{
    if (!mHadUpdate)
        CalculateImpressionData();

    if (mInView)
    {
        if (kbMassiveDebugText)
        {
            Sk8::Render::GfxMan->SetCurrentCameraIndex(Sk8::Render::CAMERAIDX_ORTHO_SCREENSPACE);

            Sk8::Render::cFont *font = Sk8::Render::GfxMan->fontMan->GetDebugFont();
            if (font != NULL)
            {
                // The text starts at the fourth corner of the ad on screen.
                const rw::math::vpu::Vector4 textPos = mScreenCoord[3];
                if (mHadUpdate)
                {
                    const float x = textPos.GetX();
                    float y = textPos.GetY();
                    font->Textf(x, y, "Name: %s, InvID: %d, CrexID: %d", GetName(), GetInvElementID(), GetCrexID());

                    const char *viewState = "Invalid";
                    y += kDebugTextLineHeight;
                    switch (GetViewState())
                    {
                        case MassiveAdClient3::VIEW_STATE_VIEW:
                            viewState = "View";
                            break;
                        case MassiveAdClient3::VIEW_STATE_IMPRESSION:
                            viewState = "Impression";
                            break;
                        case MassiveAdClient3::VIEW_STATE_OFFSCREEN:
                            viewState = "Offscreen";
                            break;
                    }

                    font->Textf(x, y, "State: %s, InView: %s", viewState, mInView ? "true" : "false");
                    y += kDebugTextLineHeight;
                    font->Textf(x, y, "Linear Size: %d", mLinearSize);
                    font->Textf(x, y + kDebugTextLineHeight, "DotProduct: %3.2f", mAngle);
                }
                else
                {
                    font->Textf(textPos.GetX(), textPos.GetY(), "Loose Ad: %s", GetName());
                }
            }
        }

        Sk8::Render::GfxMan->SetCurrentCameraIndex(Sk8::Render::CAMERAIDX_GAMEVIEWPORT1);
        const tGameTextureAsset *gameTexture = GetTexture();

        xcore::tRGBA colour = xcore::tRGBA::kRed;
        if (!mHadUpdate)
        {
            colour = xcore::tRGBA::kPurple;
        }
        else if (gameTexture != NULL && gameTexture->mMassiveAssetId != 0)
        {
            colour = mAngle < 0.0f ? xcore::tRGBA::kWhite : xcore::tRGBA::kGreen;
        }

        // The outline of the ad surface.
        { Sk8::Render::SimpleDraw::Line line(mEntity->m_Coords[0], mEntity->m_Coords[1], colour); line.Draw(); }
        { Sk8::Render::SimpleDraw::Line line(mEntity->m_Coords[1], mEntity->m_Coords[2], colour); line.Draw(); }
        { Sk8::Render::SimpleDraw::Line line(mEntity->m_Coords[2], mEntity->m_Coords[3], colour); line.Draw(); }
        { Sk8::Render::SimpleDraw::Line line(mEntity->m_Coords[3], mEntity->m_Coords[0], colour); line.Draw(); }
    }
}

/**
  \brief The ad client starts downloading the ad uAssetID for this placement.
  \param uAssetID  The ad.
  \return          Nonzero to download it: the texture does not show that ad yet.
*/
// 0x82CE1660
int MassiveAdSubscriber::MediaDownload(const unsigned int uAssetID)
{
    const tGameTextureAsset *gameTexture = GetTexture();
    const bool download = gameTexture == NULL || gameTexture->mMassiveAssetId != uAssetID;

    mIsDownloading = download;
    return download;
}

/**
  \brief The ad uAssetID is downloaded: loads it into the placement's texture (kbMassiveEnableDownloads).
  \param MediaData     The downloaded file.
  \param uDataLength   Its size in bytes.
  \param uMediaType    Its format (__MAD_MEDIATYPE).
  \param uAssetID      The ad.
  \return              Nonzero when the texture shows the ad (or downloads are off).
*/
// 0x82CE16D8






























int MassiveAdSubscriber::MediaDownloadComplete(const char *MediaData, const unsigned int uDataLength, const unsigned int uMediaType, const unsigned int uAssetID)
{
    // The download is over whatever happens next.

    mIsDownloading = false;
    if (!kbMassiveEnableDownloads)
        return 1;

    // Keeps the placement's texture loaded while the ad goes in.
    ScopedAsset scopedAsset(mEntity->m_uiGuid);

    tGameTextureAsset *gameTexture = GetTexture();
    if (gameTexture == NULL)
    {
        return 0;
    }

    // Already showing this ad.
    if (gameTexture->mMassiveAssetId == uAssetID)
    {
        return 1;
    }

    if (MediaData == NULL || uDataLength == 0)
    {
        return 0;
    }

    if (LoadMassiveAsset(gameTexture->mTexture, MediaData, uDataLength, uMediaType))
    {
        XCORE_SPAM("MediaDownloadComplete: %d\n", uAssetID);
        gameTexture->mMassiveAssetId = uAssetID;
        return 1;
    }

    return 0;
}

/**
  \brief Reports the placement's impression (in view, linear size, angle) to the ad client.
*/
// 0x82CD87C8
void MassiveAdSubscriber::Tick()
{
    CalculateImpressionData();

    mImpression.bInView = mInView;
    mImpression.uSize = mLinearSize;
    mImpression.fAngle = rw::math::vpu::Clamp(mAngle, -1.0f, 1.0f);
    SetImpression(&mImpression);

    mHadUpdate = true;
}

/**
  \brief Projects the placement with the camera of the last update (sViewProjMatrix, sEyePosition,
         sHeading): in view when its centroid is on screen and in front of the camera; then its
         corners on screen, its linear size (the screen length of its diagonal) and its angle (the
         dot product of its normal with the direction to the eye).
*/
// 0x82CCF228
void MassiveAdSubscriber::CalculateImpressionData()
{
    const XMVECTOR centroidDot = XMVector3Dot(XMVectorSubtract(mEntity->m_Centroid, sEyePosition), sHeading);
    const XMVECTOR centroidScreen = XMVector3TransformCoord(mEntity->m_Centroid, sViewProjMatrix);
    mInView = XMVector2InBounds(centroidScreen, mScreenBounds) && centroidDot.x >= 0.0f;

    if (mInView)
    {
        mScreenCoord[0] = XMVectorMultiplyAdd(XMVector3TransformCoord(mEntity->m_Coords[0], sViewProjMatrix), mScreenScale, mScreenOffset);
        mScreenCoord[1] = XMVectorMultiplyAdd(XMVector3TransformCoord(mEntity->m_Coords[1], sViewProjMatrix), mScreenScale, mScreenOffset);
        mScreenCoord[2] = XMVectorMultiplyAdd(XMVector3TransformCoord(mEntity->m_Coords[2], sViewProjMatrix), mScreenScale, mScreenOffset);
        mScreenCoord[3] = XMVectorMultiplyAdd(XMVector3TransformCoord(mEntity->m_Coords[3], sViewProjMatrix), mScreenScale, mScreenOffset);

        mScreenCoord[0] = XMVectorMax(mScreenMin, XMVectorMin(mScreenCoord[0], mScreenMax));
        mScreenCoord[1] = XMVectorMax(mScreenMin, XMVectorMin(mScreenCoord[1], mScreenMax));
        mScreenCoord[2] = XMVectorMax(mScreenMin, XMVectorMin(mScreenCoord[2], mScreenMax));
        mScreenCoord[3] = XMVectorMax(mScreenMin, XMVectorMin(mScreenCoord[3], mScreenMax));

        XMVECTOR length = XMVectorSubtract(mScreenCoord[0], mScreenCoord[2]);
        mAngle = XMVector3Dot(mEntity->m_Normal, XMVector3NormalizeEst(XMVectorSubtract(sEyePosition, mEntity->m_Centroid))).x;
        length = XMVector2Length(length);
        mLinearSize = static_cast<int>(length.x);
    }
}

/**
  \brief The game texture of the placement (the registry object of its entity's GUID).
  \return The texture asset, or NULL when it is not loaded.
*/
// 0x82CD8860
tGameTextureAsset *MassiveAdSubscriber::GetTexture()
{
    return TheGameAssetManager::Get().GetRegistryObject<tGameTextureAsset>(mEntity->m_uiGuid);
}

/**
  \brief Puts a downloaded ad into texture: a JPEG is decoded (and scaled to the texture), DXT files
         go through D3DX and are copied when their size and mip count match, Xbox 360 DXT data is
         copied after its header.
  \param texture     The placement's texture.
  \param MediaData   The downloaded file.
  \param uDataLength  Its size in bytes.
  \param uMediaType   Its format (__MAD_MEDIATYPE).
  \return            Whether the texture shows the ad.
*/
// 0x82CD88F8
#line 475
bool MassiveAdSubscriber::LoadMassiveAsset(renderengine::Texture *texture, const char *MediaData, const unsigned int uDataLength, const unsigned int uMediaType)
{
    switch (uMediaType)
    {
        case MassiveAdClient3::MAD_MEDIA_IMAGE_JPG:
        {
            JPEG::tImageData data;
            EA::Allocator::ICoreAllocator &allocator = TheXAllocator::Get().GetCoreAllocator(kMemCategory_Online);
            if (!JPEG::ReadJPEG(MediaData, uDataLength, data, allocator, true))
                return false;
            Sk8::Render::cImageOperateMan *operateMan = Sk8::Render::RenderMan::Get()->GetImageOperateMan();
            XCORE_ASSERT(operateMan);

            if (texture->GetHeight() != data.height || texture->GetWidth() != data.width)
            {
                // Scale the ad to the size of the texture (32-bit pixels).

                JPEG::tImageData resized;
                resized.width = texture->GetWidth();
                resized.height = texture->GetHeight();
                resized.bpp = 32;
                resized.rowpitch = resized.width * 4;
                resized.data = allocator.Alloc(resized.height * resized.width * 4, "TempJPG", 0);

                if (operateMan->ResizeJPEG(data, resized))
                {
                    // The scaled image replaces the decoded one.

                    allocator.Free(data.data, 0);
                    data = resized;
                }
                else
                {
                    XCORE_ASSERT(xFAIL);
                }
            }

            assman::cAssetID assetID;
            const bool loaded = operateMan->GetTextureAssetFromJPEG(data, assetID, kMemCategory_Online);
            tGameTextureAsset *pTexAsset = TheGameAssetManager::Get().GetRegistryObject<tGameTextureAsset>(assetID);
            XCORE_ASSERT(pTexAsset);
            GetTexture()->mTexture = pTexAsset->mTexture;

            // The texture asset has its own copy of the pixels.
            allocator.Free(data.data, 0);

            return loaded;
        }

        case MassiveAdClient3::MAD_MEDIA_IMAGE_DXT1_360:
        case MassiveAdClient3::MAD_MEDIA_IMAGE_DXT5_360:
        {
            // Pixel data in the texture's own format after a fixed-size header: copied as it is
            // when the sizes agree.
            renderengine::Texture::Parameters texParamsDest;
            texture->GetParameters(texParamsDest);





            const unsigned int size = renderengine::Texture::GetPixelDataSize(renderengine::Texture::TYPE_2D, texParamsDest.width, texParamsDest.height, 0,
                                                                              texParamsDest.format, texParamsDest.mipLevels, 0);
            const unsigned int headerSize = uDataLength - size;
            if (headerSize == kMassiveTextureHeaderSize)
            {
                renderengine::Texture::Locked lockedDest;

                if (texture->Lock(renderengine::Texture::LOCK_WRITE, 0, 0, lockedDest))
                {
                    memcpy(lockedDest.pixelData, MediaData + headerSize, size);
                    texture->Unlock(lockedDest);

                    return true;
                }
                else
                {
                    XCORE_ASSERT_MSG(false, "Error: Failed to lock texture!!!!!\n");
                }
            }
            else
            {
                XCORE_SPAM("Warning massive texture header size is different (%d!=%d): Name: %s\n", headerSize, kMassiveTextureHeaderSize, GetName());
            }
            break;
        }

        case MassiveAdClient3::MAD_MEDIA_IMAGE_DXT1:
        case MassiveAdClient3::MAD_MEDIA_IMAGE_DXT5:
        case MassiveAdClient3::MAD_MEDIA_IMAGE_DXT1_M:
        case MassiveAdClient3::MAD_MEDIA_IMAGE_DXT5_M:
        case MassiveAdClient3::MAD_MEDIA_IMAGE_DXT1_A:
        case MassiveAdClient3::MAD_MEDIA_IMAGE_DXT5_A:
        {
            // A DDS file: D3DX makes a texture of it, whose pixels are copied when it has the
            // size and mip count of the placement's texture.
#if defined(EA_PLATFORM_XENON)
            renderengine::Texture *pTexSrcD3D;
            if (FAILED(D3DXCreateTextureFromFileInMemory(renderengine::Device::GetD3DDevice(), MediaData, uDataLength, reinterpret_cast<D3DTexture **>(&pTexSrcD3D))))
                return false;







            if (pTexSrcD3D->GetHeight() == texture->GetHeight()
                && pTexSrcD3D->GetWidth() == texture->GetWidth()
                && pTexSrcD3D->GetNumMipLevels() == texture->GetNumMipLevels())
            {
                renderengine::Texture::Parameters texParamsDest;
                texture->GetParameters(texParamsDest);




                const unsigned int size = renderengine::Texture::GetPixelDataSize(renderengine::Texture::TYPE_2D, texParamsDest.width, texParamsDest.height, 0,
                                                                                  texParamsDest.format, texParamsDest.mipLevels, 0);


                renderengine::Texture::Locked lockedDest;
                const bool bOKDest = texture->Lock(renderengine::Texture::LOCK_WRITE, 0, 0, lockedDest);
                XCORE_ASSERT(bOKDest);
                renderengine::Texture::Locked lockedSrc;
                const bool bOKSrc = pTexSrcD3D->Lock(renderengine::Texture::LOCK_READ, 0, 0, lockedSrc);
                XCORE_ASSERT(bOKSrc);

                if (bOKDest && bOKSrc)
                {
                    memcpy(lockedDest.pixelData, lockedSrc.pixelData, size);
                }

                texture->Unlock(lockedDest);
                pTexSrcD3D->Unlock(lockedSrc);

                D3DResource_Release(pTexSrcD3D);

                return true;
            }
            else
            {
                D3DResource_Release(pTexSrcD3D);
            }
#else
            // PC: no D3DX. Massive ads are dead online content (docs/design_render_pc.md 1.5 #27): no ad
            // texture. A real path would decode the DDS with the in-tree image code into the texture.
            SK8_STUB_MSG("NetMassive: DDS ad textures are not decoded on PC");
            return false;
#endif
            break;
        }

        case MassiveAdClient3::MAD_MEDIA_VIDEO_CUSTOM_VP6:
            // Video ads are not supported.
            break;

        default:
            // The ad client offers no other format for this game's placements.
            XCORE_ASSERT_MSG(false, "Unknown Massive Media Type %d\n", uMediaType);
            break;
    }

    return false;
}

// 0x82CC1F08
assman::cAssetID MassiveAdSubscriber::GetMassiveId() const { return mMassiveId; }
// 0x82CC1F18
assman::cAssetID MassiveAdSubscriber::GetMaterialId() const { return mEntity->m_uiGuid; }
// 0x82CC1F30
assman::cAssetID MassiveAdSubscriber::IsDownloading() const { return mIsDownloading || !mHadUpdate; }

/**
  \brief The predicate for subscribers of the Massive data id.
  \param id  The Massive data asset.
*/
// 0x82CC1F68
FindByAssetId::FindByAssetId(assman::cAssetID id)
    : mId(id)
{
}

// 0x82CC1F78
bool FindByAssetId::operator()(const MassiveAdSubscriber *object) const
{
    return object->GetMassiveId() == mId;
}

/**
  \brief The predicate for subscribers of the ad placement id (the entity's GUID).
  \param id  The placement.
*/
// 0x82CC1FA0
FindByMaterialId::FindByMaterialId(assman::cAssetID id)
    : mId(id)
{
}

// 0x82CC1FB0
bool FindByMaterialId::operator()(const MassiveAdSubscriber *object) const
{
    return object->GetMaterialId() == mId;
}

/**
  \brief Deletes the subscribers of the Massive data id and removes them from objects.
  \param objects  A vector of subscribers.
  \param id       The Massive data asset.
*/
// 0x82CDD478: CleanupObjects<eastl::vector<MassiveAdSubscriber *> >
template <typename T>
void CleanupObjects(T &objects, assman::cAssetID id)
{
    const FindByAssetId isOfAsset(id);
    for (typename T::iterator it = objects.begin(); it != objects.end(); )
    {
        if (isOfAsset(*it))
        {
            delete *it;
            it = xcore::vector_eraseback(objects, it);
        }
        else
        {
            ++it;
        }
    }
}




















_XMMATRIX MassiveAdSubscriber::sViewProjMatrix = XMMatrixIdentity();
__vector4 MassiveAdSubscriber::sEyePosition = XMVectorZero();
__vector4 MassiveAdSubscriber::sHeading = XMVectorZero();

/**
  \brief Disables itself when data\\NoAds.txt exists and registers for the collection messages.
*/
// 0x82CFCCB0

Massive::Massive()
    : mUpdateTime(0.0f), mInitialized(false), mDisabled(false), mEnabled(false)
{
    MassiveAdClient3::CMassiveClientCore::SetCustomMemoryFunctions(MassiveAlloc, MassiveFree);

    // A file data\NoAds.txt turns the ads off.
    if (rw::core::filesys::Exists("data\\NoAds.txt"))
    {
        XCORE_SPAM("NoAds.txt found! Massive is disabled\n");
        mDisabled = true;
    }

    // The arenas of the collections the presentation thread loads bring the Massive data.
    PresThreadBroadcaster &broadcaster = Sk8::SK8App->GetPresThreadBroadcaster();
    mRegCollectionHandle = broadcaster.AddHandler(this, &Massive::ReceiveRegCollectionMsg, 0);
    mDRegCollectionHandle = broadcaster.AddHandler(this, &Massive::ReceiveDRegCollectionMsg, 0);
}

// 0x82CD9038
Massive::~Massive()
{
}

/**
  \brief Starts the ad client (kbMassiveEnable, not disabled, user signed in to Live) and enters
         the game's zone; the debug view joins the scene graph.
*/
// 0x82CCF770
#line 752
void Massive::Init()
{
    XCORE_ASSERT(mInitialized == false);

    if (!kbMassiveEnable || mDisabled)
    {
        return;
    }

    // The ad server knows the player by gamer tag, so the ads need a Live sign-in.
    const int userIndex = XenonSystemHudMonitor::GetUserIndex();


    if (XUserGetSigninState(userIndex) != eXUserSigninState_SignedInToLive)
    {
        return;
    }

    char gamerTag[32];
    XUserGetName(userIndex, gamerTag, sizeof(gamerTag));


    MassiveAdClient3::__MAD_MASSIVE_INIT_STRUCT options;
    memset(&options, 0, sizeof(options));

    options.szSku = const_cast<char *>(kMassiveSku);
    options.szSkuVersion = const_cast<char *>(kMassiveVersion);
    options.szThirdPartyService = const_cast<char *>(kMassiveService);
    options.szThirdPartyID = gamerTag;
    options.u_impressionFlushTime = 10000;      // milliseconds


    options.eLogLevelDebugger = MassiveAdClient3::LOG_LEVEL_SEVERE;


    options.u_libraryConfigFlags = MassiveAdClient3::MAD_CREATE_DEBUG_CSV | MassiveAdClient3::MAD_NETWORK_FAST;
    options.eLogLevelFile = MassiveAdClient3::LOG_LEVEL_IMPRESSION;

    if (kbMassiveDebug)
    {
        options.eLogLevelDebugger = MassiveAdClient3::LOG_LEVEL_DEBUG;
    }




    XCORE_SPAM("Initializing Massive...\n");

    mInitialized = MassiveAdClient3::CMassiveClientCore::Initialize(&options) != NULL;

    if (!mInitialized)
    {
        const MassiveAdClient3::__MAD_INTERNAL_ERROR error = MassiveAdClient3::CMassiveClientCore::GetLastError();
        XCORE_SPAM(" error: %d!\n", error);
        return;
    }


    XCORE_SPAM("Entering Zone...\n");
    if (MassiveAdClient3::CMassiveClientCore::EnterZone(kMassiveZone) == 0)
    {
        XCORE_SPAM("Failed to enter zone!\n");
        MassiveAdClient3::CMassiveClientCore::Shutdown(1, 0);
        mInitialized = false;
        return;
    }

    // Draw draws the debug view.

    Sk8::Render::RenderMan::Get()->TemporaryGetSceneGraph().Add(this);


    XCORE_SPAM("Massive init is done!\n");
}

/**
  \brief Deletes the subscribers, leaves the zone and shuts the ad client down.
*/
// 0x82CD9108
#line 829
void Massive::Shutdown()
{

    if (mInitialized)
    {
        XCORE_SPAM("Shutting down massive...\n");



        Sk8::Render::RenderMan::Get()->TemporaryGetSceneGraph().Remove(this);


        eastl::for_each(mLoading.begin(), mLoading.end(), xcore::DeleteItem());
        mLoading.clear();
        eastl::for_each(mObjects.begin(), mObjects.end(), xcore::DeleteItem());
        mObjects.clear();
        XCORE_SPAM("Leaving Zone...\n");
        MassiveAdClient3::CMassiveClientCore::ExitZone(kMassiveZone);


        XCORE_SPAM("Shutting down CMassiveClientCore...\n");
        MassiveAdClient3::CMassiveClientCore::Shutdown(0, 0);
        mInitialized = false;


        XCORE_SPAM("Massive shutdown is done!\n");
    }
}

/**
  \brief Starts or stops the ad client as Enable says and updates it every kMassiveUpdateTime
         seconds; kbMassiveDumpCSV restarts it (which writes the debug CSV).
  \param dT  Seconds since the last call.
*/
// 0x82CFCED8
void Massive::Update(float dT)
{
    if (mInitialized)
    {
        if (!mEnabled)
        {
            Shutdown();
        }
        else
        {
            mUpdateTime += dT;
            if (mUpdateTime >= kMassiveUpdateTime)
            {
                mUpdateTime = 0.0f;
                DoUpdate();
            }

            if (kbMassiveDumpCSV)
            {
                Shutdown();
                Init();
                kbMassiveDumpCSV.Set(false);
            }
        }
    }
    else if (mEnabled)
    {
        Init();
    }
}

/**
  \brief One update of the ad client: takes the game camera for the impressions, ticks the client,
         then moves subscribers between loading and active and creates the next new one.
*/
// 0x82CFB6B8
#line 898
void Massive::DoUpdate()
{
    PROFILE_FUNCTION();

    // The impressions are measured from the game camera.
    Sk8::Render::ViewCamera &camera = Sk8::Render::GfxMan->GetCamera(Sk8::Render::CAMERAIDX_GAMEVIEWPORT1);
    Sk8::CameraPresentation &cameraPresentation = Sk8::Presentation::Get()->GetCameraPresentation();

    const XMMATRIX viewMatrix = reinterpret_cast<const XMMATRIX &>(camera.GetViewMatrix());
    const XMMATRIX projMatrix = reinterpret_cast<const XMMATRIX &>(camera.GetProjectionMatrix());

    MassiveAdSubscriber::sViewProjMatrix = XMMatrixMultiply(viewMatrix, projMatrix);
    MassiveAdSubscriber::sEyePosition = cameraPresentation.GetMatrix().wAxis;
    MassiveAdSubscriber::sHeading = cameraPresentation.GetMatrix().zAxis;

    const MassiveAdClient3::__MAD_STATE previousState = MassiveAdClient3::CMassiveClientCore::GetState();
    {
        PROFILE_SCOPE(MassiveClientCore);
        MassiveAdClient3::CMassiveClientCore::Tick(0);
    }
    const MassiveAdClient3::__MAD_STATE state = MassiveAdClient3::CMassiveClientCore::GetState();

    if (state != previousState)
    {
        XCORE_SPAM("Massive Changed State (%s) -> (%s)\n", kMAD_STATES[previousState], kMAD_STATES[state]);
    }

    UpdateLoading();
    UpdateSubscribers();
}

/**
  \brief Draws the debug view (kbMassiveDebug): the client state and subscriber counts, and each
         active subscriber's debug view.
*/
// 0x82CE6160
void Massive::Draw()
{
    if (kbMassiveDebug && mInitialized)
    {
        Sk8::Render::GfxMan->SetCurrentCameraIndex(Sk8::Render::CAMERAIDX_ORTHO_SCREENSPACE);

        Sk8::Render::cFont *font = Sk8::Render::GfxMan->fontMan->GetDebugFont();
        if (font != NULL)
        {
            font->SetColor(xcore::tRGBA::kWhite);
            font->Textf(50.0f, 675.0f, "Massive State: %s, Subscriber Count %d, Loading %d",
                        kMAD_STATES[MassiveAdClient3::CMassiveClientCore::GetState()], mObjects.size(), mLoading.size());
        }

        eastl::for_each(mObjects.begin(), mObjects.end(), eastl::mem_fun(&MassiveAdSubscriber::DebugDraw));
    }
}

/**
  \brief A collection was registered: registers the Massive data of its arenas.
  \param msg  The message (the collection's ID).
*/
// 0x82CFB9C8
#line 951
void Massive::ReceiveRegCollectionMsg(const cMsgAssetPresRegCollection &msg)
{
    cCollection *collection = TheGameAssetManager::Get().GetRegistryObject<cCollection>(msg.GetCollectionID());
    if (collection != NULL)
    {
        for (cAssetList::cTypeIterator ia = collection->Begin(assman::kInvalidAssetType); ia.Asset() != NULL; ia.Next(assman::kInvalidAssetType))
        {
            cArena *arena = static_cast<cArena *>(ia.Asset()->AssetDataPtr());
            if (arena != NULL)
            {
                RegArena(arena);
            }
        }
    }
}

/**
  \brief A collection is being unregistered: unregisters the Massive data of its arenas.
  \param msg  The message (the collection's ID).
*/
// 0x82CF6F60
#line 969
void Massive::ReceiveDRegCollectionMsg(const cMsgAssetPresDRegCollection &msg)
{
    cCollection *collection = TheGameAssetManager::Get().GetRegistryObject<cCollection>(msg.GetCollectionID());
    XCORE_ASSERT(collection);
    if (collection != NULL)
    {
        for (cAssetList::cTypeIterator ia = collection->Begin(assman::kInvalidAssetType); ia.Asset() != NULL; ia.Next(assman::kInvalidAssetType))
        {
            cArena *arena = static_cast<cArena *>(ia.Asset()->AssetDataPtr());
            if (arena != NULL)
            {
                DRegArena(arena);
            }
        }
    }
}

/**
  \brief Registers the Massive data assets of arena.
  \param arena  A loaded arena.
*/
// 0x82CF7088
void Massive::RegArena(cArena *arena)
{
    for (cAssetList::cTypeIterator it = arena->Begin(kAssetType_MassiveData); it.Asset() != NULL; it.Next(kAssetType_MassiveData))
    {
        RegMassiveData(it.Asset()->AssetID());
    }
}

/**
  \brief Unregisters the Massive data assets of arena.
  \param arena  An arena being unloaded.
*/
// 0x82CF50C8
void Massive::DRegArena(cArena *arena)
{
    for (cAssetList::cTypeIterator it = arena->Begin(kAssetType_MassiveData); it.Asset() != NULL; it.Next(kAssetType_MassiveData))
    {
        DRegMassiveData(it.Asset()->AssetID());
    }
}

/**
  \brief Queues the ad placements of the Massive data assetId (UpdateSubscribers creates their
         subscribers).
  \param assetId  The Massive data asset.
*/
// 0x82CF5178
#line 1008
void Massive::RegMassiveData(assman::cAssetID assetId)
{
    const pegasus::tMassiveData *massiveData = TheGameAssetManager::Get().GetRegistryObject<pegasus::tMassiveData>(assetId);
    XCORE_ASSERT(massiveData != NULL);
    if (massiveData != NULL)
    {
        for (unsigned int i = 0; i < static_cast<unsigned int>(massiveData->GetNumEntities()); ++i)
        {
            const pegasus::tMassiveData::tEntity *entity = massiveData->GetEntity(i);
            mAssets.insert(MassiveDataAssets::value_type(assetId, entity));
        }
    }
}

/**
  \brief Forgets the placements of the Massive data assetId and deletes their subscribers.
  \param assetId  The Massive data asset.
*/
// 0x82CECAD0
#line 1023
void Massive::DRegMassiveData(assman::cAssetID assetId)
{
    // Forget its placements.
    mAssets.erase(mAssets.lower_bound(assetId), mAssets.upper_bound(assetId));
    XCORE_ASSERT(mAssets.find(assetId) == mAssets.end());


    CleanupObjects(mObjects, assetId);
    CleanupObjects(mLoading, assetId);
}

/**
  \brief Moves the subscribers that have their ad and an impression to the active list, and the
         active ones that download a new ad back to the loading list.
*/
// 0x82CF7138
#line 1036
void Massive::UpdateLoading()
{

    PROFILE_FUNCTION();


    SubscriberObjects::iterator it = mLoading.begin();
    while (it != mLoading.end())
    {
        MassiveAdSubscriber *object = *it;
        if (!object->IsDownloading())
        {
            // The last element takes its place, so it stays where it is.
            xcore::vector_eraseback(mLoading, it);
            mObjects.push_back(object);
        }
        else
        {
            ++it;
        }
    }

    it = mObjects.begin();
    while (it != mObjects.end())
    {
        MassiveAdSubscriber *object = *it;
        if (object->IsDownloading())
        {
            xcore::vector_eraseback(mObjects, it);
            mLoading.push_back(object);
        }
        else
        {
            ++it;
        }
    }
}

/**
  \brief Creates the subscriber of the next queued placement whose texture is loaded and that has
         none loading yet (one per update).
*/
// 0x82CF72E8


void Massive::UpdateSubscribers()
{
    PROFILE_FUNCTION();

    for (MassiveDataAssets::iterator it = mAssets.begin(); it != mAssets.end(); ++it)
    {
        const pegasus::tMassiveData::tEntity *entity = it->second;

        if (eastl::find_if(mLoading.begin(), mLoading.end(), FindByMaterialId(entity->m_uiGuid)) == mLoading.end()
            && TheGameAssetManager::Get().GetRegistryAsset(entity->m_uiGuid) != NULL)
        {
            char adName[128];
            GetAdName(adName, sizeof(adName), entity->m_uiGuid);
            mLoading.push_back(new ("MassiveAdSubscriber") MassiveAdSubscriber(adName, it->first, entity));

            mAssets.erase(it);
            break;
        }
    }
}

} // namespace Net
} // namespace Sk8
