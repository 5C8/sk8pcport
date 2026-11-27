// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Render::cImageOperateMan: makes textures from JPEG images and back (through the RenderWare image
/// operations), keeps the texture resources it allocates by asset id and frees them when their assets
/// are unloaded (ImageOperateUnloadCallback).

#ifndef RENDER_IMAGEOPERATEMAN_H
#define RENDER_IMAGEOPERATEMAN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "renderman.h"
#include "assman/assetloader.h"
#include "EASTL/fixed_hash_map.h"
#include "rw/graphics/imageoperate/image.h"   // Image::Format (ChoseImageFormatFromTextureFormat)
#include "scaffold/core/memory/memcategories.h"
#include "xcore/impl/memory.h"

namespace JPEG {

struct tImageData;

} // namespace JPEG

namespace rw {
namespace graphics {
namespace imageoperate {

class IConverterFactory;
class IReaderFactory;
class IWriterFactory;

} // namespace imageoperate
} // namespace graphics
} // namespace rw

namespace Sk8 {
namespace Render {

class ImageOperateUnloadCallback;

/// The image operation manager (RenderMan::GetImageOperateMan): the RenderWare image reader, writer
/// and converter factories, and up to kMaxTexResources texture resources by asset id.
class cImageOperateMan
{
public:
    enum
    {
        kMaxTexResources = 64,
        kTexResourcesHashTableSize = 64,
    };

    typedef eastl::fixed_hash_map<assman::cAssetID,rw::Resource,64,64,0,eastl::hash<assman::cAssetID>,eastl::equal_to<assman::cAssetID>,0,eastl::allocator> tTexResourceHashMap;
private:
    unsigned int mTextureCount;
    static ImageOperateUnloadCallback mUnloadCallback;
    rw::graphics::imageoperate::IReaderFactory *mReaderFactory;
    rw::graphics::imageoperate::IWriterFactory *mWriterFactory;
    rw::graphics::imageoperate::IConverterFactory *mConverterFactory;
    eastl::fixed_hash_map<assman::cAssetID,rw::Resource,64,64,0,eastl::hash<assman::cAssetID>,eastl::equal_to<assman::cAssetID>,0,eastl::allocator> mTexResourceHashMap;

public:
    cImageOperateMan();

    ~cImageOperateMan();

    void DoTest();

    bool GetTextureFromJPEG(const JPEG::tImageData &jpgData, renderengine::Texture **ppTexture, rw::Resource &texResource, const xcore::MemCategoryID memcategoryID);

    bool GetTextureAssetFromJPEG(const JPEG::tImageData &jpgImage, assman::cAssetID &assetID, const xcore::MemCategoryID memcategoryID);

    bool ResizeJPEG(const JPEG::tImageData &jpgImageIn, JPEG::tImageData &jpgImageOut);

    bool CopyJPEGToTexture(const JPEG::tImageData &jpgIn, renderengine::Texture *pTex);

    bool BlendTexturesWithoutAllocate(renderengine::Texture *pTexBase, renderengine::Texture *pTexDetail, renderengine::Texture *ppTexBlend, unsigned int iX, unsigned int iY);

    bool CloneTextureWithoutCopy(renderengine::Texture *pTexSrc, renderengine::Texture **ppTexClone, rw::Resource &texResource);

    bool FreeTexResource(assman::cAssetID assetID, const xcore::MemCategoryID memcategoryID);

private:
    bool AddTextureToAssetManager(renderengine::Texture *pTex, assman::cAssetID &assetID);

    bool CopyHighestMipTextureDataONPS3TEXTUREISLINEAR(renderengine::Texture *pTexSrc, renderengine::Texture *pTexDest);

    bool LockTexture(renderengine::Texture *pTex, renderengine::Texture::Locked &locked, bool bWrite);

    bool GetImageFromJPEG(const JPEG::tImageData &jpgImage, rw::graphics::imageoperate::Image &image);

    bool GetJPEGFromImage(const rw::graphics::imageoperate::Image &image, JPEG::tImageData &jpgImage);

    bool CopyJPEGBufferToTextureBuffer(const JPEG::tImageData &jpgData, renderengine::Texture *pTex);

    bool GetImageFromTexture(renderengine::Texture *pTex, rw::graphics::imageoperate::Image &image, renderengine::Texture::Locked &locked, bool bWrite);

    bool CopyImageToTexture(rw::graphics::imageoperate::Image &image, renderengine::Texture **ppTex, rw::Resource &texResource, const xcore::MemCategoryID memcategoryID);

    bool CopyImageToTextureWithoutAllocate(rw::graphics::imageoperate::Image &image, renderengine::Texture *ppTex);

    bool CreateTextureFromImage(renderengine::Texture **ppTex, rw::graphics::imageoperate::Image &image, rw::Resource &texResource, const xcore::MemCategoryID memcategoryID);
};

/// Unload callback of the textures cImageOperateMan registered as assets: frees the texture's
/// resource when its asset is unloaded.
class ImageOperateUnloadCallback : public assman::cAssetRequestPollCallback
{
public:
    // 0x82EF89F0
#line 127
    ImageOperateUnloadCallback() { assman::cAssetRequestPollCallback(); } // builds and destroys a temporary base, as the binary does
    virtual ~ImageOperateUnloadCallback() {} // 0x82EE74B8

protected:
    // 0x82F291D0
    virtual void OnComplete(assman::cAssetID assetID)
#line 132
    {
        RenderMan::Get()->GetImageOperateMan()->FreeTexResource(assetID, kMemCategory_Render);
    }
};

rw::graphics::imageoperate::Image::Format ChoseImageFormatFromTextureFormat(renderengine::Texture *pTex);

unsigned int CeilPow2(unsigned int v);

} // namespace Render
} // namespace Sk8

#endif // RENDER_IMAGEOPERATEMAN_H
