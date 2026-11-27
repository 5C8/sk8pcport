// (c) Electronic Arts. All Rights Reserved.
/// \file
/// VideoRenderer_RwTexture and VideoRenderableOperations_RwTexture: rwmovie video rendered as three plane textures
/// (luminance and the two chroma planes) drawn through the "vp6" shader.

#include "videorenderer_rwtexture.hpp"

#include "materialman/materialman.h"
#include "render/graphicsman.h"
#include "render/materials/scopeman.h"
#include "render/renderman.h"
#include "render/simpledraw.h"
#include "renderengine/texture2d.h"
#include "rw/core/debug/debug.h"
#include "rw/math/vpu/detail/constants_operation_inline.h"
#include "rw/math/vpu/detail/vector4_type_inline.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/singletons/thexallocator.h"
#include "xcore/impl/xallocator.h"

#include <string.h>


























// 0x83823788
VideoRenderableOperations_RwTexture::VideoRenderableOperations_RwTexture() : mAllocator(NULL)
{
}
// 0x838237D0
VideoRenderableOperations_RwTexture::~VideoRenderableOperations_RwTexture()
{

}


// 0x83823808
void VideoRenderableOperations_RwTexture::Init(EA::Allocator::ICoreAllocator *allocator)
{
    mAllocator = allocator;
}



// 0x83823820
void VideoRenderableOperations_RwTexture::Shutdown()
{

}
// 0x83823828
void VideoRenderableOperations_RwTexture::Prepare(rw::movie::VideoRenderable *videoRenderable, unsigned int width, unsigned int height, rw::movie::VideoRenderable::VideoFormat videoFormat, unsigned int numVideoBuffersPerFrame)
{
    videoRenderable->SetNumBuffersUsed(numVideoBuffersPerFrame);

    unsigned int bufSizes[3];  // one data buffer per plane, sized for the frame
    rw::movie::VideoRenderable::GetDataBufSizes(width, height, videoFormat, numVideoBuffersPerFrame, bufSizes);
    for (unsigned int i = 0; i < numVideoBuffersPerFrame; ++i)
    {
        unsigned char *buf = static_cast<unsigned char *>(mAllocator->Alloc(bufSizes[i], "VideoRenderable data buffer", 0, 4, 0));

        rwASSERTM(buf, ("VideoRenderableOperations_RwTexture::Prepare: Unable to allocate memory for VideoRenderable buffer\n"));
        videoRenderable->SetData(buf, i);
        videoRenderable->SetSize(bufSizes[i], i);

        videoRenderable->SetContext(NULL, i);
    }
    // Y plane at full width, the chroma planes at half width.
    videoRenderable->SetStride(width, 0);
    videoRenderable->SetStride(width / 2, 1);
    videoRenderable->SetStride(width / 2, 2);


    videoRenderable->SetWidth(width);
    videoRenderable->SetHeight(height);
    videoRenderable->SetFormat(videoFormat);

}
// 0x83823A00
void VideoRenderableOperations_RwTexture::Release(rw::movie::VideoRenderable *videoRenderable)
{
    unsigned int numVideoBuffersPerFrame = videoRenderable->GetNumBuffersUsed();
    unsigned char *buf;

    for (unsigned int i = 0; i < numVideoBuffersPerFrame; ++i)
    {

        buf = videoRenderable->GetData(i);
        rwASSERTM(buf, ("VideoRenderableOperations_Rw4::Release: buf is NULL!\n"));
        mAllocator->Free(buf, 0);


        videoRenderable->SetData(NULL, i);
        videoRenderable->SetSize(0, i);
        videoRenderable->SetContext(NULL, i);
    }


    videoRenderable->SetWidth(0);
    videoRenderable->SetHeight(0);
    videoRenderable->SetFormat(rw::movie::VideoRenderable::VIDEOFORMAT_MAXNUM);

    videoRenderable->SetStride(0, 0);
    videoRenderable->SetStride(0, 1);
    videoRenderable->SetStride(0, 2);
}
// 0x83823B88
void VideoRenderableOperations_RwTexture::PreModify(rw::movie::VideoRenderable *videoRenderable)
{

}
// 0x83823B98
void VideoRenderableOperations_RwTexture::PostModify(rw::movie::VideoRenderable *videoRenderable)
{

}






// 0x83823BA8
/// \brief Makes the renderer (full screen, or at mPosition/mScale; userFlipVideo flips the picture vertically).
VideoRenderer_RwTexture::VideoRenderer_RwTexture(bool renderFullScreen, bool userFlipVideo) : mReleaseFunc(NULL), mReleaseFuncContext(NULL), mPositionX(0.0f), mPositionY(0.0f), mPositionZ(0.0f), mFullScreen(renderFullScreen), mUserFlipVideo(userFlipVideo)
{
    mAllocator = NULL;
    mShaderInstanceScope = NULL;
    mScaleX = 1.0f;
    mScaleY = 1.0f;

    mRenderDepth = 0.0f;
}
// 0x83823CD0
VideoRenderer_RwTexture::~VideoRenderer_RwTexture()
{
    Sk8::Render::GfxMan->GetMaterialMan().Destroy(mShaderInstanceScope);

    FreeTexture(&mLuminanceTexture);
    FreeTexture(&mBlueTexture);
    FreeTexture(&mRedTexture);
}
// 0x83823D68
VideoRenderer_RwTexture::Texture VideoRenderer_RwTexture::CreateTexture(unsigned int width, unsigned int height)
{
    rw::IResourceAllocator &resourceAllocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_MoviePlayer);

    VideoRenderer_RwTexture::Texture result;










    // An 8-bit luminance texture of one mip level for one plane.
    unsigned int textureFlags = renderengine::Texture::FLAG_RENDERABLE;






    renderengine::Texture2D::Parameters reTextureParam;


    reTextureParam.SetFlags(textureFlags);
    reTextureParam.SetWidth(width);
    reTextureParam.SetHeight(height);
    reTextureParam.SetMipLevels(1);
    reTextureParam.SetFormat(renderengine::PIXELFORMAT_LIN_L8);

    rw::ResourceDescriptor rwTextureResDesc = renderengine::Texture2D::GetResourceDescriptor(reTextureParam);
    result.textureResource = resourceAllocator.Allocate(rwTextureResDesc, NULL);

    result.textureAsset.mTexture = renderengine::Texture2D::Initialize(result.textureResource, reTextureParam);















    return result;
}
// 0x83823EB0
void VideoRenderer_RwTexture::FreeTexture(VideoRenderer_RwTexture::Texture *asset)
{
    if (asset != NULL)
    {
        if (asset->textureAsset.mTexture != NULL)
        {
            asset->textureAsset.mTexture->Release();
        }


        if (asset->textureResource)
        {
            rw::IResourceAllocator &resourceAllocator = TheXAllocator::Get().GetResourceAllocator(kMemCategory_MoviePlayer);
            resourceAllocator.Free(asset->textureResource);
        }
    }

}



// 0x83823F50
/// \brief Creates the "vp6" shader scope and the plane textures (chroma at half size).
void VideoRenderer_RwTexture::Init(EA::Allocator::ICoreAllocator *allocator, unsigned int width, unsigned int height)
{
    mAllocator = allocator;
    mShaderInstanceScope = Sk8::Render::GfxMan->CreateScopeFromEffectName("vp6");
    mLuminanceTexture = CreateTexture(width, height);
    mRedTexture = CreateTexture(width / 2, height / 2);
    mBlueTexture = CreateTexture(width / 2, height / 2);
}






// 0x83824050
/// \brief Data buffers a frame of the format needs: 3 planes for YV12, 1 for RGB.
unsigned int VideoRenderer_RwTexture::GetNumberOfVideoBuffers(rw::movie::VideoRenderable::VideoFormat format)
{
    unsigned int numBuffers = 0;

    switch (format)
    {
    case rw::movie::VideoRenderable::VIDEOFORMAT_YV12:
    case rw::movie::VideoRenderable::VIDEOFORMAT_YV12_BORDER48:


        numBuffers = 3;
        break;

    case rw::movie::VideoRenderable::VIDEOFORMAT_RGB24:
    case rw::movie::VideoRenderable::VIDEOFORMAT_ARGB32:
        numBuffers = 1;
    }





    return numBuffers;
}



// 0x838240C0
float VideoRenderer_RwTexture::GetRenderingDelay()
{

    return 0.0f;
}




// 0x838240D8
void VideoRenderer_RwTexture::SetReleaseRenderableCallback(void (*releaseFunc)(rw::movie::VideoRenderable *, rw::movie::MovieDecoder *), rw::movie::MovieDecoder *pContext)
{
    mReleaseFunc = releaseFunc;
    mReleaseFuncContext = pContext;
}


// 0x83824100
void VideoRenderer_RwTexture::SetPositionX(float x)
{
    rwASSERTM(x>= 0.0f, ("VideoRenderer_RwTexture::SetPositionX bad parameters"));
    mPositionX = x;
}



// 0x838241A8
void VideoRenderer_RwTexture::SetPositionY(float y)
{
    rwASSERTM(y>=0.0f, ("VideoRenderer_RwTexture::SetPositionY bad parameters"));
    mPositionY = y;
}



// 0x83824250
void VideoRenderer_RwTexture::SetPositionZ(float z)
{
    mPositionZ = z;
}



// 0x83824268
float VideoRenderer_RwTexture::GetPositionX()
{
    return mPositionX;
}



// 0x83824278
float VideoRenderer_RwTexture::GetPositionY()
{
    return mPositionY;
}



// 0x83824288
float VideoRenderer_RwTexture::GetPositionZ()
{
    return mPositionZ;
}



// 0x83824298
void VideoRenderer_RwTexture::SetScaleX(float sx)
{
    mScaleX = sx;
}



// 0x838242B0
void VideoRenderer_RwTexture::SetScaleY(float sy)
{
    mScaleY = sy;
}



// 0x838242C8
float VideoRenderer_RwTexture::GetScaleX()
{
    return mScaleX;

}



// 0x838242D8
float VideoRenderer_RwTexture::GetScaleY()
{
    return mScaleY;
}
// 0x838242E8
/// \brief Copies a plane into a locked texture, row by row when the texture's stride differs from the plane width.
void VideoRenderer_RwTexture::FillTextureData(unsigned int srcWidth, unsigned int srcHeight, unsigned char *srcData, renderengine::Texture::Locked *dest)
{
    unsigned char *currTextureLine = static_cast<unsigned char *>(dest->pixelData);

    rwASSERTM((dest->width >= srcWidth), ("FillTextureData buffer is not big enough"));
    rwASSERTM((dest->height >= srcHeight), ("FillTextureData buffer is not big enough"));

    if (dest->stride == srcWidth)
    {
        // Same layout: one copy.
        memcpy(currTextureLine, srcData, srcWidth * srcHeight);
    }
    else
    {
        // Copy each line, stepping the texture by its stride.
        for (unsigned int h = 0; h < dest->height; ++h)
        {
            memcpy(currTextureLine, srcData, srcWidth);

            srcData += srcWidth;
            currTextureLine += dest->stride;
        }
    }
}
// 0x83824498
void VideoRenderer_RwTexture::Render(rw::movie::VideoRenderable *videoRenderable, int vp6Border)
{
    // Draws the Y/Cb/Cr planes (past a VP6 border of vp6Border pixels) as one quad through the "vp6" shader.
    unsigned char *y = videoRenderable->GetData(0);
    unsigned char *cb = videoRenderable->GetData(1);
    unsigned char *cr = videoRenderable->GetData(2);

    int dataOfs = vp6Border * videoRenderable->GetWidth() + vp6Border;
    y += dataOfs;
    dataOfs = static_cast<unsigned short>(vp6Border * (videoRenderable->GetWidth() + 2) / 4);
    cb += dataOfs;
    cr += dataOfs;

    rw::math::vpu::Vector2 uv[4];
    bool flip = videoRenderable->IsFrameContentFlipped() ^ mUserFlipVideo;
    if (flip)
    {
        uv[0].Set(0.0f, 0.0f);
        uv[1].Set(0.0f, 1.0f);
        uv[2].Set(1.0f, 1.0f);
        uv[3].Set(1.0f, 0.0f);
    }
    else
    {
        uv[0].Set(0.0f, 1.0f);
        uv[1].Set(0.0f, 0.0f);
        uv[2].Set(1.0f, 0.0f);
        uv[3].Set(1.0f, 1.0f);
    }

    // Upload the planes: Y into the luminance texture, Cb into mBlueTexture, Cr into mRedTexture.
    renderengine::Texture::Locked locked[3];
    mLuminanceTexture.textureAsset.mTexture->Lock(renderengine::Texture::LOCK_WRITE, 0, 0, locked[0]);
    mBlueTexture.textureAsset.mTexture->Lock(renderengine::Texture::LOCK_WRITE, 0, 0, locked[1]);
    mRedTexture.textureAsset.mTexture->Lock(renderengine::Texture::LOCK_WRITE, 0, 0, locked[2]);

    FillTextureData(videoRenderable->GetWidth(), videoRenderable->GetHeight(), y, &locked[0]);
    FillTextureData(videoRenderable->GetWidth() / 2, videoRenderable->GetHeight() / 2, cb, &locked[1]);
    FillTextureData(videoRenderable->GetWidth() / 2, videoRenderable->GetHeight() / 2, cr, &locked[2]);

    mLuminanceTexture.textureAsset.mTexture->Unlock(locked[0]);
    mBlueTexture.textureAsset.mTexture->Unlock(locked[1]);
    mRedTexture.textureAsset.mTexture->Unlock(locked[2]);



    renderengine::Texture *tex[3];
    tex[0] = mLuminanceTexture.textureAsset.mTexture;
    tex[1] = mBlueTexture.textureAsset.mTexture;
    tex[2] = mRedTexture.textureAsset.mTexture;










    float cameraWidth = static_cast<float>(Sk8::Render::GfxMan->GetScreenWidth());
    float cameraHeight = static_cast<float>(Sk8::Render::GfxMan->GetScreenHeight());



    float left;
    float right;
    float top;
    float bot;


    // Full screen (letterboxed to 16:9 on a 4:3 screen), or at the position and scale.
#if !defined(EA_PLATFORM_XENON)
    // PC, any aspect: full screen = the 16:9 picture fitted inside the screen and centred; a movie in a
    // window sits at its place of the 1280x720 layout (ViewCamera::LayoutToScreen).
    if (mFullScreen)
    {
        float width = cameraWidth;
        if (width * 9.0f > cameraHeight * 16.0f)
            width = cameraHeight * 16.0f / 9.0f;
        const float height = width * 9.0f / 16.0f;
        left = (cameraWidth - width) * 0.5f;
        right = left + width;
        bot = (cameraHeight - height) * 0.5f;
        top = bot + height;
    }
    else
    {
        float x = mPositionX, y = mPositionY, s = 1.0f;
        Sk8::Render::ViewCamera::LayoutToScreen(&x, &y, &s);
        left = x;
        right = left + videoRenderable->GetWidth() * mScaleX * s;
        top = y + videoRenderable->GetHeight() * mScaleY * s;
        bot = y;
    }
#else
    if (mFullScreen)
    {
        if (Sk8::Render::GfxMan->IsWidescreen())
        {

            left = 0.0f;
            right = cameraWidth;
            top = cameraHeight;
            bot = 0.0f;
        }
        else
        {
            // 4:3 screen: a 16:9 band centred vertically.
            left = 0.0f;
            right = cameraWidth;

            const float videoHeight = right * 9.0f / 16.0f;

            bot = (cameraHeight - videoHeight) / 2.0f;
            top = bot + videoHeight;
        }
    }
    else
    {

        left = mPositionX;
        right = left + videoRenderable->GetWidth() * mScaleX;
        top = mPositionY + videoRenderable->GetHeight() * mScaleY;
        bot = mPositionY;
    }
#endif

    rw::math::vpu::Vector4 verts[4];
    verts[0].Set(left, top, mRenderDepth, 1.0f);
    verts[1].Set(left, bot, mRenderDepth, 1.0f);
    verts[2].Set(right, bot, mRenderDepth, 1.0f);
    verts[3].Set(right, top, mRenderDepth, 1.0f);

    Sk8::Render::SimpleDraw::Draw_QuadListMultiTextured(4, verts, uv, tex, xcore::tRGBA::kWhite, rw::math::vpu::GetMatrix44_Identity(), mShaderInstanceScope, false, false, true);
}

// 0x83824B00
/// \brief Renders a YV12 frame (with or without the 48-pixel VP6 border), then hands the renderable back to the decoder.
void VideoRenderer_RwTexture::Render(rw::movie::VideoRenderable *videoRenderable)
{

    switch (videoRenderable->GetFormat())
    {
    case rw::movie::VideoRenderable::VIDEOFORMAT_YV12:

        Render(videoRenderable, 0);
        break;
    case rw::movie::VideoRenderable::VIDEOFORMAT_YV12_BORDER48:
        Render(videoRenderable, 48);
        break;
    default:
        rwASSERTM(false, ("Unsupported VideoRenderable format\n"));
    }



    rwASSERTM(videoRenderable, ("VideoRenderer_Rw::Render: videoRenderable is NULL\n"));



    if (mReleaseFunc != NULL)
    {
        rwASSERTM(mReleaseFuncContext, ("VideoRenderer_RwTexture::Render: mReleaseFuncContext is NULL\n"));
        mReleaseFunc(videoRenderable, mReleaseFuncContext);
    }
}
