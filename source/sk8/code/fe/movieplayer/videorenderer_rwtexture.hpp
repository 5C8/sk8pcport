// (c) Electronic Arts. All Rights Reserved.

/// \file
/// VideoRenderer_RwTexture: rwmovie video renderer that draws decoded movie frames through renderengine textures.

#ifndef FE_MOVIEPLAYER_VIDEORENDERER_RWTEXTURE_HPP
#define FE_MOVIEPLAYER_VIDEORENDERER_RWTEXTURE_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "assets/gameassets.h"
#include "renderengine/texture.h"
#include "rwmovie/irenderer.h"

namespace EA {
namespace Allocator {

class ICoreAllocator;

} // namespace Allocator
} // namespace EA

class cInstanceScope;

/// rwmovie renderable operations for VideoRenderer_RwTexture: prepares, releases and locks the frame
/// buffers the decoder writes into, allocated from mAllocator.
class VideoRenderableOperations_RwTexture : public rw::movie::IVideoRenderableOperations
{
    EA::Allocator::ICoreAllocator *mAllocator;

public:
    VideoRenderableOperations_RwTexture();

    virtual ~VideoRenderableOperations_RwTexture();

    virtual void Init(EA::Allocator::ICoreAllocator *allocator);

    virtual void Shutdown();

    virtual void Prepare(rw::movie::VideoRenderable *videoRenderable, unsigned int width, unsigned int height, rw::movie::VideoRenderable::VideoFormat videoFormat, unsigned int numVideoBuffersPerFrame);

    virtual void Release(rw::movie::VideoRenderable *videoRenderable);

    virtual void PreModify(rw::movie::VideoRenderable *videoRenderable);

    virtual void PostModify(rw::movie::VideoRenderable *videoRenderable);
};

/// rwmovie video renderer: copies each decoded YUV frame into three textures (luminance and the two
/// chroma planes) and draws them with a shader, full screen or at a position and scale.
class VideoRenderer_RwTexture : public rw::movie::IVideoRenderer
{
public:
    /// One plane texture: the game texture asset and its sampler and texture resources.
    struct Texture
    {
        tGameTextureAsset textureAsset;
        rw::Resource samplerResource;
        rw::Resource textureResource;

        // (default constructor: compiler-generated, as the PDB has it)
    };

private:
    void (*mReleaseFunc)(rw::movie::VideoRenderable *, rw::movie::MovieDecoder *);
    rw::movie::MovieDecoder *mReleaseFuncContext;
    VideoRenderer_RwTexture::Texture mLuminanceTexture;
    VideoRenderer_RwTexture::Texture mRedTexture;
    VideoRenderer_RwTexture::Texture mBlueTexture;
    cInstanceScope *mShaderInstanceScope;
    EA::Allocator::ICoreAllocator *mAllocator;
    float mPositionX;
    float mPositionY;
    float mPositionZ;
    float mScaleX;
    float mScaleY;
    float mRenderDepth;
    bool mFullScreen;
    bool mUserFlipVideo;

public:
    VideoRenderer_RwTexture(bool renderFullScreen, bool userFlipVideo);

    virtual ~VideoRenderer_RwTexture();

    virtual void Init(EA::Allocator::ICoreAllocator *allocator, unsigned int width, unsigned int height);

    virtual unsigned int GetNumberOfVideoBuffers(rw::movie::VideoRenderable::VideoFormat format);

    virtual float GetRenderingDelay();

    virtual void SetReleaseRenderableCallback(void (*releaseFunc)(rw::movie::VideoRenderable *, rw::movie::MovieDecoder *), rw::movie::MovieDecoder *pContext);

    virtual void SetPositionX(float x);

    virtual void SetPositionY(float y);

    virtual void SetPositionZ(float z);

    virtual float GetPositionX();

    virtual float GetPositionY();

    virtual float GetPositionZ();

    virtual void SetScaleX(float sx);

    virtual void SetScaleY(float sy);

    virtual float GetScaleX();

    virtual float GetScaleY();

private:
    void Render(rw::movie::VideoRenderable *videoRenderable, int vp6Border);

public:
    virtual void Render(rw::movie::VideoRenderable *videoRenderable);

    void SetRenderDepth(float d)
    {
        mRenderDepth = d;
    }

    float GetRenderDepth() const;

private:
    void FillTextureData(unsigned int srcWidth, unsigned int srcHeight, unsigned char *srcData, renderengine::Texture::Locked *dest);

    VideoRenderer_RwTexture::Texture CreateTexture(unsigned int width, unsigned int height);

    void FreeTexture(VideoRenderer_RwTexture::Texture *asset);
};

#endif // FE_MOVIEPLAYER_VIDEORENDERER_RWTEXTURE_HPP
