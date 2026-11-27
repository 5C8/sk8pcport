// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::cac_morph: generated accessors for the "cac_morph" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_CAC_MORPH_H
#define GENERATED_ATTRIBSYS_CLASSES_CAC_MORPH_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "be/be_online.h"
#include "fe/fe_thumbnail.h"

namespace Attrib {
namespace Gen {

/// One morph control of the character creation (CAC) screens: the screen (cac_screen), and for each
/// axis its morph zone, labels, range, step and default value; read by
/// Sk8::BE::CACMorphParams::Init.
class cac_morph : private Attrib::Instance
{
    typedef Sk8::FE::eCaCState TypeOf_cac_screen;
    typedef const char *TypeOf_label_x_axis_negative;
    typedef const char *TypeOf_label_x_axis_positive;
    typedef const char *TypeOf_label_y_axis_negative;
    typedef const char *TypeOf_label_y_axis_positive;
    typedef float TypeOf_x_axis_default;
    typedef float TypeOf_x_axis_max;
    typedef float TypeOf_x_axis_min;
    typedef float TypeOf_x_axis_step;
    typedef Sk8::BE::MORPH_ZONES TypeOf_x_axis_zone;
    typedef float TypeOf_y_axis_default;
    typedef float TypeOf_y_axis_max;
    typedef float TypeOf_y_axis_min;
    typedef float TypeOf_y_axis_step;
    typedef Sk8::BE::MORPH_ZONES TypeOf_y_axis_zone;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        const char *label_x_axis_negative;
        const char *label_x_axis_positive;
        const char *label_y_axis_positive;
        const char *label_y_axis_negative;
        float y_axis_step;
        Sk8::FE::eCaCState cac_screen;
        Sk8::BE::MORPH_ZONES y_axis_zone;
        float x_axis_min;
        float y_axis_min;
        Sk8::BE::MORPH_ZONES x_axis_zone;
        float x_axis_max;
        float y_axis_max;
        float x_axis_step;
    };

    // 0x838E8DE8
    static unsigned __int64 ClassKey()
    {
        return 0x7EE2A01BA401A6C1ull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x838E8D50
    cac_morph(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    cac_morph(const Attrib::RefSpec &, unsigned int);

    cac_morph(const Attrib::Instance &);

    cac_morph(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x838E8DC0
    ~cac_morph()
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

    const cac_morph &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const cac_morph &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const cac_morph &) const;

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

    // 0x838E8E00
    const Sk8::FE::eCaCState &cac_screen() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->cac_screen;
    }

    bool cac_screen(Sk8::FE::eCaCState &) const;

    bool cac_screen(Attrib::TAttrib<enum Sk8::FE::eCaCState> &) const;

    bool Set_cac_screen(const Sk8::FE::eCaCState &);

    // 0x838E8E30
    const char *const &label_x_axis_negative() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->label_x_axis_negative;
    }

    bool label_x_axis_negative(const char *&) const;

    bool label_x_axis_negative(Attrib::TAttrib<char const *> &) const;

    bool Set_label_x_axis_negative(const char *const &);

    // 0x838E8E58
    const char *const &label_x_axis_positive() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->label_x_axis_positive;
    }

    bool label_x_axis_positive(const char *&) const;

    bool label_x_axis_positive(Attrib::TAttrib<char const *> &) const;

    bool Set_label_x_axis_positive(const char *const &);

    // 0x838E8E88
    const char *const &label_y_axis_negative() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->label_y_axis_negative;
    }

    bool label_y_axis_negative(const char *&) const;

    bool label_y_axis_negative(Attrib::TAttrib<char const *> &) const;

    bool Set_label_y_axis_negative(const char *const &);

    // 0x838E8EB8
    const char *const &label_y_axis_positive() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->label_y_axis_positive;
    }

    bool label_y_axis_positive(const char *&) const;

    bool label_y_axis_positive(Attrib::TAttrib<char const *> &) const;

    bool Set_label_y_axis_positive(const char *const &);

    // 0x838E8EE8
    const float &x_axis_default() const
    {
        const TypeOf_x_axis_default *value = static_cast<const TypeOf_x_axis_default *>(GetAttributePointer(0xCBD2F57ED8FBC018ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_x_axis_default *>(Attrib::DefaultDataArea(sizeof(TypeOf_x_axis_default)));
    }

    bool x_axis_default(float &) const;

    bool x_axis_default(Attrib::TAttrib<float> &) const;

    bool Set_x_axis_default(const float &);

    // 0x838E8F60
    const float &x_axis_max() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->x_axis_max;
    }

    bool x_axis_max(float &) const;

    bool x_axis_max(Attrib::TAttrib<float> &) const;

    bool Set_x_axis_max(const float &);

    // 0x838E8F90
    const float &x_axis_min() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->x_axis_min;
    }

    bool x_axis_min(float &) const;

    bool x_axis_min(Attrib::TAttrib<float> &) const;

    bool Set_x_axis_min(const float &);

    // 0x838E8FC0
    const float &x_axis_step() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->x_axis_step;
    }

    bool x_axis_step(float &) const;

    bool x_axis_step(Attrib::TAttrib<float> &) const;

    bool Set_x_axis_step(const float &);

    // 0x838E8FF0
    const Sk8::BE::MORPH_ZONES &x_axis_zone() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->x_axis_zone;
    }

    bool x_axis_zone(Sk8::BE::MORPH_ZONES &) const;

    bool x_axis_zone(Attrib::TAttrib<enum Sk8::BE::MORPH_ZONES> &) const;

    bool Set_x_axis_zone(const Sk8::BE::MORPH_ZONES &);

    // 0x838E9020
    const float &y_axis_default() const
    {
        const TypeOf_y_axis_default *value = static_cast<const TypeOf_y_axis_default *>(GetAttributePointer(0xF0A9940D138B6334ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_y_axis_default *>(Attrib::DefaultDataArea(sizeof(TypeOf_y_axis_default)));
    }

    bool y_axis_default(float &) const;

    bool y_axis_default(Attrib::TAttrib<float> &) const;

    bool Set_y_axis_default(const float &);

    // 0x838E9098
    const float &y_axis_max() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->y_axis_max;
    }

    bool y_axis_max(float &) const;

    bool y_axis_max(Attrib::TAttrib<float> &) const;

    bool Set_y_axis_max(const float &);

    // 0x838E90C8
    const float &y_axis_min() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->y_axis_min;
    }

    bool y_axis_min(float &) const;

    bool y_axis_min(Attrib::TAttrib<float> &) const;

    bool Set_y_axis_min(const float &);

    // 0x838E90F8
    const float &y_axis_step() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->y_axis_step;
    }

    bool y_axis_step(float &) const;

    bool y_axis_step(Attrib::TAttrib<float> &) const;

    bool Set_y_axis_step(const float &);

    // 0x838E9128
    const Sk8::BE::MORPH_ZONES &y_axis_zone() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->y_axis_zone;
    }

    bool y_axis_zone(Sk8::BE::MORPH_ZONES &) const;

    bool y_axis_zone(Attrib::TAttrib<enum Sk8::BE::MORPH_ZONES> &) const;

    bool Set_y_axis_zone(const Sk8::BE::MORPH_ZONES &);

private:
    static unsigned int GetLayoutSize();

    static const cac_morph &ConvertFromInstance(const Attrib::Instance &);

    static cac_morph &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_CAC_MORPH_H
