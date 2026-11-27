// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::cac_position: generated accessors for the "cac_position" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_CAC_POSITION_H
#define GENERATED_ATTRIBSYS_CLASSES_CAC_POSITION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "fe/fe_thumbnail.h"
#include "rw/math/vpu/vector3.h"

namespace Attrib {
namespace Gen {

/// Create-a-character screen layout, one collection per screen (cac_screen): character and board
/// positions and rotations, camera position, rotation, pitch, field of view and near plane, the
/// selection ring's item count, spacing, rotation and scale, and the standard-definition offsets;
/// read by Sk8::CACPosition::Init, Sk8::FE::CACCamera and CaCSelectionRingManager.
class cac_position : private Attrib::Instance
{
    typedef float TypeOf_board_rot_x;
    typedef float TypeOf_board_rot_y;
    typedef float TypeOf_board_x;
    typedef float TypeOf_board_y;
    typedef float TypeOf_board_z;
    typedef Sk8::FE::eCaCState TypeOf_cac_screen;
    typedef float TypeOf_camera_field_of_view;
    typedef float TypeOf_camera_near_plane;
    typedef float TypeOf_camera_pitch;
    typedef rw::math::vpu::Vector3 TypeOf_camera_position;
    typedef float TypeOf_camera_rotation;
    typedef float TypeOf_character_rot_y;
    typedef float TypeOf_character_x;
    typedef float TypeOf_character_y;
    typedef float TypeOf_character_z;
    typedef float TypeOf_selring_item_rotation_x;
    typedef float TypeOf_selring_item_rotation_y;
    typedef float TypeOf_selring_item_scale_factor;
    typedef float TypeOf_selring_item_spacing;
    typedef unsigned int TypeOf_selring_num_items_loaded;
    typedef unsigned int TypeOf_selring_num_items_shown;
    typedef rw::math::vpu::Vector3 TypeOf_selring_selected_item_position;
    typedef rw::math::vpu::Vector3 TypeOf_standard_def_offset;
    typedef float TypeOf_standard_def_rotation_x;
    typedef float TypeOf_standard_def_rotation_y;
    typedef float TypeOf_standard_def_spacing;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        rw::math::vpu::Vector3 camera_position;
        rw::math::vpu::Vector3 standard_def_offset;
        rw::math::vpu::Vector3 selring_selected_item_position;
        float character_x;
        float board_rot_x;
        float board_rot_y;
        unsigned int selring_num_items_loaded;
        float selring_item_rotation_y;
        float board_x;
        unsigned int selring_num_items_shown;
        float camera_pitch;
        Sk8::FE::eCaCState cac_screen;
        float board_y;
        float board_z;
        float standard_def_spacing;
        float standard_def_rotation_y;
        float camera_rotation;
        float standard_def_rotation_x;
        float camera_field_of_view;
        float camera_near_plane;
        float selring_item_rotation_x;
        float selring_item_scale_factor;
        float character_z;
        float character_y;

        _LayoutStruct();
    };

    // 0x83838660
    static unsigned __int64 ClassKey()
    {
        return 0x368E3F0A1E6F265Eull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x838385C8
    cac_position(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    cac_position(const Attrib::RefSpec &, unsigned int);

    cac_position(const Attrib::Instance &);

    cac_position(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x83838638
    ~cac_position()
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

    const cac_position &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const cac_position &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const cac_position &) const;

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

    // 0x83839438
    const float &board_rot_x() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->board_rot_x;
    }

    bool board_rot_x(float &) const;

    bool board_rot_x(Attrib::TAttrib<float> &) const;

    bool Set_board_rot_x(const float &);

    // 0x83839468
    const float &board_rot_y() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->board_rot_y;
    }

    bool board_rot_y(float &) const;

    bool board_rot_y(Attrib::TAttrib<float> &) const;

    bool Set_board_rot_y(const float &);

    // 0x83839498
    const float &board_x() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->board_x;
    }

    bool board_x(float &) const;

    bool board_x(Attrib::TAttrib<float> &) const;

    bool Set_board_x(const float &);

    // 0x838394C8
    const float &board_y() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->board_y;
    }

    bool board_y(float &) const;

    bool board_y(Attrib::TAttrib<float> &) const;

    bool Set_board_y(const float &);

    // 0x838394F8
    const float &board_z() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->board_z;
    }

    bool board_z(float &) const;

    bool board_z(Attrib::TAttrib<float> &) const;

    bool Set_board_z(const float &);

    // 0x83838678
    const Sk8::FE::eCaCState &cac_screen() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->cac_screen;
    }

    bool cac_screen(Sk8::FE::eCaCState &) const;

    bool cac_screen(Attrib::TAttrib<enum Sk8::FE::eCaCState> &) const;

    bool Set_cac_screen(const Sk8::FE::eCaCState &);

    // 0x83838EA0
    const float &camera_field_of_view() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->camera_field_of_view;
    }

    bool camera_field_of_view(float &) const;

    bool camera_field_of_view(Attrib::TAttrib<float> &) const;

    bool Set_camera_field_of_view(const float &);

    // 0x83838ED0
    const float &camera_near_plane() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->camera_near_plane;
    }

    bool camera_near_plane(float &) const;

    bool camera_near_plane(Attrib::TAttrib<float> &) const;

    bool Set_camera_near_plane(const float &);

    // 0x83838F00
    const float &camera_pitch() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->camera_pitch;
    }

    bool camera_pitch(float &) const;

    bool camera_pitch(Attrib::TAttrib<float> &) const;

    bool Set_camera_pitch(const float &);

    // 0x83838F30
    const rw::math::vpu::Vector3 &camera_position() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->camera_position;
    }

    bool camera_position(rw::math::vpu::Vector3 &) const;

    bool camera_position(Attrib::TAttrib<rw::math::vpu::Vector3> &) const;

    bool Set_camera_position(const rw::math::vpu::Vector3 &);

    // 0x83838F58
    const float &camera_rotation() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->camera_rotation;
    }

    bool camera_rotation(float &) const;

    bool camera_rotation(Attrib::TAttrib<float> &) const;

    bool Set_camera_rotation(const float &);

    // 0x83839528
    const float &character_rot_y() const
    {
        const TypeOf_character_rot_y *value = static_cast<const TypeOf_character_rot_y *>(GetAttributePointer(0x905FC3166CBADB96ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_character_rot_y *>(Attrib::DefaultDataArea(sizeof(TypeOf_character_rot_y)));
    }

    bool character_rot_y(float &) const;

    bool character_rot_y(Attrib::TAttrib<float> &) const;

    bool Set_character_rot_y(const float &);

    // 0x838395A0
    const float &character_x() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->character_x;
    }

    bool character_x(float &) const;

    bool character_x(Attrib::TAttrib<float> &) const;

    bool Set_character_x(const float &);

    // 0x838395D0
    const float &character_y() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->character_y;
    }

    bool character_y(float &) const;

    bool character_y(Attrib::TAttrib<float> &) const;

    bool Set_character_y(const float &);

    // 0x83839600
    const float &character_z() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->character_z;
    }

    bool character_z(float &) const;

    bool character_z(Attrib::TAttrib<float> &) const;

    bool Set_character_z(const float &);

    // 0x838386A8
    const float &selring_item_rotation_x() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->selring_item_rotation_x;
    }

    bool selring_item_rotation_x(float &) const;

    bool selring_item_rotation_x(Attrib::TAttrib<float> &) const;

    bool Set_selring_item_rotation_x(const float &);

    // 0x838386D8
    const float &selring_item_rotation_y() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->selring_item_rotation_y;
    }

    bool selring_item_rotation_y(float &) const;

    bool selring_item_rotation_y(Attrib::TAttrib<float> &) const;

    bool Set_selring_item_rotation_y(const float &);

    // 0x83838708
    const float &selring_item_scale_factor() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->selring_item_scale_factor;
    }

    bool selring_item_scale_factor(float &) const;

    bool selring_item_scale_factor(Attrib::TAttrib<float> &) const;

    bool Set_selring_item_scale_factor(const float &);

    // 0x83838738
    const float &selring_item_spacing() const
    {
        const TypeOf_selring_item_spacing *value = static_cast<const TypeOf_selring_item_spacing *>(GetAttributePointer(0x1EF7765BE3BAAD4Bull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_selring_item_spacing *>(Attrib::DefaultDataArea(sizeof(TypeOf_selring_item_spacing)));
    }

    bool selring_item_spacing(float &) const;

    bool selring_item_spacing(Attrib::TAttrib<float> &) const;

    bool Set_selring_item_spacing(const float &);

    // 0x838387B0
    const unsigned int &selring_num_items_loaded() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->selring_num_items_loaded;
    }

    bool selring_num_items_loaded(unsigned int &) const;

    bool selring_num_items_loaded(Attrib::TAttrib<unsigned int> &) const;

    bool Set_selring_num_items_loaded(const unsigned int &);

    // 0x838387E0
    const unsigned int &selring_num_items_shown() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->selring_num_items_shown;
    }

    bool selring_num_items_shown(unsigned int &) const;

    bool selring_num_items_shown(Attrib::TAttrib<unsigned int> &) const;

    bool Set_selring_num_items_shown(const unsigned int &);

    // 0x83838810
    const rw::math::vpu::Vector3 &selring_selected_item_position() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->selring_selected_item_position;
    }

    bool selring_selected_item_position(rw::math::vpu::Vector3 &) const;

    bool selring_selected_item_position(Attrib::TAttrib<rw::math::vpu::Vector3> &) const;

    bool Set_selring_selected_item_position(const rw::math::vpu::Vector3 &);

    // 0x83838840
    const rw::math::vpu::Vector3 &standard_def_offset() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->standard_def_offset;
    }

    bool standard_def_offset(rw::math::vpu::Vector3 &) const;

    bool standard_def_offset(Attrib::TAttrib<rw::math::vpu::Vector3> &) const;

    bool Set_standard_def_offset(const rw::math::vpu::Vector3 &);

    // 0x83838870
    const float &standard_def_rotation_x() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->standard_def_rotation_x;
    }

    bool standard_def_rotation_x(float &) const;

    bool standard_def_rotation_x(Attrib::TAttrib<float> &) const;

    bool Set_standard_def_rotation_x(const float &);

    // 0x838388A0
    const float &standard_def_rotation_y() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->standard_def_rotation_y;
    }

    bool standard_def_rotation_y(float &) const;

    bool standard_def_rotation_y(Attrib::TAttrib<float> &) const;

    bool Set_standard_def_rotation_y(const float &);

    // 0x838388D0
    const float &standard_def_spacing() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->standard_def_spacing;
    }

    bool standard_def_spacing(float &) const;

    bool standard_def_spacing(Attrib::TAttrib<float> &) const;

    bool Set_standard_def_spacing(const float &);

private:
    static unsigned int GetLayoutSize();

    static const cac_position &ConvertFromInstance(const Attrib::Instance &);

    static cac_position &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_CAC_POSITION_H
