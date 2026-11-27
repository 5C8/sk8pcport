// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::recognizer: generated accessors for the "recognizer" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_RECOGNIZER_H
#define GENERATED_ATTRIBSYS_CLASSES_RECOGNIZER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "ext-include/maths/matrix.h"
#include "rw/math/vpu/vector2.h"

namespace Attrib {
namespace Gen {

/// Settings of the input pattern recognizer (Recognizer::Matcher, Recognizer::KnownPatterns):
/// lifetime, pattern culling and the debug drawing of the user input and the matched pattern.
class recognizer : private Attrib::Instance
{
    typedef Attrib::Types::FloatColour TypeOf_background_colour;
    typedef rw::math::vpu::Vector2 TypeOf_debug_draw_centre;
    typedef bool TypeOf_do_debug_draw;
    typedef bool TypeOf_do_draw_matched_pattern;
    typedef bool TypeOf_do_draw_user_input;
    typedef Attrib::Types::FloatColour TypeOf_grid_colour;
    typedef float TypeOf_grid_pixel_scale;
    typedef float TypeOf_input_point_scale;
    typedef Attrib::Types::FloatColour TypeOf_last_userinput_colour;
    typedef unsigned int TypeOf_lifetime;
    typedef Attrib::Types::FloatColour TypeOf_matched_pattern_colour;
    typedef int TypeOf_num_inputs_to_draw;
    typedef unsigned char TypeOf_NumTicksPatternNotInRangeBeforeCulling;
    typedef float TypeOf_pixels_in_scale;
    typedef Attrib::Types::FloatColour TypeOf_user_input_colour;
    typedef Attrib::Types::FloatColour TypeOf_user_input_point_colour;
    typedef Attrib::Types::FloatColour TypeOf_user_input_used_for_pattern_colour;
    typedef rw::math::vpu::Vector2 TypeOf_userinput_draw_centre;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        unsigned char NumTicksPatternNotInRangeBeforeCulling;
    };

    // 0x82A7B6C0
    static unsigned __int64 ClassKey()
    {
        return 0x7F086875D621C88Cull;
    }

    static void *operator new(unsigned int, void *);

    // 0x830AE088
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::recognizer");
    }

    static void operator delete(void *, void *);

    // 0x830AE100
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::recognizer");
    }

    // 0x82A7F2F8
    recognizer(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    recognizer(const Attrib::RefSpec &, unsigned int);

    recognizer(const Attrib::Instance &);

    recognizer(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x82A7B6B8
    ~recognizer()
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

    const recognizer &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const recognizer &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const recognizer &) const;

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

    // 0x82A7B6E0
    const Attrib::Types::FloatColour &background_colour() const
    {
        const TypeOf_background_colour *value = static_cast<const TypeOf_background_colour *>(GetAttributePointer(0xA43AEFC4496BD18Aull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_background_colour *>(Attrib::DefaultDataArea(sizeof(TypeOf_background_colour)));
    }

    bool background_colour(Attrib::Types::FloatColour &) const;

    bool background_colour(Attrib::TAttrib<Attrib::Types::FloatColour> &) const;

    bool Set_background_colour(const Attrib::Types::FloatColour &);

    // 0x82A7B740
    const rw::math::vpu::Vector2 &debug_draw_centre() const
    {
        const TypeOf_debug_draw_centre *value = static_cast<const TypeOf_debug_draw_centre *>(GetAttributePointer(0x0386DA40DEC478DFull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_debug_draw_centre *>(Attrib::DefaultDataArea(sizeof(TypeOf_debug_draw_centre)));
    }

    bool debug_draw_centre(rw::math::vpu::Vector2 &) const;

    bool debug_draw_centre(Attrib::TAttrib<rw::math::vpu::Vector2> &) const;

    bool Set_debug_draw_centre(const rw::math::vpu::Vector2 &);

    const bool &do_debug_draw() const;

    bool do_debug_draw(bool &) const;

    bool do_debug_draw(Attrib::TAttrib<bool> &) const;

    bool Set_do_debug_draw(const bool &);

    const bool &do_draw_matched_pattern() const;

    bool do_draw_matched_pattern(bool &) const;

    bool do_draw_matched_pattern(Attrib::TAttrib<bool> &) const;

    bool Set_do_draw_matched_pattern(const bool &);

    // 0x82A7B7A0
    const bool &do_draw_user_input() const
    {
        const TypeOf_do_draw_user_input *value = static_cast<const TypeOf_do_draw_user_input *>(GetAttributePointer(0x0CDFB6FCE76D3C54ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_do_draw_user_input *>(Attrib::DefaultDataArea(sizeof(TypeOf_do_draw_user_input)));
    }

    bool do_draw_user_input(bool &) const;

    bool do_draw_user_input(Attrib::TAttrib<bool> &) const;

    bool Set_do_draw_user_input(const bool &);

    // 0x82A7B800
    const Attrib::Types::FloatColour &grid_colour() const
    {
        const TypeOf_grid_colour *value = static_cast<const TypeOf_grid_colour *>(GetAttributePointer(0x85A34D21C39D4A41ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_grid_colour *>(Attrib::DefaultDataArea(sizeof(TypeOf_grid_colour)));
    }

    bool grid_colour(Attrib::Types::FloatColour &) const;

    bool grid_colour(Attrib::TAttrib<Attrib::Types::FloatColour> &) const;

    bool Set_grid_colour(const Attrib::Types::FloatColour &);

    // 0x82A7B860
    const float &grid_pixel_scale() const
    {
        const TypeOf_grid_pixel_scale *value = static_cast<const TypeOf_grid_pixel_scale *>(GetAttributePointer(0x481C1693A081A6CDull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_grid_pixel_scale *>(Attrib::DefaultDataArea(sizeof(TypeOf_grid_pixel_scale)));
    }

    bool grid_pixel_scale(float &) const;

    bool grid_pixel_scale(Attrib::TAttrib<float> &) const;

    bool Set_grid_pixel_scale(const float &);

    const float &input_point_scale() const;

    bool input_point_scale(float &) const;

    bool input_point_scale(Attrib::TAttrib<float> &) const;

    bool Set_input_point_scale(const float &);

    // 0x82A7B8C0
    const Attrib::Types::FloatColour &last_userinput_colour() const
    {
        const TypeOf_last_userinput_colour *value = static_cast<const TypeOf_last_userinput_colour *>(GetAttributePointer(0xCAA6C03CC55C84A5ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_last_userinput_colour *>(Attrib::DefaultDataArea(sizeof(TypeOf_last_userinput_colour)));
    }

    bool last_userinput_colour(Attrib::Types::FloatColour &) const;

    bool last_userinput_colour(Attrib::TAttrib<Attrib::Types::FloatColour> &) const;

    bool Set_last_userinput_colour(const Attrib::Types::FloatColour &);

    // 0x82A7B920
    const unsigned int &lifetime() const
    {
        const TypeOf_lifetime *value = static_cast<const TypeOf_lifetime *>(GetAttributePointer(0xCAAFAF92D3893B92ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_lifetime *>(Attrib::DefaultDataArea(sizeof(TypeOf_lifetime)));
    }

    bool lifetime(unsigned int &) const;

    bool lifetime(Attrib::TAttrib<unsigned int> &) const;

    bool Set_lifetime(const unsigned int &);

    // 0x82A7B980
    const Attrib::Types::FloatColour &matched_pattern_colour() const
    {
        const TypeOf_matched_pattern_colour *value = static_cast<const TypeOf_matched_pattern_colour *>(GetAttributePointer(0x06EC96D7EE3F354Full, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_matched_pattern_colour *>(Attrib::DefaultDataArea(sizeof(TypeOf_matched_pattern_colour)));
    }

    bool matched_pattern_colour(Attrib::Types::FloatColour &) const;

    bool matched_pattern_colour(Attrib::TAttrib<Attrib::Types::FloatColour> &) const;

    bool Set_matched_pattern_colour(const Attrib::Types::FloatColour &);

    // 0x82A7B9E0
    const int &num_inputs_to_draw() const
    {
        const TypeOf_num_inputs_to_draw *value = static_cast<const TypeOf_num_inputs_to_draw *>(GetAttributePointer(0x3EFF60CB102FE2BCull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_num_inputs_to_draw *>(Attrib::DefaultDataArea(sizeof(TypeOf_num_inputs_to_draw)));
    }

    bool num_inputs_to_draw(int &) const;

    bool num_inputs_to_draw(Attrib::TAttrib<int> &) const;

    bool Set_num_inputs_to_draw(const int &);

    // 0x82A7F398
    const unsigned char &NumTicksPatternNotInRangeBeforeCulling() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->NumTicksPatternNotInRangeBeforeCulling;
    }

    bool NumTicksPatternNotInRangeBeforeCulling(unsigned char &) const;

    bool NumTicksPatternNotInRangeBeforeCulling(Attrib::TAttrib<unsigned char> &) const;

    bool Set_NumTicksPatternNotInRangeBeforeCulling(const unsigned char &);

    // 0x82A7BA40
    const float &pixels_in_scale() const
    {
        const TypeOf_pixels_in_scale *value = static_cast<const TypeOf_pixels_in_scale *>(GetAttributePointer(0x0FECB44C96791635ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_pixels_in_scale *>(Attrib::DefaultDataArea(sizeof(TypeOf_pixels_in_scale)));
    }

    bool pixels_in_scale(float &) const;

    bool pixels_in_scale(Attrib::TAttrib<float> &) const;

    bool Set_pixels_in_scale(const float &);

    // 0x82A7BAA0
    const Attrib::Types::FloatColour &user_input_colour() const
    {
        const TypeOf_user_input_colour *value = static_cast<const TypeOf_user_input_colour *>(GetAttributePointer(0x23FF57FDEDDC69ABull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_user_input_colour *>(Attrib::DefaultDataArea(sizeof(TypeOf_user_input_colour)));
    }

    bool user_input_colour(Attrib::Types::FloatColour &) const;

    bool user_input_colour(Attrib::TAttrib<Attrib::Types::FloatColour> &) const;

    bool Set_user_input_colour(const Attrib::Types::FloatColour &);

    const Attrib::Types::FloatColour &user_input_point_colour() const;

    bool user_input_point_colour(Attrib::Types::FloatColour &) const;

    bool user_input_point_colour(Attrib::TAttrib<Attrib::Types::FloatColour> &) const;

    bool Set_user_input_point_colour(const Attrib::Types::FloatColour &);

    const Attrib::Types::FloatColour &user_input_used_for_pattern_colour() const;

    bool user_input_used_for_pattern_colour(Attrib::Types::FloatColour &) const;

    bool user_input_used_for_pattern_colour(Attrib::TAttrib<Attrib::Types::FloatColour> &) const;

    bool Set_user_input_used_for_pattern_colour(const Attrib::Types::FloatColour &);

    // 0x82A7BB00
    const rw::math::vpu::Vector2 &userinput_draw_centre() const
    {
        const TypeOf_userinput_draw_centre *value = static_cast<const TypeOf_userinput_draw_centre *>(GetAttributePointer(0x8C0E38A149514F2Cull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_userinput_draw_centre *>(Attrib::DefaultDataArea(sizeof(TypeOf_userinput_draw_centre)));
    }

    bool userinput_draw_centre(rw::math::vpu::Vector2 &) const;

    bool userinput_draw_centre(Attrib::TAttrib<rw::math::vpu::Vector2> &) const;

    bool Set_userinput_draw_centre(const rw::math::vpu::Vector2 &);

private:
    static unsigned int GetLayoutSize();

    static const recognizer &ConvertFromInstance(const Attrib::Instance &);

    static recognizer &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_RECOGNIZER_H
