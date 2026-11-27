// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::AptTextureUnit, AptVectorUnit and AptRenderingUnitFactory: the vertex strips Apt's cast elements (solid
/// shapes and textured quads) are drawn with.

#include "aptrenderingunit.h"

#include "aptintegration.h"
#include "aptloadingintegration.h"
#include "aptrenderingintegration.h"
#include "render/simpledraw.h"
#include "renderengine/texture.h"
#include "rw/math/vpu/detail/matrix44_operation_inline.h"

// The #line directives put each assert on the line the binary passes as __LINE__.

typedef SingletonHolder<Sk8::Render::SimpleDraw, DynamicMemorySingletonTypeTraits<Sk8::Render::SimpleDraw> > TheSimpleDraw;

/// Number of vertices of a textured quad (two triangles).
enum { kTextureUnitNumVerts = 6 };

namespace Sk8 {
namespace FE {

/**
  \brief Builds the quad of a textured cast element: its colour, texture ID and texture transform, and its six
         vertices (x, y pairs of the element's data at AptRenderingIntegration::ZDepth). The UVs are computed once
         the texture is known (SetGameTextureInfo).
  \param pAptCastElement  The cast element (two triangles).
*/
// 0x837BA530
AptTextureUnit::AptTextureUnit(tAptCastRenderingElement *pAptCastElement)
    : AptRenderingUnit(pAptCastElement->Type)
{
    m_colour = xcore::tRGBA(pAptCastElement->r, pAptCastElement->g, pAptCastElement->b, pAptCastElement->a);
    m_aptTextureID = pAptCastElement->AptTextureID;
    m_pTextureInfo = NULL;
    AptIntegration::SetAptMatrix(m_textureTransform, &pAptCastElement->TextureMatrix);

#line 17
    XCORE_ASSERT(pAptCastElement->NumPrims == 2);

    m_strip.NumVerts = kTextureUnitNumVerts;

#line 23
    m_strip.pPositions = new (kMemCategory_FE, "AptTextureUnitStrips", EA::Allocator::MEM_PERM) rw::math::vpu::Vector4[m_strip.NumVerts];

    int k = 0;
    for (int i = 0; i < m_strip.NumVerts; i++)
    {
        float x = pAptCastElement->pData[k++];
        float y = pAptCastElement->pData[k++];

        m_strip.pPositions[i] = rw::math::vpu::Vector4(x, y, AptRenderingIntegration::ZDepth, 1.0f);
    }

#line 35
    m_strip.pDrawUVs = new (kMemCategory_FE, "AptTextureUnitStrips", EA::Allocator::MEM_PERM) rw::math::vpu::Vector2[m_strip.NumVerts];
}

// 0x837BA848
AptTextureUnit::~AptTextureUnit()
{
    delete[] m_strip.pPositions;
    delete[] m_strip.pDrawUVs;
}

/**
  \brief Sets the unit's texture and computes the UVs: the texture transform maps positions to texels, scaled
         here to 0..1 by the texture's size.
  \param pTextureInfo  The texture (nothing happens without one).
*/
// 0x837BA8A8
void AptTextureUnit::SetGameTextureInfo(tAptTextureInfo *pTextureInfo)
{
    if (pTextureInfo->texture == NULL)
    {
        return;
    }

    m_pTextureInfo = pTextureInfo;

#line 53
    const renderengine::Texture *pTexture = pTextureInfo->texture;
    XCORE_ASSERT(pTexture);

    float xScale = 1.0f / (float)pTexture->GetWidth();
    float yScale = 1.0f / (float)pTexture->GetHeight();

    m_textureTransform.GetElem(0, 0) *= xScale;
    m_textureTransform.GetElem(1, 0) *= xScale;
    m_textureTransform.GetElem(3, 0) *= xScale;
    m_textureTransform.GetElem(0, 1) *= yScale;
    m_textureTransform.GetElem(1, 1) *= yScale;
    m_textureTransform.GetElem(3, 1) *= yScale;

#line 87
    for (int i = 0; i < m_strip.NumVerts; i++)
    {
#line 91
        rw::math::vpu::Vector4 UV = m_strip.pPositions[i] * m_textureTransform;
        m_strip.pDrawUVs[i] = rw::math::vpu::Vector2(UV.GetX(), UV.GetY());
    }
}

/**
  \brief Draws the quad with its texture in its colour under Apt's colour transform (nothing when fully
         transparent or without a texture).
  \param vertexTransform  Apt's vertex matrix.
  \param overrideZDepth   Draw at zDepth instead of the unit's depth.
*/
// 0x837BAB10
void AptTextureUnit::Draw(const rw::math::vpu::Matrix44 &vertexTransform, xcore::tRGBA &colourScale, xcore::tRGBA &colourTranslate, bool overrideZDepth, float zDepth)
{
#line 100
    if (m_pTextureInfo == NULL || m_pTextureInfo->texture == NULL)
    {
        return;
    }

#line 103
    xcore::tRGBA colour = (m_colour * colourScale) + colourTranslate;

#line 105
    if (colour.Alpha() <= 0.0f)
    {
        return;
    }

#line 110
    rw::math::vpu::Vector4 *drawVerts = m_strip.pPositions;

    if (overrideZDepth)
    {
#line 117
        drawVerts = new (kMemCategory_FE, "AptTextureUnitTemporaryStrips", EA::Allocator::MEM_TEMP) rw::math::vpu::Vector4[m_strip.NumVerts];

        // Only the first three vertices get the depth (and are copied): as in the binary.
        for (int i = 0; i < 3; i++)
        {
            drawVerts[i] = m_strip.pPositions[i];
            drawVerts[i].GetZ() = zDepth;
        }
    }

#line 127
    TheSimpleDraw::Get().Draw_TriListTextured_Fasttrack(m_strip.NumVerts, drawVerts, m_strip.pDrawUVs, m_pTextureInfo->texture, colour, vertexTransform);

    if (overrideZDepth)
    {
        delete[] drawVerts;
    }
}

/**
  \brief Builds the strip of a solid cast element: its colour and one strip of 3 vertices per triangle (x, y pairs
         of the element's data at AptRenderingIntegration::ZDepth).
  \param pAptCastElement  The cast element (APTRENDERTYPE_SOLID).
*/
// 0x837BAD88
AptVectorUnit::AptVectorUnit(tAptCastRenderingElement *pAptCastElement)
    : AptRenderingUnit(pAptCastElement->Type)
{
#line 140
    XCORE_ASSERT(pAptCastElement->Type == APTRENDERTYPE_SOLID);

    m_colour = xcore::tRGBA(pAptCastElement->r, pAptCastElement->g, pAptCastElement->b, pAptCastElement->a);

#line 146
    m_numStrips = 1;

    if (m_numStrips > 0)
    {
#line 150
        m_pStrips = new (kMemCategory_FE, "AptVectorUnitStrips", EA::Allocator::MEM_PERM) tAptVectorStrip[m_numStrips];

        int k = 0;
        for (int i = 0; i < m_numStrips; i++)
        {
            tAptVectorStrip *pStrip = &m_pStrips[i];

#line 158
            pStrip->NumVerts = pAptCastElement->NumPrims * 3;

#line 160
            XCORE_ASSERT(pStrip->NumVerts);

#line 162
            pStrip->pPositions = new (kMemCategory_FE, "AptVectorUnitStrips", EA::Allocator::MEM_PERM) rw::math::vpu::Vector4[pStrip->NumVerts];

            for (int j = 0; j < pStrip->NumVerts; j++)
            {
                float x = pAptCastElement->pData[k++];
                float y = pAptCastElement->pData[k++];

                pStrip->pPositions[j] = rw::math::vpu::Vector4(x, y, AptRenderingIntegration::ZDepth, 1.0f);
            }
        }
    }
    else
    {
        m_pStrips = NULL;
    }
}

// 0x837BB0C8
AptVectorUnit::~AptVectorUnit()
{
    if (m_numStrips > 0)
    {
        for (int i = 0; i < m_numStrips; i++)
        {
            tAptVectorStrip *pStrip = &m_pStrips[i];
            delete[] pStrip->pPositions;
        }

        delete[] m_pStrips;
    }
}

/**
  \brief Draws the strips in the unit's colour under Apt's colour transform (nothing when fully transparent).
  \param vertexTransform  Apt's vertex matrix.
  \param overrideZDepth   Draw at zDepth instead of the unit's depth.
*/
// 0x837BB180
void AptVectorUnit::Draw(const rw::math::vpu::Matrix44 &vertexTransform, xcore::tRGBA &colourScale, xcore::tRGBA &colourTranslate, bool overrideZDepth, float zDepth)
{
#line 197
    xcore::tRGBA colour = (m_colour * colourScale) + colourTranslate;

#line 203
    if (colour.Alpha() <= 0.0f)
    {
        return;
    }

    tAptVectorStrip *pStrip;
    rw::math::vpu::Vector4 *drawVerts;

#line 209
    for (int i = 0; i < m_numStrips; i++)
    {
#line 211
        pStrip = &m_pStrips[i];

        if (overrideZDepth)
        {
#line 218
            drawVerts = new (kMemCategory_FE, "AptVectorUnitTemporaryStrips", EA::Allocator::MEM_TEMP) rw::math::vpu::Vector4[pStrip->NumVerts];

            for (int j = 0; j < pStrip->NumVerts; j++)
            {
                drawVerts[j] = pStrip->pPositions[j];
                drawVerts[j].GetZ() = zDepth;
            }
        }
        else
        {
            drawVerts = pStrip->pPositions;
        }

#line 231
        Sk8::Render::SimpleDraw::Draw_TriList draw(pStrip->NumVerts, drawVerts, colour, vertexTransform);

        if (overrideZDepth)
        {
            delete[] drawVerts;
        }
    }
}

/**
  \return  Strip number index.
*/
// 0x837BB418
const tAptVectorStrip *AptVectorUnit::GetStrip(int index)
{
#line 243
    XCORE_ASSERT(index < this->m_numStrips);
    return &m_pStrips[index];
}

/**
  \brief Creates the rendering unit of a cast element: a vector unit for a solid shape, a texture unit for a
         textured one (lines are not supported).
  \return  The new unit, or NULL.
*/
// 0x837BB480
AptRenderingUnit *AptRenderingUnitFactory::GenerateUnit(tAptCastRenderingElement *pAptCastElement)
{
    // The breaks after the returns are in the binary (dead branches).
    switch (pAptCastElement->Type)
    {
    case APTRENDERTYPE_SOLID:
        return new (kMemCategory_FE, "AptVectorUnit", EA::Allocator::MEM_PERM) AptVectorUnit(pAptCastElement);
        break;

    case APTRENDERTYPE_TEXTURECLAMPED:
    case APTRENDERTYPE_TEXTUREWRAPPED:
        return new (kMemCategory_FE, "AptTextureUnit", EA::Allocator::MEM_PERM) AptTextureUnit(pAptCastElement);
        break;

    default:
        return NULL;
    }
}

} // namespace FE
} // namespace Sk8
