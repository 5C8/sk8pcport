// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::postfx_animation: generated accessors for the "postfx_animation" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_POSTFX_ANIMATION_H
#define GENERATED_ATTRIBSYS_CLASSES_POSTFX_ANIMATION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "util/pointgraph.h"

namespace Attrib {
namespace Gen {

/// Animation of the full-screen post effects over time for presentation events (bail, personal
/// best, challenge completed): blend curves between the game, bail fall, pain and rest looks and
/// the personal best intro, near and far colour grading (brightness, colour, contrast, greyscale,
/// negative, post brightness, modulate and quantize), bloom, grunge vignette, quantize and stencil
/// settings, scrolling noise, the personal best sine, start and end times and debug overrides;
/// created by Sk8::Render::PostFX and Sk8::PostfxPresentation, read by PostFX
/// (VisualFX_Animation_PB, VisualFX_Animation_DEBUGOVERIDE).
class postfx_animation : private Attrib::Instance
{
    typedef float TypeOf_aaaStartTime;
    typedef float TypeOf_aabEndTime;
    typedef float TypeOf_bail;
    typedef Sk8::PointNegGraphData4 TypeOf_bail_fall_to_pain_blend;
    typedef Sk8::PointNegGraphData4 TypeOf_bail_game_to_fall_blend;
    typedef Sk8::PointNegGraphData4 TypeOf_bail_pain_blend;
    typedef Sk8::PointNegGraphData4 TypeOf_bail_rest_blend;
    typedef Sk8::PointNegGraphData4 TypeOf_bloom_multiply_high;
    typedef Sk8::PointNegGraphData4 TypeOf_bloom_multiply_low;
    typedef Sk8::PointNegGraphData4 TypeOf_bloom_multiply_med;
    typedef Sk8::PointNegGraphData4 TypeOf_bloom_threshold;
    typedef Sk8::PointNegGraphData4 TypeOf_challenge_completed_game_blend;
    typedef Sk8::PointNegGraphData4 TypeOf_common_far_dist;
    typedef Sk8::PointNegGraphData4 TypeOf_common_grunge_vignette_centreX;
    typedef Sk8::PointNegGraphData4 TypeOf_common_grunge_vignette_centreY;
    typedef Sk8::PointNegGraphData4 TypeOf_common_grunge_vignette_radius;
    typedef Sk8::PointNegGraphData4 TypeOf_common_grunge_vignette_width;
    typedef Sk8::PointNegGraphData4 TypeOf_common_near_dist;
    typedef Sk8::PointNegGraphData4 TypeOf_common_quantize_radius;
    typedef Sk8::PointNegGraphData4 TypeOf_common_quantize_width;
    typedef Sk8::PointNegGraphData4 TypeOf_common_stencil_modulate;
    typedef int TypeOf_debug_overide;
    typedef bool TypeOf_debug_overide_replay;
    typedef float TypeOf_debug_time;
    typedef Sk8::PointNegGraphData4 TypeOf_far_brightness;
    typedef Sk8::PointNegGraphData4 TypeOf_far_colour_blue;
    typedef Sk8::PointNegGraphData4 TypeOf_far_colour_green;
    typedef Sk8::PointNegGraphData4 TypeOf_far_colour_intensity;
    typedef Sk8::PointNegGraphData4 TypeOf_far_colour_red;
    typedef Sk8::PointNegGraphData4 TypeOf_far_contrast;
    typedef Sk8::PointNegGraphData4 TypeOf_far_contrast_midpoint;
    typedef Sk8::PointNegGraphData4 TypeOf_far_greyscale;
    typedef Sk8::PointNegGraphData4 TypeOf_far_negative;
    typedef Sk8::PointNegGraphData4 TypeOf_far_post_brightness;
    typedef Sk8::PointNegGraphData4 TypeOf_far_post_modulate;
    typedef Sk8::PointNegGraphData4 TypeOf_far_post_quantize;
    typedef Sk8::PointNegGraphData4 TypeOf_near_brightness;
    typedef Sk8::PointNegGraphData4 TypeOf_near_colour_blue;
    typedef Sk8::PointNegGraphData4 TypeOf_near_colour_green;
    typedef Sk8::PointNegGraphData4 TypeOf_near_colour_intensity;
    typedef Sk8::PointNegGraphData4 TypeOf_near_colour_red;
    typedef Sk8::PointNegGraphData4 TypeOf_near_contrast;
    typedef Sk8::PointNegGraphData4 TypeOf_near_contrast_midpoint;
    typedef Sk8::PointNegGraphData4 TypeOf_near_greyscale;
    typedef Sk8::PointNegGraphData4 TypeOf_near_negative;
    typedef Sk8::PointNegGraphData4 TypeOf_near_post_brightness;
    typedef Sk8::PointNegGraphData4 TypeOf_near_post_modulate;
    typedef Sk8::PointNegGraphData4 TypeOf_near_post_quantize;
    typedef Sk8::PointNegGraphData4 TypeOf_noise_brightness_blue;
    typedef Sk8::PointNegGraphData4 TypeOf_noise_brightness_green;
    typedef Sk8::PointNegGraphData4 TypeOf_noise_brightness_red;
    typedef Sk8::PointNegGraphData4 TypeOf_noise_modulate_blue;
    typedef Sk8::PointNegGraphData4 TypeOf_noise_modulate_green;
    typedef Sk8::PointNegGraphData4 TypeOf_noise_modulate_red;
    typedef Sk8::PointNegGraphData4 TypeOf_noise_scale_x;
    typedef Sk8::PointNegGraphData4 TypeOf_noise_scale_y;
    typedef Sk8::PointNegGraphData4 TypeOf_noise_scroll_time;
    typedef Sk8::PointNegGraphData4 TypeOf_noise_scroll_x;
    typedef Sk8::PointNegGraphData4 TypeOf_noise_scroll_y;
    typedef Sk8::PointNegGraphData4 TypeOf_pb_game_to_intro_blend;
    typedef float TypeOf_pb_sin_freq;
    typedef Sk8::PointNegGraphData4 TypeOf_pb_sine_amplitude;
    typedef Sk8::PointNegGraphData4 TypeOf_pb_sine_to_achieved_blend;

public:
    // 0x82E47BA0
    static unsigned __int64 ClassKey()
    {
        return 0x716E979EFF5B29C8ull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x82E4B908
    postfx_animation(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    postfx_animation(const Attrib::RefSpec &, unsigned int);

    postfx_animation(const Attrib::Instance &);

    postfx_animation(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x82E47B98
    ~postfx_animation()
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

    const postfx_animation &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const postfx_animation &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const postfx_animation &) const;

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

    // 0x82EE0310
    const float &aaaStartTime() const
    {
        const TypeOf_aaaStartTime *value = static_cast<const TypeOf_aaaStartTime *>(GetAttributePointer(0x5AE897FB94323386ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_aaaStartTime *>(Attrib::DefaultDataArea(sizeof(TypeOf_aaaStartTime)));
    }

    bool aaaStartTime(float &) const;

    bool aaaStartTime(Attrib::TAttrib<float> &) const;

    bool Set_aaaStartTime(const float &);

    // 0x82EE0370
    const float &aabEndTime() const
    {
        const TypeOf_aabEndTime *value = static_cast<const TypeOf_aabEndTime *>(GetAttributePointer(0xC1EBE5538308FFFDull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_aabEndTime *>(Attrib::DefaultDataArea(sizeof(TypeOf_aabEndTime)));
    }

    bool aabEndTime(float &) const;

    bool aabEndTime(Attrib::TAttrib<float> &) const;

    bool Set_aabEndTime(const float &);

    const float &bail() const;

    bool bail(float &) const;

    bool bail(Attrib::TAttrib<float> &) const;

    bool Set_bail(const float &);

    // 0x82EE03D0
    const Sk8::PointNegGraphData4 &bail_fall_to_pain_blend() const
    {
        const TypeOf_bail_fall_to_pain_blend *value = static_cast<const TypeOf_bail_fall_to_pain_blend *>(GetAttributePointer(0x3E05F6E58FDD6EC8ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_bail_fall_to_pain_blend *>(Attrib::DefaultDataArea(sizeof(TypeOf_bail_fall_to_pain_blend)));
    }

    bool bail_fall_to_pain_blend(Sk8::PointNegGraphData4 &) const;

    bool bail_fall_to_pain_blend(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_bail_fall_to_pain_blend(const Sk8::PointNegGraphData4 &);

    // 0x82EE0430
    const Sk8::PointNegGraphData4 &bail_game_to_fall_blend() const
    {
        const TypeOf_bail_game_to_fall_blend *value = static_cast<const TypeOf_bail_game_to_fall_blend *>(GetAttributePointer(0x3046BCE7D443AC49ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_bail_game_to_fall_blend *>(Attrib::DefaultDataArea(sizeof(TypeOf_bail_game_to_fall_blend)));
    }

    bool bail_game_to_fall_blend(Sk8::PointNegGraphData4 &) const;

    bool bail_game_to_fall_blend(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_bail_game_to_fall_blend(const Sk8::PointNegGraphData4 &);

    const Sk8::PointNegGraphData4 &bail_pain_blend() const;

    bool bail_pain_blend(Sk8::PointNegGraphData4 &) const;

    bool bail_pain_blend(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_bail_pain_blend(const Sk8::PointNegGraphData4 &);

    // 0x82EE0490
    const Sk8::PointNegGraphData4 &bail_rest_blend() const
    {
        const TypeOf_bail_rest_blend *value = static_cast<const TypeOf_bail_rest_blend *>(GetAttributePointer(0x3EC241B756BF27C9ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_bail_rest_blend *>(Attrib::DefaultDataArea(sizeof(TypeOf_bail_rest_blend)));
    }

    bool bail_rest_blend(Sk8::PointNegGraphData4 &) const;

    bool bail_rest_blend(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_bail_rest_blend(const Sk8::PointNegGraphData4 &);

    // 0x82EE04F0
    const Sk8::PointNegGraphData4 &bloom_multiply_high() const
    {
        const TypeOf_bloom_multiply_high *value = static_cast<const TypeOf_bloom_multiply_high *>(GetAttributePointer(0x0C327FFEA8EA6286ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_bloom_multiply_high *>(Attrib::DefaultDataArea(sizeof(TypeOf_bloom_multiply_high)));
    }

    bool bloom_multiply_high(Sk8::PointNegGraphData4 &) const;

    bool bloom_multiply_high(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_bloom_multiply_high(const Sk8::PointNegGraphData4 &);

    // 0x82EE0550
    const Sk8::PointNegGraphData4 &bloom_multiply_low() const
    {
        const TypeOf_bloom_multiply_low *value = static_cast<const TypeOf_bloom_multiply_low *>(GetAttributePointer(0x33582B68E8733D61ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_bloom_multiply_low *>(Attrib::DefaultDataArea(sizeof(TypeOf_bloom_multiply_low)));
    }

    bool bloom_multiply_low(Sk8::PointNegGraphData4 &) const;

    bool bloom_multiply_low(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_bloom_multiply_low(const Sk8::PointNegGraphData4 &);

    // 0x82EE05B0
    const Sk8::PointNegGraphData4 &bloom_multiply_med() const
    {
        const TypeOf_bloom_multiply_med *value = static_cast<const TypeOf_bloom_multiply_med *>(GetAttributePointer(0x5CA249B4F0C60D81ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_bloom_multiply_med *>(Attrib::DefaultDataArea(sizeof(TypeOf_bloom_multiply_med)));
    }

    bool bloom_multiply_med(Sk8::PointNegGraphData4 &) const;

    bool bloom_multiply_med(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_bloom_multiply_med(const Sk8::PointNegGraphData4 &);

    // 0x82EE0610
    const Sk8::PointNegGraphData4 &bloom_threshold() const
    {
        const TypeOf_bloom_threshold *value = static_cast<const TypeOf_bloom_threshold *>(GetAttributePointer(0x1C226B5FDD1A430Dull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_bloom_threshold *>(Attrib::DefaultDataArea(sizeof(TypeOf_bloom_threshold)));
    }

    bool bloom_threshold(Sk8::PointNegGraphData4 &) const;

    bool bloom_threshold(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_bloom_threshold(const Sk8::PointNegGraphData4 &);

    // 0x82EE0670
    const Sk8::PointNegGraphData4 &challenge_completed_game_blend() const
    {
        const TypeOf_challenge_completed_game_blend *value = static_cast<const TypeOf_challenge_completed_game_blend *>(GetAttributePointer(0xAA502E639E93CFBDull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_challenge_completed_game_blend *>(Attrib::DefaultDataArea(sizeof(TypeOf_challenge_completed_game_blend)));
    }

    bool challenge_completed_game_blend(Sk8::PointNegGraphData4 &) const;

    bool challenge_completed_game_blend(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_challenge_completed_game_blend(const Sk8::PointNegGraphData4 &);

    // 0x82EE06D0
    const Sk8::PointNegGraphData4 &common_far_dist() const
    {
        const TypeOf_common_far_dist *value = static_cast<const TypeOf_common_far_dist *>(GetAttributePointer(0xB5B4F93006F0CCF3ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_common_far_dist *>(Attrib::DefaultDataArea(sizeof(TypeOf_common_far_dist)));
    }

    bool common_far_dist(Sk8::PointNegGraphData4 &) const;

    bool common_far_dist(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_common_far_dist(const Sk8::PointNegGraphData4 &);

    // 0x82EE0730
    const Sk8::PointNegGraphData4 &common_grunge_vignette_centreX() const
    {
        const TypeOf_common_grunge_vignette_centreX *value = static_cast<const TypeOf_common_grunge_vignette_centreX *>(GetAttributePointer(0x393B9DC1D5EB9743ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_common_grunge_vignette_centreX *>(Attrib::DefaultDataArea(sizeof(TypeOf_common_grunge_vignette_centreX)));
    }

    bool common_grunge_vignette_centreX(Sk8::PointNegGraphData4 &) const;

    bool common_grunge_vignette_centreX(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_common_grunge_vignette_centreX(const Sk8::PointNegGraphData4 &);

    // 0x82EE0790
    const Sk8::PointNegGraphData4 &common_grunge_vignette_centreY() const
    {
        const TypeOf_common_grunge_vignette_centreY *value = static_cast<const TypeOf_common_grunge_vignette_centreY *>(GetAttributePointer(0x368CA5B61D7AD150ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_common_grunge_vignette_centreY *>(Attrib::DefaultDataArea(sizeof(TypeOf_common_grunge_vignette_centreY)));
    }

    bool common_grunge_vignette_centreY(Sk8::PointNegGraphData4 &) const;

    bool common_grunge_vignette_centreY(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_common_grunge_vignette_centreY(const Sk8::PointNegGraphData4 &);

    // 0x82EE07F0
    const Sk8::PointNegGraphData4 &common_grunge_vignette_radius() const
    {
        const TypeOf_common_grunge_vignette_radius *value = static_cast<const TypeOf_common_grunge_vignette_radius *>(GetAttributePointer(0x243C209107E37FFFull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_common_grunge_vignette_radius *>(Attrib::DefaultDataArea(sizeof(TypeOf_common_grunge_vignette_radius)));
    }

    bool common_grunge_vignette_radius(Sk8::PointNegGraphData4 &) const;

    bool common_grunge_vignette_radius(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_common_grunge_vignette_radius(const Sk8::PointNegGraphData4 &);

    // 0x82EE0850
    const Sk8::PointNegGraphData4 &common_grunge_vignette_width() const
    {
        const TypeOf_common_grunge_vignette_width *value = static_cast<const TypeOf_common_grunge_vignette_width *>(GetAttributePointer(0x21CD1C1EC0DC365Aull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_common_grunge_vignette_width *>(Attrib::DefaultDataArea(sizeof(TypeOf_common_grunge_vignette_width)));
    }

    bool common_grunge_vignette_width(Sk8::PointNegGraphData4 &) const;

    bool common_grunge_vignette_width(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_common_grunge_vignette_width(const Sk8::PointNegGraphData4 &);

    // 0x82EE08B0
    const Sk8::PointNegGraphData4 &common_near_dist() const
    {
        const TypeOf_common_near_dist *value = static_cast<const TypeOf_common_near_dist *>(GetAttributePointer(0x635DDCB474A62BD2ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_common_near_dist *>(Attrib::DefaultDataArea(sizeof(TypeOf_common_near_dist)));
    }

    bool common_near_dist(Sk8::PointNegGraphData4 &) const;

    bool common_near_dist(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_common_near_dist(const Sk8::PointNegGraphData4 &);

    // 0x82EE0910
    const Sk8::PointNegGraphData4 &common_quantize_radius() const
    {
        const TypeOf_common_quantize_radius *value = static_cast<const TypeOf_common_quantize_radius *>(GetAttributePointer(0xBC7263966D44EB65ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_common_quantize_radius *>(Attrib::DefaultDataArea(sizeof(TypeOf_common_quantize_radius)));
    }

    bool common_quantize_radius(Sk8::PointNegGraphData4 &) const;

    bool common_quantize_radius(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_common_quantize_radius(const Sk8::PointNegGraphData4 &);

    // 0x82EE0970
    const Sk8::PointNegGraphData4 &common_quantize_width() const
    {
        const TypeOf_common_quantize_width *value = static_cast<const TypeOf_common_quantize_width *>(GetAttributePointer(0xDFEF4595A9834D11ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_common_quantize_width *>(Attrib::DefaultDataArea(sizeof(TypeOf_common_quantize_width)));
    }

    bool common_quantize_width(Sk8::PointNegGraphData4 &) const;

    bool common_quantize_width(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_common_quantize_width(const Sk8::PointNegGraphData4 &);

    // 0x82EE09D0
    const Sk8::PointNegGraphData4 &common_stencil_modulate() const
    {
        const TypeOf_common_stencil_modulate *value = static_cast<const TypeOf_common_stencil_modulate *>(GetAttributePointer(0xB7806D9E1BAF15C9ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_common_stencil_modulate *>(Attrib::DefaultDataArea(sizeof(TypeOf_common_stencil_modulate)));
    }

    bool common_stencil_modulate(Sk8::PointNegGraphData4 &) const;

    bool common_stencil_modulate(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_common_stencil_modulate(const Sk8::PointNegGraphData4 &);

    // 0x82EE0A30
    const int &debug_overide() const
    {
        const TypeOf_debug_overide *value = static_cast<const TypeOf_debug_overide *>(GetAttributePointer(0xC6ACD441FAED687Eull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_debug_overide *>(Attrib::DefaultDataArea(sizeof(TypeOf_debug_overide)));
    }

    bool debug_overide(int &) const;

    bool debug_overide(Attrib::TAttrib<int> &) const;

    bool Set_debug_overide(const int &);

    // 0x82EE0A90
    const bool &debug_overide_replay() const
    {
        const TypeOf_debug_overide_replay *value = static_cast<const TypeOf_debug_overide_replay *>(GetAttributePointer(0x68889C1748D0AE60ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_debug_overide_replay *>(Attrib::DefaultDataArea(sizeof(TypeOf_debug_overide_replay)));
    }

    bool debug_overide_replay(bool &) const;

    bool debug_overide_replay(Attrib::TAttrib<bool> &) const;

    bool Set_debug_overide_replay(const bool &);

    // 0x82EE0AF0
    const float &debug_time() const
    {
        const TypeOf_debug_time *value = static_cast<const TypeOf_debug_time *>(GetAttributePointer(0xC56FA19C41496F95ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_debug_time *>(Attrib::DefaultDataArea(sizeof(TypeOf_debug_time)));
    }

    bool debug_time(float &) const;

    bool debug_time(Attrib::TAttrib<float> &) const;

    bool Set_debug_time(const float &);

    // 0x82EE0B50
    const Sk8::PointNegGraphData4 &far_brightness() const
    {
        const TypeOf_far_brightness *value = static_cast<const TypeOf_far_brightness *>(GetAttributePointer(0x6F34C5C9C36250DCull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_far_brightness *>(Attrib::DefaultDataArea(sizeof(TypeOf_far_brightness)));
    }

    bool far_brightness(Sk8::PointNegGraphData4 &) const;

    bool far_brightness(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_far_brightness(const Sk8::PointNegGraphData4 &);

    // 0x82EE0BB0
    const Sk8::PointNegGraphData4 &far_colour_blue() const
    {
        const TypeOf_far_colour_blue *value = static_cast<const TypeOf_far_colour_blue *>(GetAttributePointer(0x251D306AE3662431ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_far_colour_blue *>(Attrib::DefaultDataArea(sizeof(TypeOf_far_colour_blue)));
    }

    bool far_colour_blue(Sk8::PointNegGraphData4 &) const;

    bool far_colour_blue(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_far_colour_blue(const Sk8::PointNegGraphData4 &);

    // 0x82EE0C10
    const Sk8::PointNegGraphData4 &far_colour_green() const
    {
        const TypeOf_far_colour_green *value = static_cast<const TypeOf_far_colour_green *>(GetAttributePointer(0x3044DC7EA57EA1DBull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_far_colour_green *>(Attrib::DefaultDataArea(sizeof(TypeOf_far_colour_green)));
    }

    bool far_colour_green(Sk8::PointNegGraphData4 &) const;

    bool far_colour_green(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_far_colour_green(const Sk8::PointNegGraphData4 &);

    // 0x82EE0C70
    const Sk8::PointNegGraphData4 &far_colour_intensity() const
    {
        const TypeOf_far_colour_intensity *value = static_cast<const TypeOf_far_colour_intensity *>(GetAttributePointer(0xFF3471276AAABFA0ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_far_colour_intensity *>(Attrib::DefaultDataArea(sizeof(TypeOf_far_colour_intensity)));
    }

    bool far_colour_intensity(Sk8::PointNegGraphData4 &) const;

    bool far_colour_intensity(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_far_colour_intensity(const Sk8::PointNegGraphData4 &);

    // 0x82EE0CD0
    const Sk8::PointNegGraphData4 &far_colour_red() const
    {
        const TypeOf_far_colour_red *value = static_cast<const TypeOf_far_colour_red *>(GetAttributePointer(0xF039D55FAD7A134Bull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_far_colour_red *>(Attrib::DefaultDataArea(sizeof(TypeOf_far_colour_red)));
    }

    bool far_colour_red(Sk8::PointNegGraphData4 &) const;

    bool far_colour_red(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_far_colour_red(const Sk8::PointNegGraphData4 &);

    // 0x82EE0D30
    const Sk8::PointNegGraphData4 &far_contrast() const
    {
        const TypeOf_far_contrast *value = static_cast<const TypeOf_far_contrast *>(GetAttributePointer(0xF7B10B6E4ABB612Cull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_far_contrast *>(Attrib::DefaultDataArea(sizeof(TypeOf_far_contrast)));
    }

    bool far_contrast(Sk8::PointNegGraphData4 &) const;

    bool far_contrast(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_far_contrast(const Sk8::PointNegGraphData4 &);

    // 0x82EE0D90
    const Sk8::PointNegGraphData4 &far_contrast_midpoint() const
    {
        const TypeOf_far_contrast_midpoint *value = static_cast<const TypeOf_far_contrast_midpoint *>(GetAttributePointer(0xAB5872D5385F99B2ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_far_contrast_midpoint *>(Attrib::DefaultDataArea(sizeof(TypeOf_far_contrast_midpoint)));
    }

    bool far_contrast_midpoint(Sk8::PointNegGraphData4 &) const;

    bool far_contrast_midpoint(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_far_contrast_midpoint(const Sk8::PointNegGraphData4 &);

    // 0x82EE0DF0
    const Sk8::PointNegGraphData4 &far_greyscale() const
    {
        const TypeOf_far_greyscale *value = static_cast<const TypeOf_far_greyscale *>(GetAttributePointer(0xB44B5CE8B1CC054Aull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_far_greyscale *>(Attrib::DefaultDataArea(sizeof(TypeOf_far_greyscale)));
    }

    bool far_greyscale(Sk8::PointNegGraphData4 &) const;

    bool far_greyscale(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_far_greyscale(const Sk8::PointNegGraphData4 &);

    // 0x82EE0E50
    const Sk8::PointNegGraphData4 &far_negative() const
    {
        const TypeOf_far_negative *value = static_cast<const TypeOf_far_negative *>(GetAttributePointer(0xC00F882BB64E2B0Aull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_far_negative *>(Attrib::DefaultDataArea(sizeof(TypeOf_far_negative)));
    }

    bool far_negative(Sk8::PointNegGraphData4 &) const;

    bool far_negative(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_far_negative(const Sk8::PointNegGraphData4 &);

    // 0x82EE0EB0
    const Sk8::PointNegGraphData4 &far_post_brightness() const
    {
        const TypeOf_far_post_brightness *value = static_cast<const TypeOf_far_post_brightness *>(GetAttributePointer(0xE417151AB37CBA2Eull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_far_post_brightness *>(Attrib::DefaultDataArea(sizeof(TypeOf_far_post_brightness)));
    }

    bool far_post_brightness(Sk8::PointNegGraphData4 &) const;

    bool far_post_brightness(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_far_post_brightness(const Sk8::PointNegGraphData4 &);

    // 0x82EE0F10
    const Sk8::PointNegGraphData4 &far_post_modulate() const
    {
        const TypeOf_far_post_modulate *value = static_cast<const TypeOf_far_post_modulate *>(GetAttributePointer(0x91558D416A6FF9CDull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_far_post_modulate *>(Attrib::DefaultDataArea(sizeof(TypeOf_far_post_modulate)));
    }

    bool far_post_modulate(Sk8::PointNegGraphData4 &) const;

    bool far_post_modulate(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_far_post_modulate(const Sk8::PointNegGraphData4 &);

    // 0x82EE0F70
    const Sk8::PointNegGraphData4 &far_post_quantize() const
    {
        const TypeOf_far_post_quantize *value = static_cast<const TypeOf_far_post_quantize *>(GetAttributePointer(0x7FF3C1AB2E1EFF13ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_far_post_quantize *>(Attrib::DefaultDataArea(sizeof(TypeOf_far_post_quantize)));
    }

    bool far_post_quantize(Sk8::PointNegGraphData4 &) const;

    bool far_post_quantize(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_far_post_quantize(const Sk8::PointNegGraphData4 &);

    // 0x82EE0FD0
    const Sk8::PointNegGraphData4 &near_brightness() const
    {
        const TypeOf_near_brightness *value = static_cast<const TypeOf_near_brightness *>(GetAttributePointer(0xB2AD114543471483ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_near_brightness *>(Attrib::DefaultDataArea(sizeof(TypeOf_near_brightness)));
    }

    bool near_brightness(Sk8::PointNegGraphData4 &) const;

    bool near_brightness(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_near_brightness(const Sk8::PointNegGraphData4 &);

    // 0x82EE1030
    const Sk8::PointNegGraphData4 &near_colour_blue() const
    {
        const TypeOf_near_colour_blue *value = static_cast<const TypeOf_near_colour_blue *>(GetAttributePointer(0x2D5CE9663AF5EF4Bull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_near_colour_blue *>(Attrib::DefaultDataArea(sizeof(TypeOf_near_colour_blue)));
    }

    bool near_colour_blue(Sk8::PointNegGraphData4 &) const;

    bool near_colour_blue(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_near_colour_blue(const Sk8::PointNegGraphData4 &);

    // 0x82EE1090
    const Sk8::PointNegGraphData4 &near_colour_green() const
    {
        const TypeOf_near_colour_green *value = static_cast<const TypeOf_near_colour_green *>(GetAttributePointer(0x6BC74C41CD946D1Bull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_near_colour_green *>(Attrib::DefaultDataArea(sizeof(TypeOf_near_colour_green)));
    }

    bool near_colour_green(Sk8::PointNegGraphData4 &) const;

    bool near_colour_green(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_near_colour_green(const Sk8::PointNegGraphData4 &);

    // 0x82EE10F0
    const Sk8::PointNegGraphData4 &near_colour_intensity() const
    {
        const TypeOf_near_colour_intensity *value = static_cast<const TypeOf_near_colour_intensity *>(GetAttributePointer(0x771E9E6A75AC3413ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_near_colour_intensity *>(Attrib::DefaultDataArea(sizeof(TypeOf_near_colour_intensity)));
    }

    bool near_colour_intensity(Sk8::PointNegGraphData4 &) const;

    bool near_colour_intensity(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_near_colour_intensity(const Sk8::PointNegGraphData4 &);

    // 0x82EE1150
    const Sk8::PointNegGraphData4 &near_colour_red() const
    {
        const TypeOf_near_colour_red *value = static_cast<const TypeOf_near_colour_red *>(GetAttributePointer(0x555742F19F0199B3ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_near_colour_red *>(Attrib::DefaultDataArea(sizeof(TypeOf_near_colour_red)));
    }

    bool near_colour_red(Sk8::PointNegGraphData4 &) const;

    bool near_colour_red(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_near_colour_red(const Sk8::PointNegGraphData4 &);

    // 0x82EE11B0
    const Sk8::PointNegGraphData4 &near_contrast() const
    {
        const TypeOf_near_contrast *value = static_cast<const TypeOf_near_contrast *>(GetAttributePointer(0x297A6D21445AE451ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_near_contrast *>(Attrib::DefaultDataArea(sizeof(TypeOf_near_contrast)));
    }

    bool near_contrast(Sk8::PointNegGraphData4 &) const;

    bool near_contrast(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_near_contrast(const Sk8::PointNegGraphData4 &);

    // 0x82EE1210
    const Sk8::PointNegGraphData4 &near_contrast_midpoint() const
    {
        const TypeOf_near_contrast_midpoint *value = static_cast<const TypeOf_near_contrast_midpoint *>(GetAttributePointer(0xF50A2257B30758CAull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_near_contrast_midpoint *>(Attrib::DefaultDataArea(sizeof(TypeOf_near_contrast_midpoint)));
    }

    bool near_contrast_midpoint(Sk8::PointNegGraphData4 &) const;

    bool near_contrast_midpoint(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_near_contrast_midpoint(const Sk8::PointNegGraphData4 &);

    // 0x82EE1270
    const Sk8::PointNegGraphData4 &near_greyscale() const
    {
        const TypeOf_near_greyscale *value = static_cast<const TypeOf_near_greyscale *>(GetAttributePointer(0x060A0DFAF00DE957ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_near_greyscale *>(Attrib::DefaultDataArea(sizeof(TypeOf_near_greyscale)));
    }

    bool near_greyscale(Sk8::PointNegGraphData4 &) const;

    bool near_greyscale(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_near_greyscale(const Sk8::PointNegGraphData4 &);

    // 0x82EE12D0
    const Sk8::PointNegGraphData4 &near_negative() const
    {
        const TypeOf_near_negative *value = static_cast<const TypeOf_near_negative *>(GetAttributePointer(0xB298FD4C2A71578Aull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_near_negative *>(Attrib::DefaultDataArea(sizeof(TypeOf_near_negative)));
    }

    bool near_negative(Sk8::PointNegGraphData4 &) const;

    bool near_negative(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_near_negative(const Sk8::PointNegGraphData4 &);

    // 0x82EE1330
    const Sk8::PointNegGraphData4 &near_post_brightness() const
    {
        const TypeOf_near_post_brightness *value = static_cast<const TypeOf_near_post_brightness *>(GetAttributePointer(0x812E840C4E569B29ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_near_post_brightness *>(Attrib::DefaultDataArea(sizeof(TypeOf_near_post_brightness)));
    }

    bool near_post_brightness(Sk8::PointNegGraphData4 &) const;

    bool near_post_brightness(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_near_post_brightness(const Sk8::PointNegGraphData4 &);

    // 0x82EE1390
    const Sk8::PointNegGraphData4 &near_post_modulate() const
    {
        const TypeOf_near_post_modulate *value = static_cast<const TypeOf_near_post_modulate *>(GetAttributePointer(0x6AEA1694D86D6AB8ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_near_post_modulate *>(Attrib::DefaultDataArea(sizeof(TypeOf_near_post_modulate)));
    }

    bool near_post_modulate(Sk8::PointNegGraphData4 &) const;

    bool near_post_modulate(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_near_post_modulate(const Sk8::PointNegGraphData4 &);

    // 0x82EE13F0
    const Sk8::PointNegGraphData4 &near_post_quantize() const
    {
        const TypeOf_near_post_quantize *value = static_cast<const TypeOf_near_post_quantize *>(GetAttributePointer(0xEB0E01CFF160E6DDull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_near_post_quantize *>(Attrib::DefaultDataArea(sizeof(TypeOf_near_post_quantize)));
    }

    bool near_post_quantize(Sk8::PointNegGraphData4 &) const;

    bool near_post_quantize(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_near_post_quantize(const Sk8::PointNegGraphData4 &);

    // 0x82EE1450
    const Sk8::PointNegGraphData4 &noise_brightness_blue() const
    {
        const TypeOf_noise_brightness_blue *value = static_cast<const TypeOf_noise_brightness_blue *>(GetAttributePointer(0x075EC1A46BA03C4Dull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_noise_brightness_blue *>(Attrib::DefaultDataArea(sizeof(TypeOf_noise_brightness_blue)));
    }

    bool noise_brightness_blue(Sk8::PointNegGraphData4 &) const;

    bool noise_brightness_blue(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_noise_brightness_blue(const Sk8::PointNegGraphData4 &);

    // 0x82EE14B0
    const Sk8::PointNegGraphData4 &noise_brightness_green() const
    {
        const TypeOf_noise_brightness_green *value = static_cast<const TypeOf_noise_brightness_green *>(GetAttributePointer(0x40FA90E4D133BD43ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_noise_brightness_green *>(Attrib::DefaultDataArea(sizeof(TypeOf_noise_brightness_green)));
    }

    bool noise_brightness_green(Sk8::PointNegGraphData4 &) const;

    bool noise_brightness_green(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_noise_brightness_green(const Sk8::PointNegGraphData4 &);

    // 0x82EE1510
    const Sk8::PointNegGraphData4 &noise_brightness_red() const
    {
        const TypeOf_noise_brightness_red *value = static_cast<const TypeOf_noise_brightness_red *>(GetAttributePointer(0x36421D45F7ED66F7ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_noise_brightness_red *>(Attrib::DefaultDataArea(sizeof(TypeOf_noise_brightness_red)));
    }

    bool noise_brightness_red(Sk8::PointNegGraphData4 &) const;

    bool noise_brightness_red(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_noise_brightness_red(const Sk8::PointNegGraphData4 &);

    // 0x82EE1570
    const Sk8::PointNegGraphData4 &noise_modulate_blue() const
    {
        const TypeOf_noise_modulate_blue *value = static_cast<const TypeOf_noise_modulate_blue *>(GetAttributePointer(0x0402CB68E7EF57EFull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_noise_modulate_blue *>(Attrib::DefaultDataArea(sizeof(TypeOf_noise_modulate_blue)));
    }

    bool noise_modulate_blue(Sk8::PointNegGraphData4 &) const;

    bool noise_modulate_blue(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_noise_modulate_blue(const Sk8::PointNegGraphData4 &);

    // 0x82EE15D0
    const Sk8::PointNegGraphData4 &noise_modulate_green() const
    {
        const TypeOf_noise_modulate_green *value = static_cast<const TypeOf_noise_modulate_green *>(GetAttributePointer(0x79E7B661E4E17CC0ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_noise_modulate_green *>(Attrib::DefaultDataArea(sizeof(TypeOf_noise_modulate_green)));
    }

    bool noise_modulate_green(Sk8::PointNegGraphData4 &) const;

    bool noise_modulate_green(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_noise_modulate_green(const Sk8::PointNegGraphData4 &);

    // 0x82EE1630
    const Sk8::PointNegGraphData4 &noise_modulate_red() const
    {
        const TypeOf_noise_modulate_red *value = static_cast<const TypeOf_noise_modulate_red *>(GetAttributePointer(0x1AF88762AA1E82B9ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_noise_modulate_red *>(Attrib::DefaultDataArea(sizeof(TypeOf_noise_modulate_red)));
    }

    bool noise_modulate_red(Sk8::PointNegGraphData4 &) const;

    bool noise_modulate_red(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_noise_modulate_red(const Sk8::PointNegGraphData4 &);

    // 0x82EE1690
    const Sk8::PointNegGraphData4 &noise_scale_x() const
    {
        const TypeOf_noise_scale_x *value = static_cast<const TypeOf_noise_scale_x *>(GetAttributePointer(0xEBB436EF035733C4ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_noise_scale_x *>(Attrib::DefaultDataArea(sizeof(TypeOf_noise_scale_x)));
    }

    bool noise_scale_x(Sk8::PointNegGraphData4 &) const;

    bool noise_scale_x(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_noise_scale_x(const Sk8::PointNegGraphData4 &);

    // 0x82EE16F0
    const Sk8::PointNegGraphData4 &noise_scale_y() const
    {
        const TypeOf_noise_scale_y *value = static_cast<const TypeOf_noise_scale_y *>(GetAttributePointer(0xAB3595EE2118CB92ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_noise_scale_y *>(Attrib::DefaultDataArea(sizeof(TypeOf_noise_scale_y)));
    }

    bool noise_scale_y(Sk8::PointNegGraphData4 &) const;

    bool noise_scale_y(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_noise_scale_y(const Sk8::PointNegGraphData4 &);

    // 0x82EE1750
    const Sk8::PointNegGraphData4 &noise_scroll_time() const
    {
        const TypeOf_noise_scroll_time *value = static_cast<const TypeOf_noise_scroll_time *>(GetAttributePointer(0x23A9EB244078D1CFull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_noise_scroll_time *>(Attrib::DefaultDataArea(sizeof(TypeOf_noise_scroll_time)));
    }

    bool noise_scroll_time(Sk8::PointNegGraphData4 &) const;

    bool noise_scroll_time(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_noise_scroll_time(const Sk8::PointNegGraphData4 &);

    // 0x82EE17B0
    const Sk8::PointNegGraphData4 &noise_scroll_x() const
    {
        const TypeOf_noise_scroll_x *value = static_cast<const TypeOf_noise_scroll_x *>(GetAttributePointer(0xAC72DB7889E7C127ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_noise_scroll_x *>(Attrib::DefaultDataArea(sizeof(TypeOf_noise_scroll_x)));
    }

    bool noise_scroll_x(Sk8::PointNegGraphData4 &) const;

    bool noise_scroll_x(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_noise_scroll_x(const Sk8::PointNegGraphData4 &);

    // 0x82EE1810
    const Sk8::PointNegGraphData4 &noise_scroll_y() const
    {
        const TypeOf_noise_scroll_y *value = static_cast<const TypeOf_noise_scroll_y *>(GetAttributePointer(0xB96F62927B96D23Full, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_noise_scroll_y *>(Attrib::DefaultDataArea(sizeof(TypeOf_noise_scroll_y)));
    }

    bool noise_scroll_y(Sk8::PointNegGraphData4 &) const;

    bool noise_scroll_y(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_noise_scroll_y(const Sk8::PointNegGraphData4 &);

    // 0x82EE1870
    const Sk8::PointNegGraphData4 &pb_game_to_intro_blend() const
    {
        const TypeOf_pb_game_to_intro_blend *value = static_cast<const TypeOf_pb_game_to_intro_blend *>(GetAttributePointer(0x9E907F08B536FA58ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_pb_game_to_intro_blend *>(Attrib::DefaultDataArea(sizeof(TypeOf_pb_game_to_intro_blend)));
    }

    bool pb_game_to_intro_blend(Sk8::PointNegGraphData4 &) const;

    bool pb_game_to_intro_blend(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_pb_game_to_intro_blend(const Sk8::PointNegGraphData4 &);

    // 0x82EE18D0
    const float &pb_sin_freq() const
    {
        const TypeOf_pb_sin_freq *value = static_cast<const TypeOf_pb_sin_freq *>(GetAttributePointer(0xF0A8EA570DDABB47ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_pb_sin_freq *>(Attrib::DefaultDataArea(sizeof(TypeOf_pb_sin_freq)));
    }

    bool pb_sin_freq(float &) const;

    bool pb_sin_freq(Attrib::TAttrib<float> &) const;

    bool Set_pb_sin_freq(const float &);

    // 0x82EE1930
    const Sk8::PointNegGraphData4 &pb_sine_amplitude() const
    {
        const TypeOf_pb_sine_amplitude *value = static_cast<const TypeOf_pb_sine_amplitude *>(GetAttributePointer(0xCDD799EF6B223C5Aull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_pb_sine_amplitude *>(Attrib::DefaultDataArea(sizeof(TypeOf_pb_sine_amplitude)));
    }

    bool pb_sine_amplitude(Sk8::PointNegGraphData4 &) const;

    bool pb_sine_amplitude(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_pb_sine_amplitude(const Sk8::PointNegGraphData4 &);

    // 0x82EE1990
    const Sk8::PointNegGraphData4 &pb_sine_to_achieved_blend() const
    {
        const TypeOf_pb_sine_to_achieved_blend *value = static_cast<const TypeOf_pb_sine_to_achieved_blend *>(GetAttributePointer(0xB154FFCBBA386DACull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_pb_sine_to_achieved_blend *>(Attrib::DefaultDataArea(sizeof(TypeOf_pb_sine_to_achieved_blend)));
    }

    bool pb_sine_to_achieved_blend(Sk8::PointNegGraphData4 &) const;

    bool pb_sine_to_achieved_blend(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_pb_sine_to_achieved_blend(const Sk8::PointNegGraphData4 &);

private:
    static unsigned int GetLayoutSize();

    static const postfx_animation &ConvertFromInstance(const Attrib::Instance &);

    static postfx_animation &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_POSTFX_ANIMATION_H
