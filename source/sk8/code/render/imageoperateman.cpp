// (c) Electronic Arts. All Rights Reserved.
/// \file
/// cImageOperateMan: imageoperate on textures and JPEG images, and textures registered as assets.

#include "imageoperateman.h"
#include "imageoperatefilters.h"
#include "jpeg.h"
#include "renderman.h"
#include "simpledraw.h"
#include "assets/gameassetmanager.h"
#include "assets/gameassets.h"
#include "render/materials/gameeffects.h"
#include "receffects/stateman.h"
#include "renderengine/imageoptexturehelper.h"
#include "renderengine/texture.h"
#include "renderengine/textureformatinfo.h"
#include "rw/graphics/imageoperate/convert.h"
#include "rw/graphics/imageoperate/defaultconverterfactory.h"
#include "rw/graphics/imageoperate/defaultreaderfactory.h"
#include "rw/graphics/imageoperate/defaultwriterfactory.h"
#include "rw/graphics/imageoperate/detail/image_inl.h"
#include "rw/graphics/imageoperate/detail/imagedescriptor_inl.h"
#include "rw/graphics/imageoperate/manager.h"
#include "scaffold/singletons/thexallocator.h"

typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > TheGameAssetManager;
namespace Sk8 {
namespace Render {
ImageOperateUnloadCallback cImageOperateMan::mUnloadCallback;
// 0x82F39BD0: imageoperate with the render category's allocator and the default factories.
cImageOperateMan::cImageOperateMan() : mTextureCount(0)
{
    rw::graphics::imageoperate::Manager::Options options;
    options.SetAllocator(&TheXAllocator::Get().GetResourceAllocator(kMemCategory_Render));
    mReaderFactory = new (kMemCategory_Render, "imageoperate::DefaultReaderFactory", EA::Allocator::MEM_PERM) rw::graphics::imageoperate::DefaultReaderFactory;
    options.SetReaderFactory(mReaderFactory);
    mWriterFactory = new (kMemCategory_Render, "imageoperate::DefaultWriterFactory", EA::Allocator::MEM_PERM) rw::graphics::imageoperate::DefaultWriterFactory;
    options.SetWriterFactory(mWriterFactory);
    mConverterFactory = new (kMemCategory_Render, "imageoperate::DefaultConverterFactory", EA::Allocator::MEM_PERM) rw::graphics::imageoperate::DefaultConverterFactory;
    options.SetConverterFactory(mConverterFactory);
    const bool bOK = rw::graphics::imageoperate::Manager::Initialize(options);
    XCORE_ASSERT(bOK);
}
// 0x82F36500
cImageOperateMan::~cImageOperateMan()
{
    rw::graphics::imageoperate::Manager::Release();
    delete mConverterFactory;   mConverterFactory = NULL;
    delete mWriterFactory;      mWriterFactory = NULL;
    delete mReaderFactory;      mReaderFactory = NULL;
}

/** \brief Debug test: blends test textures and draws them and the results on screen. */
// 0x82F31A70
void cImageOperateMan::DoTest()
{
    GfxMan->SetCurrentCameraIndex(CAMERAIDX_ORTHO_SCREENSPACE);

    // Test textures: a base and a detail to blend onto it, as linear and as DXT textures.
    char linBase[] = "cac_male_face_00_cauc_light.Texture";
    char linDetail[] = "beard_magnum_brown.Texture";
    char dxtBase[] = "dxt_cac_male_face_00_cauc_light.Texture";
    char dxtDetail[] = "dxt_beard_magnum_brown.Texture";

    tGameTextureAsset *pTexAssetLinBase = TheGameAssetManager::Get().GetRegistryObject<tGameTextureAsset>(linBase);
    tGameTextureAsset *pTexAssetLinDetail = TheGameAssetManager::Get().GetRegistryObject<tGameTextureAsset>(linDetail);
    tGameTextureAsset *pTexAssetDxtBase = TheGameAssetManager::Get().GetRegistryObject<tGameTextureAsset>(dxtBase);
    tGameTextureAsset *pTexAssetDxtDetail = TheGameAssetManager::Get().GetRegistryObject<tGameTextureAsset>(dxtDetail);




    XCORE_ASSERT(pTexAssetLinBase);
    XCORE_ASSERT(pTexAssetLinDetail);
    XCORE_ASSERT(pTexAssetDxtBase);
    XCORE_ASSERT(pTexAssetDxtDetail);

    renderengine::Texture *pTexLinBase = pTexAssetLinBase->mTexture;
    renderengine::Texture *pTexLinDetail = pTexAssetLinDetail->mTexture;
    renderengine::Texture *pTexDxtBase = pTexAssetDxtBase->mTexture;
    renderengine::Texture *pTexDxtDetail = pTexAssetDxtDetail->mTexture;
    renderengine::Texture *pTexLinTarget = NULL;
    renderengine::Texture *pTexDxtTarget = NULL;

    XCORE_ASSERT(pTexLinBase);
    XCORE_ASSERT(pTexLinDetail);
    XCORE_ASSERT(pTexDxtBase);
    XCORE_ASSERT(pTexDxtDetail);

    // The blend targets: textures shaped like the details, blended into in place.
    rw::Resource texResourceBlendLin;
    rw::Resource texResourceBlendDXT;

    bool bOK = CloneTextureWithoutCopy(pTexLinDetail, &pTexLinTarget, texResourceBlendLin);

    XCORE_ASSERT(bOK);
    bOK = CloneTextureWithoutCopy(pTexDxtDetail, &pTexDxtTarget, texResourceBlendDXT);
    XCORE_ASSERT(bOK);

    bOK = BlendTexturesWithoutAllocate(pTexLinBase, pTexLinDetail, pTexLinTarget, 0, 0);
    XCORE_ASSERT(bOK);
    bOK = BlendTexturesWithoutAllocate(pTexDxtBase, pTexDxtDetail, pTexDxtTarget, 0, 0);
    XCORE_ASSERT(bOK);

    // Screen positions of the quads: the base at (left, bottom), its mip levels 2 and 3 above it,
    // side by side; the blended textures are drawn offsetX to the right of them.
    static float bottom = 10.0f;
    static float offsetY = 300.0f;
    static float top = bottom + offsetY;
    static float left = 40.0f;
    static float offsetX = 600.0f;
    static float right = left + offsetX;

    static float offsetMip2Y = 150.0f;
    static float offsetMip2X = 300.0f;
    static float leftMip2 = left;
    static float bottomMip2 = top;
    static float topMip2 = offsetMip2Y + bottomMip2;
    static float rightMip2 = offsetMip2X + leftMip2;

    static float offsetMip3Y = 75.0f;
    static float offsetMip3X = 150.0f;
    static float leftMip3 = rightMip2;
    static float bottomMip3 = bottomMip2;
    static float topMip3 = offsetMip3Y + bottomMip3;
    static float rightMip3 = offsetMip3X + leftMip3;

    rw::math::vpu::Vector4 verts[4] = {
        rw::math::vpu::Vector4(left, bottom, 0.0f, 1.0f), rw::math::vpu::Vector4(right, bottom, 0.0f, 1.0f),
        rw::math::vpu::Vector4(right, top, 0.0f, 1.0f), rw::math::vpu::Vector4(left, top, 0.0f, 1.0f)};
    rw::math::vpu::Vector4 vertsMip2[4] = {
        rw::math::vpu::Vector4(leftMip2, bottomMip2, 0.0f, 1.0f), rw::math::vpu::Vector4(rightMip2, bottomMip2, 0.0f, 1.0f),
        rw::math::vpu::Vector4(rightMip2, topMip2, 0.0f, 1.0f), rw::math::vpu::Vector4(leftMip2, topMip2, 0.0f, 1.0f)};
    rw::math::vpu::Vector4 vertsMip3[4] = {
        rw::math::vpu::Vector4(leftMip3, bottomMip3, 0.0f, 1.0f), rw::math::vpu::Vector4(rightMip3, bottomMip3, 0.0f, 1.0f),
        rw::math::vpu::Vector4(rightMip3, topMip3, 0.0f, 1.0f), rw::math::vpu::Vector4(leftMip3, topMip3, 0.0f, 1.0f)};
    const rw::math::vpu::Vector2 uv[4] = {
        rw::math::vpu::Vector2(0.0f, 0.0f), rw::math::vpu::Vector2(1.0f, 0.0f), rw::math::vpu::Vector2(1.0f, 1.0f),
        rw::math::vpu::Vector2(0.0f, 1.0f)};


















    // Opaque, unblended, no depth test while the quads are drawn (restored on return).
    cStateHandle<cRasterizerStateDefinition,renderengine::RasterizerState>::AutoSetAndRestore rasterizerState(States::RasterizerState_Solid);
    cStateHandle<cDepthStateDefinition,renderengine::DepthStencilState>::AutoSetAndRestore depthState(States::ZTestDisable_ZWriteEnable);
    cStateHandle<cBlendStateDefinition,renderengine::BlendState>::AutoSetAndRestore blendState(States::AlphaBlendDisabled_AlphaTestDisabled);
    // The DXT base and its mip levels...
    SimpleDraw::Draw_QuadListTextured(4, verts, uv, pTexDxtBase, xcore::tRGBA::kWhite);
    SimpleDraw::Draw_QuadListTextured(4, vertsMip2, uv, pTexDxtBase, xcore::tRGBA::kWhite);
    SimpleDraw::Draw_QuadListTextured(4, vertsMip3, uv, pTexDxtBase, xcore::tRGBA::kWhite);

    for (unsigned int i = 0; i < 4; ++i)
    {
        verts[i].SetX(verts[i].GetX() + offsetX);
        vertsMip2[i].SetX(vertsMip2[i].GetX() + offsetX);
        vertsMip3[i].SetX(vertsMip3[i].GetX() + offsetX);
    }
    // ...and the DXT blend result next to them.
    SimpleDraw::Draw_QuadListTextured(4, verts, uv, pTexDxtTarget, xcore::tRGBA::kWhite);
    SimpleDraw::Draw_QuadListTextured(4, vertsMip2, uv, pTexDxtTarget, xcore::tRGBA::kWhite);
    SimpleDraw::Draw_QuadListTextured(4, vertsMip3, uv, pTexDxtTarget, xcore::tRGBA::kWhite);


    if (pTexLinTarget != NULL)
    {
        pTexLinTarget->Release();
        TheXAllocator::Get().GetResourceAllocator(kMemCategory_Render).Free(texResourceBlendLin);
    }
    if (pTexDxtTarget != NULL)
    {
        pTexDxtTarget->Release();
        TheXAllocator::Get().GetResourceAllocator(kMemCategory_Render).Free(texResourceBlendDXT);
    }
}



















































/**
  \brief The imageoperate format a texture's images are converted to: A8R8G8B8 for A8R8G8B8
         textures, DXT5 for DXT5 ones (tiled or linear), else none.
*/
// 0x82EEB470
rw::graphics::imageoperate::Image::Format ChoseImageFormatFromTextureFormat(renderengine::Texture *pTex)
{
    renderengine::Texture::Parameters params;
    pTex->GetParameters(params);

    const renderengine::PixelFormat format = params.GetFormat();
    if ((format == renderengine::PIXELFORMAT_A8R8G8B8) || (format == renderengine::PIXELFORMAT_LIN_A8R8G8B8))
    {
        return rw::graphics::imageoperate::Image::FORMAT_A8R8G8B8;
    }
    if ((format == renderengine::PIXELFORMAT_DXT5) || (format == renderengine::PIXELFORMAT_LIN_DXT5))
    {
        return rw::graphics::imageoperate::Image::FORMAT_DXT5;
    }
    return rw::graphics::imageoperate::Image::FORMAT_NA;
}




/**
  \brief Blends a detail texture onto a base texture into an existing texture (with mip levels,
         in that texture's format).
  \param ppTexBlend  The texture that receives the blend.
  \param iX, iY      Where the detail goes on the base.
*/
// 0x82F205C8
bool cImageOperateMan::BlendTexturesWithoutAllocate(renderengine::Texture *pTexBase, renderengine::Texture *pTexDetail,
                                                    renderengine::Texture *ppTexBlend, unsigned int iX, unsigned int iY)
{
    rw::graphics::imageoperate::Image imgBaseDetail[2];
    rw::graphics::imageoperate::Image imgBlend;
    rw::graphics::imageoperate::Image imgBlendMips;
    rw::graphics::imageoperate::Image imgBlendDXT;
    renderengine::Texture::Locked lockedBase;
    renderengine::Texture::Locked lockedDetail;

    bool bOK = GetImageFromTexture(pTexBase, imgBaseDetail[0], lockedBase, false);


    XCORE_ASSERT(bOK);

    bOK = GetImageFromTexture(pTexDetail, imgBaseDetail[1], lockedDetail, false);
    XCORE_ASSERT(bOK);

    ApplyBlendFilter_ConvertBaseDetail(imgBaseDetail, 2, imgBlend, iX, iY);
    ApplyMipmapsCreate(&imgBlend, 1, imgBlendMips);
    ConvertImageFormat(&imgBlendMips, imgBlendDXT, ChoseImageFormatFromTextureFormat(ppTexBlend));

    bOK = CopyImageToTextureWithoutAllocate(imgBlendDXT, ppTexBlend);




    XCORE_ASSERT(bOK);

    pTexBase->Unlock(lockedBase);
    pTexDetail->Unlock(lockedDetail);
    rw::graphics::imageoperate::Image::DestroyBuffers(imgBlend, NULL);
    rw::graphics::imageoperate::Image::DestroyBuffers(imgBlendMips, NULL);
    rw::graphics::imageoperate::Image::DestroyBuffers(imgBlendDXT, NULL);
    return bOK;
}



/** \brief Creates a texture like pTexSrc (pixels not copied); texResource receives its memory. */
// 0x82F10100
bool cImageOperateMan::CloneTextureWithoutCopy(renderengine::Texture *pTexSrc, renderengine::Texture **ppTexClone, rw::Resource &texResource)
{
    renderengine::Texture::Parameters texParams;
    pTexSrc->GetParameters(texParams);

    const rw::ResourceDescriptor rd = renderengine::Texture::GetResourceDescriptor(texParams);
    texResource = TheXAllocator::Get().GetResourceAllocator(kMemCategory_Render).Allocate(rd, NULL);

    renderengine::Texture *pTexClone = renderengine::Texture::Initialize(texResource, texParams);
    *ppTexClone = pTexClone;
    return pTexClone != NULL;
}






/// True when x is a power of two (or 0).
// 0x82EEB560
static bool IsPow2(int x)
{
    return ((x - 1) & x) == 0;
}
/** \brief A 2D texture for image (size, mip levels, format; linear unless both sides are powers of 2). */
// 0x82F10228
bool cImageOperateMan::CreateTextureFromImage(renderengine::Texture **ppTex, rw::graphics::imageoperate::Image &image,
                                              rw::Resource &texResource, const xcore::MemCategoryID memcategoryID)
{
    renderengine::Texture::Parameters texParams;
    texParams.SetType(renderengine::Texture::TYPE_2D);
    texParams.SetFlags(0);
    texParams.SetWidth(image.GetWidth());
    texParams.SetHeight(image.GetHeight());
    texParams.SetDepth(0);
    texParams.SetMipLevels(image.GetNumMipmapLevels());

    // Textures whose sides are not both powers of two are linear.
    const bool bPow2 = IsPow2(image.GetWidth()) && IsPow2(image.GetHeight());
    renderengine::TextureFormatInfo::TextureFormatMode textureFormatMode = renderengine::TextureFormatInfo::TEXTUREFORMAT_DEFAULT;
    if (!bPow2)
        textureFormatMode = renderengine::TextureFormatInfo::TEXTUREFORMAT_LINEAR;
    texParams.SetFormat(renderengine::TextureFormatInfo::ConvertImageFormatToTexturePixelFormat(image.GetFormat(), textureFormatMode));

    const rw::ResourceDescriptor rd = renderengine::Texture::GetResourceDescriptor(texParams);
    texResource = TheXAllocator::Get().GetResourceAllocator(memcategoryID).Allocate(rd, NULL);

    renderengine::Texture *pTex = renderengine::Texture::Initialize(texResource, texParams);
    *ppTex = pTex;
    return pTex != NULL;
}














/**
  \brief Locks the top mip level of a texture for reading or writing.
*/
// 0x82EEB580
bool cImageOperateMan::LockTexture(renderengine::Texture *pTex, renderengine::Texture::Locked &locked, bool bWrite)
{
    return pTex->Lock(bWrite ? renderengine::Texture::LOCK_WRITE : renderengine::Texture::LOCK_READ, 0, 0, locked);
}








/**
  \brief Locks a texture's top mip level and points an image at its pixels (one mip level, the
         texture's size, pitch and format).
  \param locked  Receives the lock; the caller unlocks.
*/
// 0x82EEB5B8
bool cImageOperateMan::GetImageFromTexture(renderengine::Texture *pTex, rw::graphics::imageoperate::Image &image,
                                           renderengine::Texture::Locked &locked, bool bWrite)
{
    renderengine::Texture::Parameters texParams;
    pTex->GetParameters(texParams);

    const bool bLocked = LockTexture(pTex, locked, bWrite);



    XCORE_ASSERT(bLocked);

    image.SetPixelBuffer(locked.pixelData);

    rw::graphics::imageoperate::Image::Descriptor imageDescriptor;
    imageDescriptor.SetFormat(renderengine::TextureFormatInfo::ConvertTexturePixelFormatToImageFormat(texParams.GetFormat()));
    imageDescriptor.SetWidth(texParams.GetWidth());
    imageDescriptor.SetHeight(texParams.GetHeight());
    imageDescriptor.SetPitch(locked.stride);
    imageDescriptor.SetNumMipmapLevels(1);
    image.SetImageDescriptor(imageDescriptor);
    return true;
}



/**
  \brief Points an image at a JPEG image's pixels (32 bit A8R8G8B8).
*/
// 0x82EEB6F0
bool cImageOperateMan::GetImageFromJPEG(const JPEG::tImageData &jpgImage, rw::graphics::imageoperate::Image &image)
{
    image.SetPixelBuffer(jpgImage.data);

    rw::graphics::imageoperate::Image::Descriptor imageDescriptor;
    imageDescriptor.SetFormat(rw::graphics::imageoperate::Image::FORMAT_A8R8G8B8);
    imageDescriptor.SetWidth(jpgImage.width);
    imageDescriptor.SetHeight(jpgImage.height);
    imageDescriptor.SetPitch(jpgImage.rowpitch);
    image.SetImageDescriptor(imageDescriptor);
    return true;
}



/**
  \brief Points a JPEG image at an image's pixels (size and pitch of the image, 32 bits per pixel).
*/
// 0x82EEB798
bool cImageOperateMan::GetJPEGFromImage(const rw::graphics::imageoperate::Image &image, JPEG::tImageData &jpgImage)
{
    jpgImage.data = image.GetPixelBuffer();

    rw::graphics::imageoperate::Image::Descriptor imageDescriptor = image.GetImageDescriptor();
    jpgImage.width = imageDescriptor.GetWidth();
    jpgImage.height = imageDescriptor.GetHeight();
    jpgImage.rowpitch = imageDescriptor.GetPitch(0);
    jpgImage.bpp = 32;
    return true;
}



/// The smallest power of two not less than v.
// 0x82EEB8A0
unsigned int CeilPow2(unsigned int v)
{
    unsigned int mask = v - 1; // gets the bits below its highest set bit, one at a time
    while (((mask + 1) & mask) != 0)
        mask |= mask + 1;
    return mask + 1;
}
// 0x82F103F8
bool cImageOperateMan::ResizeJPEG(const JPEG::tImageData &jpgImageIn, JPEG::tImageData &jpgImageOut)
{
    rw::graphics::imageoperate::Image imageIn;
    rw::graphics::imageoperate::Image imageOut;

    bool bOK = GetImageFromJPEG(jpgImageIn, imageIn);



    XCORE_ASSERT(bOK);

    bOK = GetImageFromJPEG(jpgImageOut, imageOut);
    XCORE_ASSERT(bOK);

    ApplyResizeFilter_Bilinear(&imageIn, 1, imageOut);

    bOK = GetJPEGFromImage(imageOut, jpgImageOut);
    XCORE_ASSERT(bOK);
    return bOK;
}


/** \brief Creates a texture from a JPEG image. */
// 0x82F32880
bool cImageOperateMan::GetTextureFromJPEG(const JPEG::tImageData &jpgData, renderengine::Texture **ppTexture,
                                          rw::Resource &texResource, const xcore::MemCategoryID memcategoryID)
{
    rw::graphics::imageoperate::Image imgJPEG;

    bool bOK = GetImageFromJPEG(jpgData, imgJPEG);


    XCORE_ASSERT(bOK);

    bOK = CopyImageToTexture(imgJPEG, ppTexture, texResource, memcategoryID);
    XCORE_ASSERT(bOK);
    return bOK;
}
/** \brief Registers pTex as a texture asset named "imageoperate texture <n>"; assetID receives its ID. */
// 0x82F10528
bool cImageOperateMan::AddTextureToAssetManager(renderengine::Texture *pTex, assman::cAssetID &assetID)
{
    tGameTextureAsset *textureAsset = new (kMemCategory_Asset, "tGameTextureAsset", EA::Allocator::MEM_PERM) tGameTextureAsset;
    XCORE_ASSERT(textureAsset);
    textureAsset->mTexture = pTex;

    char textureName[64];
    sprintf(textureName, "imageoperate texture %d", mTextureCount++);
    assetID = assman::cAssetID(textureName);

    TheGameAssetManager::Get().AddRegistryAsset(assetID, kAssetType_Texture, textureAsset);
    // The binary keeps only the inlined RenderMan::Get assert of a statement whose result is unused.
    RenderMan::Get();
    return true;
}


/** \brief Copies the top mip level's pixels of pTexSrc to pTexDest (same size and format). */
// 0x82EEB8E0
bool cImageOperateMan::CopyHighestMipTextureDataONPS3TEXTUREISLINEAR(renderengine::Texture *pTexSrc,
                                                                     renderengine::Texture *pTexDest)
{
    renderengine::Texture::Locked lockedDest;
    renderengine::Texture::Locked lockedSrc;
    pTexDest->Lock(renderengine::Texture::LOCK_WRITE, 0, 0, lockedDest);
    pTexSrc->Lock(renderengine::Texture::LOCK_READ, 0, 0, lockedSrc);

    renderengine::Texture::Parameters texParamsSrc;
    renderengine::Texture::Parameters texParamsDest;
    pTexSrc->GetParameters(texParamsSrc);
    pTexDest->GetParameters(texParamsDest);

    XCORE_ASSERT(texParamsSrc.GetWidth() == texParamsDest.GetWidth());
    XCORE_ASSERT(texParamsSrc.GetHeight() == texParamsDest.GetHeight());
    XCORE_ASSERT(texParamsSrc.GetDepth() == texParamsDest.GetDepth());
    XCORE_ASSERT(texParamsSrc.GetFormat() == texParamsDest.GetFormat());

    memcpy(lockedDest.pixelData, lockedSrc.pixelData,
           renderengine::Texture::GetPixelDataSize(renderengine::Texture::TYPE_2D, texParamsDest.GetWidth(),
                                                   texParamsDest.GetHeight(), 0, texParamsDest.GetFormat(), 1, 0));

    pTexDest->Unlock(lockedDest);
    pTexSrc->Unlock(lockedSrc);
    return true;
}














/**
  \brief Copies a JPEG image into a texture: straight into its pixels when the texture is an
         A8R8G8B8 texture of the image's size, else through an image converted to the texture.
*/
// 0x82F32960
bool cImageOperateMan::CopyJPEGToTexture(const JPEG::tImageData &jpgIn, renderengine::Texture *pTex)
{
    renderengine::Texture::Parameters texParams;
    pTex->GetParameters(texParams);

    if ((texParams.GetWidth() == uint32_t(jpgIn.width)) && (texParams.GetHeight() == uint32_t(jpgIn.height)) &&
        (texParams.GetFormat() == renderengine::PIXELFORMAT_A8R8G8B8))
    {
        const bool bOK = CopyJPEGBufferToTextureBuffer(jpgIn, pTex);



        XCORE_ASSERT(bOK);
        return bOK;
    }

    rw::Resource texResource;
    rw::graphics::imageoperate::Image imgIn;

    bool bOK = GetImageFromJPEG(jpgIn, imgIn);
    XCORE_ASSERT(bOK);

    // pTex exists, so CopyImageToTexture converts into it and allocates nothing.
    bOK = CopyImageToTexture(imgIn, &pTex, texResource, kMemCategory_Render);


    XCORE_ASSERT(bOK);
    return bOK;
}


/** \brief Copies a JPEG image's pixels into an A8R8G8B8 texture of its size. */
// 0x82EEBAD0
bool cImageOperateMan::CopyJPEGBufferToTextureBuffer(const JPEG::tImageData &jpgData, renderengine::Texture *pTex)
{
    renderengine::Texture::Parameters texParams;
    pTex->GetParameters(texParams);
    using renderengine::PIXELFORMAT_A8R8G8B8; // the asserted expression names it unqualified
    XCORE_ASSERT(texParams.GetWidth() == uint32_t(jpgData.width));
    XCORE_ASSERT(texParams.GetHeight() == uint32_t(jpgData.height));
    XCORE_ASSERT(texParams.GetFormat() == PIXELFORMAT_A8R8G8B8);

    renderengine::Texture::Locked locked;
    pTex->Lock(renderengine::Texture::LOCK_WRITE, 0, 0, locked);
    memcpy(locked.pixelData, jpgData.data,
           renderengine::Texture::GetPixelDataSize(renderengine::Texture::TYPE_2D, texParams.GetWidth(),
                                                   texParams.GetHeight(), 0, texParams.GetFormat(),
                                                   texParams.GetMipLevels(), 0));
    pTex->Unlock(locked);
    return true;
}












/**
  \brief Creates a texture from a JPEG image and registers it as a texture asset; the texture's
         memory is kept by asset ID for FreeTexResource.
  \param assetID  Receives the asset ID.
*/
// 0x82F365D8
bool cImageOperateMan::GetTextureAssetFromJPEG(const JPEG::tImageData &jpgImage, assman::cAssetID &assetID,
                                               const xcore::MemCategoryID memcategoryID)
{
    renderengine::Texture *pTexJPEG = NULL;
    rw::Resource texResource;

    bool bOK = GetTextureFromJPEG(jpgImage, &pTexJPEG, texResource, memcategoryID);



    XCORE_ASSERT(bOK);

    bOK = AddTextureToAssetManager(pTexJPEG, assetID);
    XCORE_ASSERT(bOK);

    mTexResourceHashMap.insert(tTexResourceHashMap::value_type(assetID, texResource));
    return bOK;
}

/** \brief Frees the texture memory GetTextureAssetFromJPEG kept for assetID; false if unknown. */
// 0x82F20808
bool cImageOperateMan::FreeTexResource(assman::cAssetID assetID, const xcore::MemCategoryID memcategoryID)
{
    tTexResourceHashMap::iterator iter = mTexResourceHashMap.find(assetID);
    if (iter == mTexResourceHashMap.end())
    {
        xcore::ConsolePrintFunction("*** cImageOperateMan::FreeTexResource: can't find asset ID 0x%016I64x ***\n", assetID);
        return false;
    }

    TheXAllocator::Get().GetResourceAllocator(memcategoryID).Free(iter->second);
    mTexResourceHashMap.erase(assetID);
    return true;
}




/**
  \brief Copies an image into a texture, every mip level of the texture, endian swapped for the
         GPU: with no texture (*ppTex NULL) one is created for the image; else the image gets mip
         levels and the texture's format first (image then holds the converted copy).
  \param texResource  Receives the memory of a created texture.
*/
// 0x82F20908
bool cImageOperateMan::CopyImageToTexture(rw::graphics::imageoperate::Image &image, renderengine::Texture **ppTex,
                                          rw::Resource &texResource, const xcore::MemCategoryID memcategoryID)
{
    renderengine::Texture::Parameters texParams;
    rw::graphics::imageoperate::Image imgConvert;

    if (*ppTex == NULL)
    {
        const bool bOK = CreateTextureFromImage(ppTex, image, texResource, memcategoryID);







        XCORE_ASSERT(bOK);
        (*ppTex)->GetParameters(texParams);
    }
    else
    {
        rw::graphics::imageoperate::Image::Descriptor imageDesc;
        imageDesc = image.GetImageDescriptor();

        rw::graphics::imageoperate::Image imgMips;
        ApplyMipmapsCreate(&image, 1, imgMips);
        (*ppTex)->GetParameters(texParams);
        ConvertImageFormat(&imgMips, imgConvert,
                           renderengine::TextureFormatInfo::ConvertTexturePixelFormatToImageFormat(texParams.GetFormat()));
        rw::graphics::imageoperate::Image::DestroyBuffers(imgMips, NULL);
        image = imgConvert;
    }

    rw::graphics::imageoperate::Convert::EndianSwapPixelBuffer(image, rw::graphics::imageoperate::Convert::ENDIAN_TARGET);
    for (unsigned int mipLevel = 0; mipLevel < texParams.GetMipLevels(); ++mipLevel)
    {
        renderengine::CopyToTexture(*ppTex, image, mipLevel);
    }
    return true;
}










/**
  \brief Copies an image into every mip level of an existing texture.
*/
// 0x82EEBC38
bool cImageOperateMan::CopyImageToTextureWithoutAllocate(rw::graphics::imageoperate::Image &image,
                                                         renderengine::Texture *ppTex)
{
    renderengine::Texture::Parameters texParams;
    ppTex->GetParameters(texParams);

    for (unsigned int mipLevel = 0; mipLevel < texParams.GetMipLevels(); ++mipLevel)
    {
        renderengine::CopyToTexture(ppTex, image, mipLevel);
    }
    return true;
}

} // namespace Render
} // namespace Sk8
