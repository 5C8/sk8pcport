// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::material_model: generated accessors for the "material_model" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_MATERIAL_MODEL_H
#define GENERATED_ATTRIBSYS_CLASSES_MATERIAL_MODEL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "ext-include/maths/matrix.h"
#include "rw/math/vpu/vector4.h"

namespace Sk8 {
namespace Render {

// Defined in render/renderreflecttypes.h (only referenced here; it is reached through renderman.h ->
// render/renderreflecttypes.h, which leads here through postprocessor.h).
struct tTechniqueData;

} // namespace Render
} // namespace Sk8

namespace Attrib {
namespace Gen {

/// Shader parameters of a render material (colours, tints, specular, fog, sky, bloom, shadow, rim
/// light, lightmap and water settings, the technique and texture samples); class key built by
/// ScopeMan::CreateAllMaterialsFromAttribulator, Sk8::Render::PostFX (constructor; exposure read by
/// ApplyToneMap, GenerateBloomBuffers, SetParameters) and the Sk8::SkaterPresEntity constructor
/// (vtx_offset read by InitSkinParams, PreClothUpdate).
class material_model : private Attrib::Instance
{
    typedef Attrib::Types::Vector4 TypeOf_ambient_color;
    typedef rw::math::vpu::Vector4 TypeOf_anisotropy;
    typedef rw::math::vpu::Vector4 TypeOf_anisotropy_roughness;
    typedef rw::math::vpu::Vector4 TypeOf_brightness_modulator;
    typedef rw::math::vpu::Vector4 TypeOf_card_blend;
    typedef rw::math::vpu::Vector4 TypeOf_desaturate;
    typedef rw::math::vpu::Vector4 TypeOf_diffuse_scale;
    typedef Attrib::Types::Vector4 TypeOf_diffuse_tint;
    typedef Attrib::Types::Vector4 TypeOf_diffuse_tint0;
    typedef rw::math::vpu::Vector4 TypeOf_diffusevideo_bloom;
    typedef Attrib::Types::Vector4 TypeOf_exposure;
    typedef Attrib::Types::Vector4 TypeOf_fake_bloom_color_dot;
    typedef Attrib::Types::Vector4 TypeOf_fog_colour;
    typedef Attrib::Types::Vector4 TypeOf_fog_near_taper_max;
    typedef Attrib::Types::Vector4 TypeOf_fresnel_exponent;
    typedef Attrib::Types::Vector4 TypeOf_heightMapScale;
    typedef rw::math::vpu::Vector4 TypeOf_light_channels;
    typedef rw::math::vpu::Vector4 TypeOf_light_channels0;
    typedef rw::math::vpu::Vector4 TypeOf_lightmap_level;
    typedef Attrib::Types::Vector4 TypeOf_LM_Hi_Col;
    typedef Attrib::Types::Vector4 TypeOf_LM_Lo_Col;
    typedef Attrib::Types::Vector4 TypeOf_luminance_color;
    typedef rw::math::vpu::Vector4 TypeOf_mipmap_control;
    typedef rw::math::vpu::Vector4 TypeOf_normal_map_brightness;
    typedef Attrib::Types::Vector4 TypeOf_normal_map_multiplier;
    typedef Attrib::Types::Vector4 TypeOf_palette;
    typedef rw::math::vpu::Vector4 TypeOf_quad;
    typedef rw::math::vpu::Vector4 TypeOf_rimLightSpread;
    typedef rw::math::vpu::Vector4 TypeOf_rimLightSunCrank;
    typedef rw::math::vpu::Vector4 TypeOf_rimLightTint;
    typedef rw::math::vpu::Vector4 TypeOf_second_spec;
    typedef rw::math::vpu::Vector4 TypeOf_shadow_bias;
    typedef Attrib::Types::Vector4 TypeOf_shadow_color;
    typedef rw::math::vpu::Vector4 TypeOf_shadow_scale;
    typedef float TypeOf_sky_antisun_power;
    typedef float TypeOf_sky_bloom_base_brightness;
    typedef float TypeOf_sky_bloom_dot_multiplier;
    typedef float TypeOf_sky_bloom_dot_power;
    typedef Attrib::Types::Vector4 TypeOf_sky_bloom_intensity;
    typedef Attrib::Types::Vector4 TypeOf_sky_bloom_power_multiplier_base;
    typedef Attrib::Types::Vector4 TypeOf_sky_color_antisun;
    typedef Attrib::Types::Vector4 TypeOf_sky_color_antisun_intensity;
    typedef Attrib::Types::Vector4 TypeOf_sky_color_horizon;
    typedef Attrib::Types::Vector4 TypeOf_sky_color_horizon_intensity;
    typedef Attrib::Types::Vector4 TypeOf_sky_color_peak;
    typedef Attrib::Types::Vector4 TypeOf_sky_color_peak_intensity;
    typedef Attrib::Types::Vector4 TypeOf_sky_color_sun;
    typedef Attrib::Types::Vector4 TypeOf_sky_color_sun_intensity;
    typedef Attrib::Types::Vector4 TypeOf_sky_horizon_power;
    typedef Attrib::Types::Vector4 TypeOf_sky_newmethod;
    typedef Attrib::Types::Vector4 TypeOf_sky_sun_power;
    typedef rw::math::vpu::Vector4 TypeOf_spec_multiplier;
    typedef rw::math::vpu::Vector4 TypeOf_spec_power;
    typedef rw::math::vpu::Vector4 TypeOf_spec_shadow_mintapermax;
    typedef rw::math::vpu::Vector4 TypeOf_spec_spread;
    typedef rw::math::vpu::Vector4 TypeOf_spec_spread_sec;
    typedef Attrib::Types::Vector4 TypeOf_spec_tint;
    typedef Attrib::Types::Vector4 TypeOf_spec_tint_sheen;
    typedef Attrib::Types::Vector4 TypeOf_spec_tint2;
    typedef rw::math::vpu::Vector4 TypeOf_spiral;
    typedef Attrib::Types::Vector4 TypeOf_sun_radius;
    typedef Sk8::Render::tTechniqueData TypeOf_technique;
    typedef Attrib::Types::Vector4 TypeOf_tex_samples;
    typedef rw::math::vpu::Vector4 TypeOf_transition;
    typedef Attrib::Types::Vector4 TypeOf_Tree_Sunlight_Direction;
    typedef Attrib::Types::Vector4 TypeOf_Tree_Sunlight_Mid_Range;
    typedef rw::math::vpu::Vector4 TypeOf_viewerForceLighting;
    typedef rw::math::vpu::Vector4 TypeOf_viewtransparency;
    typedef rw::math::vpu::Vector4 TypeOf_vtx_offset;
    typedef rw::math::vpu::Vector4 TypeOf_waterfrequency;
    typedef rw::math::vpu::Vector4 TypeOf_waterspeed;
    typedef rw::math::vpu::Vector4 TypeOf_wavebias;
    typedef rw::math::vpu::Vector4 TypeOf_zbias;

public:
    // 0x82DEF858
    static unsigned __int64 ClassKey()
    {
        return 0xD590F15C91FBB4A1ull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x82DF6E50
    material_model(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    material_model(const Attrib::RefSpec &, unsigned int);

    material_model(const Attrib::Instance &);

    material_model(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x82DEF850
    ~material_model()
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

    const material_model &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const material_model &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const material_model &) const;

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

    const Attrib::Types::Vector4 &ambient_color() const;

    bool ambient_color(Attrib::Types::Vector4 &) const;

    bool ambient_color(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_ambient_color(const Attrib::Types::Vector4 &);

    const rw::math::vpu::Vector4 &anisotropy() const;

    bool anisotropy(rw::math::vpu::Vector4 &) const;

    bool anisotropy(Attrib::TAttrib<rw::math::vpu::Vector4> &) const;

    bool Set_anisotropy(const rw::math::vpu::Vector4 &);

    const rw::math::vpu::Vector4 &anisotropy_roughness() const;

    bool anisotropy_roughness(rw::math::vpu::Vector4 &) const;

    bool anisotropy_roughness(Attrib::TAttrib<rw::math::vpu::Vector4> &) const;

    bool Set_anisotropy_roughness(const rw::math::vpu::Vector4 &);

    const rw::math::vpu::Vector4 &brightness_modulator() const;

    bool brightness_modulator(rw::math::vpu::Vector4 &) const;

    bool brightness_modulator(Attrib::TAttrib<rw::math::vpu::Vector4> &) const;

    bool Set_brightness_modulator(const rw::math::vpu::Vector4 &);

    const rw::math::vpu::Vector4 &card_blend() const;

    bool card_blend(rw::math::vpu::Vector4 &) const;

    bool card_blend(Attrib::TAttrib<rw::math::vpu::Vector4> &) const;

    bool Set_card_blend(const rw::math::vpu::Vector4 &);

    const rw::math::vpu::Vector4 &desaturate() const;

    bool desaturate(rw::math::vpu::Vector4 &) const;

    bool desaturate(Attrib::TAttrib<rw::math::vpu::Vector4> &) const;

    bool Set_desaturate(const rw::math::vpu::Vector4 &);

    const rw::math::vpu::Vector4 &diffuse_scale() const;

    bool diffuse_scale(rw::math::vpu::Vector4 &) const;

    bool diffuse_scale(Attrib::TAttrib<rw::math::vpu::Vector4> &) const;

    bool Set_diffuse_scale(const rw::math::vpu::Vector4 &);

    const Attrib::Types::Vector4 &diffuse_tint() const;

    bool diffuse_tint(Attrib::Types::Vector4 &) const;

    bool diffuse_tint(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_diffuse_tint(const Attrib::Types::Vector4 &);

    const Attrib::Types::Vector4 &diffuse_tint0() const;

    bool diffuse_tint0(Attrib::Types::Vector4 &) const;

    bool diffuse_tint0(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_diffuse_tint0(const Attrib::Types::Vector4 &);

    const rw::math::vpu::Vector4 &diffusevideo_bloom() const;

    bool diffusevideo_bloom(rw::math::vpu::Vector4 &) const;

    bool diffusevideo_bloom(Attrib::TAttrib<rw::math::vpu::Vector4> &) const;

    bool Set_diffusevideo_bloom(const rw::math::vpu::Vector4 &);

    // 0x82EDEFA8
    const Attrib::Types::Vector4 &exposure() const
    {
        const TypeOf_exposure *value = static_cast<const TypeOf_exposure *>(GetAttributePointer(0xC11A5DA4074C3F70ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_exposure *>(Attrib::DefaultDataArea(sizeof(TypeOf_exposure)));
    }

    bool exposure(Attrib::Types::Vector4 &) const;

    bool exposure(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_exposure(const Attrib::Types::Vector4 &);

    const Attrib::Types::Vector4 &fake_bloom_color_dot() const;

    bool fake_bloom_color_dot(Attrib::Types::Vector4 &) const;

    bool fake_bloom_color_dot(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_fake_bloom_color_dot(const Attrib::Types::Vector4 &);

    const Attrib::Types::Vector4 &fog_colour() const;

    bool fog_colour(Attrib::Types::Vector4 &) const;

    bool fog_colour(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_fog_colour(const Attrib::Types::Vector4 &);

    const Attrib::Types::Vector4 &fog_near_taper_max() const;

    bool fog_near_taper_max(Attrib::Types::Vector4 &) const;

    bool fog_near_taper_max(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_fog_near_taper_max(const Attrib::Types::Vector4 &);

    const Attrib::Types::Vector4 &fresnel_exponent() const;

    bool fresnel_exponent(Attrib::Types::Vector4 &) const;

    bool fresnel_exponent(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_fresnel_exponent(const Attrib::Types::Vector4 &);

    const Attrib::Types::Vector4 &heightMapScale() const;

    bool heightMapScale(Attrib::Types::Vector4 &) const;

    bool heightMapScale(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_heightMapScale(const Attrib::Types::Vector4 &);

    const rw::math::vpu::Vector4 &light_channels() const;

    bool light_channels(rw::math::vpu::Vector4 &) const;

    bool light_channels(Attrib::TAttrib<rw::math::vpu::Vector4> &) const;

    bool Set_light_channels(const rw::math::vpu::Vector4 &);

    const rw::math::vpu::Vector4 &light_channels0() const;

    bool light_channels0(rw::math::vpu::Vector4 &) const;

    bool light_channels0(Attrib::TAttrib<rw::math::vpu::Vector4> &) const;

    bool Set_light_channels0(const rw::math::vpu::Vector4 &);

    const rw::math::vpu::Vector4 &lightmap_level() const;

    bool lightmap_level(rw::math::vpu::Vector4 &) const;

    bool lightmap_level(Attrib::TAttrib<rw::math::vpu::Vector4> &) const;

    bool Set_lightmap_level(const rw::math::vpu::Vector4 &);

    const Attrib::Types::Vector4 &LM_Hi_Col() const;

    bool LM_Hi_Col(Attrib::Types::Vector4 &) const;

    bool LM_Hi_Col(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_LM_Hi_Col(const Attrib::Types::Vector4 &);

    const Attrib::Types::Vector4 &LM_Lo_Col() const;

    bool LM_Lo_Col(Attrib::Types::Vector4 &) const;

    bool LM_Lo_Col(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_LM_Lo_Col(const Attrib::Types::Vector4 &);

    const Attrib::Types::Vector4 &luminance_color() const;

    bool luminance_color(Attrib::Types::Vector4 &) const;

    bool luminance_color(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_luminance_color(const Attrib::Types::Vector4 &);

    const rw::math::vpu::Vector4 &mipmap_control() const;

    bool mipmap_control(rw::math::vpu::Vector4 &) const;

    bool mipmap_control(Attrib::TAttrib<rw::math::vpu::Vector4> &) const;

    bool Set_mipmap_control(const rw::math::vpu::Vector4 &);

    const rw::math::vpu::Vector4 &normal_map_brightness() const;

    bool normal_map_brightness(rw::math::vpu::Vector4 &) const;

    bool normal_map_brightness(Attrib::TAttrib<rw::math::vpu::Vector4> &) const;

    bool Set_normal_map_brightness(const rw::math::vpu::Vector4 &);

    const Attrib::Types::Vector4 &normal_map_multiplier() const;

    bool normal_map_multiplier(Attrib::Types::Vector4 &) const;

    bool normal_map_multiplier(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_normal_map_multiplier(const Attrib::Types::Vector4 &);

    const Attrib::Types::Vector4 &palette() const;

    bool palette(Attrib::Types::Vector4 &) const;

    bool palette(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_palette(const Attrib::Types::Vector4 &);

    const rw::math::vpu::Vector4 &quad() const;

    bool quad(rw::math::vpu::Vector4 &) const;

    bool quad(Attrib::TAttrib<rw::math::vpu::Vector4> &) const;

    bool Set_quad(const rw::math::vpu::Vector4 &);

    const rw::math::vpu::Vector4 &rimLightSpread() const;

    bool rimLightSpread(rw::math::vpu::Vector4 &) const;

    bool rimLightSpread(Attrib::TAttrib<rw::math::vpu::Vector4> &) const;

    bool Set_rimLightSpread(const rw::math::vpu::Vector4 &);

    const rw::math::vpu::Vector4 &rimLightSunCrank() const;

    bool rimLightSunCrank(rw::math::vpu::Vector4 &) const;

    bool rimLightSunCrank(Attrib::TAttrib<rw::math::vpu::Vector4> &) const;

    bool Set_rimLightSunCrank(const rw::math::vpu::Vector4 &);

    const rw::math::vpu::Vector4 &rimLightTint() const;

    bool rimLightTint(rw::math::vpu::Vector4 &) const;

    bool rimLightTint(Attrib::TAttrib<rw::math::vpu::Vector4> &) const;

    bool Set_rimLightTint(const rw::math::vpu::Vector4 &);

    const rw::math::vpu::Vector4 &second_spec() const;

    bool second_spec(rw::math::vpu::Vector4 &) const;

    bool second_spec(Attrib::TAttrib<rw::math::vpu::Vector4> &) const;

    bool Set_second_spec(const rw::math::vpu::Vector4 &);

    const rw::math::vpu::Vector4 &shadow_bias() const;

    bool shadow_bias(rw::math::vpu::Vector4 &) const;

    bool shadow_bias(Attrib::TAttrib<rw::math::vpu::Vector4> &) const;

    bool Set_shadow_bias(const rw::math::vpu::Vector4 &);

    const Attrib::Types::Vector4 &shadow_color() const;

    bool shadow_color(Attrib::Types::Vector4 &) const;

    bool shadow_color(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_shadow_color(const Attrib::Types::Vector4 &);

    const rw::math::vpu::Vector4 &shadow_scale() const;

    bool shadow_scale(rw::math::vpu::Vector4 &) const;

    bool shadow_scale(Attrib::TAttrib<rw::math::vpu::Vector4> &) const;

    bool Set_shadow_scale(const rw::math::vpu::Vector4 &);

    const float &sky_antisun_power() const;

    bool sky_antisun_power(float &) const;

    bool sky_antisun_power(Attrib::TAttrib<float> &) const;

    bool Set_sky_antisun_power(const float &);

    const float &sky_bloom_base_brightness() const;

    bool sky_bloom_base_brightness(float &) const;

    bool sky_bloom_base_brightness(Attrib::TAttrib<float> &) const;

    bool Set_sky_bloom_base_brightness(const float &);

    const float &sky_bloom_dot_multiplier() const;

    bool sky_bloom_dot_multiplier(float &) const;

    bool sky_bloom_dot_multiplier(Attrib::TAttrib<float> &) const;

    bool Set_sky_bloom_dot_multiplier(const float &);

    const float &sky_bloom_dot_power() const;

    bool sky_bloom_dot_power(float &) const;

    bool sky_bloom_dot_power(Attrib::TAttrib<float> &) const;

    bool Set_sky_bloom_dot_power(const float &);

    const Attrib::Types::Vector4 &sky_bloom_intensity() const;

    bool sky_bloom_intensity(Attrib::Types::Vector4 &) const;

    bool sky_bloom_intensity(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_sky_bloom_intensity(const Attrib::Types::Vector4 &);

    const Attrib::Types::Vector4 &sky_bloom_power_multiplier_base() const;

    bool sky_bloom_power_multiplier_base(Attrib::Types::Vector4 &) const;

    bool sky_bloom_power_multiplier_base(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_sky_bloom_power_multiplier_base(const Attrib::Types::Vector4 &);

    const Attrib::Types::Vector4 &sky_color_antisun() const;

    bool sky_color_antisun(Attrib::Types::Vector4 &) const;

    bool sky_color_antisun(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_sky_color_antisun(const Attrib::Types::Vector4 &);

    const Attrib::Types::Vector4 &sky_color_antisun_intensity() const;

    bool sky_color_antisun_intensity(Attrib::Types::Vector4 &) const;

    bool sky_color_antisun_intensity(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_sky_color_antisun_intensity(const Attrib::Types::Vector4 &);

    const Attrib::Types::Vector4 &sky_color_horizon() const;

    bool sky_color_horizon(Attrib::Types::Vector4 &) const;

    bool sky_color_horizon(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_sky_color_horizon(const Attrib::Types::Vector4 &);

    const Attrib::Types::Vector4 &sky_color_horizon_intensity() const;

    bool sky_color_horizon_intensity(Attrib::Types::Vector4 &) const;

    bool sky_color_horizon_intensity(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_sky_color_horizon_intensity(const Attrib::Types::Vector4 &);

    const Attrib::Types::Vector4 &sky_color_peak() const;

    bool sky_color_peak(Attrib::Types::Vector4 &) const;

    bool sky_color_peak(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_sky_color_peak(const Attrib::Types::Vector4 &);

    const Attrib::Types::Vector4 &sky_color_peak_intensity() const;

    bool sky_color_peak_intensity(Attrib::Types::Vector4 &) const;

    bool sky_color_peak_intensity(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_sky_color_peak_intensity(const Attrib::Types::Vector4 &);

    const Attrib::Types::Vector4 &sky_color_sun() const;

    bool sky_color_sun(Attrib::Types::Vector4 &) const;

    bool sky_color_sun(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_sky_color_sun(const Attrib::Types::Vector4 &);

    const Attrib::Types::Vector4 &sky_color_sun_intensity() const;

    bool sky_color_sun_intensity(Attrib::Types::Vector4 &) const;

    bool sky_color_sun_intensity(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_sky_color_sun_intensity(const Attrib::Types::Vector4 &);

    const Attrib::Types::Vector4 &sky_horizon_power() const;

    bool sky_horizon_power(Attrib::Types::Vector4 &) const;

    bool sky_horizon_power(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_sky_horizon_power(const Attrib::Types::Vector4 &);

    const Attrib::Types::Vector4 &sky_newmethod() const;

    bool sky_newmethod(Attrib::Types::Vector4 &) const;

    bool sky_newmethod(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_sky_newmethod(const Attrib::Types::Vector4 &);

    const Attrib::Types::Vector4 &sky_sun_power() const;

    bool sky_sun_power(Attrib::Types::Vector4 &) const;

    bool sky_sun_power(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_sky_sun_power(const Attrib::Types::Vector4 &);

    const rw::math::vpu::Vector4 &spec_multiplier() const;

    bool spec_multiplier(rw::math::vpu::Vector4 &) const;

    bool spec_multiplier(Attrib::TAttrib<rw::math::vpu::Vector4> &) const;

    bool Set_spec_multiplier(const rw::math::vpu::Vector4 &);

    const rw::math::vpu::Vector4 &spec_power() const;

    bool spec_power(rw::math::vpu::Vector4 &) const;

    bool spec_power(Attrib::TAttrib<rw::math::vpu::Vector4> &) const;

    bool Set_spec_power(const rw::math::vpu::Vector4 &);

    const rw::math::vpu::Vector4 &spec_shadow_mintapermax() const;

    bool spec_shadow_mintapermax(rw::math::vpu::Vector4 &) const;

    bool spec_shadow_mintapermax(Attrib::TAttrib<rw::math::vpu::Vector4> &) const;

    bool Set_spec_shadow_mintapermax(const rw::math::vpu::Vector4 &);

    const rw::math::vpu::Vector4 &spec_spread() const;

    bool spec_spread(rw::math::vpu::Vector4 &) const;

    bool spec_spread(Attrib::TAttrib<rw::math::vpu::Vector4> &) const;

    bool Set_spec_spread(const rw::math::vpu::Vector4 &);

    const rw::math::vpu::Vector4 &spec_spread_sec() const;

    bool spec_spread_sec(rw::math::vpu::Vector4 &) const;

    bool spec_spread_sec(Attrib::TAttrib<rw::math::vpu::Vector4> &) const;

    bool Set_spec_spread_sec(const rw::math::vpu::Vector4 &);

    const Attrib::Types::Vector4 &spec_tint() const;

    bool spec_tint(Attrib::Types::Vector4 &) const;

    bool spec_tint(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_spec_tint(const Attrib::Types::Vector4 &);

    const Attrib::Types::Vector4 &spec_tint_sheen() const;

    bool spec_tint_sheen(Attrib::Types::Vector4 &) const;

    bool spec_tint_sheen(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_spec_tint_sheen(const Attrib::Types::Vector4 &);

    const Attrib::Types::Vector4 &spec_tint2() const;

    bool spec_tint2(Attrib::Types::Vector4 &) const;

    bool spec_tint2(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_spec_tint2(const Attrib::Types::Vector4 &);

    const rw::math::vpu::Vector4 &spiral() const;

    bool spiral(rw::math::vpu::Vector4 &) const;

    bool spiral(Attrib::TAttrib<rw::math::vpu::Vector4> &) const;

    bool Set_spiral(const rw::math::vpu::Vector4 &);

    const Attrib::Types::Vector4 &sun_radius() const;

    bool sun_radius(Attrib::Types::Vector4 &) const;

    bool sun_radius(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_sun_radius(const Attrib::Types::Vector4 &);

    const Sk8::Render::tTechniqueData &technique(unsigned int) const;

    bool technique(Sk8::Render::tTechniqueData &, unsigned int) const;

    bool technique(Attrib::TAttrib<Sk8::Render::tTechniqueData> &) const;

    unsigned int Num_technique() const;

    bool Set_technique(const Sk8::Render::tTechniqueData &, unsigned int);

    const Attrib::Types::Vector4 &tex_samples() const;

    bool tex_samples(Attrib::Types::Vector4 &) const;

    bool tex_samples(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_tex_samples(const Attrib::Types::Vector4 &);

    const rw::math::vpu::Vector4 &transition() const;

    bool transition(rw::math::vpu::Vector4 &) const;

    bool transition(Attrib::TAttrib<rw::math::vpu::Vector4> &) const;

    bool Set_transition(const rw::math::vpu::Vector4 &);

    const Attrib::Types::Vector4 &Tree_Sunlight_Direction() const;

    bool Tree_Sunlight_Direction(Attrib::Types::Vector4 &) const;

    bool Tree_Sunlight_Direction(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_Tree_Sunlight_Direction(const Attrib::Types::Vector4 &);

    const Attrib::Types::Vector4 &Tree_Sunlight_Mid_Range() const;

    bool Tree_Sunlight_Mid_Range(Attrib::Types::Vector4 &) const;

    bool Tree_Sunlight_Mid_Range(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_Tree_Sunlight_Mid_Range(const Attrib::Types::Vector4 &);

    const rw::math::vpu::Vector4 &viewerForceLighting() const;

    bool viewerForceLighting(rw::math::vpu::Vector4 &) const;

    bool viewerForceLighting(Attrib::TAttrib<rw::math::vpu::Vector4> &) const;

    bool Set_viewerForceLighting(const rw::math::vpu::Vector4 &);

    const rw::math::vpu::Vector4 &viewtransparency() const;

    bool viewtransparency(rw::math::vpu::Vector4 &) const;

    bool viewtransparency(Attrib::TAttrib<rw::math::vpu::Vector4> &) const;

    bool Set_viewtransparency(const rw::math::vpu::Vector4 &);

    // 0x82DEF878
    const rw::math::vpu::Vector4 &vtx_offset() const
    {
        const TypeOf_vtx_offset *value = static_cast<const TypeOf_vtx_offset *>(GetAttributePointer(0x04D8C07A69610CD5ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_vtx_offset *>(Attrib::DefaultDataArea(sizeof(TypeOf_vtx_offset)));
    }

    bool vtx_offset(rw::math::vpu::Vector4 &) const;

    bool vtx_offset(Attrib::TAttrib<rw::math::vpu::Vector4> &) const;

    bool Set_vtx_offset(const rw::math::vpu::Vector4 &);

    const rw::math::vpu::Vector4 &waterfrequency() const;

    bool waterfrequency(rw::math::vpu::Vector4 &) const;

    bool waterfrequency(Attrib::TAttrib<rw::math::vpu::Vector4> &) const;

    bool Set_waterfrequency(const rw::math::vpu::Vector4 &);

    const rw::math::vpu::Vector4 &waterspeed() const;

    bool waterspeed(rw::math::vpu::Vector4 &) const;

    bool waterspeed(Attrib::TAttrib<rw::math::vpu::Vector4> &) const;

    bool Set_waterspeed(const rw::math::vpu::Vector4 &);

    const rw::math::vpu::Vector4 &wavebias() const;

    bool wavebias(rw::math::vpu::Vector4 &) const;

    bool wavebias(Attrib::TAttrib<rw::math::vpu::Vector4> &) const;

    bool Set_wavebias(const rw::math::vpu::Vector4 &);

    const rw::math::vpu::Vector4 &zbias() const;

    bool zbias(rw::math::vpu::Vector4 &) const;

    bool zbias(Attrib::TAttrib<rw::math::vpu::Vector4> &) const;

    bool Set_zbias(const rw::math::vpu::Vector4 &);

private:
    static unsigned int GetLayoutSize();

    static const material_model &ConvertFromInstance(const Attrib::Instance &);

    static material_model &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_MATERIAL_MODEL_H
