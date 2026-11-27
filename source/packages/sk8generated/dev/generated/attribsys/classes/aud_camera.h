// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::aud_camera: generated accessors for the "aud_camera" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_AUD_CAMERA_H
#define GENERATED_ATTRIBSYS_CLASSES_AUD_CAMERA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "sk8extern/transition/transitiontypes.h"
namespace Attrib {
namespace Gen {

/// Audio tuning of the camera: the offset of the listener from the camera (Camera_Offset); read by
/// the Sk8::Audio::SFXCTL_3DObjPos constructor.
class aud_camera : private Attrib::Instance
{
    typedef float TypeOf_Camera_Offset;

public:
    // 0x829056C8
    static unsigned __int64 ClassKey()
    {
        return 0xE021F89D327BFB0Full;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    aud_camera(unsigned __int64, unsigned int);

    aud_camera(const Attrib::RefSpec &, unsigned int);

    aud_camera(const Attrib::Instance &);

    // 0x82905678
    aud_camera(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
    }

    // 0x829056B8
    ~aud_camera()
    {
    }

    unsigned __int64 GetClass() const;

    const Attrib::Instance &GetBase() const { return *this; }

    Attrib::Instance &GetBase() { return *this; }

    void Modify(unsigned __int64, unsigned int);

    unsigned __int64 GenerateUniqueKey(const char *) const;

    // 0x82922400
    void Change(unsigned __int64 collectionKey)
    {
        Attrib::Instance::Change(Attrib::FindCollection(ClassKey(), collectionKey));
    }

    void Change(const Attrib::RefSpec &);

    // 0x829056C0
    void Change(const Attrib::Collection *collection)
    {
        Attrib::Instance::Change(collection);
    }

    void ChangeWithDefault(unsigned __int64);

    void ChangeWithDefault(const Attrib::RefSpec &);

    const aud_camera &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const aud_camera &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const aud_camera &) const;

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

    // 0x829056F0
    const float &Camera_Offset() const
    {
        const TypeOf_Camera_Offset *value = static_cast<const TypeOf_Camera_Offset *>(GetAttributePointer(0xA6F853B935E46E5Full, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Camera_Offset *>(Attrib::DefaultDataArea(sizeof(TypeOf_Camera_Offset)));
    }

    bool Camera_Offset(float &) const;

    bool Camera_Offset(Attrib::TAttrib<float> &) const;

    bool Set_Camera_Offset(const float &);

private:
    static unsigned int GetLayoutSize();

    static const aud_camera &ConvertFromInstance(const Attrib::Instance &);

    static aud_camera &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_AUD_CAMERA_H
