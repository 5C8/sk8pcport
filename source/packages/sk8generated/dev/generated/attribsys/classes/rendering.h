// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::rendering: generated accessors for the "rendering" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_RENDERING_H
#define GENERATED_ATTRIBSYS_CLASSES_RENDERING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "ext-include/maths/matrix.h"
#include "generated/attribsys/codegen.h"
#include "rw/math/vpu/vector3.h"
#include "rw/math/vpu/vector4.h"

namespace Attrib {
namespace Gen {

/// Renderer settings: camera planes and field of view, cascaded shadow maps, deck ambient
/// occlusion, lightmap colour lookup, fish-eye lens, tone mapping, LOD switch distances, particle
/// distances and debug displays.
class rendering : private Attrib::Instance
{
    typedef float TypeOf_CameraFarPlane;
    typedef float TypeOf_CameraFOV;
    typedef float TypeOf_CameraNearPlane;
    typedef bool TypeOf_CameraShowFrustrumAndAxis;
    typedef bool TypeOf_CameraTweakingEnabled;
    typedef float TypeOf_CharacterLODSwitchDistances;
    typedef Attrib::Types::FloatColour TypeOf_clearColor;
    typedef float TypeOf_CreateACharacterBlends;
    typedef bool TypeOf_CreateACharacterEnabled;
    typedef float TypeOf_csm_level_0_offset;
    typedef float TypeOf_csm_level_0_size;
    typedef float TypeOf_csm_level_0_size_360;
    typedef float TypeOf_csm_main_dir_offset;
    typedef Attrib::Types::Vector4 TypeOf_deck_ao_colour;
    typedef float TypeOf_deck_ao_heightfalloff;
    typedef float TypeOf_deck_ao_radius;
    typedef float TypeOf_deck_ao_xlen;
    typedef float TypeOf_deck_ao_zlen;
    typedef bool TypeOf_DrawDebugOverlay;
    typedef bool TypeOf_EnableFPSText;
    typedef float TypeOf_FishEye_adjust_h_ratio;
    typedef float TypeOf_FishEye_adjust_v_ratio;
    typedef float TypeOf_FishEye_h_upscaler;
    typedef float TypeOf_FishEye_h_warp_multiplier;
    typedef float TypeOf_FishEye_v_upscaler;
    typedef float TypeOf_FishEye_v_warp_multiplier;
    typedef float TypeOf_FishEye_vignette_multiplier;
    typedef float TypeOf_FishEye_vignette_power;
    typedef float TypeOf_FishEye_warp_multiplier;
    typedef float TypeOf_FishEye_warp_power;
    typedef int TypeOf_lightmap_low_level;
    typedef Attrib::Types::Vector4 TypeOf_lightmaplut_colour_base;
    typedef Attrib::Types::Vector4 TypeOf_lightmaplut_colour_low;
    typedef Attrib::Types::Vector4 TypeOf_lightmaplut_colour_med;
    typedef Attrib::Types::Vector4 TypeOf_lightmaplut_colour_top;
    typedef int TypeOf_lightmaplut_med_level;
    typedef float TypeOf_LightPosition;
    typedef rw::math::vpu::Vector4 TypeOf_logo_offset;
    typedef rw::math::vpu::Vector4 TypeOf_logo_scale;
    typedef int TypeOf_pass_count;
    typedef Attrib::RefSpec TypeOf_passes;
    typedef float TypeOf_ps_cameraflash_distance;
    typedef float TypeOf_ps_fluffyfluff_position;
    typedef float TypeOf_ps_leaf_distance;
    typedef float TypeOf_ps_steam_distance;
    typedef rw::math::vpu::Vector3 TypeOf_recrenderlightposition;
    typedef rw::math::vpu::Vector3 TypeOf_shadow_end;
    typedef rw::math::vpu::Vector3 TypeOf_shadow_offset;
    typedef rw::math::vpu::Vector3 TypeOf_shadow_start;
    typedef unsigned int TypeOf_shadowmap_size;
    typedef bool TypeOf_ShowCharacterSkin;
    typedef float TypeOf_tonemap_damping;
    typedef float TypeOf_tonemap_desiredluminance;
    typedef bool TypeOf_tonemap_enable;
    typedef float TypeOf_tonemap_max_exposure_character;
    typedef float TypeOf_tonemap_MaxExposure;
    typedef float TypeOf_tonemap_min_exposure_character;
    typedef float TypeOf_tonemap_MinExposure;
    typedef float TypeOf_tonemap_yline_skip;
    typedef float TypeOf_VehicleLODSwitchDistance;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        Attrib::Private _Array_CreateACharacterBlends;
        float CreateACharacterBlends[4];
        Attrib::Private _Array_LightPosition;
        float LightPosition[3];
        float CameraFOV;
        float CameraFarPlane;
        bool ShowCharacterSkin;
        bool CameraShowFrustrumAndAxis;
        bool CameraTweakingEnabled;
        float CameraNearPlane;
        bool CreateACharacterEnabled;
        bool EnableFPSText;
    };

    // 0x82961420
    static unsigned __int64 ClassKey()
    {
        return 0x1FFDC8E3ACA07C1Full;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x82970FE8
    rendering(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    rendering(const Attrib::RefSpec &, unsigned int);

    rendering(const Attrib::Instance &);

    // 0x82970F88
    rendering(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    // 0x829613C8
    ~rendering()
    {
    }

    unsigned __int64 GetClass() const;

    // 0x829613D8
    const Attrib::Instance &GetBase() const
    {
        return *this;
    }

    // 0x829613D0
    Attrib::Instance &GetBase()
    {
        return *this;
    }

    void Modify(unsigned __int64, unsigned int);

    unsigned __int64 GenerateUniqueKey(const char *) const;

    void Change(unsigned __int64);

    void Change(const Attrib::RefSpec &);

    void Change(const Attrib::Collection *);

    void ChangeWithDefault(unsigned __int64);

    void ChangeWithDefault(const Attrib::RefSpec &);

    // 0x829613E0
    const rendering &operator=(const Attrib::Instance &rhs)
    {
        Attrib::Instance::operator=(rhs);
        return *this;
    }

    // 0x82971088
    const rendering &operator=(const rendering &rhs)
    {
        Attrib::Instance::operator=(rhs);
        return *this;
    }

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const rendering &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const rendering &) const;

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

    // 0x829710C8
    const float &CameraFarPlane() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->CameraFarPlane;
    }

    bool CameraFarPlane(float &) const;

    bool CameraFarPlane(Attrib::TAttrib<float> &) const;

    bool Set_CameraFarPlane(const float &);

    // 0x829710D8
    const float &CameraFOV() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->CameraFOV;
    }

    bool CameraFOV(float &) const;

    bool CameraFOV(Attrib::TAttrib<float> &) const;

    bool Set_CameraFOV(const float &);

    // 0x829710E8
    const float &CameraNearPlane() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->CameraNearPlane;
    }

    bool CameraNearPlane(float &) const;

    bool CameraNearPlane(Attrib::TAttrib<float> &) const;

    bool Set_CameraNearPlane(const float &);

    const bool &CameraShowFrustrumAndAxis() const;

    bool CameraShowFrustrumAndAxis(bool &) const;

    bool CameraShowFrustrumAndAxis(Attrib::TAttrib<bool> &) const;

    bool Set_CameraShowFrustrumAndAxis(const bool &);

    // 0x829710F8
    const bool &CameraTweakingEnabled() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->CameraTweakingEnabled;
    }

    bool CameraTweakingEnabled(bool &) const;

    bool CameraTweakingEnabled(Attrib::TAttrib<bool> &) const;

    bool Set_CameraTweakingEnabled(const bool &);

    // 0x82EDE228
    const float &CharacterLODSwitchDistances(unsigned int index) const
    {
        const TypeOf_CharacterLODSwitchDistances *value = static_cast<const TypeOf_CharacterLODSwitchDistances *>(GetAttributePointer(0xF412FC7B191F16C8ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_CharacterLODSwitchDistances *>(Attrib::DefaultDataArea(sizeof(TypeOf_CharacterLODSwitchDistances)));
    }

    bool CharacterLODSwitchDistances(float &, unsigned int) const;

    bool CharacterLODSwitchDistances(Attrib::TAttrib<float> &) const;

    unsigned int Num_CharacterLODSwitchDistances() const;

    bool Set_CharacterLODSwitchDistances(const float &, unsigned int);

    // 0x82EDE288
    const Attrib::Types::FloatColour &clearColor() const
    {
        const TypeOf_clearColor *value = static_cast<const TypeOf_clearColor *>(GetAttributePointer(0xDDD2940B2E797393ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_clearColor *>(Attrib::DefaultDataArea(sizeof(TypeOf_clearColor)));
    }

    bool clearColor(Attrib::Types::FloatColour &) const;

    bool clearColor(Attrib::TAttrib<Attrib::Types::FloatColour> &) const;

    bool Set_clearColor(const Attrib::Types::FloatColour &);

    const float &CreateACharacterBlends(unsigned int) const;

    bool CreateACharacterBlends(float &, unsigned int) const;

    bool CreateACharacterBlends(Attrib::TAttrib<float> &) const;

    unsigned int Num_CreateACharacterBlends() const;

    bool Set_CreateACharacterBlends(const float &, unsigned int);

    const bool &CreateACharacterEnabled() const;

    bool CreateACharacterEnabled(bool &) const;

    bool CreateACharacterEnabled(Attrib::TAttrib<bool> &) const;

    bool Set_CreateACharacterEnabled(const bool &);

    const float &csm_level_0_offset() const;

    bool csm_level_0_offset(float &) const;

    bool csm_level_0_offset(Attrib::TAttrib<float> &) const;

    bool Set_csm_level_0_offset(const float &);

    // 0x82EDE2E8
    const float &csm_level_0_size() const
    {
        const TypeOf_csm_level_0_size *value = static_cast<const TypeOf_csm_level_0_size *>(GetAttributePointer(0xC1E51168DD06BD38ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_csm_level_0_size *>(Attrib::DefaultDataArea(sizeof(TypeOf_csm_level_0_size)));
    }

    bool csm_level_0_size(float &) const;

    bool csm_level_0_size(Attrib::TAttrib<float> &) const;

    bool Set_csm_level_0_size(const float &);

    // 0x82EDE348
    const float &csm_level_0_size_360() const
    {
        const TypeOf_csm_level_0_size_360 *value = static_cast<const TypeOf_csm_level_0_size_360 *>(GetAttributePointer(0x5EE8B06446292C5Eull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_csm_level_0_size_360 *>(Attrib::DefaultDataArea(sizeof(TypeOf_csm_level_0_size_360)));
    }

    bool csm_level_0_size_360(float &) const;

    bool csm_level_0_size_360(Attrib::TAttrib<float> &) const;

    bool Set_csm_level_0_size_360(const float &);

    // 0x82EDE3A8
    const float &csm_main_dir_offset() const
    {
        const TypeOf_csm_main_dir_offset *value = static_cast<const TypeOf_csm_main_dir_offset *>(GetAttributePointer(0x62C03852C5F4D2ABull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_csm_main_dir_offset *>(Attrib::DefaultDataArea(sizeof(TypeOf_csm_main_dir_offset)));
    }

    bool csm_main_dir_offset(float &) const;

    bool csm_main_dir_offset(Attrib::TAttrib<float> &) const;

    bool Set_csm_main_dir_offset(const float &);

    // 0x82EDE408
    const Attrib::Types::Vector4 &deck_ao_colour() const
    {
        const TypeOf_deck_ao_colour *value = static_cast<const TypeOf_deck_ao_colour *>(GetAttributePointer(0xEB5F62DA0D8ECB01ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_deck_ao_colour *>(Attrib::DefaultDataArea(sizeof(TypeOf_deck_ao_colour)));
    }

    bool deck_ao_colour(Attrib::Types::Vector4 &) const;

    bool deck_ao_colour(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_deck_ao_colour(const Attrib::Types::Vector4 &);

    // 0x82EDE468
    const float &deck_ao_heightfalloff() const
    {
        const TypeOf_deck_ao_heightfalloff *value = static_cast<const TypeOf_deck_ao_heightfalloff *>(GetAttributePointer(0xC5415DD3823B6B29ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_deck_ao_heightfalloff *>(Attrib::DefaultDataArea(sizeof(TypeOf_deck_ao_heightfalloff)));
    }

    bool deck_ao_heightfalloff(float &) const;

    bool deck_ao_heightfalloff(Attrib::TAttrib<float> &) const;

    bool Set_deck_ao_heightfalloff(const float &);

    // 0x82EDE4C8
    const float &deck_ao_radius() const
    {
        const TypeOf_deck_ao_radius *value = static_cast<const TypeOf_deck_ao_radius *>(GetAttributePointer(0xDAD1D10DA3226BA2ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_deck_ao_radius *>(Attrib::DefaultDataArea(sizeof(TypeOf_deck_ao_radius)));
    }

    bool deck_ao_radius(float &) const;

    bool deck_ao_radius(Attrib::TAttrib<float> &) const;

    bool Set_deck_ao_radius(const float &);

    // 0x82EDE528
    const float &deck_ao_xlen() const
    {
        const TypeOf_deck_ao_xlen *value = static_cast<const TypeOf_deck_ao_xlen *>(GetAttributePointer(0x196AED84AB3EF932ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_deck_ao_xlen *>(Attrib::DefaultDataArea(sizeof(TypeOf_deck_ao_xlen)));
    }

    bool deck_ao_xlen(float &) const;

    bool deck_ao_xlen(Attrib::TAttrib<float> &) const;

    bool Set_deck_ao_xlen(const float &);

    // 0x82EDE588
    const float &deck_ao_zlen() const
    {
        const TypeOf_deck_ao_zlen *value = static_cast<const TypeOf_deck_ao_zlen *>(GetAttributePointer(0xC80DF1088E67A19Bull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_deck_ao_zlen *>(Attrib::DefaultDataArea(sizeof(TypeOf_deck_ao_zlen)));
    }

    bool deck_ao_zlen(float &) const;

    bool deck_ao_zlen(Attrib::TAttrib<float> &) const;

    bool Set_deck_ao_zlen(const float &);

    // 0x82E47580
    const bool &DrawDebugOverlay() const
    {
        const TypeOf_DrawDebugOverlay *value = static_cast<const TypeOf_DrawDebugOverlay *>(GetAttributePointer(0xFC7FF317F44C7576ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_DrawDebugOverlay *>(Attrib::DefaultDataArea(sizeof(TypeOf_DrawDebugOverlay)));
    }

    bool DrawDebugOverlay(bool &) const;

    bool DrawDebugOverlay(Attrib::TAttrib<bool> &) const;

    bool Set_DrawDebugOverlay(const bool &);

    const bool &EnableFPSText() const;

    bool EnableFPSText(bool &) const;

    bool EnableFPSText(Attrib::TAttrib<bool> &) const;

    bool Set_EnableFPSText(const bool &);

    // 0x82EDE5E8
    const float &FishEye_adjust_h_ratio() const
    {
        const TypeOf_FishEye_adjust_h_ratio *value = static_cast<const TypeOf_FishEye_adjust_h_ratio *>(GetAttributePointer(0xB98D4668E5DF201Eull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_FishEye_adjust_h_ratio *>(Attrib::DefaultDataArea(sizeof(TypeOf_FishEye_adjust_h_ratio)));
    }

    bool FishEye_adjust_h_ratio(float &) const;

    bool FishEye_adjust_h_ratio(Attrib::TAttrib<float> &) const;

    bool Set_FishEye_adjust_h_ratio(const float &);

    // 0x82EDE648
    const float &FishEye_adjust_v_ratio() const
    {
        const TypeOf_FishEye_adjust_v_ratio *value = static_cast<const TypeOf_FishEye_adjust_v_ratio *>(GetAttributePointer(0xE1A08E911A064E88ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_FishEye_adjust_v_ratio *>(Attrib::DefaultDataArea(sizeof(TypeOf_FishEye_adjust_v_ratio)));
    }

    bool FishEye_adjust_v_ratio(float &) const;

    bool FishEye_adjust_v_ratio(Attrib::TAttrib<float> &) const;

    bool Set_FishEye_adjust_v_ratio(const float &);

    // 0x82EDE6A8
    const float &FishEye_h_upscaler() const
    {
        const TypeOf_FishEye_h_upscaler *value = static_cast<const TypeOf_FishEye_h_upscaler *>(GetAttributePointer(0xBD4FD11D8686A431ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_FishEye_h_upscaler *>(Attrib::DefaultDataArea(sizeof(TypeOf_FishEye_h_upscaler)));
    }

    bool FishEye_h_upscaler(float &) const;

    bool FishEye_h_upscaler(Attrib::TAttrib<float> &) const;

    bool Set_FishEye_h_upscaler(const float &);

    // 0x82EDE708
    const float &FishEye_h_warp_multiplier() const
    {
        const TypeOf_FishEye_h_warp_multiplier *value = static_cast<const TypeOf_FishEye_h_warp_multiplier *>(GetAttributePointer(0x59F7C644DEF5B7A8ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_FishEye_h_warp_multiplier *>(Attrib::DefaultDataArea(sizeof(TypeOf_FishEye_h_warp_multiplier)));
    }

    bool FishEye_h_warp_multiplier(float &) const;

    bool FishEye_h_warp_multiplier(Attrib::TAttrib<float> &) const;

    bool Set_FishEye_h_warp_multiplier(const float &);

    // 0x82EDE768
    const float &FishEye_v_upscaler() const
    {
        const TypeOf_FishEye_v_upscaler *value = static_cast<const TypeOf_FishEye_v_upscaler *>(GetAttributePointer(0x5905218EC008C9CAull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_FishEye_v_upscaler *>(Attrib::DefaultDataArea(sizeof(TypeOf_FishEye_v_upscaler)));
    }

    bool FishEye_v_upscaler(float &) const;

    bool FishEye_v_upscaler(Attrib::TAttrib<float> &) const;

    bool Set_FishEye_v_upscaler(const float &);

    // 0x82EDE7C8
    const float &FishEye_v_warp_multiplier() const
    {
        const TypeOf_FishEye_v_warp_multiplier *value = static_cast<const TypeOf_FishEye_v_warp_multiplier *>(GetAttributePointer(0xAF65240EB61442FDull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_FishEye_v_warp_multiplier *>(Attrib::DefaultDataArea(sizeof(TypeOf_FishEye_v_warp_multiplier)));
    }

    bool FishEye_v_warp_multiplier(float &) const;

    bool FishEye_v_warp_multiplier(Attrib::TAttrib<float> &) const;

    bool Set_FishEye_v_warp_multiplier(const float &);

    // 0x82EDE828
    const float &FishEye_vignette_multiplier() const
    {
        const TypeOf_FishEye_vignette_multiplier *value = static_cast<const TypeOf_FishEye_vignette_multiplier *>(GetAttributePointer(0x74AE1570D9E0CABBull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_FishEye_vignette_multiplier *>(Attrib::DefaultDataArea(sizeof(TypeOf_FishEye_vignette_multiplier)));
    }

    bool FishEye_vignette_multiplier(float &) const;

    bool FishEye_vignette_multiplier(Attrib::TAttrib<float> &) const;

    bool Set_FishEye_vignette_multiplier(const float &);

    // 0x82EDE888
    const float &FishEye_vignette_power() const
    {
        const TypeOf_FishEye_vignette_power *value = static_cast<const TypeOf_FishEye_vignette_power *>(GetAttributePointer(0x715478E1C89B25BFull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_FishEye_vignette_power *>(Attrib::DefaultDataArea(sizeof(TypeOf_FishEye_vignette_power)));
    }

    bool FishEye_vignette_power(float &) const;

    bool FishEye_vignette_power(Attrib::TAttrib<float> &) const;

    bool Set_FishEye_vignette_power(const float &);

    // 0x82EDE8E8
    const float &FishEye_warp_multiplier() const
    {
        const TypeOf_FishEye_warp_multiplier *value = static_cast<const TypeOf_FishEye_warp_multiplier *>(GetAttributePointer(0x13B56EFC09EF308Full, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_FishEye_warp_multiplier *>(Attrib::DefaultDataArea(sizeof(TypeOf_FishEye_warp_multiplier)));
    }

    bool FishEye_warp_multiplier(float &) const;

    bool FishEye_warp_multiplier(Attrib::TAttrib<float> &) const;

    bool Set_FishEye_warp_multiplier(const float &);

    // 0x82EDE948
    const float &FishEye_warp_power() const
    {
        const TypeOf_FishEye_warp_power *value = static_cast<const TypeOf_FishEye_warp_power *>(GetAttributePointer(0x4C6FDC39C7C08995ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_FishEye_warp_power *>(Attrib::DefaultDataArea(sizeof(TypeOf_FishEye_warp_power)));
    }

    bool FishEye_warp_power(float &) const;

    bool FishEye_warp_power(Attrib::TAttrib<float> &) const;

    bool Set_FishEye_warp_power(const float &);

    // 0x82EDE9A8
    const int &lightmap_low_level() const
    {
        const TypeOf_lightmap_low_level *value = static_cast<const TypeOf_lightmap_low_level *>(GetAttributePointer(0xFA4E22E73F1DC1A6ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_lightmap_low_level *>(Attrib::DefaultDataArea(sizeof(TypeOf_lightmap_low_level)));
    }

    bool lightmap_low_level(int &) const;

    bool lightmap_low_level(Attrib::TAttrib<int> &) const;

    bool Set_lightmap_low_level(const int &);

    // 0x82EDEA08
    const Attrib::Types::Vector4 &lightmaplut_colour_base() const
    {
        const TypeOf_lightmaplut_colour_base *value = static_cast<const TypeOf_lightmaplut_colour_base *>(GetAttributePointer(0x4C28A00FE91DA9C9ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_lightmaplut_colour_base *>(Attrib::DefaultDataArea(sizeof(TypeOf_lightmaplut_colour_base)));
    }

    bool lightmaplut_colour_base(Attrib::Types::Vector4 &) const;

    bool lightmaplut_colour_base(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_lightmaplut_colour_base(const Attrib::Types::Vector4 &);

    // 0x82EDEA68
    const Attrib::Types::Vector4 &lightmaplut_colour_low() const
    {
        const TypeOf_lightmaplut_colour_low *value = static_cast<const TypeOf_lightmaplut_colour_low *>(GetAttributePointer(0xAFF6B00F436C0C89ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_lightmaplut_colour_low *>(Attrib::DefaultDataArea(sizeof(TypeOf_lightmaplut_colour_low)));
    }

    bool lightmaplut_colour_low(Attrib::Types::Vector4 &) const;

    bool lightmaplut_colour_low(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_lightmaplut_colour_low(const Attrib::Types::Vector4 &);

    // 0x82EDEAC8
    const Attrib::Types::Vector4 &lightmaplut_colour_med() const
    {
        const TypeOf_lightmaplut_colour_med *value = static_cast<const TypeOf_lightmaplut_colour_med *>(GetAttributePointer(0xD3FB2DBDBDBDB5ACull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_lightmaplut_colour_med *>(Attrib::DefaultDataArea(sizeof(TypeOf_lightmaplut_colour_med)));
    }

    bool lightmaplut_colour_med(Attrib::Types::Vector4 &) const;

    bool lightmaplut_colour_med(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_lightmaplut_colour_med(const Attrib::Types::Vector4 &);

    // 0x82EDEB28
    const Attrib::Types::Vector4 &lightmaplut_colour_top() const
    {
        const TypeOf_lightmaplut_colour_top *value = static_cast<const TypeOf_lightmaplut_colour_top *>(GetAttributePointer(0xE20139F8B5F9A251ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_lightmaplut_colour_top *>(Attrib::DefaultDataArea(sizeof(TypeOf_lightmaplut_colour_top)));
    }

    bool lightmaplut_colour_top(Attrib::Types::Vector4 &) const;

    bool lightmaplut_colour_top(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_lightmaplut_colour_top(const Attrib::Types::Vector4 &);

    // 0x82EDEB88
    const int &lightmaplut_med_level() const
    {
        const TypeOf_lightmaplut_med_level *value = static_cast<const TypeOf_lightmaplut_med_level *>(GetAttributePointer(0x5A6FE6E59EBC58B7ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_lightmaplut_med_level *>(Attrib::DefaultDataArea(sizeof(TypeOf_lightmaplut_med_level)));
    }

    bool lightmaplut_med_level(int &) const;

    bool lightmaplut_med_level(Attrib::TAttrib<int> &) const;

    bool Set_lightmaplut_med_level(const int &);

    // 0x82EF2C18
    const float &LightPosition(unsigned int index) const
    {
        const _LayoutStruct *layout = static_cast<const _LayoutStruct *>(GetLayoutPointer());
        if (index < layout->_Array_LightPosition.GetLength())
            return layout->LightPosition[index];
        return *static_cast<const TypeOf_LightPosition *>(Attrib::DefaultDataArea(sizeof(TypeOf_LightPosition)));
    }

    bool LightPosition(float &, unsigned int) const;

    bool LightPosition(Attrib::TAttrib<float> &) const;

    unsigned int Num_LightPosition() const;

    bool Set_LightPosition(const float &, unsigned int);

    // 0x82EDEBE8
    const rw::math::vpu::Vector4 &logo_offset() const
    {
        const TypeOf_logo_offset *value = static_cast<const TypeOf_logo_offset *>(GetAttributePointer(0xDF5765A619FFFC5Dull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_logo_offset *>(Attrib::DefaultDataArea(sizeof(TypeOf_logo_offset)));
    }

    bool logo_offset(rw::math::vpu::Vector4 &) const;

    bool logo_offset(Attrib::TAttrib<rw::math::vpu::Vector4> &) const;

    bool Set_logo_offset(const rw::math::vpu::Vector4 &);

    // 0x82EDEC48
    const rw::math::vpu::Vector4 &logo_scale() const
    {
        const TypeOf_logo_scale *value = static_cast<const TypeOf_logo_scale *>(GetAttributePointer(0x09C1A10D6D3C647Bull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_logo_scale *>(Attrib::DefaultDataArea(sizeof(TypeOf_logo_scale)));
    }

    bool logo_scale(rw::math::vpu::Vector4 &) const;

    bool logo_scale(Attrib::TAttrib<rw::math::vpu::Vector4> &) const;

    bool Set_logo_scale(const rw::math::vpu::Vector4 &);

    const int &pass_count() const;

    bool pass_count(int &) const;

    bool pass_count(Attrib::TAttrib<int> &) const;

    bool Set_pass_count(const int &);

    const Attrib::RefSpec &passes(unsigned int) const;

    bool passes(Attrib::RefSpec &, unsigned int) const;

    bool passes(Attrib::TAttrib<Attrib::RefSpec> &) const;

    unsigned int Num_passes() const;

    bool Set_passes(const Attrib::RefSpec &, unsigned int);

    // 0x82E3B738
    const float &ps_cameraflash_distance() const
    {
        const TypeOf_ps_cameraflash_distance *value = static_cast<const TypeOf_ps_cameraflash_distance *>(GetAttributePointer(0xF8A5B384BFF91DACull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_ps_cameraflash_distance *>(Attrib::DefaultDataArea(sizeof(TypeOf_ps_cameraflash_distance)));
    }

    bool ps_cameraflash_distance(float &) const;

    bool ps_cameraflash_distance(Attrib::TAttrib<float> &) const;

    bool Set_ps_cameraflash_distance(const float &);

    // 0x82E3B798
    const float &ps_fluffyfluff_position() const
    {
        const TypeOf_ps_fluffyfluff_position *value = static_cast<const TypeOf_ps_fluffyfluff_position *>(GetAttributePointer(0x3C4EF1C9635E3281ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_ps_fluffyfluff_position *>(Attrib::DefaultDataArea(sizeof(TypeOf_ps_fluffyfluff_position)));
    }

    bool ps_fluffyfluff_position(float &) const;

    bool ps_fluffyfluff_position(Attrib::TAttrib<float> &) const;

    bool Set_ps_fluffyfluff_position(const float &);

    // 0x82E3B7F8
    const float &ps_leaf_distance() const
    {
        const TypeOf_ps_leaf_distance *value = static_cast<const TypeOf_ps_leaf_distance *>(GetAttributePointer(0xF9D2E186E02E799Cull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_ps_leaf_distance *>(Attrib::DefaultDataArea(sizeof(TypeOf_ps_leaf_distance)));
    }

    bool ps_leaf_distance(float &) const;

    bool ps_leaf_distance(Attrib::TAttrib<float> &) const;

    bool Set_ps_leaf_distance(const float &);

    // 0x82E3B858
    const float &ps_steam_distance() const
    {
        const TypeOf_ps_steam_distance *value = static_cast<const TypeOf_ps_steam_distance *>(GetAttributePointer(0xBC28CA7252EEDD61ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_ps_steam_distance *>(Attrib::DefaultDataArea(sizeof(TypeOf_ps_steam_distance)));
    }

    bool ps_steam_distance(float &) const;

    bool ps_steam_distance(Attrib::TAttrib<float> &) const;

    bool Set_ps_steam_distance(const float &);

    const rw::math::vpu::Vector3 &recrenderlightposition() const;

    bool recrenderlightposition(rw::math::vpu::Vector3 &) const;

    bool recrenderlightposition(Attrib::TAttrib<rw::math::vpu::Vector3> &) const;

    bool Set_recrenderlightposition(const rw::math::vpu::Vector3 &);

    const rw::math::vpu::Vector3 &shadow_end() const;

    bool shadow_end(rw::math::vpu::Vector3 &) const;

    bool shadow_end(Attrib::TAttrib<rw::math::vpu::Vector3> &) const;

    bool Set_shadow_end(const rw::math::vpu::Vector3 &);

    const rw::math::vpu::Vector3 &shadow_offset() const;

    bool shadow_offset(rw::math::vpu::Vector3 &) const;

    bool shadow_offset(Attrib::TAttrib<rw::math::vpu::Vector3> &) const;

    bool Set_shadow_offset(const rw::math::vpu::Vector3 &);

    const rw::math::vpu::Vector3 &shadow_start() const;

    bool shadow_start(rw::math::vpu::Vector3 &) const;

    bool shadow_start(Attrib::TAttrib<rw::math::vpu::Vector3> &) const;

    bool Set_shadow_start(const rw::math::vpu::Vector3 &);

    const unsigned int &shadowmap_size() const;

    bool shadowmap_size(unsigned int &) const;

    bool shadowmap_size(Attrib::TAttrib<unsigned int> &) const;

    bool Set_shadowmap_size(const unsigned int &);

    const bool &ShowCharacterSkin() const;

    bool ShowCharacterSkin(bool &) const;

    bool ShowCharacterSkin(Attrib::TAttrib<bool> &) const;

    bool Set_ShowCharacterSkin(const bool &);

    // 0x82EDECA8
    const float &tonemap_damping() const
    {
        const TypeOf_tonemap_damping *value = static_cast<const TypeOf_tonemap_damping *>(GetAttributePointer(0xC6A7451BC264D690ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_tonemap_damping *>(Attrib::DefaultDataArea(sizeof(TypeOf_tonemap_damping)));
    }

    bool tonemap_damping(float &) const;

    bool tonemap_damping(Attrib::TAttrib<float> &) const;

    bool Set_tonemap_damping(const float &);

    // 0x82EDED08
    const float &tonemap_desiredluminance() const
    {
        const TypeOf_tonemap_desiredluminance *value = static_cast<const TypeOf_tonemap_desiredluminance *>(GetAttributePointer(0x418C16548A4A19D7ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_tonemap_desiredluminance *>(Attrib::DefaultDataArea(sizeof(TypeOf_tonemap_desiredluminance)));
    }

    bool tonemap_desiredluminance(float &) const;

    bool tonemap_desiredluminance(Attrib::TAttrib<float> &) const;

    bool Set_tonemap_desiredluminance(const float &);

    const bool &tonemap_enable() const;

    bool tonemap_enable(bool &) const;

    bool tonemap_enable(Attrib::TAttrib<bool> &) const;

    bool Set_tonemap_enable(const bool &);

    // 0x82EDED68
    const float &tonemap_max_exposure_character() const
    {
        const TypeOf_tonemap_max_exposure_character *value = static_cast<const TypeOf_tonemap_max_exposure_character *>(GetAttributePointer(0xC9E750EAC2F30AF5ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_tonemap_max_exposure_character *>(Attrib::DefaultDataArea(sizeof(TypeOf_tonemap_max_exposure_character)));
    }

    bool tonemap_max_exposure_character(float &) const;

    bool tonemap_max_exposure_character(Attrib::TAttrib<float> &) const;

    bool Set_tonemap_max_exposure_character(const float &);

    // 0x82EDEDC8
    const float &tonemap_MaxExposure() const
    {
        const TypeOf_tonemap_MaxExposure *value = static_cast<const TypeOf_tonemap_MaxExposure *>(GetAttributePointer(0x9D2C1C81C9021AA1ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_tonemap_MaxExposure *>(Attrib::DefaultDataArea(sizeof(TypeOf_tonemap_MaxExposure)));
    }

    bool tonemap_MaxExposure(float &) const;

    bool tonemap_MaxExposure(Attrib::TAttrib<float> &) const;

    bool Set_tonemap_MaxExposure(const float &);

    // 0x82EDEE28
    const float &tonemap_min_exposure_character() const
    {
        const TypeOf_tonemap_min_exposure_character *value = static_cast<const TypeOf_tonemap_min_exposure_character *>(GetAttributePointer(0x1400C3A84CF3EA96ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_tonemap_min_exposure_character *>(Attrib::DefaultDataArea(sizeof(TypeOf_tonemap_min_exposure_character)));
    }

    bool tonemap_min_exposure_character(float &) const;

    bool tonemap_min_exposure_character(Attrib::TAttrib<float> &) const;

    bool Set_tonemap_min_exposure_character(const float &);

    // 0x82EDEE88
    const float &tonemap_MinExposure() const
    {
        const TypeOf_tonemap_MinExposure *value = static_cast<const TypeOf_tonemap_MinExposure *>(GetAttributePointer(0xBB6A331328CD6322ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_tonemap_MinExposure *>(Attrib::DefaultDataArea(sizeof(TypeOf_tonemap_MinExposure)));
    }

    bool tonemap_MinExposure(float &) const;

    bool tonemap_MinExposure(Attrib::TAttrib<float> &) const;

    bool Set_tonemap_MinExposure(const float &);

    // 0x82EDEEE8
    const float &tonemap_yline_skip() const
    {
        const TypeOf_tonemap_yline_skip *value = static_cast<const TypeOf_tonemap_yline_skip *>(GetAttributePointer(0x23A7AEF6712D8FDAull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_tonemap_yline_skip *>(Attrib::DefaultDataArea(sizeof(TypeOf_tonemap_yline_skip)));
    }

    bool tonemap_yline_skip(float &) const;

    bool tonemap_yline_skip(Attrib::TAttrib<float> &) const;

    bool Set_tonemap_yline_skip(const float &);

    // 0x82EDEF48
    const float &VehicleLODSwitchDistance(unsigned int index) const
    {
        const TypeOf_VehicleLODSwitchDistance *value = static_cast<const TypeOf_VehicleLODSwitchDistance *>(GetAttributePointer(0x5D6975B42DACE3A7ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_VehicleLODSwitchDistance *>(Attrib::DefaultDataArea(sizeof(TypeOf_VehicleLODSwitchDistance)));
    }

    bool VehicleLODSwitchDistance(float &, unsigned int) const;

    bool VehicleLODSwitchDistance(Attrib::TAttrib<float> &) const;

    unsigned int Num_VehicleLODSwitchDistance() const;

    bool Set_VehicleLODSwitchDistance(const float &, unsigned int);

private:
    static unsigned int GetLayoutSize();

    static const rendering &ConvertFromInstance(const Attrib::Instance &);

    static rendering &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_RENDERING_H
