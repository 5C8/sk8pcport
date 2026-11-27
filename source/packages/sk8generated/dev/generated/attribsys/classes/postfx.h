// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::postfx: generated accessors for the "postfx" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_POSTFX_H
#define GENERATED_ATTRIBSYS_CLASSES_POSTFX_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "ext-include/maths/matrix.h"
#include "rw/math/vpu/vector4.h"

namespace Attrib {
namespace Gen {

/// Settings of the post-processing effects: bloom, depth of field, motion blur, the final colour
/// matrix (tints, brightness, contrast, mono), the FX colour treatments (greyscale, negative,
/// saturation, quantise) and the grunge vignette, plus debug switches; read by Sk8::Render::PostFX
/// (constructor, SetParameters, SetParameters_FX, SetParameters_Vignette, SetFinalMatrix,
/// GenerateBloomBuffers, Apply, ApplyUber).
class postfx : private Attrib::Instance
{
    typedef bool TypeOf_aEnableNISEffects;
    typedef bool TypeOf_AttribOveride;
    typedef float TypeOf_bloom_multiply_A;
    typedef float TypeOf_bloom_multiply_B;
    typedef float TypeOf_bloom_multiply_C;
    typedef float TypeOf_bloom_threshold;
    typedef float TypeOf_debug_bloomuvoffset;
    typedef bool TypeOf_debug_show_matte;
    typedef bool TypeOf_debug_showprocess;
    typedef bool TypeOf_debug_showstencil;
    typedef float TypeOf_DOF_Exposure_Max_CoC;
    typedef float TypeOf_DOF_Exposure_Max_Value;
    typedef float TypeOf_DOF_Exposure_Min_CoC;
    typedef float TypeOf_DOF_Exposure_Min_Value;
    typedef rw::math::vpu::Vector4 TypeOf_DOF_planes;
    typedef bool TypeOf_enabled;
    typedef Attrib::Types::Vector4 TypeOf_final_Blue_tint;
    typedef Attrib::Types::Vector4 TypeOf_final_Green_tint;
    typedef float TypeOf_final_mono_brightness;
    typedef float TypeOf_final_mono_contrast;
    typedef float TypeOf_final_mono_contrast_midpoint;
    typedef Attrib::Types::Vector4 TypeOf_final_Red_tint;
    typedef Attrib::Types::Vector4 TypeOf_final_RGB_brightness;
    typedef Attrib::Types::Vector4 TypeOf_final_RGB_contrast;
    typedef float TypeOf_fx_Brightness;
    typedef float TypeOf_fx_Contrast;
    typedef float TypeOf_fx_Contrast_Midpoint;
    typedef float TypeOf_fx_control_lerp;
    typedef bool TypeOf_fx_control_lerp_overide;
    typedef float TypeOf_fx_control_speed_maxspeed;
    typedef float TypeOf_fx_control_speed_minspeed;
    typedef float TypeOf_fx_Greyscale;
    typedef rw::math::vpu::Vector4 TypeOf_fx_grunge_vignette_center;
    typedef float TypeOf_fx_grunge_vignette_radius;
    typedef float TypeOf_fx_grunge_vignette_width;
    typedef bool TypeOf_fx_Negative;
    typedef float TypeOf_fx_NISFar_Dist;
    typedef float TypeOf_fx_NISNear_Dist;
    typedef float TypeOf_fx_PostBrightness;
    typedef float TypeOf_fx_PostModulate;
    typedef float TypeOf_fx_PostQuantise;
    typedef float TypeOf_fx_quantise_radius;
    typedef float TypeOf_fx_quantise_width;
    typedef Attrib::Types::Vector4 TypeOf_fx_Saturate_Colour;
    typedef float TypeOf_fx_Saturate_Intensity;
    typedef float TypeOf_fx_StencilIntensity;
    typedef float TypeOf_maxCoC;
    typedef bool TypeOf_motion_blur_enable;
    typedef float TypeOf_motion_blur_intensity;
    typedef Attrib::Types::Vector4 TypeOf_noise1_brightness;
    typedef Attrib::Types::Vector4 TypeOf_noise1_modulate;
    typedef rw::math::vpu::Vector4 TypeOf_noise1_scale;
    typedef rw::math::vpu::Vector4 TypeOf_noise1_scroll;
    typedef float TypeOf_screen_shrink;
    typedef bool TypeOf_tint_enable;

public:
    // 0x82EDF570
    static unsigned __int64 ClassKey()
    {
        return 0x46F43159BC8272ABull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x82EF2F00
    postfx(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    postfx(const Attrib::RefSpec &, unsigned int);

    postfx(const Attrib::Instance &);

    postfx(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x82EDF568
    ~postfx()
    {
    }

    unsigned __int64 GetClass() const;

    const Attrib::Instance &GetBase() const { return *this; }

    Attrib::Instance &GetBase() { return *this; }

    void Modify(unsigned __int64, unsigned int);

    unsigned __int64 GenerateUniqueKey(const char *) const;

    void Change(unsigned __int64);

    void Change(const Attrib::RefSpec &);

    void Change(const Attrib::Collection *);

    void ChangeWithDefault(unsigned __int64);

    void ChangeWithDefault(const Attrib::RefSpec &);

    const postfx &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const postfx &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const postfx &) const;

    using Attrib::Instance::GetCollection;
    using Attrib::Instance::GetParent;
    using Attrib::Instance::SetParent;
    using Attrib::Instance::IsValid;
    using Attrib::Instance::IsDynamic;
    using Attrib::Instance::GetDynamicCollection;
    using Attrib::Instance::GetConstCollection;
    using Attrib::Instance::GetParentCollection;
    using Attrib::Instance::Get;
    using Attrib::Instance::Lookup;
    using Attrib::Instance::Contains;
    using Attrib::Instance::Iterator;
    using Attrib::Instance::LocalAttribCount;
    using Attrib::Instance::Add;
    using Attrib::Instance::Remove;
    using Attrib::Instance::Unmodify;
    using Attrib::Instance::Reserve;
    using Attrib::Instance::Flatten;
    using Attrib::Instance::Clone;
    using Attrib::Instance::Merge;
    using Attrib::Instance::GetMsgPort;
    using Attrib::Instance::SetMsgPort;

    // 0x82EDF590
    const bool &aEnableNISEffects() const
    {
        const TypeOf_aEnableNISEffects *value = static_cast<const TypeOf_aEnableNISEffects *>(GetAttributePointer(0x73A897ED2667A528ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_aEnableNISEffects *>(Attrib::DefaultDataArea(sizeof(TypeOf_aEnableNISEffects)));
    }

    bool aEnableNISEffects(bool &) const;

    bool aEnableNISEffects(Attrib::TAttrib<bool> &) const;

    bool Set_aEnableNISEffects(const bool &);

    const bool &AttribOveride() const;

    bool AttribOveride(bool &) const;

    bool AttribOveride(Attrib::TAttrib<bool> &) const;

    bool Set_AttribOveride(const bool &);

    const float &bloom_multiply_A() const;

    bool bloom_multiply_A(float &) const;

    bool bloom_multiply_A(Attrib::TAttrib<float> &) const;

    bool Set_bloom_multiply_A(const float &);

    const float &bloom_multiply_B() const;

    bool bloom_multiply_B(float &) const;

    bool bloom_multiply_B(Attrib::TAttrib<float> &) const;

    bool Set_bloom_multiply_B(const float &);

    const float &bloom_multiply_C() const;

    bool bloom_multiply_C(float &) const;

    bool bloom_multiply_C(Attrib::TAttrib<float> &) const;

    bool Set_bloom_multiply_C(const float &);

    // 0x82EDF5F0
    const float &bloom_threshold() const
    {
        const TypeOf_bloom_threshold *value = static_cast<const TypeOf_bloom_threshold *>(GetAttributePointer(0x1C226B5FDD1A430Dull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_bloom_threshold *>(Attrib::DefaultDataArea(sizeof(TypeOf_bloom_threshold)));
    }

    bool bloom_threshold(float &) const;

    bool bloom_threshold(Attrib::TAttrib<float> &) const;

    bool Set_bloom_threshold(const float &);

    // 0x82EDF650
    const float &debug_bloomuvoffset() const
    {
        const TypeOf_debug_bloomuvoffset *value = static_cast<const TypeOf_debug_bloomuvoffset *>(GetAttributePointer(0x88A3DA4A1D1D4179ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_debug_bloomuvoffset *>(Attrib::DefaultDataArea(sizeof(TypeOf_debug_bloomuvoffset)));
    }

    bool debug_bloomuvoffset(float &) const;

    bool debug_bloomuvoffset(Attrib::TAttrib<float> &) const;

    bool Set_debug_bloomuvoffset(const float &);

    const bool &debug_show_matte() const;

    bool debug_show_matte(bool &) const;

    bool debug_show_matte(Attrib::TAttrib<bool> &) const;

    bool Set_debug_show_matte(const bool &);

    // 0x82EDF6B0
    const bool &debug_showprocess() const
    {
        const TypeOf_debug_showprocess *value = static_cast<const TypeOf_debug_showprocess *>(GetAttributePointer(0xDE28DC51848E90D8ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_debug_showprocess *>(Attrib::DefaultDataArea(sizeof(TypeOf_debug_showprocess)));
    }

    bool debug_showprocess(bool &) const;

    bool debug_showprocess(Attrib::TAttrib<bool> &) const;

    bool Set_debug_showprocess(const bool &);

    // 0x82EDF710
    const bool &debug_showstencil() const
    {
        const TypeOf_debug_showstencil *value = static_cast<const TypeOf_debug_showstencil *>(GetAttributePointer(0xF71B7FDA6A2CCCC4ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_debug_showstencil *>(Attrib::DefaultDataArea(sizeof(TypeOf_debug_showstencil)));
    }

    bool debug_showstencil(bool &) const;

    bool debug_showstencil(Attrib::TAttrib<bool> &) const;

    bool Set_debug_showstencil(const bool &);

    // 0x82EDF770
    const float &DOF_Exposure_Max_CoC() const
    {
        const TypeOf_DOF_Exposure_Max_CoC *value = static_cast<const TypeOf_DOF_Exposure_Max_CoC *>(GetAttributePointer(0xE90BC76A36076ACCull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_DOF_Exposure_Max_CoC *>(Attrib::DefaultDataArea(sizeof(TypeOf_DOF_Exposure_Max_CoC)));
    }

    bool DOF_Exposure_Max_CoC(float &) const;

    bool DOF_Exposure_Max_CoC(Attrib::TAttrib<float> &) const;

    bool Set_DOF_Exposure_Max_CoC(const float &);

    // 0x82EDF7D0
    const float &DOF_Exposure_Max_Value() const
    {
        const TypeOf_DOF_Exposure_Max_Value *value = static_cast<const TypeOf_DOF_Exposure_Max_Value *>(GetAttributePointer(0x636016E024460B93ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_DOF_Exposure_Max_Value *>(Attrib::DefaultDataArea(sizeof(TypeOf_DOF_Exposure_Max_Value)));
    }

    bool DOF_Exposure_Max_Value(float &) const;

    bool DOF_Exposure_Max_Value(Attrib::TAttrib<float> &) const;

    bool Set_DOF_Exposure_Max_Value(const float &);

    // 0x82EDF830
    const float &DOF_Exposure_Min_CoC() const
    {
        const TypeOf_DOF_Exposure_Min_CoC *value = static_cast<const TypeOf_DOF_Exposure_Min_CoC *>(GetAttributePointer(0xAAC73C007F343E21ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_DOF_Exposure_Min_CoC *>(Attrib::DefaultDataArea(sizeof(TypeOf_DOF_Exposure_Min_CoC)));
    }

    bool DOF_Exposure_Min_CoC(float &) const;

    bool DOF_Exposure_Min_CoC(Attrib::TAttrib<float> &) const;

    bool Set_DOF_Exposure_Min_CoC(const float &);

    // 0x82EDF890
    const float &DOF_Exposure_Min_Value() const
    {
        const TypeOf_DOF_Exposure_Min_Value *value = static_cast<const TypeOf_DOF_Exposure_Min_Value *>(GetAttributePointer(0xD2B132C5F4BD450Bull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_DOF_Exposure_Min_Value *>(Attrib::DefaultDataArea(sizeof(TypeOf_DOF_Exposure_Min_Value)));
    }

    bool DOF_Exposure_Min_Value(float &) const;

    bool DOF_Exposure_Min_Value(Attrib::TAttrib<float> &) const;

    bool Set_DOF_Exposure_Min_Value(const float &);

    // 0x82EDF8F0
    const rw::math::vpu::Vector4 &DOF_planes() const
    {
        const TypeOf_DOF_planes *value = static_cast<const TypeOf_DOF_planes *>(GetAttributePointer(0xF53954F62983A1C0ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_DOF_planes *>(Attrib::DefaultDataArea(sizeof(TypeOf_DOF_planes)));
    }

    bool DOF_planes(rw::math::vpu::Vector4 &) const;

    bool DOF_planes(Attrib::TAttrib<rw::math::vpu::Vector4> &) const;

    bool Set_DOF_planes(const rw::math::vpu::Vector4 &);

    const bool &enabled() const;

    bool enabled(bool &) const;

    bool enabled(Attrib::TAttrib<bool> &) const;

    bool Set_enabled(const bool &);

    // 0x82EDF950
    const Attrib::Types::Vector4 &final_Blue_tint() const
    {
        const TypeOf_final_Blue_tint *value = static_cast<const TypeOf_final_Blue_tint *>(GetAttributePointer(0xDD9E13945C3B7A90ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_final_Blue_tint *>(Attrib::DefaultDataArea(sizeof(TypeOf_final_Blue_tint)));
    }

    bool final_Blue_tint(Attrib::Types::Vector4 &) const;

    bool final_Blue_tint(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_final_Blue_tint(const Attrib::Types::Vector4 &);

    // 0x82EDF9B0
    const Attrib::Types::Vector4 &final_Green_tint() const
    {
        const TypeOf_final_Green_tint *value = static_cast<const TypeOf_final_Green_tint *>(GetAttributePointer(0x0D05471E6C6BD7DBull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_final_Green_tint *>(Attrib::DefaultDataArea(sizeof(TypeOf_final_Green_tint)));
    }

    bool final_Green_tint(Attrib::Types::Vector4 &) const;

    bool final_Green_tint(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_final_Green_tint(const Attrib::Types::Vector4 &);

    // 0x82EDFA10
    const float &final_mono_brightness() const
    {
        const TypeOf_final_mono_brightness *value = static_cast<const TypeOf_final_mono_brightness *>(GetAttributePointer(0x34208B03222CFA4Cull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_final_mono_brightness *>(Attrib::DefaultDataArea(sizeof(TypeOf_final_mono_brightness)));
    }

    bool final_mono_brightness(float &) const;

    bool final_mono_brightness(Attrib::TAttrib<float> &) const;

    bool Set_final_mono_brightness(const float &);

    // 0x82EDFA70
    const float &final_mono_contrast() const
    {
        const TypeOf_final_mono_contrast *value = static_cast<const TypeOf_final_mono_contrast *>(GetAttributePointer(0x7B6FEBF1507321BAull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_final_mono_contrast *>(Attrib::DefaultDataArea(sizeof(TypeOf_final_mono_contrast)));
    }

    bool final_mono_contrast(float &) const;

    bool final_mono_contrast(Attrib::TAttrib<float> &) const;

    bool Set_final_mono_contrast(const float &);

    // 0x82EDFAD0
    const float &final_mono_contrast_midpoint() const
    {
        const TypeOf_final_mono_contrast_midpoint *value = static_cast<const TypeOf_final_mono_contrast_midpoint *>(GetAttributePointer(0x419CDDF18B68907Aull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_final_mono_contrast_midpoint *>(Attrib::DefaultDataArea(sizeof(TypeOf_final_mono_contrast_midpoint)));
    }

    bool final_mono_contrast_midpoint(float &) const;

    bool final_mono_contrast_midpoint(Attrib::TAttrib<float> &) const;

    bool Set_final_mono_contrast_midpoint(const float &);

    // 0x82EDFB30
    const Attrib::Types::Vector4 &final_Red_tint() const
    {
        const TypeOf_final_Red_tint *value = static_cast<const TypeOf_final_Red_tint *>(GetAttributePointer(0x04DE6A6C0D702554ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_final_Red_tint *>(Attrib::DefaultDataArea(sizeof(TypeOf_final_Red_tint)));
    }

    bool final_Red_tint(Attrib::Types::Vector4 &) const;

    bool final_Red_tint(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_final_Red_tint(const Attrib::Types::Vector4 &);

    // 0x82EDFB90
    const Attrib::Types::Vector4 &final_RGB_brightness() const
    {
        const TypeOf_final_RGB_brightness *value = static_cast<const TypeOf_final_RGB_brightness *>(GetAttributePointer(0x3D4170BFF2E8122Eull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_final_RGB_brightness *>(Attrib::DefaultDataArea(sizeof(TypeOf_final_RGB_brightness)));
    }

    bool final_RGB_brightness(Attrib::Types::Vector4 &) const;

    bool final_RGB_brightness(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_final_RGB_brightness(const Attrib::Types::Vector4 &);

    const Attrib::Types::Vector4 &final_RGB_contrast() const;

    bool final_RGB_contrast(Attrib::Types::Vector4 &) const;

    bool final_RGB_contrast(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_final_RGB_contrast(const Attrib::Types::Vector4 &);

    // 0x82EDFBF0
    const float &fx_Brightness() const
    {
        const TypeOf_fx_Brightness *value = static_cast<const TypeOf_fx_Brightness *>(GetAttributePointer(0x115CE17A7468B2A2ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_fx_Brightness *>(Attrib::DefaultDataArea(sizeof(TypeOf_fx_Brightness)));
    }

    bool fx_Brightness(float &) const;

    bool fx_Brightness(Attrib::TAttrib<float> &) const;

    bool Set_fx_Brightness(const float &);

    // 0x82EDFC50
    const float &fx_Contrast() const
    {
        const TypeOf_fx_Contrast *value = static_cast<const TypeOf_fx_Contrast *>(GetAttributePointer(0x2D8565E8DB0C47EBull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_fx_Contrast *>(Attrib::DefaultDataArea(sizeof(TypeOf_fx_Contrast)));
    }

    bool fx_Contrast(float &) const;

    bool fx_Contrast(Attrib::TAttrib<float> &) const;

    bool Set_fx_Contrast(const float &);

    // 0x82EDFCB0
    const float &fx_Contrast_Midpoint() const
    {
        const TypeOf_fx_Contrast_Midpoint *value = static_cast<const TypeOf_fx_Contrast_Midpoint *>(GetAttributePointer(0xB35EA6884AF61148ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_fx_Contrast_Midpoint *>(Attrib::DefaultDataArea(sizeof(TypeOf_fx_Contrast_Midpoint)));
    }

    bool fx_Contrast_Midpoint(float &) const;

    bool fx_Contrast_Midpoint(Attrib::TAttrib<float> &) const;

    bool Set_fx_Contrast_Midpoint(const float &);

    const float &fx_control_lerp() const;

    bool fx_control_lerp(float &) const;

    bool fx_control_lerp(Attrib::TAttrib<float> &) const;

    bool Set_fx_control_lerp(const float &);

    const bool &fx_control_lerp_overide() const;

    bool fx_control_lerp_overide(bool &) const;

    bool fx_control_lerp_overide(Attrib::TAttrib<bool> &) const;

    bool Set_fx_control_lerp_overide(const bool &);

    const float &fx_control_speed_maxspeed() const;

    bool fx_control_speed_maxspeed(float &) const;

    bool fx_control_speed_maxspeed(Attrib::TAttrib<float> &) const;

    bool Set_fx_control_speed_maxspeed(const float &);

    const float &fx_control_speed_minspeed() const;

    bool fx_control_speed_minspeed(float &) const;

    bool fx_control_speed_minspeed(Attrib::TAttrib<float> &) const;

    bool Set_fx_control_speed_minspeed(const float &);

    // 0x82EDFD10
    const float &fx_Greyscale() const
    {
        const TypeOf_fx_Greyscale *value = static_cast<const TypeOf_fx_Greyscale *>(GetAttributePointer(0xBC14BA39611FA609ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_fx_Greyscale *>(Attrib::DefaultDataArea(sizeof(TypeOf_fx_Greyscale)));
    }

    bool fx_Greyscale(float &) const;

    bool fx_Greyscale(Attrib::TAttrib<float> &) const;

    bool Set_fx_Greyscale(const float &);

    // 0x82EDFD70
    const rw::math::vpu::Vector4 &fx_grunge_vignette_center() const
    {
        const TypeOf_fx_grunge_vignette_center *value = static_cast<const TypeOf_fx_grunge_vignette_center *>(GetAttributePointer(0x9A959CE33D88D724ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_fx_grunge_vignette_center *>(Attrib::DefaultDataArea(sizeof(TypeOf_fx_grunge_vignette_center)));
    }

    bool fx_grunge_vignette_center(rw::math::vpu::Vector4 &) const;

    bool fx_grunge_vignette_center(Attrib::TAttrib<rw::math::vpu::Vector4> &) const;

    bool Set_fx_grunge_vignette_center(const rw::math::vpu::Vector4 &);

    // 0x82EDFDD0
    const float &fx_grunge_vignette_radius() const
    {
        const TypeOf_fx_grunge_vignette_radius *value = static_cast<const TypeOf_fx_grunge_vignette_radius *>(GetAttributePointer(0xE7E20E86932EFE42ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_fx_grunge_vignette_radius *>(Attrib::DefaultDataArea(sizeof(TypeOf_fx_grunge_vignette_radius)));
    }

    bool fx_grunge_vignette_radius(float &) const;

    bool fx_grunge_vignette_radius(Attrib::TAttrib<float> &) const;

    bool Set_fx_grunge_vignette_radius(const float &);

    // 0x82EDFE30
    const float &fx_grunge_vignette_width() const
    {
        const TypeOf_fx_grunge_vignette_width *value = static_cast<const TypeOf_fx_grunge_vignette_width *>(GetAttributePointer(0x44112097D99056BFull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_fx_grunge_vignette_width *>(Attrib::DefaultDataArea(sizeof(TypeOf_fx_grunge_vignette_width)));
    }

    bool fx_grunge_vignette_width(float &) const;

    bool fx_grunge_vignette_width(Attrib::TAttrib<float> &) const;

    bool Set_fx_grunge_vignette_width(const float &);

    // 0x82EDFE90
    const bool &fx_Negative() const
    {
        const TypeOf_fx_Negative *value = static_cast<const TypeOf_fx_Negative *>(GetAttributePointer(0xB3E0EC6C65B57077ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_fx_Negative *>(Attrib::DefaultDataArea(sizeof(TypeOf_fx_Negative)));
    }

    bool fx_Negative(bool &) const;

    bool fx_Negative(Attrib::TAttrib<bool> &) const;

    bool Set_fx_Negative(const bool &);

    const float &fx_NISFar_Dist() const;

    bool fx_NISFar_Dist(float &) const;

    bool fx_NISFar_Dist(Attrib::TAttrib<float> &) const;

    bool Set_fx_NISFar_Dist(const float &);

    const float &fx_NISNear_Dist() const;

    bool fx_NISNear_Dist(float &) const;

    bool fx_NISNear_Dist(Attrib::TAttrib<float> &) const;

    bool Set_fx_NISNear_Dist(const float &);

    // 0x82EDFEF0
    const float &fx_PostBrightness() const
    {
        const TypeOf_fx_PostBrightness *value = static_cast<const TypeOf_fx_PostBrightness *>(GetAttributePointer(0xFC0C9B61C0A9096Full, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_fx_PostBrightness *>(Attrib::DefaultDataArea(sizeof(TypeOf_fx_PostBrightness)));
    }

    bool fx_PostBrightness(float &) const;

    bool fx_PostBrightness(Attrib::TAttrib<float> &) const;

    bool Set_fx_PostBrightness(const float &);

    // 0x82EDFF50
    const float &fx_PostModulate() const
    {
        const TypeOf_fx_PostModulate *value = static_cast<const TypeOf_fx_PostModulate *>(GetAttributePointer(0xF838FEF05292F2FEull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_fx_PostModulate *>(Attrib::DefaultDataArea(sizeof(TypeOf_fx_PostModulate)));
    }

    bool fx_PostModulate(float &) const;

    bool fx_PostModulate(Attrib::TAttrib<float> &) const;

    bool Set_fx_PostModulate(const float &);

    // 0x82EDFFB0
    const float &fx_PostQuantise() const
    {
        const TypeOf_fx_PostQuantise *value = static_cast<const TypeOf_fx_PostQuantise *>(GetAttributePointer(0xF08626375060E3B7ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_fx_PostQuantise *>(Attrib::DefaultDataArea(sizeof(TypeOf_fx_PostQuantise)));
    }

    bool fx_PostQuantise(float &) const;

    bool fx_PostQuantise(Attrib::TAttrib<float> &) const;

    bool Set_fx_PostQuantise(const float &);

    // 0x82EE0010
    const float &fx_quantise_radius() const
    {
        const TypeOf_fx_quantise_radius *value = static_cast<const TypeOf_fx_quantise_radius *>(GetAttributePointer(0xB64661AF4753C735ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_fx_quantise_radius *>(Attrib::DefaultDataArea(sizeof(TypeOf_fx_quantise_radius)));
    }

    bool fx_quantise_radius(float &) const;

    bool fx_quantise_radius(Attrib::TAttrib<float> &) const;

    bool Set_fx_quantise_radius(const float &);

    // 0x82EE0070
    const float &fx_quantise_width() const
    {
        const TypeOf_fx_quantise_width *value = static_cast<const TypeOf_fx_quantise_width *>(GetAttributePointer(0xA304A5E07845E6ADull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_fx_quantise_width *>(Attrib::DefaultDataArea(sizeof(TypeOf_fx_quantise_width)));
    }

    bool fx_quantise_width(float &) const;

    bool fx_quantise_width(Attrib::TAttrib<float> &) const;

    bool Set_fx_quantise_width(const float &);

    // 0x82EE00D0
    const Attrib::Types::Vector4 &fx_Saturate_Colour() const
    {
        const TypeOf_fx_Saturate_Colour *value = static_cast<const TypeOf_fx_Saturate_Colour *>(GetAttributePointer(0xD8562F47882B35CDull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_fx_Saturate_Colour *>(Attrib::DefaultDataArea(sizeof(TypeOf_fx_Saturate_Colour)));
    }

    bool fx_Saturate_Colour(Attrib::Types::Vector4 &) const;

    bool fx_Saturate_Colour(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_fx_Saturate_Colour(const Attrib::Types::Vector4 &);

    // 0x82EE0130
    const float &fx_Saturate_Intensity() const
    {
        const TypeOf_fx_Saturate_Intensity *value = static_cast<const TypeOf_fx_Saturate_Intensity *>(GetAttributePointer(0xA010F4BA3E4CA905ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_fx_Saturate_Intensity *>(Attrib::DefaultDataArea(sizeof(TypeOf_fx_Saturate_Intensity)));
    }

    bool fx_Saturate_Intensity(float &) const;

    bool fx_Saturate_Intensity(Attrib::TAttrib<float> &) const;

    bool Set_fx_Saturate_Intensity(const float &);

    // 0x82EE0190
    const float &fx_StencilIntensity() const
    {
        const TypeOf_fx_StencilIntensity *value = static_cast<const TypeOf_fx_StencilIntensity *>(GetAttributePointer(0xD98FACCCE74380D8ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_fx_StencilIntensity *>(Attrib::DefaultDataArea(sizeof(TypeOf_fx_StencilIntensity)));
    }

    bool fx_StencilIntensity(float &) const;

    bool fx_StencilIntensity(Attrib::TAttrib<float> &) const;

    bool Set_fx_StencilIntensity(const float &);

    // 0x82EE01F0
    const float &maxCoC() const
    {
        const TypeOf_maxCoC *value = static_cast<const TypeOf_maxCoC *>(GetAttributePointer(0x368B9887963ED632ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_maxCoC *>(Attrib::DefaultDataArea(sizeof(TypeOf_maxCoC)));
    }

    bool maxCoC(float &) const;

    bool maxCoC(Attrib::TAttrib<float> &) const;

    bool Set_maxCoC(const float &);

    // 0x82EE0250
    const bool &motion_blur_enable() const
    {
        const TypeOf_motion_blur_enable *value = static_cast<const TypeOf_motion_blur_enable *>(GetAttributePointer(0x6280B5C86D1BB1CFull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_motion_blur_enable *>(Attrib::DefaultDataArea(sizeof(TypeOf_motion_blur_enable)));
    }

    bool motion_blur_enable(bool &) const;

    bool motion_blur_enable(Attrib::TAttrib<bool> &) const;

    bool Set_motion_blur_enable(const bool &);

    // 0x82EE02B0
    const float &motion_blur_intensity() const
    {
        const TypeOf_motion_blur_intensity *value = static_cast<const TypeOf_motion_blur_intensity *>(GetAttributePointer(0xBF9461E3A8A4C420ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_motion_blur_intensity *>(Attrib::DefaultDataArea(sizeof(TypeOf_motion_blur_intensity)));
    }

    bool motion_blur_intensity(float &) const;

    bool motion_blur_intensity(Attrib::TAttrib<float> &) const;

    bool Set_motion_blur_intensity(const float &);

    const Attrib::Types::Vector4 &noise1_brightness() const;

    bool noise1_brightness(Attrib::Types::Vector4 &) const;

    bool noise1_brightness(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_noise1_brightness(const Attrib::Types::Vector4 &);

    const Attrib::Types::Vector4 &noise1_modulate() const;

    bool noise1_modulate(Attrib::Types::Vector4 &) const;

    bool noise1_modulate(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_noise1_modulate(const Attrib::Types::Vector4 &);

    const rw::math::vpu::Vector4 &noise1_scale() const;

    bool noise1_scale(rw::math::vpu::Vector4 &) const;

    bool noise1_scale(Attrib::TAttrib<rw::math::vpu::Vector4> &) const;

    bool Set_noise1_scale(const rw::math::vpu::Vector4 &);

    const rw::math::vpu::Vector4 &noise1_scroll() const;

    bool noise1_scroll(rw::math::vpu::Vector4 &) const;

    bool noise1_scroll(Attrib::TAttrib<rw::math::vpu::Vector4> &) const;

    bool Set_noise1_scroll(const rw::math::vpu::Vector4 &);

    const float &screen_shrink() const;

    bool screen_shrink(float &) const;

    bool screen_shrink(Attrib::TAttrib<float> &) const;

    bool Set_screen_shrink(const float &);

    const bool &tint_enable() const;

    bool tint_enable(bool &) const;

    bool tint_enable(Attrib::TAttrib<bool> &) const;

    bool Set_tint_enable(const bool &);

private:
    static unsigned int GetLayoutSize();

    static const postfx &ConvertFromInstance(const Attrib::Instance &);

    static postfx &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_POSTFX_H
