// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::aud_tricks: generated accessors for the "aud_tricks" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_AUD_TRICKS_H
#define GENERATED_ATTRIBSYS_CLASSES_AUD_TRICKS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"

namespace Attrib {
namespace Gen {

/// Audio tuning of trick sounds: the trick volume, whether board flips play a sound (PlayBoardFlip)
/// and, per axis, the board flip volume, minimum input and maximum value; read by
/// Sk8::Audio::SFXObj_Tricks (CheckForBoardFlips, UpdateBoardFlips).
class aud_tricks : private Attrib::Instance
{
    typedef int TypeOf_BoardFlipsVolX;
    typedef int TypeOf_BoardFlipsVolY;
    typedef int TypeOf_BoardFlipsVolZ;
    typedef float TypeOf_MaxValueX;
    typedef float TypeOf_MaxValueY;
    typedef float TypeOf_MaxValueZ;
    typedef int TypeOf_MinInputX;
    typedef int TypeOf_MinInputY;
    typedef int TypeOf_MinInputZ;
    typedef bool TypeOf_PlayBoardFlip;
    typedef int TypeOf_TrickVol;

public:
    // 0x82917C10
    static unsigned __int64 ClassKey()
    {
        return 0x3A1E85980B9A0CBFull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    aud_tricks(unsigned __int64, unsigned int);

    aud_tricks(const Attrib::RefSpec &, unsigned int);

    aud_tricks(const Attrib::Instance &);

    // 0x82917BC0
    aud_tricks(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
    }

    // 0x82917C00
    ~aud_tricks()
    {
    }

    unsigned __int64 GetClass() const;

    const Attrib::Instance &GetBase() const { return *this; }

    Attrib::Instance &GetBase() { return *this; }

    void Modify(unsigned __int64, unsigned int);

    unsigned __int64 GenerateUniqueKey(const char *) const;

    // 0x829260D8
    void Change(unsigned __int64 collectionKey)
    {
        Attrib::Instance::Change(Attrib::FindCollection(ClassKey(), collectionKey));
    }

    void Change(const Attrib::RefSpec &);

    // 0x82917C08
    void Change(const Attrib::Collection *collection)
    {
        Attrib::Instance::Change(collection);
    }

    void ChangeWithDefault(unsigned __int64);

    void ChangeWithDefault(const Attrib::RefSpec &);

    const aud_tricks &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const aud_tricks &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const aud_tricks &) const;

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

    // 0x82917C30
    const int &BoardFlipsVolX() const
    {
        const TypeOf_BoardFlipsVolX *value = static_cast<const TypeOf_BoardFlipsVolX *>(GetAttributePointer(0x13C155A181A55BA4ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_BoardFlipsVolX *>(Attrib::DefaultDataArea(sizeof(TypeOf_BoardFlipsVolX)));
    }

    bool BoardFlipsVolX(int &) const;

    bool BoardFlipsVolX(Attrib::TAttrib<int> &) const;

    bool Set_BoardFlipsVolX(const int &);

    // 0x82917C90
    const int &BoardFlipsVolY() const
    {
        const TypeOf_BoardFlipsVolY *value = static_cast<const TypeOf_BoardFlipsVolY *>(GetAttributePointer(0xD2D0EBAC43842F6Dull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_BoardFlipsVolY *>(Attrib::DefaultDataArea(sizeof(TypeOf_BoardFlipsVolY)));
    }

    bool BoardFlipsVolY(int &) const;

    bool BoardFlipsVolY(Attrib::TAttrib<int> &) const;

    bool Set_BoardFlipsVolY(const int &);

    // 0x82917CF0
    const int &BoardFlipsVolZ() const
    {
        const TypeOf_BoardFlipsVolZ *value = static_cast<const TypeOf_BoardFlipsVolZ *>(GetAttributePointer(0x99E6FF024834E4C7ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_BoardFlipsVolZ *>(Attrib::DefaultDataArea(sizeof(TypeOf_BoardFlipsVolZ)));
    }

    bool BoardFlipsVolZ(int &) const;

    bool BoardFlipsVolZ(Attrib::TAttrib<int> &) const;

    bool Set_BoardFlipsVolZ(const int &);

    // 0x82917D50
    const float &MaxValueX() const
    {
        const TypeOf_MaxValueX *value = static_cast<const TypeOf_MaxValueX *>(GetAttributePointer(0x1494BB20854C155Cull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MaxValueX *>(Attrib::DefaultDataArea(sizeof(TypeOf_MaxValueX)));
    }

    bool MaxValueX(float &) const;

    bool MaxValueX(Attrib::TAttrib<float> &) const;

    bool Set_MaxValueX(const float &);

    // 0x82917DB0
    const float &MaxValueY() const
    {
        const TypeOf_MaxValueY *value = static_cast<const TypeOf_MaxValueY *>(GetAttributePointer(0x02D39586635FB1A3ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MaxValueY *>(Attrib::DefaultDataArea(sizeof(TypeOf_MaxValueY)));
    }

    bool MaxValueY(float &) const;

    bool MaxValueY(Attrib::TAttrib<float> &) const;

    bool Set_MaxValueY(const float &);

    // 0x82917E10
    const float &MaxValueZ() const
    {
        const TypeOf_MaxValueZ *value = static_cast<const TypeOf_MaxValueZ *>(GetAttributePointer(0x8EDBACCBA6FE46ADull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MaxValueZ *>(Attrib::DefaultDataArea(sizeof(TypeOf_MaxValueZ)));
    }

    bool MaxValueZ(float &) const;

    bool MaxValueZ(Attrib::TAttrib<float> &) const;

    bool Set_MaxValueZ(const float &);

    // 0x82917E70
    const int &MinInputX() const
    {
        const TypeOf_MinInputX *value = static_cast<const TypeOf_MinInputX *>(GetAttributePointer(0x5C73CF6A0D50C8D8ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MinInputX *>(Attrib::DefaultDataArea(sizeof(TypeOf_MinInputX)));
    }

    bool MinInputX(int &) const;

    bool MinInputX(Attrib::TAttrib<int> &) const;

    bool Set_MinInputX(const int &);

    // 0x82917ED0
    const int &MinInputY() const
    {
        const TypeOf_MinInputY *value = static_cast<const TypeOf_MinInputY *>(GetAttributePointer(0xEE157886DE5D3C97ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MinInputY *>(Attrib::DefaultDataArea(sizeof(TypeOf_MinInputY)));
    }

    bool MinInputY(int &) const;

    bool MinInputY(Attrib::TAttrib<int> &) const;

    bool Set_MinInputY(const int &);

    // 0x82917F30
    const int &MinInputZ() const
    {
        const TypeOf_MinInputZ *value = static_cast<const TypeOf_MinInputZ *>(GetAttributePointer(0x9A0316625B63CD99ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MinInputZ *>(Attrib::DefaultDataArea(sizeof(TypeOf_MinInputZ)));
    }

    bool MinInputZ(int &) const;

    bool MinInputZ(Attrib::TAttrib<int> &) const;

    bool Set_MinInputZ(const int &);

    // 0x82917F90
    const bool &PlayBoardFlip() const
    {
        const TypeOf_PlayBoardFlip *value = static_cast<const TypeOf_PlayBoardFlip *>(GetAttributePointer(0x583378561673B34Eull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_PlayBoardFlip *>(Attrib::DefaultDataArea(sizeof(TypeOf_PlayBoardFlip)));
    }

    bool PlayBoardFlip(bool &) const;

    bool PlayBoardFlip(Attrib::TAttrib<bool> &) const;

    bool Set_PlayBoardFlip(const bool &);

    // 0x82917FF0
    const int &TrickVol() const
    {
        const TypeOf_TrickVol *value = static_cast<const TypeOf_TrickVol *>(GetAttributePointer(0xB565D4D763128252ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_TrickVol *>(Attrib::DefaultDataArea(sizeof(TypeOf_TrickVol)));
    }

    bool TrickVol(int &) const;

    bool TrickVol(Attrib::TAttrib<int> &) const;

    bool Set_TrickVol(const int &);

private:
    static unsigned int GetLayoutSize();

    static const aud_tricks &ConvertFromInstance(const Attrib::Instance &);

    static aud_tricks &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_AUD_TRICKS_H
