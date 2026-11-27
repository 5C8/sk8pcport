// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::AptRenderingUnit: drawable pieces (textured and vector shapes) built from Apt cast elements.

#ifndef FE_APT_APTRENDERINGUNIT_H
#define FE_APT_APTRENDERINGUNIT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/fe_thumbnail.h"

namespace Sk8 {
namespace FE {

struct tAptTextureInfo;

/// Base of the units an Apt cast element is rendered with; m_type says which kind it is.
class AptRenderingUnit
{
    eAptRenderType m_type;

public:
    AptRenderingUnit(eAptRenderType type)
    : m_type(type)
    {
    }

    virtual ~AptRenderingUnit()
    {
    }

    eAptRenderType GetType()
    {
        return m_type;
    }

    virtual void Draw(const rw::math::vpu::Matrix44 &, xcore::tRGBA &, xcore::tRGBA &, bool, float) = 0;

#if !defined(EA_PLATFORM_XENON)
    /// PC: the unit's vector strips (the bounds of full-screen shapes, AptRenderingIntegration).
    virtual int PcStripCount() const { return 0; }
    virtual const tAptVectorStrip *PcStrip(int) const { return NULL; }
#endif
};

/// Creates the rendering unit that matches an Apt cast element's type.
class AptRenderingUnitFactory
{
public:
    AptRenderingUnitFactory();

    virtual ~AptRenderingUnitFactory();

    static AptRenderingUnit *GenerateUnit(tAptCastRenderingElement *pAptCastElement);
};

/// Textured strip: one vector strip drawn with an Apt texture, a colour and a texture transform.
class AptTextureUnit : public AptRenderingUnit
{
    tAptVectorStrip m_strip;
    xcore::tRGBA m_colour;
    int m_aptTextureID;
    rw::math::vpu::Matrix44 m_textureTransform;
    tAptTextureInfo *m_pTextureInfo;

public:
    AptTextureUnit(tAptCastRenderingElement *pAptCastElement);

    virtual ~AptTextureUnit();

    int GetAptTextureID()
    {
        return m_aptTextureID;
    }

    void SetGameTextureInfo(tAptTextureInfo *pTextureInfo);

#if !defined(EA_PLATFORM_XENON)
    virtual int PcStripCount() const { return 1; }
    virtual const tAptVectorStrip *PcStrip(int) const { return &m_strip; }
#endif

    virtual void Draw(const rw::math::vpu::Matrix44 &vertexTransform, xcore::tRGBA &colourScale, xcore::tRGBA &colourTranslate, bool overrideZDepth, float zDepth);
};

/// Untextured vector shape: m_numStrips vector strips drawn in one colour.
class AptVectorUnit : public AptRenderingUnit
{
    int m_numStrips;
    tAptVectorStrip *m_pStrips;
    xcore::tRGBA m_colour;

public:
    AptVectorUnit(tAptCastRenderingElement *pAptCastElement);

    virtual ~AptVectorUnit();

    virtual void Draw(const rw::math::vpu::Matrix44 &vertexTransform, xcore::tRGBA &colourScale, xcore::tRGBA &colourTranslate, bool overrideZDepth, float zDepth);

    const tAptVectorStrip *GetStrip(int index);

#if !defined(EA_PLATFORM_XENON)
    virtual int PcStripCount() const { return m_numStrips; }
    virtual const tAptVectorStrip *PcStrip(int index) const { return &m_pStrips[index]; }
#endif
};

} // namespace FE
} // namespace Sk8

#endif // FE_APT_APTRENDERINGUNIT_H
