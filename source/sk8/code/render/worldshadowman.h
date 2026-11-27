// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The world shadow manager: renders the pegasus depth maps around the camera into the world shadow texture.

#ifndef RENDER_WORLDSHADOWMAN_H
#define RENDER_WORLDSHADOWMAN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "renderengine/texture.h"
#include "pegasus/depthmapcpudata.h"
#include "xcore/containers/xvector.h"

namespace rw {

class IResourceAllocator;

} // namespace rw

namespace Sk8 {
namespace Render {

/// Keeps the pegasus world shadow height maps (tDepthMapCPUData, run-length encoded) of the loaded areas and fills
/// a shadow texture from them around a point each frame, with the matrix and UV offsets that map world positions
/// onto it.
class cWorldShadowMan
{
    typedef xcore::xvector<pegasus::tDepthMapCPUData *,37,1> pegasusList_t;
    xcore::xvector<pegasus::tDepthMapCPUData *,37,1> m_HullList;
    int m_TexWidth;
    int m_TexHeight;
    renderengine::Texture *m_pTexture;
    rw::math::vpu::Vector4 m_UVOfsset_Black;
    rw::math::vpu::Vector4 m_UVOfsset_White;
    rw::math::vpu::Matrix44 m_ShadowMatrix;
    renderengine::SamplerState *m_pSamplerState;
    int m_XPos;
    int m_YPos;
    int m_Frame;
    renderengine::Texture::Locked m_texlock;
    rw::IResourceAllocator *m_Allocator;

public:
    cWorldShadowMan();

    ~cWorldShadowMan();

    void Initialise();

    void AddPegasusType(pegasus::tDepthMapCPUData *pData);

    void RemovePegasusType(pegasus::tDepthMapCPUData *pData);

    void FillShadow(const rw::math::vpu::Vector4 vBoundsCenter, rw::math::vpu::Vector4 &sunMatX, rw::math::vpu::Vector4 &sunMatZ);

    void FillShadowOLD(const rw::math::vpu::Vector4 vBoundsCenter, rw::math::vpu::Vector4 &sunMatX, rw::math::vpu::Vector4 &sunMatZ);

    void FillShadowDEBUG(const rw::math::vpu::Vector4 vBoundsCenter, rw::math::vpu::Vector4 &sunMatX, rw::math::vpu::Vector4 &sunMatZ);

    void BeginFrame();

    void Update();

    void EndFrame();

    void RenderTexture();

    const renderengine::Texture *GetTexture()
    {
        return m_pTexture;
    }

private:
    void InitialiseTextureARGB32();

    void ClearTextureARGB32();

    void InitialiseTextureDXT1();

    float ReadPixel_RLE(int iX, int iY, pegasus::tDepthMapCPUData *pData);

    void ReadRect_RLE(int xPosLS, int yPosLS, int xSize, int ySize, float inHeight, pegasus::tDepthMapCPUData *pData, unsigned int *buffer);

    void ReadRect_RLE_Debug(int, int, int, int, float, pegasus::tDepthMapCPUData *, unsigned int *, int);

    void FillTextureFromDepth(pegasus::tDepthMapCPUData *, unsigned int *, int, int, int, int, float);
};

/// Resolution scale FillShadowOLD and FillShadowDEBUG use (0.2f, defined in worldshadowman.cpp).
extern float m_ResScale;

} // namespace Render
} // namespace Sk8

#endif // RENDER_WORLDSHADOWMAN_H
