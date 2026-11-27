// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The world shadow manager: the pegasus world height maps, read around the objects that receive world shadows
/// into a small shadow texture, with the matrix rows that map world positions onto it.
#include "worldshadowman.h"

#include "renderman.h"
#include "simpledraw.h"
#include "renderengine/stateparams.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include "scaffold/singletons/thexallocator.h"

#include <d3d9types.h>
#include <math.h>
#include <string.h>

namespace Sk8 {
namespace Render {

float m_ResScale = 0.2f;

// Texels of the height maps per world unit is 1 / m_ResScale. Pixel colours of the shadow texture (A8R8G8B8).
enum
{
    kShadowPixel = 0xFF000000,   // black: in shadow
    kLitPixel = 0xFFFFFFFF       // white: lit
};

/// An empty list of height maps, allocating from the shadow memory category.
// 0x82F2E8C0
cWorldShadowMan::cWorldShadowMan()
{
    m_Allocator = &TheXAllocator::Get().GetResourceAllocator(kMemCategory_Shadow);
    m_HullList.clear();
}

// 0x82F1FAC0
cWorldShadowMan::~cWorldShadowMan()
{
}

/**
  \brief Adds a height map; its bounds are rounded down to whole world units.
  \param pData  The height map.
*/
// 0x82F3C420
void cWorldShadowMan::AddPegasusType(pegasus::tDepthMapCPUData *pData)
{
    m_HullList.push_back(pData);
    pData->m_MinX = floor(pData->m_MinX);
    pData->m_MaxX = floor(pData->m_MaxX);
    pData->m_MinY = floor(pData->m_MinY);
    pData->m_MaxY = floor(pData->m_MaxY);
}

/**
  \brief Removes a height map.
  \param pData  The height map.
*/
// 0x82F363E0
void cWorldShadowMan::RemovePegasusType(pegasus::tDepthMapCPUData *pData)
{
    for (pegasusList_t::iterator it = m_HullList.begin(); it != m_HullList.end(); ++it)
    {
        if (*it == pData)
        {
            m_HullList.erase(it);
            return;
        }
    }
}

/// Fills the shadow texture with white (lit).
// 0x82EEA850
void cWorldShadowMan::ClearTextureARGB32()
{
    renderengine::Texture::Locked texlock;
    m_pTexture->Lock(renderengine::Texture::LOCK_WRITE, 0, 0, texlock);

    unsigned int *pPixel = static_cast<unsigned int *>(texlock.pixelData);
    for (int y = 0; y < texlock.height; ++y)
    {
        for (int x = 0; x < texlock.width; ++x)
            *pPixel++ = kLitPixel;
        pPixel += texlock.stride / 4 - texlock.width;
    }

    m_pTexture->Unlock(texlock);
}

/// Creates the shadow texture: linear A8R8G8B8 of m_TexWidth x m_TexHeight, cleared to white.
// 0x82F0F838
void cWorldShadowMan::InitialiseTextureARGB32()
{
    renderengine::Texture::Parameters texParams;
    texParams.SetFlags(0);
    texParams.SetFormat(renderengine::PIXELFORMAT_LIN_A8R8G8B8);
    texParams.SetWidth(m_TexWidth);
    texParams.SetHeight(m_TexHeight);
    texParams.SetType(renderengine::Texture::TYPE_2D);
    texParams.SetDepth(1);
    texParams.SetMipLevels(1);

    rw::ResourceDescriptor resDesc = renderengine::Texture::GetResourceDescriptor(texParams);
    rw::Resource resource;
    resource = m_Allocator->Allocate(resDesc);
    m_pTexture = renderengine::Texture::Initialize(resource, texParams);

    ClearTextureARGB32();
}

/// Creates the shadow texture as DXT1 (not used: Initialise creates the A8R8G8B8 one).
// 0x82F0F950
void cWorldShadowMan::InitialiseTextureDXT1()
{
    renderengine::Texture::Parameters texParams;
    texParams.SetType(renderengine::Texture::TYPE_2D);
    texParams.SetDepth(1);
    texParams.SetMipLevels(1);
    texParams.SetFlags(0);
    texParams.SetFormat(renderengine::PIXELFORMAT_DXT1);
    texParams.SetWidth(m_TexWidth);
    texParams.SetHeight(m_TexHeight);

    rw::ResourceDescriptor resDesc = renderengine::Texture::GetResourceDescriptor(texParams);
    rw::Resource resource;
    resource = m_Allocator->Allocate(resDesc);
    m_pTexture = renderengine::Texture::Initialize(resource, texParams);

    renderengine::Texture::Locked texlock;
    m_pTexture->Lock(renderengine::Texture::LOCK_WRITE, 0, 0, texlock);

    // Shipped code, kept: writes two overlapping 16-byte blocks a quarter of the way into the block
    // data (white then black) and leaves the rest of the texture as it was.
    unsigned int *pBlock = static_cast<unsigned int *>(texlock.pixelData) + (m_TexHeight / 4) * (m_TexWidth / 4) / 4 - 4;
    pBlock[0] = 0xFFFFFFFF;
    pBlock[1] = 0xFFFFFFFF;
    pBlock[2] = 0;
    pBlock[3] = 0;
    pBlock += 2;
    pBlock[0] = 0;
    pBlock[1] = 0;
    pBlock[2] = 0;
    pBlock[3] = 0;

    m_pTexture->Unlock(texlock);
}

/**
  \brief Creates the 128x128 shadow texture and its point-sampled sampler state, the UV offsets of its black and
         white texels and the sun's matrix (rows: the sun's right, up and direction axes as columns).
*/
// 0x82F0FAF8
void cWorldShadowMan::Initialise()
{
    m_TexWidth = 128;
    m_TexHeight = 128;
    InitialiseTextureARGB32();

    rw::math::vpu::Vector3 SunDir(-0.79771f, -0.443888f, -0.408195f);
    rw::math::vpu::Vector3 SunUp(0.0f, 1.0f, 0.0f);

    m_UVOfsset_White = rw::math::vpu::Vector4((float)(m_TexWidth - 6) / (float)m_TexWidth, (float)(m_TexHeight - 2) / (float)m_TexHeight, 0.0f, 0.0f);
    m_UVOfsset_Black = rw::math::vpu::Vector4((float)(m_TexWidth - 2) / (float)m_TexWidth, (float)(m_TexHeight - 2) / (float)m_TexHeight, 0.0f, 0.0f);

    m_ShadowMatrix.SetW(rw::math::vpu::Vector4(0.0f, 0.0f, 0.0f, 1.0f));
    SunDir = rw::math::vpu::Normalize(SunDir);
    rw::math::vpu::Vector3 SunRight = rw::math::vpu::Cross(SunDir, SunUp);
    SunUp = rw::math::vpu::Cross(SunDir, SunRight);
    m_ShadowMatrix.SetX(rw::math::vpu::Vector4(SunRight.GetX(), SunUp.GetX(), SunDir.GetX(), 0.0f));
    m_ShadowMatrix.SetY(rw::math::vpu::Vector4(SunRight.GetY(), SunUp.GetY(), SunDir.GetY(), 0.0f));
    m_ShadowMatrix.SetZ(rw::math::vpu::Vector4(SunRight.GetZ(), SunUp.GetZ(), SunDir.GetZ(), 0.0f));

    renderengine::SamplerState::Parameters ssParams;
    ssParams.SetMagFilter(renderengine::SamplerState::FILTERMODE_NEAREST);
    ssParams.SetMinFilter(renderengine::SamplerState::FILTERMODE_NEAREST);
    ssParams.SetMipFilter(renderengine::SamplerState::FILTERMODE_NONE);
    ssParams.SetAddressU(renderengine::SamplerState::ADDRESSINGMODE_WRAP);
    ssParams.SetAddressV(renderengine::SamplerState::ADDRESSINGMODE_WRAP);
    rw::ResourceDescriptor resDesc = renderengine::SamplerState::GetResourceDescriptor(ssParams);
    rw::Resource resource;
    resource = m_Allocator->Allocate(resDesc);
    m_pSamplerState = renderengine::SamplerState::Initialize(resource, ssParams);

    // Locked once here; FillShadowOLD writes through m_texlock's pixel pointer every frame.
    m_pTexture->Lock(renderengine::Texture::LOCK_WRITE, 0, 0, m_texlock);
    m_pTexture->Unlock(m_texlock);
    m_Frame = 0;
}

/**
  \brief Reads one height map pixel. Each row is run-length encoded: a run byte (bit 7: a 13-bit length, the low
         5 bits and the next byte; else a 5-bit length; bits 5-6: a 16-bit height follows, low byte first, else
         the run is empty), the run covering length + 1 pixels.
  \param iX     Column.
  \param iY     Row.
  \param pData  The height map.
  \return       The world height; -100000 where the map is empty, -1000000 outside it.
*/
// 0x82EEA940
float cWorldShadowMan::ReadPixel_RLE(int iX, int iY, pegasus::tDepthMapCPUData *pData)
{
    if ((float)iX >= pData->m_Width || iX < 0 || (float)iY >= pData->m_Height || iY < 0)
        return -1000000.0f;

    const unsigned char *pRLE = &pData->m_pRLEData[pData->m_pOffsetData[iY]];
    int runStart = 0;
    int runLength;
    unsigned short height;
    for (;;)
    {
        const unsigned int runCode = *pRLE++;
        if ((runCode & 0x80) != 0)
            runLength = ((runCode & 0x1F) << 8) + *pRLE++;
        else
            runLength = runCode & 0x1F;
        ++runLength;

        if ((runCode & 0x60) == 0)
        {
            height = 0;
        }
        else
        {
            const unsigned char heightLow = *pRLE++;
            const unsigned char heightHigh = *pRLE++;
            height = (unsigned short)((heightHigh << 8) + heightLow);
        }

        if (iX <= runStart + runLength)
            break;
        runStart += runLength;
    }

    if (height == 0)
        return -100000.0f;
    return (pData->m_MaxH - pData->m_MinH) * ((float)height * (1.0f / 65535.0f)) + pData->m_MinH;
}

#if defined(SK8_PC)
/**
  rief PC: ReadPixel_RLE for `count` consecutive pixels of one row (iX0, iX0 + 1, ...), decoding the row once.
         The binary decodes the row from its start for every pixel (FillShadowOLD: 192 per height map and object,
         ~4 % of the render thread); the pixels found are the same (the run a pixel falls in only moves forward
         as iX grows), so are the values.
*/
static void ReadRow_RLE(int iX0, int count, int iY, const pegasus::tDepthMapCPUData *pData, float *pOut)
{
    const bool rowOutside = (float)iY >= pData->m_Height || iY < 0;
    const unsigned char *pRLE = rowOutside ? NULL : &pData->m_pRLEData[pData->m_pOffsetData[iY]];
    bool haveRun = false;
    int runStart = 0;
    int runLength = 0;
    unsigned short height = 0;
    for (int i = 0; i < count; ++i)
    {
        const int iX = iX0 + i;
        if (rowOutside || (float)iX >= pData->m_Width || iX < 0)
        {
            pOut[i] = -1000000.0f;
            continue;
        }
        // The binary's search: the first run with iX <= runStart + runLength (runStart sums the runs before it).
        if (haveRun && !(iX <= runStart + runLength))
        {
            runStart += runLength;
            haveRun = false;
        }
        while (!haveRun)
        {
            const unsigned int runCode = *pRLE++;
            if ((runCode & 0x80) != 0)
                runLength = ((runCode & 0x1F) << 8) + *pRLE++;
            else
                runLength = runCode & 0x1F;
            ++runLength;

            if ((runCode & 0x60) == 0)
            {
                height = 0;
            }
            else
            {
                const unsigned char heightLow = *pRLE++;
                const unsigned char heightHigh = *pRLE++;
                height = (unsigned short)((heightHigh << 8) + heightLow);
            }

            if (iX <= runStart + runLength)
                haveRun = true;
            else
                runStart += runLength;
        }

        if (height == 0)
            pOut[i] = -100000.0f;
        else
            pOut[i] = (pData->m_MaxH - pData->m_MinH) * ((float)height * (1.0f / 65535.0f)) + pData->m_MinH;
    }
}
#endif

/// Starts a frame: the texture is filled in four bands, one per frame.
// 0x82EEAAC8
void cWorldShadowMan::BeginFrame()
{
    m_XPos = 0;
    if (m_Frame == 0)
        m_YPos = 0;
    else if (m_Frame == 1)
        m_YPos = m_TexHeight / 4;
    else if (m_Frame == 2)
        m_YPos = m_TexHeight / 2;
    else
        m_YPos = m_TexHeight / 4 + m_TexHeight / 2;
}

// 0x82EEAB58
void cWorldShadowMan::Update()
{
}

// 0x82EEAB60
void cWorldShadowMan::ReadRect_RLE(int xPosLS, int yPosLS, int xSize, int ySize, float inHeight, pegasus::tDepthMapCPUData *pData, unsigned int *buffer)
{
}

/**
  \brief Fills the shadow texture for an object (FillShadowOLD).
  \param vBoundsCenter  The object's bounds centre.
  \param sunMatX        Receives the row that gives the texture U of a world position.
  \param sunMatZ        Receives the row that gives the texture V.
*/
// 0x82F364B8
void cWorldShadowMan::FillShadow(const rw::math::vpu::Vector4 vBoundsCenter, rw::math::vpu::Vector4 &sunMatX, rw::math::vpu::Vector4 &sunMatZ)
{
    FillShadowOLD(vBoundsCenter, sunMatX, sunMatZ);
}

/**
  \brief Debug version of FillShadow: draws the first height map in use around the object into the whole texture
         (black, heights from green to blue) and returns the rows mapping world positions onto it.
  \param vBoundsCenter  The object's bounds centre.
  \param sunMatX        Receives the row that gives the texture U of a world position.
  \param sunMatZ        Receives the row that gives the texture V.
*/
// 0x82EFE788
void cWorldShadowMan::FillShadowDEBUG(const rw::math::vpu::Vector4 vBoundsCenter, rw::math::vpu::Vector4 &sunMatX, rw::math::vpu::Vector4 &sunMatZ)
{
    m_pTexture->Lock(renderengine::Texture::LOCK_WRITE, 0, 0, m_texlock);
    char *pPixels = static_cast<char *>(m_texlock.pixelData);
    const rw::math::vpu::Vector4 transVec = vBoundsCenter * m_ShadowMatrix;

    for (int y = 0; y < m_TexHeight; ++y)
    {
        unsigned int *pPixel = reinterpret_cast<unsigned int *>(pPixels + (m_texlock.stride / 4) * y * 4);
        for (int x = 0; x < m_TexWidth; ++x)
            *pPixel++ = kShadowPixel;
    }

    for (pegasusList_t::iterator it = m_HullList.begin(); it != m_HullList.end(); ++it)
    {
        pegasus::tDepthMapCPUData *pData = *it;
        if (pData->m_MaxH < -100000.0f)
            continue;

        // The texture is centred on the object.
        const rw::math::vpu::VecFloat posX = (1.0f / m_ResScale) * (transVec.GetX() - pData->m_MinX);
        const rw::math::vpu::VecFloat posY = (1.0f / m_ResScale) * (transVec.GetY() - pData->m_MinY);
        const int iX = (int)(float)floor(posX) - 64;
        const int iY = (int)(float)floor(posY) - 64;

        for (int y = 0; y < m_TexHeight; ++y)
        {
            unsigned int *pPixel = reinterpret_cast<unsigned int *>(pPixels + (m_texlock.stride / 4) * y * 4);
            for (int x = 0; x < m_TexWidth; ++x, ++pPixel)
            {
                const float val = ReadPixel_RLE(x + iX, y + iY, pData);
                if (val >= pData->m_MinH)
                {
                    const unsigned int shade = (unsigned int)((val - pData->m_MinH) / (pData->m_MaxH - pData->m_MinH) * 255.0f);
                    *pPixel = 0xFF00FF00 - shade * 255;
                }
            }
        }

        const float scaleU = 1.0f / ((float)m_TexWidth * m_ResScale);
        const float originU = -(scaleU * ((float)iX * m_ResScale + pData->m_MinX));
        const float offsetU = originU + (float)(m_XPos + 8) / (float)m_TexWidth;
        sunMatX = rw::math::vpu::Vector4(m_ShadowMatrix.xAxis.GetX() * scaleU, m_ShadowMatrix.yAxis.GetX() * scaleU, m_ShadowMatrix.zAxis.GetX() * scaleU, rw::math::vpu::VecFloat(offsetU));

        const float scaleV = 1.0f / ((float)m_TexHeight * m_ResScale);
        const float originV = -(scaleV * ((float)iY * m_ResScale + pData->m_MinY));
        const float offsetV = originV + (float)(m_YPos + 16) / (float)m_TexHeight;
        sunMatZ = rw::math::vpu::Vector4(m_ShadowMatrix.xAxis.GetY() * scaleV, m_ShadowMatrix.yAxis.GetY() * scaleV, m_ShadowMatrix.zAxis.GetY() * scaleV, rw::math::vpu::VecFloat(offsetV));
        break;
    }

    m_XPos += 16;
    if (m_XPos > (int)m_pTexture->GetWidth())
    {
        m_XPos = 0;
        m_YPos += 32;
    }

    m_pTexture->Unlock(m_texlock);
}

/**
  \brief Fills the next 12x16 texel cell of the shadow texture for an object: a texel is black where a height map
         lies above the object's centre (6 texels left to 5 right, 8 up to 7 down of it). The first height map in
         use gives the rows mapping world positions onto the cell.
  \param vBoundsCenter  The object's bounds centre.
  \param sunMatX        Receives the row that gives the texture U of a world position.
  \param sunMatZ        Receives the row that gives the texture V.
*/
// 0x82F2E978
void cWorldShadowMan::FillShadowOLD(const rw::math::vpu::Vector4 vBoundsCenter, rw::math::vpu::Vector4 &sunMatX, rw::math::vpu::Vector4 &sunMatZ)
{
    enum
    {
        kCellWidth = 12,
        kCellHeight = 16
    };

    char *pPixelsBase = static_cast<char *>(m_texlock.pixelData);
    const rw::math::vpu::Vector4 transVec = vBoundsCenter * m_ShadowMatrix;
    bool bTempBuffer[kCellHeight * kCellWidth];
    for (int i = 0; i < kCellHeight * kCellWidth; ++i)
        bTempBuffer[i] = false;

    bool bFirst = true;
    for (pegasusList_t::iterator iter = m_HullList.begin(); iter != m_HullList.end(); ++iter)
    {
        pegasus::tDepthMapCPUData *pData = *iter;
        if (pData->m_MaxH < -100000.0f)
            continue;

        const rw::math::vpu::VecFloat posX = (1.0f / m_ResScale) * (transVec.GetX() - pData->m_MinX);
        const rw::math::vpu::VecFloat posY = (1.0f / m_ResScale) * (transVec.GetY() - pData->m_MinY);
        const int iX = (int)(float)floor(posX);
        const int iY = (int)(float)floor(posY);
        {
#line 788
            PROFILE_SCOPE(FillTextPerPixel);
            const float centreHeight = vBoundsCenter.GetY();
            bool *pTexel = bTempBuffer;
            for (int y = 0; y < kCellHeight; ++y)
            {
#if defined(SK8_PC)
                float rowHeights[kCellWidth];
                ReadRow_RLE(iX - 6, kCellWidth, iY - 8 + y, pData, rowHeights);
#endif
                for (int x = 0; x < kCellWidth; ++x, ++pTexel)
                {
#if defined(SK8_PC)
                    if (centreHeight < rowHeights[x])
#else
                    if (centreHeight < ReadPixel_RLE(iX - 6 + x, iY - 8 + y, pData))
#endif
                        *pTexel = true;
                }
            }
        }

        if (bFirst)
        {
            const float scaleU = 1.0f / ((float)m_TexWidth * m_ResScale);
            const float scaleV = 1.0f / ((float)m_TexHeight * m_ResScale);
            const float originU = -(scaleU * ((float)iX * m_ResScale + pData->m_MinX));
            const float offsetU = originU + (float)(m_XPos + 6) / (float)m_TexWidth;
            sunMatX = rw::math::vpu::Vector4(m_ShadowMatrix.xAxis.GetX() * scaleU, m_ShadowMatrix.yAxis.GetX() * scaleU, m_ShadowMatrix.zAxis.GetX() * scaleU, rw::math::vpu::VecFloat(offsetU));
            const float originV = -(scaleV * ((float)iY * m_ResScale + pData->m_MinY));
            const float offsetV = originV + (float)(m_YPos + 8) / (float)m_TexHeight;
            sunMatZ = rw::math::vpu::Vector4(m_ShadowMatrix.xAxis.GetY() * scaleV, m_ShadowMatrix.yAxis.GetY() * scaleV, m_ShadowMatrix.zAxis.GetY() * scaleV, rw::math::vpu::VecFloat(offsetV));
            bFirst = false;
        }
    }

    const bool *pTexel = bTempBuffer;
    for (int y = 0; y < kCellHeight; ++y)
    {
        unsigned int *pRow = reinterpret_cast<unsigned int *>(pPixelsBase + (y + m_YPos) * (m_texlock.stride / 4) * 4);
        for (int x = 0; x < kCellWidth; ++x, ++pTexel)
            pRow[x + m_XPos] = *pTexel ? kShadowPixel : kLitPixel;
    }

    m_XPos += kCellWidth;
    if ((int)(m_pTexture->GetWidth() - m_XPos) < kCellWidth)
    {
        m_XPos = 0;
        m_YPos += kCellHeight;
    }
}

/// Debug overlay: the shadow texture on screen.
// 0x82F2F170
void cWorldShadowMan::RenderTexture()
{
    // Screen rectangle of the overlay.
    static float top = 420.0f;
    static float right = 400.0f;
    static float bottom = 40.0f;
    static float left = 40.0f;

    const rw::math::vpu::Vector4 verts[4] =
    {
        rw::math::vpu::Vector4(left, bottom, 0.0f, 1.0f),
        rw::math::vpu::Vector4(right, bottom, 0.0f, 1.0f),
        rw::math::vpu::Vector4(right, top, 0.0f, 1.0f),
        rw::math::vpu::Vector4(left, top, 0.0f, 1.0f),
    };
    const rw::math::vpu::Vector2 uv[4] =
    {
        rw::math::vpu::Vector2(0.0f, 0.0f),
        rw::math::vpu::Vector2(1.0f, 0.0f),
        rw::math::vpu::Vector2(1.0f, 1.0f),
        rw::math::vpu::Vector2(0.0f, 1.0f),
    };

    GfxMan->SetCurrentCameraIndex(CAMERAIDX_ORTHO_SCREENSPACE);
    SimpleDraw::Draw_QuadListTextured(4, verts, uv, m_pTexture, xcore::tRGBA::kWhite);
}

/// Ends a frame: the next band of the texture.
// 0x82EEAB68
void cWorldShadowMan::EndFrame()
{
    if (++m_Frame > 3)
        m_Frame = 0;
}

} // namespace Render
} // namespace Sk8
