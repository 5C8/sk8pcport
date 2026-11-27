// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::aud_wheelslide: generated accessors for the "aud_wheelslide" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_AUD_WHEELSLIDE_H
#define GENERATED_ATTRIBSYS_CLASSES_AUD_WHEELSLIDE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"

namespace Attrib {
namespace Gen {

/// Audio tuning of wheel slides (power slide skids): enter and exit volumes, the wheel slide speed
/// threshold and maximum speed, and debug test surface and wheels; created by
/// Sk8::GlobalAttributeCollection (aud_wheelslide_default), read by Sk8::Audio::SFXObj_SkateBoard
/// (CheckForSkids, UpdateSkids).
class aud_wheelslide : private Attrib::Instance
{
    typedef int TypeOf_Debug_PowerslideTestSurface;
    typedef int TypeOf_Debug_PowerslideTestWheels;
    typedef int TypeOf_EnterVolume;
    typedef int TypeOf_ExitVolume;
    typedef float TypeOf_WheelSlideMaxSpeed;
    typedef float TypeOf_WheelSlideSpeedThreshold;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        float WheelSlideSpeedThreshold;
        float WheelSlideMaxSpeed;
    };

    // 0x830A23A8
    static unsigned __int64 ClassKey()
    {
        return 0x1AB551DB935546C9ull;
    }

    static void *operator new(unsigned int, void *);

    // 0x830ABC98
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::aud_wheelslide");
    }

    static void operator delete(void *, void *);

    // 0x830ABD10
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::aud_wheelslide");
    }

    // 0x830ABD90
    aud_wheelslide(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    aud_wheelslide(const Attrib::RefSpec &, unsigned int);

    aud_wheelslide(const Attrib::Instance &);

    aud_wheelslide(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x830A23A0
    ~aud_wheelslide()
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

    const aud_wheelslide &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const aud_wheelslide &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const aud_wheelslide &) const;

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

    // 0x82918050
    const int &Debug_PowerslideTestSurface() const
    {
        const TypeOf_Debug_PowerslideTestSurface *value = static_cast<const TypeOf_Debug_PowerslideTestSurface *>(GetAttributePointer(0x70168C561A47F5F2ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Debug_PowerslideTestSurface *>(Attrib::DefaultDataArea(sizeof(TypeOf_Debug_PowerslideTestSurface)));
    }

    bool Debug_PowerslideTestSurface(int &) const;

    bool Debug_PowerslideTestSurface(Attrib::TAttrib<int> &) const;

    bool Set_Debug_PowerslideTestSurface(const int &);

    // 0x829180B0
    const int &Debug_PowerslideTestWheels() const
    {
        const TypeOf_Debug_PowerslideTestWheels *value = static_cast<const TypeOf_Debug_PowerslideTestWheels *>(GetAttributePointer(0x8FAEF7A3DDF38313ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Debug_PowerslideTestWheels *>(Attrib::DefaultDataArea(sizeof(TypeOf_Debug_PowerslideTestWheels)));
    }

    bool Debug_PowerslideTestWheels(int &) const;

    bool Debug_PowerslideTestWheels(Attrib::TAttrib<int> &) const;

    bool Set_Debug_PowerslideTestWheels(const int &);

    // 0x82918110
    const int &EnterVolume() const
    {
        const TypeOf_EnterVolume *value = static_cast<const TypeOf_EnterVolume *>(GetAttributePointer(0xFB10048CCDD6ADFAull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_EnterVolume *>(Attrib::DefaultDataArea(sizeof(TypeOf_EnterVolume)));
    }

    bool EnterVolume(int &) const;

    bool EnterVolume(Attrib::TAttrib<int> &) const;

    bool Set_EnterVolume(const int &);

    // 0x82918170
    const int &ExitVolume() const
    {
        const TypeOf_ExitVolume *value = static_cast<const TypeOf_ExitVolume *>(GetAttributePointer(0x8CE42E5A9388A4C8ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_ExitVolume *>(Attrib::DefaultDataArea(sizeof(TypeOf_ExitVolume)));
    }

    bool ExitVolume(int &) const;

    bool ExitVolume(Attrib::TAttrib<int> &) const;

    bool Set_ExitVolume(const int &);

    // 0x82D59BD8
    const float &WheelSlideMaxSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->WheelSlideMaxSpeed;
    }

    bool WheelSlideMaxSpeed(float &) const;

    bool WheelSlideMaxSpeed(Attrib::TAttrib<float> &) const;

    bool Set_WheelSlideMaxSpeed(const float &);

    // 0x82D59BE8
    const float &WheelSlideSpeedThreshold() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->WheelSlideSpeedThreshold;
    }

    bool WheelSlideSpeedThreshold(float &) const;

    bool WheelSlideSpeedThreshold(Attrib::TAttrib<float> &) const;

    bool Set_WheelSlideSpeedThreshold(const float &);

private:
    static unsigned int GetLayoutSize();

    static const aud_wheelslide &ConvertFromInstance(const Attrib::Instance &);

    static aud_wheelslide &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_AUD_WHEELSLIDE_H
