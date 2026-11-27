// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::ViewerPresEntity: the presentation entity of the character previewer.

#ifndef PRESENTATION_VIEWER_VIEWERPRESENTITY_H
#define PRESENTATION_VIEWER_VIEWERPRESENTITY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "presentation/PresentationEntity.h"

namespace Schema {

class CharacterSchema;

} // namespace Schema

namespace Sk8 {

/// Presentation entity of the character previewer (432 bytes). Init adds the recipe and sets mMarqueeType from the recipe's
/// category; BindConstants binds the irradiance and light shader constants; Update and PreviewerUpdate pose the character
/// (poseBuffer, with the animation database m_animation_db_name) from the "Previewer" variables kPreviewerRotate (rotation)
/// and cvMayaBindPoseOnly (Maya bind pose); GetMtlSrtKeyList gives the material sort keys and DebugRender draws debug
/// information.
class ViewerPresEntity : public PresentationEntity
{
public:
    rw::math::vpu::Matrix44 *poseBuffer;
    float m_LastRotation;
    bool mMarqueeType;
    eastl::basic_string<char,eastl::allocator> m_animation_db_name;

    ViewerPresEntity();

    virtual ~ViewerPresEntity();

    virtual void BindConstants();

    virtual void Update();

    virtual const xcore::xvector<SORT_KEY_TYPE,37,0> &GetMtlSrtKeyList();

    virtual void Init(Schema::CharacterSchema *recipe);

    virtual void DebugRender();

    void PreviewerUpdate();
};

} // namespace Sk8

#endif // PRESENTATION_VIEWER_VIEWERPRESENTITY_H
