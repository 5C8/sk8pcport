// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::render_visualtreatments: generated accessors for the "render_visualtreatments" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_RENDER_VISUALTREATMENTS_H
#define GENERATED_ATTRIBSYS_CLASSES_RENDER_VISUALTREATMENTS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "render/RenderView.h"

namespace Attrib {
namespace Gen {

/// Look of the ribbon visual treatments (arrows, boxes, race and spot gates, sign-ups): the shader
/// data of each kind (regular, next gate, finish gate, skater mag, trasher), the animation
/// duration, fade-out distances, technique distance and view angle; class key built by
/// Sk8::RibbonPresentation (constructor, Init) and the Sk8::cRibbonArrow and Sk8::cRibbonBox
/// constructors, attributes read by the ribbons' SetRenderData and Update.
class render_visualtreatments : private Attrib::Instance
{
    typedef float TypeOf_anim_duration;
    typedef float TypeOf_fadeout_end;
    typedef float TypeOf_fadeout_start;
    typedef Sk8::Render::tVTShaderData TypeOf_finishgate_shader;
    typedef Sk8::Render::tVTShaderData TypeOf_nextgate_shader;
    typedef Sk8::Render::tVTShaderData TypeOf_regular_shader;
    typedef Sk8::Render::tVTShaderData TypeOf_skatermag_shader;
    typedef float TypeOf_technique_distance;
    typedef Sk8::Render::tVTShaderData TypeOf_trasher_shader;
    typedef float TypeOf_view_angle;

public:
    // 0x82DF1188
    static unsigned __int64 ClassKey()
    {
        return 0x43385E1A3585156Bull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x82DF7C48
    render_visualtreatments(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    render_visualtreatments(const Attrib::RefSpec &, unsigned int);

    render_visualtreatments(const Attrib::Instance &);

    render_visualtreatments(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x82DF1180
    ~render_visualtreatments()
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

    const render_visualtreatments &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const render_visualtreatments &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const render_visualtreatments &) const;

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

    // 0x82DF11A8
    const float &anim_duration() const
    {
        const TypeOf_anim_duration *value = static_cast<const TypeOf_anim_duration *>(GetAttributePointer(0x8BE3A053767D8144ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_anim_duration *>(Attrib::DefaultDataArea(sizeof(TypeOf_anim_duration)));
    }

    bool anim_duration(float &) const;

    bool anim_duration(Attrib::TAttrib<float> &) const;

    bool Set_anim_duration(const float &);

    // 0x82DF1208
    const float &fadeout_end() const
    {
        const TypeOf_fadeout_end *value = static_cast<const TypeOf_fadeout_end *>(GetAttributePointer(0x586C30F97128B79Full, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_fadeout_end *>(Attrib::DefaultDataArea(sizeof(TypeOf_fadeout_end)));
    }

    bool fadeout_end(float &) const;

    bool fadeout_end(Attrib::TAttrib<float> &) const;

    bool Set_fadeout_end(const float &);

    // 0x82DF1268
    const float &fadeout_start() const
    {
        const TypeOf_fadeout_start *value = static_cast<const TypeOf_fadeout_start *>(GetAttributePointer(0x82414189487AA20Full, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_fadeout_start *>(Attrib::DefaultDataArea(sizeof(TypeOf_fadeout_start)));
    }

    bool fadeout_start(float &) const;

    bool fadeout_start(Attrib::TAttrib<float> &) const;

    bool Set_fadeout_start(const float &);

    // 0x82DF12C8
    const Sk8::Render::tVTShaderData &finishgate_shader() const
    {
        const TypeOf_finishgate_shader *value = static_cast<const TypeOf_finishgate_shader *>(GetAttributePointer(0x971D35A542327466ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_finishgate_shader *>(Attrib::DefaultDataArea(sizeof(TypeOf_finishgate_shader)));
    }

    bool finishgate_shader(Sk8::Render::tVTShaderData &) const;

    bool finishgate_shader(Attrib::TAttrib<Sk8::Render::tVTShaderData> &) const;

    bool Set_finishgate_shader(const Sk8::Render::tVTShaderData &);

    // 0x82DF1328
    const Sk8::Render::tVTShaderData &nextgate_shader() const
    {
        const TypeOf_nextgate_shader *value = static_cast<const TypeOf_nextgate_shader *>(GetAttributePointer(0xEA172755AA2CBD43ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_nextgate_shader *>(Attrib::DefaultDataArea(sizeof(TypeOf_nextgate_shader)));
    }

    bool nextgate_shader(Sk8::Render::tVTShaderData &) const;

    bool nextgate_shader(Attrib::TAttrib<Sk8::Render::tVTShaderData> &) const;

    bool Set_nextgate_shader(const Sk8::Render::tVTShaderData &);

    // 0x82DF1388
    const Sk8::Render::tVTShaderData &regular_shader() const
    {
        const TypeOf_regular_shader *value = static_cast<const TypeOf_regular_shader *>(GetAttributePointer(0x51490AB3D6824B1Eull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_regular_shader *>(Attrib::DefaultDataArea(sizeof(TypeOf_regular_shader)));
    }

    bool regular_shader(Sk8::Render::tVTShaderData &) const;

    bool regular_shader(Attrib::TAttrib<Sk8::Render::tVTShaderData> &) const;

    bool Set_regular_shader(const Sk8::Render::tVTShaderData &);

    // 0x82DF13E8
    const Sk8::Render::tVTShaderData &skatermag_shader() const
    {
        const TypeOf_skatermag_shader *value = static_cast<const TypeOf_skatermag_shader *>(GetAttributePointer(0x0616D976F91A2353ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_skatermag_shader *>(Attrib::DefaultDataArea(sizeof(TypeOf_skatermag_shader)));
    }

    bool skatermag_shader(Sk8::Render::tVTShaderData &) const;

    bool skatermag_shader(Attrib::TAttrib<Sk8::Render::tVTShaderData> &) const;

    bool Set_skatermag_shader(const Sk8::Render::tVTShaderData &);

    // 0x82DF1448
    const float &technique_distance() const
    {
        const TypeOf_technique_distance *value = static_cast<const TypeOf_technique_distance *>(GetAttributePointer(0xFE7849D0E60D6D0Cull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_technique_distance *>(Attrib::DefaultDataArea(sizeof(TypeOf_technique_distance)));
    }

    bool technique_distance(float &) const;

    bool technique_distance(Attrib::TAttrib<float> &) const;

    bool Set_technique_distance(const float &);

    // 0x82DF14A8
    const Sk8::Render::tVTShaderData &trasher_shader() const
    {
        const TypeOf_trasher_shader *value = static_cast<const TypeOf_trasher_shader *>(GetAttributePointer(0x50376FD5CAF489D9ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_trasher_shader *>(Attrib::DefaultDataArea(sizeof(TypeOf_trasher_shader)));
    }

    bool trasher_shader(Sk8::Render::tVTShaderData &) const;

    bool trasher_shader(Attrib::TAttrib<Sk8::Render::tVTShaderData> &) const;

    bool Set_trasher_shader(const Sk8::Render::tVTShaderData &);

    const float &view_angle() const;

    bool view_angle(float &) const;

    bool view_angle(Attrib::TAttrib<float> &) const;

    bool Set_view_angle(const float &);

private:
    static unsigned int GetLayoutSize();

    static const render_visualtreatments &ConvertFromInstance(const Attrib::Instance &);

    static render_visualtreatments &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_RENDER_VISUALTREATMENTS_H
