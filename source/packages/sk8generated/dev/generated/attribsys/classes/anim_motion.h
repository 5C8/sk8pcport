// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::anim_motion: generated accessors for the "anim_motion" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_ANIM_MOTION_H
#define GENERATED_ATTRIBSYS_CLASSES_ANIM_MOTION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "util/pointgraph.h"
#include "generated/attribsys/classes/animation_hash.h"
namespace Attrib {
namespace Gen {

/// Tuning of the skater's animation-driven motion, one collection per motion
/// (Sk8::GlobalAttributeCollection members anim_motion_jumping, anim_motion_body_flip,
/// anim_motion_crouching, anim_motion_body_spin, anim_motion_anim_pump, anim_motion_grind_twist,
/// anim_motion_pushing, anim_motion_late_flip, anim_motion_kickturn, anim_motion_body_tilt,
/// anim_motion_power_slide, anim_motion_inair_disttocog, anim_motion_grind_height,
/// anim_motion_bumps, anim_motion_auto_pump and anim_motion_manual): landing absorption, auto pump
/// and pumping, body tilt and spin clamps, crouch heights, jump takeoff and pre-land overrides, the
/// distance to the centre of gravity in grinds and in the air, kickturn and manual balance,
/// pushing, power slides and twist. All its attributes are layout attributes, read directly from
/// the layout data.
class anim_motion : private Attrib::Instance
{
    typedef float TypeOf_absorption_factor;
    typedef float TypeOf_absorption_ground_maxforce;
    typedef float TypeOf_absorption_maxforce;
    typedef float TypeOf_absorption_skateboard_damping;
    typedef Sk8::PointGraphData8 TypeOf_absorption_upforce;
    typedef float TypeOf_auto_pump_crouch_speed;
    typedef float TypeOf_auto_pump_crouch_time;
    typedef float TypeOf_auto_pump_intent_angle_region;
    typedef float TypeOf_auto_pump_intent_mag_start;
    typedef float TypeOf_auto_pump_max_crouch;
    typedef float TypeOf_auto_pump_potential_blend;
    typedef float TypeOf_auto_pump_potential_thresh;
    typedef float TypeOf_auto_pump_pump_speed;
    typedef float TypeOf_auto_pump_rise_speed;
    typedef float TypeOf_auto_pump_standing_thresh;
    typedef float TypeOf_auto_pump_sufficient_crouch;
    typedef Sk8::PointNegGraphData8 TypeOf_blend_acc_over_frames;
    typedef Sk8::PointNegGraphData8 TypeOf_blend_speed_over_frames;
    typedef float TypeOf_body_tilt_air_clamp_acc;
    typedef float TypeOf_body_tilt_air_clamp_vel;
    typedef Sk8::PointNegGraphData4 TypeOf_body_tilt_bodyspin_factor;
    typedef float TypeOf_body_tilt_ground_clamp_acc;
    typedef float TypeOf_body_tilt_ground_clamp_vel;
    typedef Sk8::PointNegGraphData8 TypeOf_button_time_max;
    typedef Sk8::PointNegGraphData8 TypeOf_button_time_to_dv;
    typedef bool TypeOf_clamp_gesture_to_antic;
    typedef float TypeOf_clamp_high_inclusive;
    typedef bool TypeOf_clamp_jump;
    typedef float TypeOf_clamp_low_inclusive;
    typedef float TypeOf_crouch_blend_input;
    typedef float TypeOf_crouch_max_delta;
    typedef float TypeOf_crouch_max_delta_delta;
    typedef float TypeOf_crouch_max_ratio;
    typedef Sk8::PointNegGraphData8 TypeOf_crouching_max_height;
    typedef float TypeOf_crouching_min_height;
    typedef bool TypeOf_CrouchingDebugDisplay;
    typedef float TypeOf_disable_push_brake_at_slope;
    typedef float TypeOf_dynamic_out_factor_speed_vs_acc;
    typedef float TypeOf_extend_bodyflip_gesture;
    typedef float TypeOf_extend_lateflip_enable;
    typedef float TypeOf_extend_takeoff_point;
    typedef float TypeOf_goingdown_disttocog_speed;
    typedef float TypeOf_goingup_disttocog_speed;
    typedef float TypeOf_grind_disttocog_speed;
    typedef Sk8::PointNegGraphData8 TypeOf_kickturn_balance;
    typedef Sk8::PointNegGraphData8 TypeOf_kickturn_spin;
    typedef float TypeOf_last_push_out_time;
    typedef Sk8::PointNegGraphData4 TypeOf_lo_air_arm_extend;
    typedef Sk8::PointGraphData8 TypeOf_manual_balance;
    typedef float TypeOf_manual_clamp_acc;
    typedef float TypeOf_manual_clamp_vel;
    typedef float TypeOf_max_bump_mag;
    typedef float TypeOf_max_grind_disttocog;
    typedef float TypeOf_max_holding_acc;
    typedef float TypeOf_max_phys_pump;
    typedef float TypeOf_max_push_speed;
    typedef float TypeOf_MaxCrouchFromDeckAngle;
    typedef float TypeOf_min_bump_blend_value;
    typedef float TypeOf_min_bump_mag;
    typedef float TypeOf_min_goingdown_disttocog;
    typedef float TypeOf_min_grind_disttocog;
    typedef float TypeOf_min_inair_disttocog;
    typedef float TypeOf_new_pump_thresh;
    typedef Sk8::PointNegGraphData4 TypeOf_not_sliding_threshold;
    typedef Sk8::PointNegGraphData4 TypeOf_not_sliding_time_thresh;
    typedef float TypeOf_overide_preland_landnormthresh;
    typedef float TypeOf_overide_preland_velY;
    typedef float TypeOf_overide_preland_x;
    typedef float TypeOf_overide_preland_z;
    typedef float TypeOf_preland_disttocom_vel;
    typedef float TypeOf_preland_final_disttocom;
    typedef Sk8::PointGraphData8 TypeOf_pump_amplify;
    typedef float TypeOf_pump_blendin;
    typedef float TypeOf_pump_blendout;
    typedef Sk8::PointGraphData8 TypeOf_pump_maxspeed;
    typedef float TypeOf_pump_maxspeed_yaxis;
    typedef float TypeOf_pump_prop_blend;
    typedef float TypeOf_pushing_usemaxpushfromteleporttime;
    typedef float TypeOf_scale_x_acc;
    typedef bool TypeOf_show_auto_pump_debug;
    typedef float TypeOf_slide_min_entry;
    typedef Sk8::PointNegGraphData8 TypeOf_slide_phys_to_anim_spin;
    typedef float TypeOf_slide_smooth;
    typedef Sk8::PointNegGraphData4 TypeOf_slide_speed_factor;
    typedef float TypeOf_slide_speed_threshold;
    typedef Sk8::PointNegGraphData8 TypeOf_slide_speed_to_lean;
    typedef float TypeOf_slide_turn_value;
    typedef float TypeOf_spin_clamp_influence_delta;
    typedef float TypeOf_spin_clamp_influence_deltadelta;
    typedef float TypeOf_spin_influence_blendin;
    typedef float TypeOf_spin_influence_blendout;
    typedef Sk8::PointGraphData8 TypeOf_spin_map;
    typedef Sk8::PointGraphData8 TypeOf_takeoff_height_adjust;
    typedef float TypeOf_twist_max_delta;
    typedef float TypeOf_twist_max_delta_delta;
    typedef float TypeOf_twist_sensitivity;
    typedef float TypeOf_twist_smoothing;
    typedef bool TypeOf_use_gesture_speed;
    typedef float TypeOf_well_into_slide_time;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        Sk8::PointNegGraphData8 slide_phys_to_anim_spin;
        Sk8::PointNegGraphData8 button_time_max;
        Sk8::PointNegGraphData8 blend_acc_over_frames;
        Sk8::PointNegGraphData8 button_time_to_dv;
        Sk8::PointNegGraphData8 blend_speed_over_frames;
        Sk8::PointNegGraphData8 kickturn_balance;
        Sk8::PointNegGraphData8 kickturn_spin;
        Sk8::PointNegGraphData8 crouching_max_height;
        Sk8::PointNegGraphData8 slide_speed_to_lean;
        Sk8::PointGraphData8 manual_balance;
        Sk8::PointGraphData8 pump_maxspeed;
        Sk8::PointGraphData8 spin_map;
        Sk8::PointGraphData8 absorption_upforce;
        Sk8::PointGraphData8 pump_amplify;
        Sk8::PointGraphData8 takeoff_height_adjust;
        Sk8::PointNegGraphData4 slide_speed_factor;
        Sk8::PointNegGraphData4 lo_air_arm_extend;
        Sk8::PointNegGraphData4 not_sliding_threshold;
        Sk8::PointNegGraphData4 not_sliding_time_thresh;
        Sk8::PointNegGraphData4 body_tilt_bodyspin_factor;
        float auto_pump_intent_mag_start;
        float spin_influence_blendin;
        float overide_preland_velY;
        float absorption_maxforce;
        float absorption_factor;
        float min_inair_disttocog;
        float body_tilt_ground_clamp_vel;
        float min_grind_disttocog;
        float min_bump_mag;
        float well_into_slide_time;
        float slide_min_entry;
        float overide_preland_landnormthresh;
        float crouch_max_delta;
        bool clamp_gesture_to_antic;
        bool show_auto_pump_debug;
        float crouching_min_height;
        float auto_pump_sufficient_crouch;
        float max_phys_pump;
        float auto_pump_rise_speed;
        float crouch_max_ratio;
        float crouch_blend_input;
        float grind_disttocog_speed;
        float body_tilt_ground_clamp_acc;
        float pump_blendin;
        float dynamic_out_factor_speed_vs_acc;
        float goingup_disttocog_speed;
        float pump_prop_blend;
        float preland_disttocom_vel;
        float absorption_skateboard_damping;
        float crouch_max_delta_delta;
        float auto_pump_standing_thresh;
        float MaxCrouchFromDeckAngle;
        bool clamp_jump;
        float twist_sensitivity;
        float clamp_low_inclusive;
        float auto_pump_max_crouch;
        float extend_bodyflip_gesture;
        float preland_final_disttocom;
        bool use_gesture_speed;
        float slide_smooth;
        float last_push_out_time;
        float manual_clamp_vel;
        float auto_pump_potential_thresh;
        float spin_influence_blendout;
        float body_tilt_air_clamp_acc;
        float body_tilt_air_clamp_vel;
        float twist_max_delta_delta;
        float spin_clamp_influence_delta;
        float max_push_speed;
        float pump_maxspeed_yaxis;
        float auto_pump_crouch_time;
        float manual_clamp_acc;
        float twist_max_delta;
        float pushing_usemaxpushfromteleporttime;
        float min_goingdown_disttocog;
        float min_bump_blend_value;
        float slide_speed_threshold;
        float clamp_high_inclusive;
        float auto_pump_intent_angle_region;
        float extend_takeoff_point;
        float auto_pump_crouch_speed;
        float absorption_ground_maxforce;
        float max_grind_disttocog;
        bool CrouchingDebugDisplay;
        float overide_preland_z;
        float scale_x_acc;
        float overide_preland_x;
        float new_pump_thresh;
        float auto_pump_pump_speed;
        float goingdown_disttocog_speed;
        float max_bump_mag;
        float max_holding_acc;
        float twist_smoothing;
        float slide_turn_value;
        float spin_clamp_influence_deltadelta;
        float pump_blendout;
        float disable_push_brake_at_slope;
        float extend_lateflip_enable;
        float auto_pump_potential_blend;
    };

    // 0x830A2648
    static unsigned __int64 ClassKey()
    {
        return 0x90C3DECF0105631Eull;
    }

    static void *operator new(unsigned int, void *);

    // 0x830ADEF0
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::anim_motion");
    }

    static void operator delete(void *, void *);

    // 0x830ADF68
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::anim_motion");
    }

    // 0x830ADFE8
    anim_motion(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    anim_motion(const Attrib::RefSpec &, unsigned int);

    anim_motion(const Attrib::Instance &);

    anim_motion(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x830A2640
    ~anim_motion()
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

    const anim_motion &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const anim_motion &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const anim_motion &) const;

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

    // 0x83064A40
    const float &absorption_factor() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->absorption_factor;
    }

    bool absorption_factor(float &) const;

    bool absorption_factor(Attrib::TAttrib<float> &) const;

    bool Set_absorption_factor(const float &);

    // 0x83064A50
    const float &absorption_ground_maxforce() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->absorption_ground_maxforce;
    }

    bool absorption_ground_maxforce(float &) const;

    bool absorption_ground_maxforce(Attrib::TAttrib<float> &) const;

    bool Set_absorption_ground_maxforce(const float &);

    // 0x83064A60
    const float &absorption_maxforce() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->absorption_maxforce;
    }

    bool absorption_maxforce(float &) const;

    bool absorption_maxforce(Attrib::TAttrib<float> &) const;

    bool Set_absorption_maxforce(const float &);

    // 0x83064A70
    const float &absorption_skateboard_damping() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->absorption_skateboard_damping;
    }

    bool absorption_skateboard_damping(float &) const;

    bool absorption_skateboard_damping(Attrib::TAttrib<float> &) const;

    bool Set_absorption_skateboard_damping(const float &);

    // 0x83064A80
    const Sk8::PointGraphData8 &absorption_upforce() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->absorption_upforce;
    }

    bool absorption_upforce(Sk8::PointGraphData8 &) const;

    bool absorption_upforce(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_absorption_upforce(const Sk8::PointGraphData8 &);

    // 0x83064A90
    const float &auto_pump_crouch_speed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->auto_pump_crouch_speed;
    }

    bool auto_pump_crouch_speed(float &) const;

    bool auto_pump_crouch_speed(Attrib::TAttrib<float> &) const;

    bool Set_auto_pump_crouch_speed(const float &);

    // 0x83064AA0
    const float &auto_pump_crouch_time() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->auto_pump_crouch_time;
    }

    bool auto_pump_crouch_time(float &) const;

    bool auto_pump_crouch_time(Attrib::TAttrib<float> &) const;

    bool Set_auto_pump_crouch_time(const float &);

    // 0x83064AB0
    const float &auto_pump_intent_angle_region() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->auto_pump_intent_angle_region;
    }

    bool auto_pump_intent_angle_region(float &) const;

    bool auto_pump_intent_angle_region(Attrib::TAttrib<float> &) const;

    bool Set_auto_pump_intent_angle_region(const float &);

    // 0x83064AC0
    const float &auto_pump_intent_mag_start() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->auto_pump_intent_mag_start;
    }

    bool auto_pump_intent_mag_start(float &) const;

    bool auto_pump_intent_mag_start(Attrib::TAttrib<float> &) const;

    bool Set_auto_pump_intent_mag_start(const float &);

    // 0x83064AD0
    const float &auto_pump_max_crouch() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->auto_pump_max_crouch;
    }

    bool auto_pump_max_crouch(float &) const;

    bool auto_pump_max_crouch(Attrib::TAttrib<float> &) const;

    bool Set_auto_pump_max_crouch(const float &);

    // 0x83064AE0
    const float &auto_pump_potential_blend() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->auto_pump_potential_blend;
    }

    bool auto_pump_potential_blend(float &) const;

    bool auto_pump_potential_blend(Attrib::TAttrib<float> &) const;

    bool Set_auto_pump_potential_blend(const float &);

    // 0x83064AF0
    const float &auto_pump_potential_thresh() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->auto_pump_potential_thresh;
    }

    bool auto_pump_potential_thresh(float &) const;

    bool auto_pump_potential_thresh(Attrib::TAttrib<float> &) const;

    bool Set_auto_pump_potential_thresh(const float &);

    // 0x83064B00
    const float &auto_pump_pump_speed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->auto_pump_pump_speed;
    }

    bool auto_pump_pump_speed(float &) const;

    bool auto_pump_pump_speed(Attrib::TAttrib<float> &) const;

    bool Set_auto_pump_pump_speed(const float &);

    // 0x83064B10
    const float &auto_pump_rise_speed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->auto_pump_rise_speed;
    }

    bool auto_pump_rise_speed(float &) const;

    bool auto_pump_rise_speed(Attrib::TAttrib<float> &) const;

    bool Set_auto_pump_rise_speed(const float &);

    // 0x83064B20
    const float &auto_pump_standing_thresh() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->auto_pump_standing_thresh;
    }

    bool auto_pump_standing_thresh(float &) const;

    bool auto_pump_standing_thresh(Attrib::TAttrib<float> &) const;

    bool Set_auto_pump_standing_thresh(const float &);

    // 0x83064B30
    const float &auto_pump_sufficient_crouch() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->auto_pump_sufficient_crouch;
    }

    bool auto_pump_sufficient_crouch(float &) const;

    bool auto_pump_sufficient_crouch(Attrib::TAttrib<float> &) const;

    bool Set_auto_pump_sufficient_crouch(const float &);

    // 0x8302F7E8
    const Sk8::PointNegGraphData8 &blend_acc_over_frames() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->blend_acc_over_frames;
    }

    bool blend_acc_over_frames(Sk8::PointNegGraphData8 &) const;

    bool blend_acc_over_frames(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_blend_acc_over_frames(const Sk8::PointNegGraphData8 &);

    // 0x8302F7F8
    const Sk8::PointNegGraphData8 &blend_speed_over_frames() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->blend_speed_over_frames;
    }

    bool blend_speed_over_frames(Sk8::PointNegGraphData8 &) const;

    bool blend_speed_over_frames(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_blend_speed_over_frames(const Sk8::PointNegGraphData8 &);

    // 0x8300C298
    const float &body_tilt_air_clamp_acc() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->body_tilt_air_clamp_acc;
    }

    bool body_tilt_air_clamp_acc(float &) const;

    bool body_tilt_air_clamp_acc(Attrib::TAttrib<float> &) const;

    bool Set_body_tilt_air_clamp_acc(const float &);

    // 0x8300C2A8
    const float &body_tilt_air_clamp_vel() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->body_tilt_air_clamp_vel;
    }

    bool body_tilt_air_clamp_vel(float &) const;

    bool body_tilt_air_clamp_vel(Attrib::TAttrib<float> &) const;

    bool Set_body_tilt_air_clamp_vel(const float &);

    // 0x8300C2B8
    const Sk8::PointNegGraphData4 &body_tilt_bodyspin_factor() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->body_tilt_bodyspin_factor;
    }

    bool body_tilt_bodyspin_factor(Sk8::PointNegGraphData4 &) const;

    bool body_tilt_bodyspin_factor(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_body_tilt_bodyspin_factor(const Sk8::PointNegGraphData4 &);

    // 0x8300C2C8
    const float &body_tilt_ground_clamp_acc() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->body_tilt_ground_clamp_acc;
    }

    bool body_tilt_ground_clamp_acc(float &) const;

    bool body_tilt_ground_clamp_acc(Attrib::TAttrib<float> &) const;

    bool Set_body_tilt_ground_clamp_acc(const float &);

    // 0x8300C2D8
    const float &body_tilt_ground_clamp_vel() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->body_tilt_ground_clamp_vel;
    }

    bool body_tilt_ground_clamp_vel(float &) const;

    bool body_tilt_ground_clamp_vel(Attrib::TAttrib<float> &) const;

    bool Set_body_tilt_ground_clamp_vel(const float &);

    // 0x82FE91A0
    const Sk8::PointNegGraphData8 &button_time_max() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->button_time_max;
    }

    bool button_time_max(Sk8::PointNegGraphData8 &) const;

    bool button_time_max(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_button_time_max(const Sk8::PointNegGraphData8 &);

    // 0x82FE91B0
    const Sk8::PointNegGraphData8 &button_time_to_dv() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->button_time_to_dv;
    }

    bool button_time_to_dv(Sk8::PointNegGraphData8 &) const;

    bool button_time_to_dv(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_button_time_to_dv(const Sk8::PointNegGraphData8 &);

    // 0x83038D90
    const bool &clamp_gesture_to_antic() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->clamp_gesture_to_antic;
    }

    bool clamp_gesture_to_antic(bool &) const;

    bool clamp_gesture_to_antic(Attrib::TAttrib<bool> &) const;

    bool Set_clamp_gesture_to_antic(const bool &);

    // 0x82D8FB00
    const float &clamp_high_inclusive() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->clamp_high_inclusive;
    }

    bool clamp_high_inclusive(float &) const;

    bool clamp_high_inclusive(Attrib::TAttrib<float> &) const;

    bool Set_clamp_high_inclusive(const float &);

    // 0x82D8FB10
    const bool &clamp_jump() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->clamp_jump;
    }

    bool clamp_jump(bool &) const;

    bool clamp_jump(Attrib::TAttrib<bool> &) const;

    bool Set_clamp_jump(const bool &);

    // 0x82D8FB20
    const float &clamp_low_inclusive() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->clamp_low_inclusive;
    }

    bool clamp_low_inclusive(float &) const;

    bool clamp_low_inclusive(Attrib::TAttrib<float> &) const;

    bool Set_clamp_low_inclusive(const float &);

    // 0x83064B40
    const float &crouch_blend_input() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->crouch_blend_input;
    }

    bool crouch_blend_input(float &) const;

    bool crouch_blend_input(Attrib::TAttrib<float> &) const;

    bool Set_crouch_blend_input(const float &);

    // 0x83064B50
    const float &crouch_max_delta() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->crouch_max_delta;
    }

    bool crouch_max_delta(float &) const;

    bool crouch_max_delta(Attrib::TAttrib<float> &) const;

    bool Set_crouch_max_delta(const float &);

    // 0x83064B60
    const float &crouch_max_delta_delta() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->crouch_max_delta_delta;
    }

    bool crouch_max_delta_delta(float &) const;

    bool crouch_max_delta_delta(Attrib::TAttrib<float> &) const;

    bool Set_crouch_max_delta_delta(const float &);

    // 0x83064B70
    const float &crouch_max_ratio() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->crouch_max_ratio;
    }

    bool crouch_max_ratio(float &) const;

    bool crouch_max_ratio(Attrib::TAttrib<float> &) const;

    bool Set_crouch_max_ratio(const float &);

    // 0x83064B80
    const Sk8::PointNegGraphData8 &crouching_max_height() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->crouching_max_height;
    }

    bool crouching_max_height(Sk8::PointNegGraphData8 &) const;

    bool crouching_max_height(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_crouching_max_height(const Sk8::PointNegGraphData8 &);

    // 0x83064B90
    const float &crouching_min_height() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->crouching_min_height;
    }

    bool crouching_min_height(float &) const;

    bool crouching_min_height(Attrib::TAttrib<float> &) const;

    bool Set_crouching_min_height(const float &);

    // 0x83064BA0
    const bool &CrouchingDebugDisplay() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->CrouchingDebugDisplay;
    }

    bool CrouchingDebugDisplay(bool &) const;

    bool CrouchingDebugDisplay(Attrib::TAttrib<bool> &) const;

    bool Set_CrouchingDebugDisplay(const bool &);

    // 0x8300B4E0
    const float &disable_push_brake_at_slope() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->disable_push_brake_at_slope;
    }

    bool disable_push_brake_at_slope(float &) const;

    bool disable_push_brake_at_slope(Attrib::TAttrib<float> &) const;

    bool Set_disable_push_brake_at_slope(const float &);

    // 0x83030C60
    const float &dynamic_out_factor_speed_vs_acc() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->dynamic_out_factor_speed_vs_acc;
    }

    bool dynamic_out_factor_speed_vs_acc(float &) const;

    bool dynamic_out_factor_speed_vs_acc(Attrib::TAttrib<float> &) const;

    bool Set_dynamic_out_factor_speed_vs_acc(const float &);

    // 0x830055B8
    const float &extend_bodyflip_gesture() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->extend_bodyflip_gesture;
    }

    bool extend_bodyflip_gesture(float &) const;

    bool extend_bodyflip_gesture(Attrib::TAttrib<float> &) const;

    bool Set_extend_bodyflip_gesture(const float &);

    const float &extend_lateflip_enable() const;

    bool extend_lateflip_enable(float &) const;

    bool extend_lateflip_enable(Attrib::TAttrib<float> &) const;

    bool Set_extend_lateflip_enable(const float &);

    // 0x830055C8
    const float &extend_takeoff_point() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->extend_takeoff_point;
    }

    bool extend_takeoff_point(float &) const;

    bool extend_takeoff_point(Attrib::TAttrib<float> &) const;

    bool Set_extend_takeoff_point(const float &);

    // 0x8303B238
    const float &goingdown_disttocog_speed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->goingdown_disttocog_speed;
    }

    bool goingdown_disttocog_speed(float &) const;

    bool goingdown_disttocog_speed(Attrib::TAttrib<float> &) const;

    bool Set_goingdown_disttocog_speed(const float &);

    // 0x8303B248
    const float &goingup_disttocog_speed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->goingup_disttocog_speed;
    }

    bool goingup_disttocog_speed(float &) const;

    bool goingup_disttocog_speed(Attrib::TAttrib<float> &) const;

    bool Set_goingup_disttocog_speed(const float &);

    // 0x83043718
    const float &grind_disttocog_speed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->grind_disttocog_speed;
    }

    bool grind_disttocog_speed(float &) const;

    bool grind_disttocog_speed(Attrib::TAttrib<float> &) const;

    bool Set_grind_disttocog_speed(const float &);

    // 0x83033630
    const Sk8::PointNegGraphData8 &kickturn_balance() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->kickturn_balance;
    }

    bool kickturn_balance(Sk8::PointNegGraphData8 &) const;

    bool kickturn_balance(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_kickturn_balance(const Sk8::PointNegGraphData8 &);

    // 0x83033640
    const Sk8::PointNegGraphData8 &kickturn_spin() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->kickturn_spin;
    }

    bool kickturn_spin(Sk8::PointNegGraphData8 &) const;

    bool kickturn_spin(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_kickturn_spin(const Sk8::PointNegGraphData8 &);

    // 0x83030C70
    const float &last_push_out_time() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->last_push_out_time;
    }

    bool last_push_out_time(float &) const;

    bool last_push_out_time(Attrib::TAttrib<float> &) const;

    bool Set_last_push_out_time(const float &);

    // 0x8303B258
    const Sk8::PointNegGraphData4 &lo_air_arm_extend() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->lo_air_arm_extend;
    }

    bool lo_air_arm_extend(Sk8::PointNegGraphData4 &) const;

    bool lo_air_arm_extend(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_lo_air_arm_extend(const Sk8::PointNegGraphData4 &);

    // 0x8300CCC0
    const Sk8::PointGraphData8 &manual_balance() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->manual_balance;
    }

    bool manual_balance(Sk8::PointGraphData8 &) const;

    bool manual_balance(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_manual_balance(const Sk8::PointGraphData8 &);

    // 0x8300CCD0
    const float &manual_clamp_acc() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->manual_clamp_acc;
    }

    bool manual_clamp_acc(float &) const;

    bool manual_clamp_acc(Attrib::TAttrib<float> &) const;

    bool Set_manual_clamp_acc(const float &);

    // 0x8300CCE0
    const float &manual_clamp_vel() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->manual_clamp_vel;
    }

    bool manual_clamp_vel(float &) const;

    bool manual_clamp_vel(Attrib::TAttrib<float> &) const;

    bool Set_manual_clamp_vel(const float &);

    // 0x8303F680
    const float &max_bump_mag() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->max_bump_mag;
    }

    bool max_bump_mag(float &) const;

    bool max_bump_mag(Attrib::TAttrib<float> &) const;

    bool Set_max_bump_mag(const float &);

    // 0x83043728
    const float &max_grind_disttocog() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->max_grind_disttocog;
    }

    bool max_grind_disttocog(float &) const;

    bool max_grind_disttocog(Attrib::TAttrib<float> &) const;

    bool Set_max_grind_disttocog(const float &);

    // 0x83031B48
    const float &max_holding_acc() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->max_holding_acc;
    }

    bool max_holding_acc(float &) const;

    bool max_holding_acc(Attrib::TAttrib<float> &) const;

    bool Set_max_holding_acc(const float &);

    // 0x83025088
    const float &max_phys_pump() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->max_phys_pump;
    }

    bool max_phys_pump(float &) const;

    bool max_phys_pump(Attrib::TAttrib<float> &) const;

    bool Set_max_phys_pump(const float &);

    // 0x830305B8
    const float &max_push_speed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->max_push_speed;
    }

    bool max_push_speed(float &) const;

    bool max_push_speed(Attrib::TAttrib<float> &) const;

    bool Set_max_push_speed(const float &);

    // 0x83064BB0
    const float &MaxCrouchFromDeckAngle() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxCrouchFromDeckAngle;
    }

    bool MaxCrouchFromDeckAngle(float &) const;

    bool MaxCrouchFromDeckAngle(Attrib::TAttrib<float> &) const;

    bool Set_MaxCrouchFromDeckAngle(const float &);

    // 0x8303F690
    const float &min_bump_blend_value() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->min_bump_blend_value;
    }

    bool min_bump_blend_value(float &) const;

    bool min_bump_blend_value(Attrib::TAttrib<float> &) const;

    bool Set_min_bump_blend_value(const float &);

    // 0x8303F6A0
    const float &min_bump_mag() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->min_bump_mag;
    }

    bool min_bump_mag(float &) const;

    bool min_bump_mag(Attrib::TAttrib<float> &) const;

    bool Set_min_bump_mag(const float &);

    const float &min_goingdown_disttocog() const;

    bool min_goingdown_disttocog(float &) const;

    bool min_goingdown_disttocog(Attrib::TAttrib<float> &) const;

    bool Set_min_goingdown_disttocog(const float &);

    // 0x83043738
    const float &min_grind_disttocog() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->min_grind_disttocog;
    }

    bool min_grind_disttocog(float &) const;

    bool min_grind_disttocog(Attrib::TAttrib<float> &) const;

    bool Set_min_grind_disttocog(const float &);

    // 0x8303B268
    const float &min_inair_disttocog() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->min_inair_disttocog;
    }

    bool min_inair_disttocog(float &) const;

    bool min_inair_disttocog(Attrib::TAttrib<float> &) const;

    bool Set_min_inair_disttocog(const float &);

    // 0x83025098
    const float &new_pump_thresh() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->new_pump_thresh;
    }

    bool new_pump_thresh(float &) const;

    bool new_pump_thresh(Attrib::TAttrib<float> &) const;

    bool Set_new_pump_thresh(const float &);

    // 0x8304A410
    const Sk8::PointNegGraphData4 &not_sliding_threshold() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->not_sliding_threshold;
    }

    bool not_sliding_threshold(Sk8::PointNegGraphData4 &) const;

    bool not_sliding_threshold(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_not_sliding_threshold(const Sk8::PointNegGraphData4 &);

    // 0x8304A420
    const Sk8::PointNegGraphData4 &not_sliding_time_thresh() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->not_sliding_time_thresh;
    }

    bool not_sliding_time_thresh(Sk8::PointNegGraphData4 &) const;

    bool not_sliding_time_thresh(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_not_sliding_time_thresh(const Sk8::PointNegGraphData4 &);

    const float &overide_preland_landnormthresh() const;

    bool overide_preland_landnormthresh(float &) const;

    bool overide_preland_landnormthresh(Attrib::TAttrib<float> &) const;

    bool Set_overide_preland_landnormthresh(const float &);

    // 0x82A40BB8
    const float &overide_preland_velY() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->overide_preland_velY;
    }

    bool overide_preland_velY(float &) const;

    bool overide_preland_velY(Attrib::TAttrib<float> &) const;

    bool Set_overide_preland_velY(const float &);

    // 0x82A40BC8
    const float &overide_preland_x() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->overide_preland_x;
    }

    bool overide_preland_x(float &) const;

    bool overide_preland_x(Attrib::TAttrib<float> &) const;

    bool Set_overide_preland_x(const float &);

    const float &overide_preland_z() const;

    bool overide_preland_z(float &) const;

    bool overide_preland_z(Attrib::TAttrib<float> &) const;

    bool Set_overide_preland_z(const float &);

    // 0x82A40BD8
    const float &preland_disttocom_vel() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->preland_disttocom_vel;
    }

    bool preland_disttocom_vel(float &) const;

    bool preland_disttocom_vel(Attrib::TAttrib<float> &) const;

    bool Set_preland_disttocom_vel(const float &);

    // 0x82A40BE8
    const float &preland_final_disttocom() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->preland_final_disttocom;
    }

    bool preland_final_disttocom(float &) const;

    bool preland_final_disttocom(Attrib::TAttrib<float> &) const;

    bool Set_preland_final_disttocom(const float &);

    // 0x830250A8
    const Sk8::PointGraphData8 &pump_amplify() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->pump_amplify;
    }

    bool pump_amplify(Sk8::PointGraphData8 &) const;

    bool pump_amplify(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_pump_amplify(const Sk8::PointGraphData8 &);

    // 0x830250B8
    const float &pump_blendin() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->pump_blendin;
    }

    bool pump_blendin(float &) const;

    bool pump_blendin(Attrib::TAttrib<float> &) const;

    bool Set_pump_blendin(const float &);

    // 0x830250C8
    const float &pump_blendout() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->pump_blendout;
    }

    bool pump_blendout(float &) const;

    bool pump_blendout(Attrib::TAttrib<float> &) const;

    bool Set_pump_blendout(const float &);

    // 0x83064BC0
    const Sk8::PointGraphData8 &pump_maxspeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->pump_maxspeed;
    }

    bool pump_maxspeed(Sk8::PointGraphData8 &) const;

    bool pump_maxspeed(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_pump_maxspeed(const Sk8::PointGraphData8 &);

    // 0x83064BD0
    const float &pump_maxspeed_yaxis() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->pump_maxspeed_yaxis;
    }

    bool pump_maxspeed_yaxis(float &) const;

    bool pump_maxspeed_yaxis(Attrib::TAttrib<float> &) const;

    bool Set_pump_maxspeed_yaxis(const float &);

    // 0x830250D8
    const float &pump_prop_blend() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->pump_prop_blend;
    }

    bool pump_prop_blend(float &) const;

    bool pump_prop_blend(Attrib::TAttrib<float> &) const;

    bool Set_pump_prop_blend(const float &);

    // 0x830305C8
    const float &pushing_usemaxpushfromteleporttime() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->pushing_usemaxpushfromteleporttime;
    }

    bool pushing_usemaxpushfromteleporttime(float &) const;

    bool pushing_usemaxpushfromteleporttime(Attrib::TAttrib<float> &) const;

    bool Set_pushing_usemaxpushfromteleporttime(const float &);

    // 0x8303F6B0
    const float &scale_x_acc() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->scale_x_acc;
    }

    bool scale_x_acc(float &) const;

    bool scale_x_acc(Attrib::TAttrib<float> &) const;

    bool Set_scale_x_acc(const float &);

    // 0x83064BE0
    const bool &show_auto_pump_debug() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->show_auto_pump_debug;
    }

    bool show_auto_pump_debug(bool &) const;

    bool show_auto_pump_debug(Attrib::TAttrib<bool> &) const;

    bool Set_show_auto_pump_debug(const bool &);

    // 0x8304B0A0
    const float &slide_min_entry() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->slide_min_entry;
    }

    bool slide_min_entry(float &) const;

    bool slide_min_entry(Attrib::TAttrib<float> &) const;

    bool Set_slide_min_entry(const float &);

    // 0x8304D3A8
    const Sk8::PointNegGraphData8 &slide_phys_to_anim_spin() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->slide_phys_to_anim_spin;
    }

    bool slide_phys_to_anim_spin(Sk8::PointNegGraphData8 &) const;

    bool slide_phys_to_anim_spin(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_slide_phys_to_anim_spin(const Sk8::PointNegGraphData8 &);

    // 0x8304C4F0
    const float &slide_smooth() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->slide_smooth;
    }

    bool slide_smooth(float &) const;

    bool slide_smooth(Attrib::TAttrib<float> &) const;

    bool Set_slide_smooth(const float &);

    // 0x8304A430
    const Sk8::PointNegGraphData4 &slide_speed_factor() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->slide_speed_factor;
    }

    bool slide_speed_factor(Sk8::PointNegGraphData4 &) const;

    bool slide_speed_factor(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_slide_speed_factor(const Sk8::PointNegGraphData4 &);

    // 0x8304A440
    const float &slide_speed_threshold() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->slide_speed_threshold;
    }

    bool slide_speed_threshold(float &) const;

    bool slide_speed_threshold(Attrib::TAttrib<float> &) const;

    bool Set_slide_speed_threshold(const float &);

    // 0x8304C500
    const Sk8::PointNegGraphData8 &slide_speed_to_lean() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->slide_speed_to_lean;
    }

    bool slide_speed_to_lean(Sk8::PointNegGraphData8 &) const;

    bool slide_speed_to_lean(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_slide_speed_to_lean(const Sk8::PointNegGraphData8 &);

    // 0x8304B0B0
    const float &slide_turn_value() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->slide_turn_value;
    }

    bool slide_turn_value(float &) const;

    bool slide_turn_value(Attrib::TAttrib<float> &) const;

    bool Set_slide_turn_value(const float &);

    // 0x83022D68
    const float &spin_clamp_influence_delta() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->spin_clamp_influence_delta;
    }

    bool spin_clamp_influence_delta(float &) const;

    bool spin_clamp_influence_delta(Attrib::TAttrib<float> &) const;

    bool Set_spin_clamp_influence_delta(const float &);

    // 0x83022D78
    const float &spin_clamp_influence_deltadelta() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->spin_clamp_influence_deltadelta;
    }

    bool spin_clamp_influence_deltadelta(float &) const;

    bool spin_clamp_influence_deltadelta(Attrib::TAttrib<float> &) const;

    bool Set_spin_clamp_influence_deltadelta(const float &);

    // 0x83022D88
    const float &spin_influence_blendin() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->spin_influence_blendin;
    }

    bool spin_influence_blendin(float &) const;

    bool spin_influence_blendin(Attrib::TAttrib<float> &) const;

    bool Set_spin_influence_blendin(const float &);

    // 0x83022D98
    const float &spin_influence_blendout() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->spin_influence_blendout;
    }

    bool spin_influence_blendout(float &) const;

    bool spin_influence_blendout(Attrib::TAttrib<float> &) const;

    bool Set_spin_influence_blendout(const float &);

    // 0x83022DA8
    const Sk8::PointGraphData8 &spin_map() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->spin_map;
    }

    bool spin_map(Sk8::PointGraphData8 &) const;

    bool spin_map(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_spin_map(const Sk8::PointGraphData8 &);

    const Sk8::PointGraphData8 &takeoff_height_adjust() const;

    bool takeoff_height_adjust(Sk8::PointGraphData8 &) const;

    bool takeoff_height_adjust(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_takeoff_height_adjust(const Sk8::PointGraphData8 &);

    // 0x83042408
    const float &twist_max_delta() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->twist_max_delta;
    }

    bool twist_max_delta(float &) const;

    bool twist_max_delta(Attrib::TAttrib<float> &) const;

    bool Set_twist_max_delta(const float &);

    // 0x83042418
    const float &twist_max_delta_delta() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->twist_max_delta_delta;
    }

    bool twist_max_delta_delta(float &) const;

    bool twist_max_delta_delta(Attrib::TAttrib<float> &) const;

    bool Set_twist_max_delta_delta(const float &);

    // 0x83042428
    const float &twist_sensitivity() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->twist_sensitivity;
    }

    bool twist_sensitivity(float &) const;

    bool twist_sensitivity(Attrib::TAttrib<float> &) const;

    bool Set_twist_sensitivity(const float &);

    // 0x83042438
    const float &twist_smoothing() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->twist_smoothing;
    }

    bool twist_smoothing(float &) const;

    bool twist_smoothing(Attrib::TAttrib<float> &) const;

    bool Set_twist_smoothing(const float &);

    // 0x83038DA0
    const bool &use_gesture_speed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->use_gesture_speed;
    }

    bool use_gesture_speed(bool &) const;

    bool use_gesture_speed(Attrib::TAttrib<bool> &) const;

    bool Set_use_gesture_speed(const bool &);

    // 0x8304A450
    const float &well_into_slide_time() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->well_into_slide_time;
    }

    bool well_into_slide_time(float &) const;

    bool well_into_slide_time(Attrib::TAttrib<float> &) const;

    bool Set_well_into_slide_time(const float &);

private:
    static unsigned int GetLayoutSize();

    static const anim_motion &ConvertFromInstance(const Attrib::Instance &);

    static anim_motion &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_ANIM_MOTION_H
