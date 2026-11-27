// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::visualtreatments_funmeter: generated accessors for the "visualtreatments_funmeter" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_VISUALTREATMENTS_FUNMETER_H
#define GENERATED_ATTRIBSYS_CLASSES_VISUALTREATMENTS_FUNMETER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "util/pointgraph.h"

namespace Attrib {
namespace Gen {

/// Tuning of the fun meter the visual treatments follow: speed and input to fun graphs, the
/// multiplier to fun graph, the number of fun levels and the smoothing and rise and fall times;
/// held by Sk8::VisualDirector::VDWriter (mFunMeterAttribs, built by its constructor, read by
/// CalcFunMeter).
class visualtreatments_funmeter : private Attrib::Instance
{
    typedef float TypeOf_InputAndSpeed_Smoothness;
    typedef float TypeOf_Multiplier_Smoothness;
    typedef Sk8::PointNegGraphData4 TypeOf_multiplier_to_fun;
    typedef float TypeOf_Num_Levels_Of_Fun;
    typedef float TypeOf_Seconds_For_Input_To_Go_Down;
    typedef float TypeOf_Seconds_For_Input_To_Go_Up;
    typedef Sk8::PointNegGraphData16 TypeOf_speed_and_input_to_max_fun;
    typedef Sk8::PointNegGraphData8 TypeOf_speed_to_fun;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        Sk8::PointNegGraphData8 speed_to_fun;
        float Seconds_For_Input_To_Go_Down;
        float Num_Levels_Of_Fun;
        float InputAndSpeed_Smoothness;
        float Multiplier_Smoothness;
        float Seconds_For_Input_To_Go_Up;
    };

    // 0x82E84050
    static unsigned __int64 ClassKey()
    {
        return 0x733F1FE94323D441ull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x82E85410
    visualtreatments_funmeter(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    visualtreatments_funmeter(const Attrib::RefSpec &, unsigned int);

    visualtreatments_funmeter(const Attrib::Instance &);

    visualtreatments_funmeter(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x82E84048
    ~visualtreatments_funmeter()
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

    const visualtreatments_funmeter &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const visualtreatments_funmeter &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const visualtreatments_funmeter &) const;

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

    // 0x82E854B0
    const float &InputAndSpeed_Smoothness() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->InputAndSpeed_Smoothness;
    }

    bool InputAndSpeed_Smoothness(float &) const;

    bool InputAndSpeed_Smoothness(Attrib::TAttrib<float> &) const;

    bool Set_InputAndSpeed_Smoothness(const float &);

    // 0x82E854C0
    const float &Multiplier_Smoothness() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Multiplier_Smoothness;
    }

    bool Multiplier_Smoothness(float &) const;

    bool Multiplier_Smoothness(Attrib::TAttrib<float> &) const;

    bool Set_Multiplier_Smoothness(const float &);

    // 0x82E84070
    const Sk8::PointNegGraphData4 &multiplier_to_fun() const
    {
        const TypeOf_multiplier_to_fun *value = static_cast<const TypeOf_multiplier_to_fun *>(GetAttributePointer(0xEDCCDA2401EC907Cull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_multiplier_to_fun *>(Attrib::DefaultDataArea(sizeof(TypeOf_multiplier_to_fun)));
    }

    bool multiplier_to_fun(Sk8::PointNegGraphData4 &) const;

    bool multiplier_to_fun(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_multiplier_to_fun(const Sk8::PointNegGraphData4 &);

    // 0x82E854D0
    const float &Num_Levels_Of_Fun() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Num_Levels_Of_Fun;
    }

    bool Num_Levels_Of_Fun(float &) const;

    bool Num_Levels_Of_Fun(Attrib::TAttrib<float> &) const;

    bool Set_Num_Levels_Of_Fun(const float &);

    // 0x82E854E0
    const float &Seconds_For_Input_To_Go_Down() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Seconds_For_Input_To_Go_Down;
    }

    bool Seconds_For_Input_To_Go_Down(float &) const;

    bool Seconds_For_Input_To_Go_Down(Attrib::TAttrib<float> &) const;

    bool Set_Seconds_For_Input_To_Go_Down(const float &);

    // 0x82E854F0
    const float &Seconds_For_Input_To_Go_Up() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Seconds_For_Input_To_Go_Up;
    }

    bool Seconds_For_Input_To_Go_Up(float &) const;

    bool Seconds_For_Input_To_Go_Up(Attrib::TAttrib<float> &) const;

    bool Set_Seconds_For_Input_To_Go_Up(const float &);

    // 0x82E840D0
    const Sk8::PointNegGraphData16 &speed_and_input_to_max_fun() const
    {
        const TypeOf_speed_and_input_to_max_fun *value = static_cast<const TypeOf_speed_and_input_to_max_fun *>(GetAttributePointer(0x29D1BFA11A3F8F1Cull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_speed_and_input_to_max_fun *>(Attrib::DefaultDataArea(sizeof(TypeOf_speed_and_input_to_max_fun)));
    }

    bool speed_and_input_to_max_fun(Sk8::PointNegGraphData16 &) const;

    bool speed_and_input_to_max_fun(Attrib::TAttrib<Sk8::PointNegGraphData16> &) const;

    bool Set_speed_and_input_to_max_fun(const Sk8::PointNegGraphData16 &);

    // 0x82E85500
    const Sk8::PointNegGraphData8 &speed_to_fun() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->speed_to_fun;
    }

    bool speed_to_fun(Sk8::PointNegGraphData8 &) const;

    bool speed_to_fun(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_speed_to_fun(const Sk8::PointNegGraphData8 &);

private:
    static unsigned int GetLayoutSize();

    static const visualtreatments_funmeter &ConvertFromInstance(const Attrib::Instance &);

    static visualtreatments_funmeter &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_VISUALTREATMENTS_FUNMETER_H
