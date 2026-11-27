// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::RibbonPresEntity: the render entity of one challenge ribbon marker.

#ifndef PRESENTATION_RIBBON_RIBBONPRESENTITY_H
#define PRESENTATION_RIBBON_RIBBONPRESENTITY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "presentation/world/worldpresentity.h"

namespace Sk8 {

/// A ribbon marker model: its animation timer (x time, y alpha), scale, 2D and 3D colours and two
/// lights, passed to its shader as constants; enabling it restarts the animation.
class RibbonPresEntity : public WorldPresEntity
{
    rw::math::vpu::Vector4 m_Timer;
    rw::math::vpu::Vector4 m_ScaleFactor;
    rw::math::vpu::Vector4 m_Colour2d;
    rw::math::vpu::Vector4 m_Colour3d;
    rw::math::vpu::Vector4 m_LightAColour;
    rw::math::vpu::Vector4 m_LightBColour;
    rw::math::vpu::Vector4 m_LightADir;
    rw::math::vpu::Vector4 m_LightBDir;
    float m_AnimDuration;
    bool m_Enable;

public:
    RibbonPresEntity(const pegasus::tInstance *modelData);

    virtual ~RibbonPresEntity();

    void SelectTechnique(float);

    virtual void UpdateConstants();

    void Update(float dT);

    // 0x82DF1090
    void SetAlpha(float alpha)
    {
        m_Timer.SetY(alpha);
    }

    // 0x82E059C8
    virtual bool IsEnabled()
    {
        return m_Enable;
    }

    /// Enables or disables the ribbon; the timer restarts at time 0, fully opaque.
    // 0x82E059D8
    virtual void SetEnable(bool e)
    {
        m_Enable = e;
        m_Timer = rw::math::vpu::Vector4(0.0f, 1.0f, 0.0f, 0.0f);
    }

    // 0x82DF10C0
    void SetAnimDuration(float duration)
    {
        m_AnimDuration = duration;
    }

    float GetAnimDuration() const;

    void SetTime(float);

    float GetTime() const;

    // 0x82DF10D0
    void SetLightA(rw::math::vpu::Vector4 dir, rw::math::vpu::Vector4 clr)
    {
        m_LightAColour = clr;
        m_LightADir = dir;
    }

    // 0x82DF10F8
    void SetLightB(rw::math::vpu::Vector4 dir, rw::math::vpu::Vector4 clr)
    {
        m_LightBColour = clr;
        m_LightBDir = dir;
    }

    // 0x82DF1120
    void SetColour2d(rw::math::vpu::Vector4 clr)
    {
        m_Colour2d = clr;
    }

    rw::math::vpu::Vector4 GetColour2d() const;

    // 0x82DF1138
    void SetColour3d(rw::math::vpu::Vector4 clr)
    {
        m_Colour3d = clr;
    }

    rw::math::vpu::Vector4 GetColour3d() const;

    // 0x82DF1150
    void SetScaleFactor(float f)
    {
        m_ScaleFactor.SetX(f);
    }

    float GetScaleFactor() const;

    // 0x82DFF570
    void UpdateMatrix(const rw::math::vpu::Matrix44 &matrix)
    {
        SetLocalToWorldMatrix(matrix);
        CalculateWorldSpaceBoundingBoxes();
    }

protected:
    virtual void BindConstants();
};

} // namespace Sk8

#endif // PRESENTATION_RIBBON_RIBBONPRESENTITY_H
