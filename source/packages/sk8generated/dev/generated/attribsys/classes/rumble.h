// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::rumble: generated accessors for the "rumble" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_RUMBLE_H
#define GENERATED_ATTRIBSYS_CLASSES_RUMBLE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "sk8extern/input/rumbleinfo.h"
#include "state/statebehaviour.h"
#include "util/pointgraph.h"

namespace Attrib {
namespace Gen {

/// Controller rumble settings: one Sk8::Input::tRumbleInfo per event (the audio surface materials
/// and the other rumble events); held by Sk8::GlobalAttributeCollection (rumble_default), class key
/// built by the Sk8::Input::RumbleDataMapper constructor.
class rumble : private Attrib::Instance
{
    typedef Sk8::Input::tRumbleInfo TypeOf_audio_aggregate;
    typedef Sk8::Input::tRumbleInfo TypeOf_audio_dirt;
    typedef Sk8::Input::tRumbleInfo TypeOf_audio_drain;
    typedef Sk8::Input::tRumbleInfo TypeOf_audio_grass;
    typedef Sk8::Input::tRumbleInfo TypeOf_audio_grate;
    typedef Sk8::Input::tRumbleInfo TypeOf_audio_manhole;
    typedef Sk8::Input::tRumbleInfo TypeOf_audio_metal;
    typedef Sk8::Input::tRumbleInfo TypeOf_audio_plywood;
    typedef Sk8::Input::tRumbleInfo TypeOf_audio_roughasphalt;
    typedef Sk8::Input::tRumbleInfo TypeOf_audio_roughconcrete;
    typedef Sk8::Input::tRumbleInfo TypeOf_audio_smoothasphalt;
    typedef Sk8::Input::tRumbleInfo TypeOf_audio_smoothconcrete;
    typedef Sk8::Input::tRumbleInfo TypeOf_audio_woodramp;
    typedef float TypeOf_deck_decay;
    typedef Sk8::PointGraphData8 TypeOf_deck_high_freq;
    typedef Sk8::PointGraphData8 TypeOf_deck_low_freq;
    typedef float TypeOf_deck_max;
    typedef float TypeOf_deck_min;
    typedef Sk8::Input::tRumbleInfo TypeOf_default_rumble;
    typedef Sk8::Input::tRumbleInfo TypeOf_grind_braidedbnch;
    typedef Sk8::Input::tRumbleInfo TypeOf_grind_car;
    typedef Sk8::Input::tRumbleInfo TypeOf_grind_coping;
    typedef Sk8::Input::tRumbleInfo TypeOf_grind_perforatedbnch;
    typedef Sk8::Input::tRumbleInfo TypeOf_grind_plastic;
    typedef Sk8::Input::tRumbleInfo TypeOf_grind_rail1;
    typedef Sk8::Input::tRumbleInfo TypeOf_grind_rail2;
    typedef Sk8::Input::tRumbleInfo TypeOf_grind_rail3;
    typedef Sk8::Input::tRumbleInfo TypeOf_grind_rail4;
    typedef Sk8::Input::tRumbleInfo TypeOf_grind_rail5;
    typedef Sk8::Input::tRumbleInfo TypeOf_grind_roughconcrete;
    typedef Sk8::Input::tRumbleInfo TypeOf_grind_roughwood;
    typedef Sk8::Input::tRumbleInfo TypeOf_grind_smoothconcrete;
    typedef Sk8::Input::tRumbleInfo TypeOf_grind_smoothwood;
    typedef Sk8::Input::tRumbleInfo TypeOf_grind_untagged;
    typedef float TypeOf_landing_decay;
    typedef Sk8::PointGraphData8 TypeOf_landing_high_freq;
    typedef Sk8::PointGraphData8 TypeOf_landing_low_freq;
    typedef float TypeOf_landing_max;
    typedef float TypeOf_landing_min;
    typedef float TypeOf_max_speed;
    typedef float TypeOf_min_speed;
    typedef Sk8::Input::tRumbleInfo TypeOf_physics_donotalign;
    typedef Sk8::Input::tRumbleInfo TypeOf_physics_rough;
    typedef Sk8::Input::tRumbleInfo TypeOf_physics_slippery;
    typedef Sk8::Input::tRumbleInfo TypeOf_physics_slow;
    typedef Sk8::Input::tRumbleInfo TypeOf_physics_smooth;
    typedef Sk8::Input::tRumbleInfo TypeOf_physics_undefined;
    typedef Sk8::Input::tRumbleInfo TypeOf_physics_unrideable;
    typedef Sk8::Input::tRumbleInfo TypeOf_physics_veryslow;
    typedef float TypeOf_push_decay;
    typedef Sk8::PointGraphData8 TypeOf_push_high_freq;
    typedef Sk8::PointGraphData8 TypeOf_push_low_freq;
    typedef float TypeOf_push_max;
    typedef float TypeOf_push_min;
    typedef float TypeOf_skeleton_bump_scale;
    typedef float TypeOf_skeleton_decay;
    typedef Sk8::PointGraphData8 TypeOf_skeleton_high_freq;
    typedef Sk8::PointGraphData8 TypeOf_skeleton_low_freq;
    typedef float TypeOf_skeleton_max;
    typedef float TypeOf_skeleton_min;
    typedef float TypeOf_slide_decay;
    typedef Sk8::PointGraphData8 TypeOf_slide_high_freq;
    typedef Sk8::PointGraphData8 TypeOf_slide_low_freq;
    typedef float TypeOf_slide_max;
    typedef float TypeOf_slide_min;
    typedef Sk8::PointGraphData8 TypeOf_wobble_high_freq;
    typedef Sk8::PointGraphData8 TypeOf_wobble_low_freq;
    typedef float TypeOf_wobble_max;
    typedef float TypeOf_wobble_min;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        Sk8::PointGraphData8 slide_high_freq;
        Sk8::PointGraphData8 landing_high_freq;
        Sk8::PointGraphData8 slide_low_freq;
        Sk8::PointGraphData8 deck_low_freq;
        Sk8::PointGraphData8 landing_low_freq;
        Sk8::PointGraphData8 push_high_freq;
        Sk8::PointGraphData8 skeleton_low_freq;
        Sk8::PointGraphData8 push_low_freq;
        Sk8::PointGraphData8 wobble_low_freq;
        Sk8::PointGraphData8 wobble_high_freq;
        Sk8::PointGraphData8 skeleton_high_freq;
        Sk8::PointGraphData8 deck_high_freq;
        Sk8::Input::tRumbleInfo audio_smoothasphalt;
        Sk8::Input::tRumbleInfo audio_aggregate;
        Sk8::Input::tRumbleInfo audio_plywood;
        Sk8::Input::tRumbleInfo audio_grate;
        Sk8::Input::tRumbleInfo grind_roughconcrete;
        Sk8::Input::tRumbleInfo audio_smoothconcrete;
        Sk8::Input::tRumbleInfo audio_drain;
        Sk8::Input::tRumbleInfo grind_untagged;
        Sk8::Input::tRumbleInfo grind_smoothwood;
        Sk8::Input::tRumbleInfo physics_veryslow;
        Sk8::Input::tRumbleInfo physics_slow;
        Sk8::Input::tRumbleInfo grind_perforatedbnch;
        Sk8::Input::tRumbleInfo grind_rail2;
        Sk8::Input::tRumbleInfo grind_rail3;
        Sk8::Input::tRumbleInfo grind_rail1;
        Sk8::Input::tRumbleInfo grind_plastic;
        Sk8::Input::tRumbleInfo grind_rail4;
        Sk8::Input::tRumbleInfo grind_rail5;
        Sk8::Input::tRumbleInfo grind_smoothconcrete;
        Sk8::Input::tRumbleInfo grind_car;
        Sk8::Input::tRumbleInfo grind_coping;
        Sk8::Input::tRumbleInfo audio_grass;
        Sk8::Input::tRumbleInfo physics_undefined;
        Sk8::Input::tRumbleInfo audio_dirt;
        Sk8::Input::tRumbleInfo audio_metal;
        Sk8::Input::tRumbleInfo grind_roughwood;
        Sk8::Input::tRumbleInfo audio_roughasphalt;
        Sk8::Input::tRumbleInfo audio_woodramp;
        Sk8::Input::tRumbleInfo default_rumble;
        Sk8::Input::tRumbleInfo physics_rough;
        Sk8::Input::tRumbleInfo grind_braidedbnch;
        Sk8::Input::tRumbleInfo audio_manhole;
        Sk8::Input::tRumbleInfo physics_smooth;
        Sk8::Input::tRumbleInfo audio_roughconcrete;
        Sk8::Input::tRumbleInfo physics_donotalign;
        Sk8::Input::tRumbleInfo physics_unrideable;
        Sk8::Input::tRumbleInfo physics_slippery;
        float push_min;
        float wobble_min;
        float landing_min;
        float deck_max;
        float push_decay;
        float slide_min;
        float skeleton_bump_scale;
        float deck_decay;
        float max_speed;
        float slide_max;
        float landing_decay;
        float landing_max;
        float push_max;
        float min_speed;
        float slide_decay;
        float wobble_max;
        float deck_min;
        float skeleton_max;
        float skeleton_min;
        float skeleton_decay;

        _LayoutStruct();
    };

    // 0x82A3A908
    static unsigned __int64 ClassKey()
    {
        return 0xE34B3BACEEAF190Bull;
    }

    static void *operator new(unsigned int, void *);

    // 0x830AE2F0
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::rumble");
    }

    static void operator delete(void *, void *);

    // 0x830AE368
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::rumble");
    }

    // 0x830AE3E8
    rumble(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    rumble(const Attrib::RefSpec &, unsigned int);

    rumble(const Attrib::Instance &);

    // 0x82A3F820
    rumble(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    // 0x82A3A8F8
    ~rumble()
    {
    }

    unsigned __int64 GetClass() const;

    const Attrib::Instance &GetBase() const { return *this; }

    Attrib::Instance &GetBase() { return *this; }

    void Modify(unsigned __int64, unsigned int);

    unsigned __int64 GenerateUniqueKey(const char *) const;

    // 0x82A3F880
    void Change(unsigned __int64 collectionKey)
    {
        Attrib::Instance::Change(Attrib::FindCollection(ClassKey(), collectionKey));
    }

    void Change(const Attrib::RefSpec &);

    // 0x82A3A900
    void Change(const Attrib::Collection *collection)
    {
        Attrib::Instance::Change(collection);
    }

    void ChangeWithDefault(unsigned __int64);

    void ChangeWithDefault(const Attrib::RefSpec &);

    const rumble &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const rumble &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const rumble &) const;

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

    // 0x82A3F8E0
    const Sk8::Input::tRumbleInfo &audio_aggregate() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->audio_aggregate;
    }

    bool audio_aggregate(Sk8::Input::tRumbleInfo &) const;

    bool audio_aggregate(Attrib::TAttrib<Sk8::Input::tRumbleInfo> &) const;

    bool Set_audio_aggregate(const Sk8::Input::tRumbleInfo &);

    // 0x82A3F8F0
    const Sk8::Input::tRumbleInfo &audio_dirt() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->audio_dirt;
    }

    bool audio_dirt(Sk8::Input::tRumbleInfo &) const;

    bool audio_dirt(Attrib::TAttrib<Sk8::Input::tRumbleInfo> &) const;

    bool Set_audio_dirt(const Sk8::Input::tRumbleInfo &);

    // 0x82A3F900
    const Sk8::Input::tRumbleInfo &audio_drain() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->audio_drain;
    }

    bool audio_drain(Sk8::Input::tRumbleInfo &) const;

    bool audio_drain(Attrib::TAttrib<Sk8::Input::tRumbleInfo> &) const;

    bool Set_audio_drain(const Sk8::Input::tRumbleInfo &);

    // 0x82A3F910
    const Sk8::Input::tRumbleInfo &audio_grass() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->audio_grass;
    }

    bool audio_grass(Sk8::Input::tRumbleInfo &) const;

    bool audio_grass(Attrib::TAttrib<Sk8::Input::tRumbleInfo> &) const;

    bool Set_audio_grass(const Sk8::Input::tRumbleInfo &);

    // 0x82A3F920
    const Sk8::Input::tRumbleInfo &audio_grate() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->audio_grate;
    }

    bool audio_grate(Sk8::Input::tRumbleInfo &) const;

    bool audio_grate(Attrib::TAttrib<Sk8::Input::tRumbleInfo> &) const;

    bool Set_audio_grate(const Sk8::Input::tRumbleInfo &);

    // 0x82A3F930
    const Sk8::Input::tRumbleInfo &audio_manhole() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->audio_manhole;
    }

    bool audio_manhole(Sk8::Input::tRumbleInfo &) const;

    bool audio_manhole(Attrib::TAttrib<Sk8::Input::tRumbleInfo> &) const;

    bool Set_audio_manhole(const Sk8::Input::tRumbleInfo &);

    // 0x82A3F940
    const Sk8::Input::tRumbleInfo &audio_metal() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->audio_metal;
    }

    bool audio_metal(Sk8::Input::tRumbleInfo &) const;

    bool audio_metal(Attrib::TAttrib<Sk8::Input::tRumbleInfo> &) const;

    bool Set_audio_metal(const Sk8::Input::tRumbleInfo &);

    // 0x82A3F950
    const Sk8::Input::tRumbleInfo &audio_plywood() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->audio_plywood;
    }

    bool audio_plywood(Sk8::Input::tRumbleInfo &) const;

    bool audio_plywood(Attrib::TAttrib<Sk8::Input::tRumbleInfo> &) const;

    bool Set_audio_plywood(const Sk8::Input::tRumbleInfo &);

    // 0x82A3F960
    const Sk8::Input::tRumbleInfo &audio_roughasphalt() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->audio_roughasphalt;
    }

    bool audio_roughasphalt(Sk8::Input::tRumbleInfo &) const;

    bool audio_roughasphalt(Attrib::TAttrib<Sk8::Input::tRumbleInfo> &) const;

    bool Set_audio_roughasphalt(const Sk8::Input::tRumbleInfo &);

    // 0x82A3F970
    const Sk8::Input::tRumbleInfo &audio_roughconcrete() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->audio_roughconcrete;
    }

    bool audio_roughconcrete(Sk8::Input::tRumbleInfo &) const;

    bool audio_roughconcrete(Attrib::TAttrib<Sk8::Input::tRumbleInfo> &) const;

    bool Set_audio_roughconcrete(const Sk8::Input::tRumbleInfo &);

    // 0x82A3F980
    const Sk8::Input::tRumbleInfo &audio_smoothasphalt() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->audio_smoothasphalt;
    }

    bool audio_smoothasphalt(Sk8::Input::tRumbleInfo &) const;

    bool audio_smoothasphalt(Attrib::TAttrib<Sk8::Input::tRumbleInfo> &) const;

    bool Set_audio_smoothasphalt(const Sk8::Input::tRumbleInfo &);

    // 0x82A3F990
    const Sk8::Input::tRumbleInfo &audio_smoothconcrete() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->audio_smoothconcrete;
    }

    bool audio_smoothconcrete(Sk8::Input::tRumbleInfo &) const;

    bool audio_smoothconcrete(Attrib::TAttrib<Sk8::Input::tRumbleInfo> &) const;

    bool Set_audio_smoothconcrete(const Sk8::Input::tRumbleInfo &);

    // 0x82A3F9A0
    const Sk8::Input::tRumbleInfo &audio_woodramp() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->audio_woodramp;
    }

    bool audio_woodramp(Sk8::Input::tRumbleInfo &) const;

    bool audio_woodramp(Attrib::TAttrib<Sk8::Input::tRumbleInfo> &) const;

    bool Set_audio_woodramp(const Sk8::Input::tRumbleInfo &);

    // 0x82A3F9B0
    const float &deck_decay() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->deck_decay;
    }

    bool deck_decay(float &) const;

    bool deck_decay(Attrib::TAttrib<float> &) const;

    bool Set_deck_decay(const float &);

    // 0x82A3F9C0
    const Sk8::PointGraphData8 &deck_high_freq() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->deck_high_freq;
    }

    bool deck_high_freq(Sk8::PointGraphData8 &) const;

    bool deck_high_freq(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_deck_high_freq(const Sk8::PointGraphData8 &);

    // 0x82A3F9D0
    const Sk8::PointGraphData8 &deck_low_freq() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->deck_low_freq;
    }

    bool deck_low_freq(Sk8::PointGraphData8 &) const;

    bool deck_low_freq(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_deck_low_freq(const Sk8::PointGraphData8 &);

    // 0x82A3F9E0
    const float &deck_max() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->deck_max;
    }

    bool deck_max(float &) const;

    bool deck_max(Attrib::TAttrib<float> &) const;

    bool Set_deck_max(const float &);

    // 0x82A3F9F0
    const float &deck_min() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->deck_min;
    }

    bool deck_min(float &) const;

    bool deck_min(Attrib::TAttrib<float> &) const;

    bool Set_deck_min(const float &);

    const Sk8::Input::tRumbleInfo &default_rumble() const;

    bool default_rumble(Sk8::Input::tRumbleInfo &) const;

    bool default_rumble(Attrib::TAttrib<Sk8::Input::tRumbleInfo> &) const;

    bool Set_default_rumble(const Sk8::Input::tRumbleInfo &);

    // 0x82A3FA00
    const Sk8::Input::tRumbleInfo &grind_braidedbnch() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->grind_braidedbnch;
    }

    bool grind_braidedbnch(Sk8::Input::tRumbleInfo &) const;

    bool grind_braidedbnch(Attrib::TAttrib<Sk8::Input::tRumbleInfo> &) const;

    bool Set_grind_braidedbnch(const Sk8::Input::tRumbleInfo &);

    // 0x82A3FA10
    const Sk8::Input::tRumbleInfo &grind_car() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->grind_car;
    }

    bool grind_car(Sk8::Input::tRumbleInfo &) const;

    bool grind_car(Attrib::TAttrib<Sk8::Input::tRumbleInfo> &) const;

    bool Set_grind_car(const Sk8::Input::tRumbleInfo &);

    // 0x82A3FA20
    const Sk8::Input::tRumbleInfo &grind_coping() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->grind_coping;
    }

    bool grind_coping(Sk8::Input::tRumbleInfo &) const;

    bool grind_coping(Attrib::TAttrib<Sk8::Input::tRumbleInfo> &) const;

    bool Set_grind_coping(const Sk8::Input::tRumbleInfo &);

    // 0x82A3FA30
    const Sk8::Input::tRumbleInfo &grind_perforatedbnch() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->grind_perforatedbnch;
    }

    bool grind_perforatedbnch(Sk8::Input::tRumbleInfo &) const;

    bool grind_perforatedbnch(Attrib::TAttrib<Sk8::Input::tRumbleInfo> &) const;

    bool Set_grind_perforatedbnch(const Sk8::Input::tRumbleInfo &);

    // 0x82A3FA40
    const Sk8::Input::tRumbleInfo &grind_plastic() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->grind_plastic;
    }

    bool grind_plastic(Sk8::Input::tRumbleInfo &) const;

    bool grind_plastic(Attrib::TAttrib<Sk8::Input::tRumbleInfo> &) const;

    bool Set_grind_plastic(const Sk8::Input::tRumbleInfo &);

    // 0x82A3FA50
    const Sk8::Input::tRumbleInfo &grind_rail1() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->grind_rail1;
    }

    bool grind_rail1(Sk8::Input::tRumbleInfo &) const;

    bool grind_rail1(Attrib::TAttrib<Sk8::Input::tRumbleInfo> &) const;

    bool Set_grind_rail1(const Sk8::Input::tRumbleInfo &);

    // 0x82A3FA60
    const Sk8::Input::tRumbleInfo &grind_rail2() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->grind_rail2;
    }

    bool grind_rail2(Sk8::Input::tRumbleInfo &) const;

    bool grind_rail2(Attrib::TAttrib<Sk8::Input::tRumbleInfo> &) const;

    bool Set_grind_rail2(const Sk8::Input::tRumbleInfo &);

    // 0x82A3FA70
    const Sk8::Input::tRumbleInfo &grind_rail3() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->grind_rail3;
    }

    bool grind_rail3(Sk8::Input::tRumbleInfo &) const;

    bool grind_rail3(Attrib::TAttrib<Sk8::Input::tRumbleInfo> &) const;

    bool Set_grind_rail3(const Sk8::Input::tRumbleInfo &);

    // 0x82A3FA80
    const Sk8::Input::tRumbleInfo &grind_rail4() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->grind_rail4;
    }

    bool grind_rail4(Sk8::Input::tRumbleInfo &) const;

    bool grind_rail4(Attrib::TAttrib<Sk8::Input::tRumbleInfo> &) const;

    bool Set_grind_rail4(const Sk8::Input::tRumbleInfo &);

    // 0x82A3FA90
    const Sk8::Input::tRumbleInfo &grind_rail5() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->grind_rail5;
    }

    bool grind_rail5(Sk8::Input::tRumbleInfo &) const;

    bool grind_rail5(Attrib::TAttrib<Sk8::Input::tRumbleInfo> &) const;

    bool Set_grind_rail5(const Sk8::Input::tRumbleInfo &);

    // 0x82A3FAA0
    const Sk8::Input::tRumbleInfo &grind_roughconcrete() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->grind_roughconcrete;
    }

    bool grind_roughconcrete(Sk8::Input::tRumbleInfo &) const;

    bool grind_roughconcrete(Attrib::TAttrib<Sk8::Input::tRumbleInfo> &) const;

    bool Set_grind_roughconcrete(const Sk8::Input::tRumbleInfo &);

    // 0x82A3FAB0
    const Sk8::Input::tRumbleInfo &grind_roughwood() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->grind_roughwood;
    }

    bool grind_roughwood(Sk8::Input::tRumbleInfo &) const;

    bool grind_roughwood(Attrib::TAttrib<Sk8::Input::tRumbleInfo> &) const;

    bool Set_grind_roughwood(const Sk8::Input::tRumbleInfo &);

    // 0x82A3FAC0
    const Sk8::Input::tRumbleInfo &grind_smoothconcrete() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->grind_smoothconcrete;
    }

    bool grind_smoothconcrete(Sk8::Input::tRumbleInfo &) const;

    bool grind_smoothconcrete(Attrib::TAttrib<Sk8::Input::tRumbleInfo> &) const;

    bool Set_grind_smoothconcrete(const Sk8::Input::tRumbleInfo &);

    // 0x82A3FAD0
    const Sk8::Input::tRumbleInfo &grind_smoothwood() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->grind_smoothwood;
    }

    bool grind_smoothwood(Sk8::Input::tRumbleInfo &) const;

    bool grind_smoothwood(Attrib::TAttrib<Sk8::Input::tRumbleInfo> &) const;

    bool Set_grind_smoothwood(const Sk8::Input::tRumbleInfo &);

    // 0x82A3FAE0
    const Sk8::Input::tRumbleInfo &grind_untagged() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->grind_untagged;
    }

    bool grind_untagged(Sk8::Input::tRumbleInfo &) const;

    bool grind_untagged(Attrib::TAttrib<Sk8::Input::tRumbleInfo> &) const;

    bool Set_grind_untagged(const Sk8::Input::tRumbleInfo &);

    // 0x82A3FAF0
    const float &landing_decay() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->landing_decay;
    }

    bool landing_decay(float &) const;

    bool landing_decay(Attrib::TAttrib<float> &) const;

    bool Set_landing_decay(const float &);

    // 0x82A3FB00
    const Sk8::PointGraphData8 &landing_high_freq() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->landing_high_freq;
    }

    bool landing_high_freq(Sk8::PointGraphData8 &) const;

    bool landing_high_freq(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_landing_high_freq(const Sk8::PointGraphData8 &);

    // 0x82A3FB10
    const Sk8::PointGraphData8 &landing_low_freq() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->landing_low_freq;
    }

    bool landing_low_freq(Sk8::PointGraphData8 &) const;

    bool landing_low_freq(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_landing_low_freq(const Sk8::PointGraphData8 &);

    // 0x82A3FB20
    const float &landing_max() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->landing_max;
    }

    bool landing_max(float &) const;

    bool landing_max(Attrib::TAttrib<float> &) const;

    bool Set_landing_max(const float &);

    // 0x82A3FB30
    const float &landing_min() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->landing_min;
    }

    bool landing_min(float &) const;

    bool landing_min(Attrib::TAttrib<float> &) const;

    bool Set_landing_min(const float &);

    // 0x82A3FB40
    const float &max_speed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->max_speed;
    }

    bool max_speed(float &) const;

    bool max_speed(Attrib::TAttrib<float> &) const;

    bool Set_max_speed(const float &);

    // 0x82A3FB50
    const float &min_speed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->min_speed;
    }

    bool min_speed(float &) const;

    bool min_speed(Attrib::TAttrib<float> &) const;

    bool Set_min_speed(const float &);

    // 0x82A3FB60
    const Sk8::Input::tRumbleInfo &physics_donotalign() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->physics_donotalign;
    }

    bool physics_donotalign(Sk8::Input::tRumbleInfo &) const;

    bool physics_donotalign(Attrib::TAttrib<Sk8::Input::tRumbleInfo> &) const;

    bool Set_physics_donotalign(const Sk8::Input::tRumbleInfo &);

    // 0x82A3FB70
    const Sk8::Input::tRumbleInfo &physics_rough() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->physics_rough;
    }

    bool physics_rough(Sk8::Input::tRumbleInfo &) const;

    bool physics_rough(Attrib::TAttrib<Sk8::Input::tRumbleInfo> &) const;

    bool Set_physics_rough(const Sk8::Input::tRumbleInfo &);

    // 0x82A3FB80
    const Sk8::Input::tRumbleInfo &physics_slippery() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->physics_slippery;
    }

    bool physics_slippery(Sk8::Input::tRumbleInfo &) const;

    bool physics_slippery(Attrib::TAttrib<Sk8::Input::tRumbleInfo> &) const;

    bool Set_physics_slippery(const Sk8::Input::tRumbleInfo &);

    // 0x82A3FB90
    const Sk8::Input::tRumbleInfo &physics_slow() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->physics_slow;
    }

    bool physics_slow(Sk8::Input::tRumbleInfo &) const;

    bool physics_slow(Attrib::TAttrib<Sk8::Input::tRumbleInfo> &) const;

    bool Set_physics_slow(const Sk8::Input::tRumbleInfo &);

    // 0x82A3FBA0
    const Sk8::Input::tRumbleInfo &physics_smooth() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->physics_smooth;
    }

    bool physics_smooth(Sk8::Input::tRumbleInfo &) const;

    bool physics_smooth(Attrib::TAttrib<Sk8::Input::tRumbleInfo> &) const;

    bool Set_physics_smooth(const Sk8::Input::tRumbleInfo &);

    // 0x82A3FBB0
    const Sk8::Input::tRumbleInfo &physics_undefined() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->physics_undefined;
    }

    bool physics_undefined(Sk8::Input::tRumbleInfo &) const;

    bool physics_undefined(Attrib::TAttrib<Sk8::Input::tRumbleInfo> &) const;

    bool Set_physics_undefined(const Sk8::Input::tRumbleInfo &);

    // 0x82A3FBC0
    const Sk8::Input::tRumbleInfo &physics_unrideable() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->physics_unrideable;
    }

    bool physics_unrideable(Sk8::Input::tRumbleInfo &) const;

    bool physics_unrideable(Attrib::TAttrib<Sk8::Input::tRumbleInfo> &) const;

    bool Set_physics_unrideable(const Sk8::Input::tRumbleInfo &);

    // 0x82A3FBD0
    const Sk8::Input::tRumbleInfo &physics_veryslow() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->physics_veryslow;
    }

    bool physics_veryslow(Sk8::Input::tRumbleInfo &) const;

    bool physics_veryslow(Attrib::TAttrib<Sk8::Input::tRumbleInfo> &) const;

    bool Set_physics_veryslow(const Sk8::Input::tRumbleInfo &);

    // 0x82A3FBE0
    const float &push_decay() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->push_decay;
    }

    bool push_decay(float &) const;

    bool push_decay(Attrib::TAttrib<float> &) const;

    bool Set_push_decay(const float &);

    // 0x82A3FBF0
    const Sk8::PointGraphData8 &push_high_freq() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->push_high_freq;
    }

    bool push_high_freq(Sk8::PointGraphData8 &) const;

    bool push_high_freq(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_push_high_freq(const Sk8::PointGraphData8 &);

    // 0x82A3FC00
    const Sk8::PointGraphData8 &push_low_freq() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->push_low_freq;
    }

    bool push_low_freq(Sk8::PointGraphData8 &) const;

    bool push_low_freq(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_push_low_freq(const Sk8::PointGraphData8 &);

    // 0x82A3FC10
    const float &push_max() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->push_max;
    }

    bool push_max(float &) const;

    bool push_max(Attrib::TAttrib<float> &) const;

    bool Set_push_max(const float &);

    // 0x82A3FC20
    const float &push_min() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->push_min;
    }

    bool push_min(float &) const;

    bool push_min(Attrib::TAttrib<float> &) const;

    bool Set_push_min(const float &);

    // 0x82A3FC30
    const float &skeleton_bump_scale() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->skeleton_bump_scale;
    }

    bool skeleton_bump_scale(float &) const;

    bool skeleton_bump_scale(Attrib::TAttrib<float> &) const;

    bool Set_skeleton_bump_scale(const float &);

    // 0x82A3FC40
    const float &skeleton_decay() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->skeleton_decay;
    }

    bool skeleton_decay(float &) const;

    bool skeleton_decay(Attrib::TAttrib<float> &) const;

    bool Set_skeleton_decay(const float &);

    // 0x82A3FC50
    const Sk8::PointGraphData8 &skeleton_high_freq() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->skeleton_high_freq;
    }

    bool skeleton_high_freq(Sk8::PointGraphData8 &) const;

    bool skeleton_high_freq(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_skeleton_high_freq(const Sk8::PointGraphData8 &);

    // 0x82A3FC60
    const Sk8::PointGraphData8 &skeleton_low_freq() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->skeleton_low_freq;
    }

    bool skeleton_low_freq(Sk8::PointGraphData8 &) const;

    bool skeleton_low_freq(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_skeleton_low_freq(const Sk8::PointGraphData8 &);

    // 0x82A3FC70
    const float &skeleton_max() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->skeleton_max;
    }

    bool skeleton_max(float &) const;

    bool skeleton_max(Attrib::TAttrib<float> &) const;

    bool Set_skeleton_max(const float &);

    // 0x82A3FC80
    const float &skeleton_min() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->skeleton_min;
    }

    bool skeleton_min(float &) const;

    bool skeleton_min(Attrib::TAttrib<float> &) const;

    bool Set_skeleton_min(const float &);

    // 0x82A3FC90
    const float &slide_decay() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->slide_decay;
    }

    bool slide_decay(float &) const;

    bool slide_decay(Attrib::TAttrib<float> &) const;

    bool Set_slide_decay(const float &);

    // 0x82A3FCA0
    const Sk8::PointGraphData8 &slide_high_freq() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->slide_high_freq;
    }

    bool slide_high_freq(Sk8::PointGraphData8 &) const;

    bool slide_high_freq(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_slide_high_freq(const Sk8::PointGraphData8 &);

    // 0x82A3FCB0
    const Sk8::PointGraphData8 &slide_low_freq() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->slide_low_freq;
    }

    bool slide_low_freq(Sk8::PointGraphData8 &) const;

    bool slide_low_freq(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_slide_low_freq(const Sk8::PointGraphData8 &);

    // 0x82A3FCC0
    const float &slide_max() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->slide_max;
    }

    bool slide_max(float &) const;

    bool slide_max(Attrib::TAttrib<float> &) const;

    bool Set_slide_max(const float &);

    // 0x82A3FCD0
    const float &slide_min() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->slide_min;
    }

    bool slide_min(float &) const;

    bool slide_min(Attrib::TAttrib<float> &) const;

    bool Set_slide_min(const float &);

    // 0x82A3FCE0
    const Sk8::PointGraphData8 &wobble_high_freq() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->wobble_high_freq;
    }

    bool wobble_high_freq(Sk8::PointGraphData8 &) const;

    bool wobble_high_freq(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_wobble_high_freq(const Sk8::PointGraphData8 &);

    // 0x82A3FCF0
    const Sk8::PointGraphData8 &wobble_low_freq() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->wobble_low_freq;
    }

    bool wobble_low_freq(Sk8::PointGraphData8 &) const;

    bool wobble_low_freq(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_wobble_low_freq(const Sk8::PointGraphData8 &);

    // 0x82A3FD00
    const float &wobble_max() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->wobble_max;
    }

    bool wobble_max(float &) const;

    bool wobble_max(Attrib::TAttrib<float> &) const;

    bool Set_wobble_max(const float &);

    // 0x82A3FD10
    const float &wobble_min() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->wobble_min;
    }

    bool wobble_min(float &) const;

    bool wobble_min(Attrib::TAttrib<float> &) const;

    bool Set_wobble_min(const float &);

private:
    static unsigned int GetLayoutSize();

    static const rumble &ConvertFromInstance(const Attrib::Instance &);

    static rumble &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_RUMBLE_H
