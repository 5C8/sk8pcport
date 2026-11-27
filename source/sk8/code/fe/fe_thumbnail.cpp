// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The front end's dynamic textures (JPEG pictures downloaded by blob ID, loaded from an asset, a file, decoded
/// image data or a memory buffer) and FrontEndPicture, the row of pictures a thumbnail screen shows.

#include "fe_thumbnail.h"

#include "netmemory.h"
#include "assets/gameassetmanager.h"
#include "assets/gameassets.h"
#include "net/net.h"
#include "net/NetBlobs.h"
#include "render/jpeg.h"
#include "render/simpledraw.h"
#include "rw/core/stdc/string.h"
#include "rw/math/vpu/detail/matrix44_operation_inline.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/print.h"
#include "xcore/impl/xallocator.h"

#include <stdlib.h>

// The #line directives put each assert and print on the line the binary passes as __LINE__.

namespace Sk8 {
namespace FE {

/// The network singleton (transactions and event listeners).
typedef SingletonHolder<Sk8::Net::Network, DynamicMemorySingletonTypeTraits<Sk8::Net::Network> > TheNetwork;
/// The xcore allocator singleton.
typedef SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> > TheXAllocator;
/// The game asset manager singleton.
typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > TheGameAssetManager;

/// Most pictures a FrontEndPicture shows at once (Setup asserts it).
enum { kMaxViewSize = 50 };

FEDynamicTexture::FEDynamicTextureUnloadCallback FEDynamicTexture::mUnloadCallback;

/// An online picture of the default thumbnail size (175 x 98).
// 0x838001A8
FEOnlineJPEGTexture::FEOnlineJPEGTexture(__int64 id)
: FEDynamicTexture(175.0f, 98.0f), mBlobID(id), mTransactionID(0), mAttached(false)
{
}

// 0x83800240
FEOnlineJPEGTexture::FEOnlineJPEGTexture(__int64 id, float width, float height)
: FEDynamicTexture(width, height), mBlobID(id), mTransactionID(0), mAttached(false)
{
}

// 0x838002D0
FEOnlineJPEGTexture::~FEOnlineJPEGTexture()
{
    if (mBlobID != 0)
    {
        Unload();
    }
}

/**
  \brief Starts the download of the picture: listens to the network's events (once) and starts a
         Transaction_GetContentBlob for mBlobID; OnEvent makes the texture when it completes.
*/
// 0x83800360
void FEOnlineJPEGTexture::Load()
{
    if (mBlobID != 0)
    {
        if (!mAttached)
        {
            mAttached = true;
            TheNetwork::Get().RegisterListener(this);
        }

        Sk8::Net::Ptr<Sk8::Net::ITransaction> transaction(new ("Transaction_GetContentBlob") Sk8::Net::Transaction_GetContentBlob(mBlobID));
        mTransactionID = TheNetwork::Get().StartTransaction(transaction, this);
    }
}

/**
  \brief Frees the texture, stops listening to the network and cancels a running download.
*/
// 0x83800490
void FEOnlineJPEGTexture::Unload()
{
    if (mBlobID != 0)
    {
        UnloadAsset();

        if (mAttached)
        {
            TheNetwork::Get().UnregisterListener(this);
            mAttached = false;
        }
    }

    // The constructors set mTransactionID to 0, not -1, so this also cancels transaction 0 when no download
    // was started (binary behaviour, kept).
    if (mTransactionID >= 0)
    {
        TheNetwork::Get().CancelTransaction(mTransactionID);
        mTransactionID = -1;
    }
}

/**
  \brief Network event: when this texture's blob download completes with content, decodes the JPEG into
         FE memory and makes the texture asset of it.
  \param event  The event.
*/
// 0x83800558
void FEOnlineJPEGTexture::OnEvent(const Sk8::Net::OutputEvent &event)
{
    switch (event.mType)
    {
        case Sk8::Net::OE_OnTransactionCompleted:
        {
            Sk8::Net::Ptr<Sk8::Net::ITransaction> ptr = static_cast<const Sk8::Net::OutputEvent_OnTransactionComplete &>(event).mTransaction;
            switch (ptr->GetType())
            {
                case Sk8::Net::TT_GetContentBlob:
                {
                    Sk8::Net::CastPtr<Sk8::Net::Transaction_GetContentBlob> blobData(ptr);
                    if (blobData->GetTransactionId() == mTransactionID && blobData->GetContentSize() != 0)
                    {
                        xcore::MemCategoryID memcategoryID;
                        memcategoryID = kMemCategory_FE;
                        xcore::Allocator &allocator = TheXAllocator::Get().GetCoreAllocator(memcategoryID);

                        JPEG::tImageData imgData;
                        JPEG::ReadJPEG((const char *)blobData->GetContent(), blobData->GetContentSize(), imgData, allocator, true);

                        assman::cAssetID assetID;
                        bool bOk = Sk8::Render::RenderMan::Get()->GetImageOperateMan()->GetTextureAssetFromJPEG(imgData, assetID, memcategoryID);
#line 130
                        XCORE_ASSERT(bOk);
                        mAssetID = assetID;

                        delete[] imgData.data;
                        mTransactionID = -1;
                    }
                }
                break;
            }
        }
        break;
    }
}

// 0x83800730
void FEOnlineJPEGTexture::OnMessage(const Sk8::Net::Ptr<Sk8::Net::Message> &message, __int64 srcId)
{
}

// 0x83800740
FEMediaBrowserJPEGTextureFromAsset::FEMediaBrowserJPEGTextureFromAsset(assman::cAssetID assetId, float width, float height)
: FEDynamicTexture(assetId, width, height)
{
}

// 0x83800798
FEMediaBrowserJPEGTextureFromAsset::FEMediaBrowserJPEGTextureFromAsset(assman::cAssetID assetId, float width, float height, rw::math::vpu::Vector2 uv0, rw::math::vpu::Vector2 uv1, rw::math::vpu::Vector2 uv2, rw::math::vpu::Vector2 uv3)
: FEDynamicTexture(assetId, width, height, uv0, uv1, uv2, uv3)
{
}

// 0x83800868
FEMediaBrowserJPEGTextureFromAsset::~FEMediaBrowserJPEGTextureFromAsset()
{
    Unload();
}

/// Nothing to load: the asset is loaded by its owner.
// 0x838008A8
void FEMediaBrowserJPEGTextureFromAsset::Load()
{
}

// 0x838008B0
void FEMediaBrowserJPEGTextureFromAsset::Unload()
{
    UnloadAsset();
}

// 0x838008D8
FEMediaBrowserJPEGTextureFromFile::FEMediaBrowserJPEGTextureFromFile(const char *filename, float width, float height)
: FEDynamicTexture(width, height)
{
    rw::core::stdc::StringnCopy(mFilename, filename, sizeof(mFilename));
}

// 0x83800940
FEMediaBrowserJPEGTextureFromFile::~FEMediaBrowserJPEGTextureFromFile()
{
    Unload();
}

/**
  \brief Decodes the JPEG file mFilename into FE memory and makes the texture asset of it (once).
*/
// 0x83800980
void FEMediaBrowserJPEGTextureFromFile::Load()
{
    if (mAssetID == assman::kNullAssetID)
    {
        xcore::MemCategoryID memcategoryID;
        memcategoryID = kMemCategory_FE;
        xcore::Allocator &allocator = TheXAllocator::Get().GetCoreAllocator(memcategoryID);

        JPEG::tImageData imgData;
        JPEG::ReadJPEG(mFilename, imgData, allocator, true);

        assman::cAssetID assetID;
        bool bOk = Sk8::Render::RenderMan::Get()->GetImageOperateMan()->GetTextureAssetFromJPEG(imgData, assetID, memcategoryID);
#line 214
        XCORE_ASSERT(bOk);
        mAssetID = assetID;

        XCORE_PRINT("FE", "Load %s: width=%d height=%d mAssetId=%x\n", mFilename, imgData.width, imgData.height, mAssetID);

        delete[] imgData.data;
    }
}

// 0x83800AD0
void FEMediaBrowserJPEGTextureFromFile::Unload()
{
    UnloadAsset();
}

// 0x83800AF8
FEMediaBrowserJPEGTextureFromImage::FEMediaBrowserJPEGTextureFromImage(JPEG::tImageData *image, float width, float height)
: FEDynamicTexture(width, height)
{
    mImageData = image;
}

// 0x83800B58
FEMediaBrowserJPEGTextureFromImage::~FEMediaBrowserJPEGTextureFromImage()
{
    Unload();
}

/**
  \brief Makes the texture asset of the decoded image mImageData (once); the image stays its owner's.
*/
// 0x83800B98
void FEMediaBrowserJPEGTextureFromImage::Load()
{
    if (mAssetID == assman::kNullAssetID)
    {
        xcore::MemCategoryID memcategoryID = kMemCategory_FE;

        assman::cAssetID assetID;
        bool bOk = Sk8::Render::RenderMan::Get()->GetImageOperateMan()->GetTextureAssetFromJPEG(*mImageData, assetID, memcategoryID);
#line 252
        XCORE_ASSERT(bOk);
        mAssetID = assetID;

        XCORE_PRINT("FE", "Load: width=%d height=%d mAssetId=%x\n", mImageData->width, mImageData->height, mAssetID);
    }
}

// 0x83800CA0
void FEMediaBrowserJPEGTextureFromImage::Unload()
{
    UnloadAsset();
}

// 0x83800CC8
FEOnlineViewJPEGTexture::FEOnlineViewJPEGTexture(void *pictureBuffer, unsigned int size, float width, float height)
: FEDynamicTexture(width, height), mpBuffer(pictureBuffer), mSize(size)
{
}

/// Frees the texture and the online back end's downloaded photo buffer (mpBuffer).
// 0x83800D38
FEOnlineViewJPEGTexture::~FEOnlineViewJPEGTexture()
{
    Unload();

    Sk8::BE::OnlineBackEnd *onlineBackEnd = (Sk8::BE::OnlineBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_ONLINE);
    onlineBackEnd->GetDownloadToViewPhoto()->ReleaseBuffer();
}

/**
  \brief Decodes the JPEG in mpBuffer into FE memory and makes the texture asset of it. Unlike the other
         textures it does not check for an already loaded asset.
*/
// 0x83800DA0
void FEOnlineViewJPEGTexture::Load()
{
    xcore::MemCategoryID memcategoryID;
    memcategoryID = kMemCategory_FE;
    xcore::Allocator &allocator = TheXAllocator::Get().GetCoreAllocator(memcategoryID);

    JPEG::tImageData imgData;
    JPEG::ReadJPEG((const char *)mpBuffer, mSize, imgData, allocator, true);

    assman::cAssetID assetID;
    bool bOk = Sk8::Render::RenderMan::Get()->GetImageOperateMan()->GetTextureAssetFromJPEG(imgData, assetID, memcategoryID);
#line 298
    XCORE_ASSERT(bOk);
    mAssetID = assetID;

    XCORE_PRINT("FE", "Load from memory: width=%d height=%d mAssetId=%x\n", imgData.width, imgData.height, mAssetID);

    delete[] imgData.data;
}

// 0x83800ED0
void FEOnlineViewJPEGTexture::Unload()
{
    UnloadAsset();
}

// 0x83800EF8
FrontEndPicture::FrontEndPicture()
{
    Reset();
}

// 0x83800F58
FrontEndPicture::~FrontEndPicture()
{
    Reset();
}

// 0x83800FA0
void FrontEndPicture::Initialize()
{
}

// 0x83800FA8
void FrontEndPicture::Shutdown()
{
}

// 0x83800FB0
void FrontEndPicture::HandleOverlayReady()
{
}

// 0x83800FB8
void FrontEndPicture::Update(unsigned int dT)
{
}

/**
  \brief Draws the picture an Apt placeholder asks for: the number in its target name is the 1-based
         position in the current view.
  \param dT           Unused.
  \param view_matrix  Transform of the placeholder.
  \param target       Name of the placeholder (e.g. "thumb3").
*/
// 0x83800FC8
void FrontEndPicture::Render(unsigned int dT, const rw::math::vpu::Matrix44 &view_matrix, char *target)
{
    int index = GetParseIndex(target) - 1;
    if (index + mCurViewStartIndex < GetNumPictures())
    {
        FEDynamicTexture *tex = mTextures[index + mCurViewStartIndex];
        if (tex->GetAssetID() != assman::kNullAssetID)
        {
            rw::math::vpu::Vector2 center_point(tex->GetWidth() / 2.0f, tex->GetHeight() / 2.0f);
            RenderAsset(center_point, view_matrix, tex->GetWidth(), tex->GetHeight(), GetAsset(tex->GetAssetID()), tex->GetUV());
        }
    }
}

/**
  \brief The number at the end of a name: the last run of digits in str.
  \param str  The name.
  \return     Its value; the binary passes NULL to atoi when str has no digit (kept).
*/
// 0x83801138
int FrontEndPicture::GetParseIndex(char *str)
{
    bool inIntSeries = false;
    char *lastIndexPtr = NULL;

    while (*str != '\0')
    {
        if (IsNumeric(*str))
        {
            if (!inIntSeries)
            {
                lastIndexPtr = str;
                inIntSeries = true;
            }
        }
        else
        {
            inIntSeries = false;
        }

        str++;
    }

    return atoi(lastIndexPtr);
}

// 0x838011D8
bool FrontEndPicture::IsNumeric(char c)
{
    return c >= '0' && c <= '9';
}

/**
  \brief The texture asset of an asset ID, or missingtexture.Texture when it is not in the registry.
  \param assetId  The asset.
  \return         The texture asset.
*/
// 0x83801220
tGameTextureAsset *FrontEndPicture::GetAsset(assman::cAssetID assetId)
{
    tGameTextureAsset *asset = TheGameAssetManager::Get().GetRegistryObject<tGameTextureAsset>(assetId);

    if (asset == NULL)
    {
        asset = TheGameAssetManager::Get().GetRegistryObject<tGameTextureAsset>(assman::cAssetID("missingtexture.Texture"));
    }

    return asset;
}

/**
  \brief Draws a textured quad of width x height centred on the placeholder's origin.
  \param center       Unused (the quad is centred by GrabVerts).
  \param view_matrix  Transform of the quad.
  \param width        Width of the quad.
  \param height       Height of the quad.
  \param asset        The texture.
  \param pUV          The four corner UVs.
*/
// 0x838012A0
void FrontEndPicture::RenderAsset(rw::math::vpu::Vector2 center, const rw::math::vpu::Matrix44 &view_matrix, float width, float height, tGameTextureAsset *asset, const rw::math::vpu::Vector2 *pUV)
{
    rw::math::vpu::Vector4 verts[4];
    GrabVerts(verts, -(width / 2.0f), -(height / 2.0f), width, height);

    for (int i = 0; i < 4; i++)
    {
        verts[i] = verts[i] * view_matrix;
    }

    Sk8::Render::SimpleDraw::Draw_QuadListTextured(4, verts, pUV, asset->mTexture, xcore::tRGBA(1.0f, 1.0f, 1.0f, 1.0f));
}

/**
  \brief The four corners of a rectangle, in the order top left, top right, bottom right, bottom left.
  \param verts  Receives the corners (z 0, w 1).
  \param left   Left edge.
  \param top    Top edge.
  \param width  Width.
  \param heigh  Height.
*/
// 0x83801428
void FrontEndPicture::GrabVerts(rw::math::vpu::Vector4 *verts, float left, float top, float width, float heigh)
{
    for (int i = 0; i < 4; i++)
    {
        // Bits 1 and 0 of 12 >> i (12, 6, 3, 1) are the corner's x and y: (0,0), (1,0), (1,1), (0,1).
        int c = 12 >> i;
        float ix = (float)((c & 2) >> 1);
        float iy = (float)(c & 1);

        verts[i].SetX(left + width * ix);
        verts[i].SetY(top + heigh * iy);
        verts[i].SetZ(0.0f);
        verts[i].SetW(1.0f);
    }
}

/**
  \brief Rotates the corners about (-rot_offset_x, -rot_offset_y), scales them by zoom and moves them to
         the screen position.
  \param verts         The four corners (x and y changed).
  \param screen_x      Screen x.
  \param screen_y      Screen y.
  \param rot           Rotation in radians.
  \param rot_offset_x  X offset added before the rotation.
  \param rot_offset_y  Y offset added before the rotation.
  \param zoom          Scale.
*/
// 0x83801568
void FrontEndPicture::PositionVertsOnScreen(rw::math::vpu::Vector4 *verts, float screen_x, float screen_y, float rot, float rot_offset_x, float rot_offset_y, float zoom)
{
    for (int i = 0; i < 4; i++)
    {
        float x = rw::math::vpu::Cos(rot) * ((verts[i].GetX() + rot_offset_x) * zoom) - rw::math::vpu::Sin(rot) * ((verts[i].GetY() + rot_offset_y) * zoom) + screen_x;
        float y = rw::math::vpu::Sin(rot) * ((verts[i].GetX() + rot_offset_x) * zoom) + rw::math::vpu::Cos(rot) * ((verts[i].GetY() + rot_offset_y) * zoom) + screen_y;

        verts[i].SetX(x);
        verts[i].SetY(y);
    }
}

/**
  \brief Shows viewSize pictures at a time and loads the ones in view.
  \param viewSize  Pictures in view.
*/
// 0x83801828
void FrontEndPicture::Setup(int viewSize)
{
    mViewSize = viewSize;
    // The binary passes the line the macro call ends on (476).
#line 475
    XCORE_ASSERT_MSG(mViewSize <= kMaxViewSize, "YOU ARE LOADING WAY MORE PICTURES THEN YOU SHOULD BE\n"
                                                "\t - to save loading time when using thumbnail screens ALL thumbnails are now resident in memory, as we SHOULD NEVER load more then 30 thumnbails - Glen K");

    ReloadViewableTextures();
}

/**
  \brief Deletes every picture and empties the view.
*/
// 0x838018A0
void FrontEndPicture::Reset()
{
    while (!mTextures.empty())
    {
        delete mTextures.back();
        mTextures.pop_back();
    }

    mViewSize = 0;
    mCurViewStartIndex = 0;
}

/// Loads the pictures in view.
// 0x83801958
void FrontEndPicture::ReloadViewableTextures()
{
    for (int i = 0; i < mViewSize && mCurViewStartIndex + i < GetNumPictures(); i++)
    {
        mTextures[mCurViewStartIndex + i]->Load();
    }
}

/**
  \brief Scrolls the view by offset pictures. Only the start index changes: the loops over the pictures
         that leave and enter the view are empty or only call GetNumPictures in the binary (their unload
         and load code is gone; all thumbnails stay resident, see Setup).
  \param offset  Pictures to scroll (negative: back).
*/
// 0x83801A10
void FrontEndPicture::MoveView(int offset)
{
    if (offset > 0)
    {
        for (int i = 0; i < offset; i++)
        {
            GetNumPictures();
        }

        for (int i = 0; i < offset; i++)
        {
        }

        mCurViewStartIndex += offset;
#line 528
        XCORE_ASSERT(mCurViewStartIndex < GetNumPictures());
    }
    else if (offset < 0)
    {
        offset = -offset;
        mCurViewStartIndex -= offset;
#line 534
        XCORE_ASSERT(mCurViewStartIndex >= 0);

        for (int i = 0; i < offset; i++)
        {
        }

        for (int i = 0; i < offset; i++)
        {
            GetNumPictures();
        }
    }
}

} // namespace FE
} // namespace Sk8
