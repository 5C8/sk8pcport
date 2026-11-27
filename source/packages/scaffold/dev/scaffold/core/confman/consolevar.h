// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Console variables (tVarLabel and its typed subclasses, kept by cVarMan in sections) and the
/// static references through which code declares and reads them (cVarRef and its subclasses).

#ifndef SCAFFOLD_CORE_CONFMAN_CONSOLEVAR_H
#define SCAFFOLD_CORE_CONFMAN_CONSOLEVAR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/base/ostypes.h"
#include "rw/math/vpu/vector2.h"
#include "rw/math/vpu/vector3.h"
#include "rw/math/vpu/vector4.h"

/// The type of a console variable (tVarLabel::mType).
enum eVarType
{
    kVarTypeByte = 0,
    kVarTypeBool = 1,
    kVarTypeInt = 2,
    kVarTypeByte4 = 3,
    kVarTypeFloat = 4,
    kVarTypeRgba = 5,
    kVarTypeEnum = 6,
    kVarTypeVector2 = 7,
    kVarTypeVector3 = 8,
    kVarTypeVector4 = 9,
    kVarTypeCallback = 10,
    kVarTypeNum = 11,
};

/// One named value of an enum console variable (tVarEnum::mEnumTags is an array of them).
struct tCFMEnumTag
{
    const char *Text;
    int Value;
};

/// A console variable, the part common to all types: its type, name (label) and title, the next
/// variable of its section (cVarSection keeps them sorted by title) and the function called when
/// its value is changed.
struct tVarLabel
{
    eVarType mType;
    char mLabel[64];
    char mTitle[126];
    tVarLabel *mNext;
    void (*mUpdateFn)();

    tVarLabel(eVarType type, const char *label, const char *title, void (*update)());
};

/// A bool console variable: default and current value.
struct tVarBool : public tVarLabel
{
    bool mDefault;
    bool mValue;

    tVarBool(const char *label, const char *title, bool defv, void (*update)());
};

/// A byte console variable: default and current value.
struct tVarByte : public tVarLabel
{
    unsigned char mDefault;
    unsigned char mValue;

    tVarByte(const char *label, const char *title, unsigned char defv, void (*update)());
};

/// A 4-byte (unsigned int) console variable: default and current value.
struct tVarByte4 : public tVarLabel
{
    unsigned int mDefault;
    unsigned int mValue;

    tVarByte4(const char *label, const char *title, unsigned int defv, void (*update)());
};

/// A callback console variable: the function it holds.
struct tVarCallback : public tVarLabel
{
    void (*mValue)(void *);

    tVarCallback(const char *label, const char *title, void (*callback)(void *), void (*update)());
};

/// An enumeration console variable: default and current value, and the enumerators (name and value)
/// that ParseEnumTags reads from the values string.
struct tVarEnum : public tVarLabel
{
    int mDefault;
    int mValue;
private:
    int mNumEnumTags;
    tCFMEnumTag *mEnumTags;
    char *mIdentSpace;

public:
    tVarEnum(const char *label, const char *title, int defv, const char *values, void (*update)());

    ~tVarEnum();

    void ParseEnumTags(const char *values);

    bool HasEnumTags();

    // 0x830A2AB0
    int GetNumEnumTags()
    {
        return mNumEnumTags;
    }

    // 0x830A2AC0
    const tCFMEnumTag *GetEnumTags()
    {
        return mEnumTags;
    }
};

/// A float console variable: default value, limits and current value.
struct tVarFloat : public tVarLabel
{
    float mDefault;
    float mMinValue;
    float mMaxValue;
    float mValue;

    tVarFloat(const char *label, const char *title, float defv, float minv, float maxv, void (*update)());
};

/// An int console variable: default value, limits and current value.
struct tVarInt : public tVarLabel
{
    int mDefault;
    int mMinValue;
    int mMaxValue;
    int mValue;

    tVarInt(const char *label, const char *title, int defv, int minv, int maxv, void (*update)());
};

/// A colour console variable: default and current value.
struct tVarRgba : public tVarLabel
{
    rw::RGBA mDefault;
    rw::RGBA mValue;

    tVarRgba(const char *label, const char *title, const rw::RGBA &defv, void (*update)());
};

/// A 2D vector console variable: default value, limits and current value.
struct tVarVector2 : public tVarLabel
{
    rw::math::vpu::Vector2 mDefault;
    rw::math::vpu::Vector2 mMinValue;
    rw::math::vpu::Vector2 mMaxValue;
    rw::math::vpu::Vector2 mValue;

    tVarVector2(const char *label, const char *title, const rw::math::vpu::Vector2 &defv, const rw::math::vpu::Vector2 &minv, const rw::math::vpu::Vector2 &maxv, void (*update)());
};

/// A 3D vector console variable: default value, limits and current value.
struct tVarVector3 : public tVarLabel
{
    rw::math::vpu::Vector3 mDefault;
    rw::math::vpu::Vector3 mMinValue;
    rw::math::vpu::Vector3 mMaxValue;
    rw::math::vpu::Vector3 mValue;

    tVarVector3(const char *label, const char *title, const rw::math::vpu::Vector3 &defv, const rw::math::vpu::Vector3 &minv, const rw::math::vpu::Vector3 &maxv, void (*update)());
};

/// A 4D vector console variable: default value, limits and current value.
struct tVarVector4 : public tVarLabel
{
    rw::math::vpu::Vector4 mDefault;
    rw::math::vpu::Vector4 mMinValue;
    rw::math::vpu::Vector4 mMaxValue;
    rw::math::vpu::Vector4 mValue;

    tVarVector4(const char *label, const char *title, const rw::math::vpu::Vector4 &defv, const rw::math::vpu::Vector4 &minv, const rw::math::vpu::Vector4 &maxv, void (*update)());
};

/// A reference to a console variable, declared statically by the code that uses the variable: it
/// names the section, label, title and default value, puts itself on sReferenceList when
/// constructed, and cVarMan::Init links it to the variable (Link), creating the variable when it
/// does not exist yet. The subclasses add the typed default and the typed target variable.
class cVarRef
{
    friend class cVarMan;   // cVarMan::Init walks sReferenceList and calls Link

protected:
    eVarType mConVarType;
    const char *mSection;
    const char *mLabel;
    const char *mTitle;
    cVarRef *mNext;
    void (*mUpdateFn)();
private:
    static cVarRef *sReferenceList;

public:
    cVarRef(eVarType type, const char *section, const char *label, const char *title, void (*update)());

    virtual ~cVarRef();

    virtual void ExecUpdate();

    virtual tVarLabel *GetTarget() = 0;

private:
    void Link();
};

/// A reference to a bool console variable.
class cVarBoolRef : public cVarRef
{
    friend class cVarRef;   // cVarRef::Link calls Link

    bool mDefault;
    tVarBool *mTarget;

public:
    cVarBoolRef(const char *section, const char *label, const char *title, bool defv, void (*update)());

    // 0x827A7310
    virtual ~cVarBoolRef()
    {
    }

    // 0x827F1808
    operator bool()
    {
        return mTarget->mValue;
    }

    void Set(bool value);

    // 0x827A7328
    virtual tVarLabel *GetTarget()
    {
        return mTarget;
    }

private:
    void Link();
};

/// A reference to a 4-byte (unsigned int) console variable.
class cVarByte4Ref : public cVarRef
{
    friend class cVarRef;   // cVarRef::Link calls Link

    unsigned int mDefault;
    tVarByte4 *mTarget;

public:
    cVarByte4Ref(const char *section, const char *label, const char *title, unsigned int defv, void (*update)());

    // 0x8374CCB0
    virtual ~cVarByte4Ref()
    {
    }

    operator unsigned int();

    void Set(unsigned int value);

    // 0x8374CCA8
    virtual tVarLabel *GetTarget()
    {
        return mTarget;
    }

private:
    void Link();
};

/// A reference to a byte console variable.
class cVarByteRef : public cVarRef
{
    friend class cVarRef;   // cVarRef::Link calls Link

    unsigned char mDefault;
    tVarByte *mTarget;

public:
    cVarByteRef(const char *section, const char *label, const char *title, unsigned char defv, void (*update)());

    // 0x8374CB10
    virtual ~cVarByteRef()
    {
    }

    operator unsigned char();

    void Set(unsigned char value);

    // 0x8374CB08
    virtual tVarLabel *GetTarget()
    {
        return mTarget;
    }

private:
    void Link();
};

/// A reference to a callback console variable.
class cVarCallbackRef : public cVarRef
{
    friend class cVarRef;   // cVarRef::Link calls Link

    void (*mCallbackFn)(void *);
    tVarCallback *mTarget;

public:
    cVarCallbackRef(const char *section, const char *label, const char *title, void (*callback)(void *), void (*update)());

    // 0x82842770
    virtual ~cVarCallbackRef()
    {
    }

    void Set(void (*value)(void *));

    // 0x82842788
    virtual tVarLabel *GetTarget()
    {
        return mTarget;
    }

private:
    void Link();
};

/// A reference to an enumeration console variable.
class cVarEnumRef : public cVarRef
{
    friend class cVarRef;   // cVarRef::Link calls Link

    int mDefault;
    const char *mValues;
    tVarEnum *mTarget;

public:
    cVarEnumRef(const char *section, const char *label, const char *title, int defv, const char *values, void (*update)());

    // 0x827F1978
    virtual ~cVarEnumRef()
    {
    }

    // 0x82842760
    operator int()
    {
        return mTarget->mValue;
    }

    void Set(int value);

    // 0x827F1990
    virtual tVarLabel *GetTarget()
    {
        return mTarget;
    }

private:
    void Link();
};

/// A reference to a float console variable.
class cVarFloatRef : public cVarRef
{
    friend class cVarRef;   // cVarRef::Link calls Link

    float mDefault;
    float mMinValue;
    float mMaxValue;
    tVarFloat *mTarget;

public:
    cVarFloatRef(const char *section, const char *label, const char *title, float defv, float minv, float maxv, void (*update)());

    // 0x827F18C8
    virtual ~cVarFloatRef()
    {
    }

    // 0x827F18E0
    operator float()
    {
        return mTarget->mValue;
    }

    void Set(float value);

    // 0x827F18F0
    virtual tVarLabel *GetTarget()
    {
        return mTarget;
    }

private:
    void Link();
};

/// A reference to an int console variable.
class cVarIntRef : public cVarRef
{
    friend class cVarRef;   // cVarRef::Link calls Link

    int mDefault;
    int mMinValue;
    int mMaxValue;
    tVarInt *mTarget;

public:
    cVarIntRef(const char *section, const char *label, const char *title, int defv, int minv, int maxv, void (*update)());

    // 0x827F1818
    virtual ~cVarIntRef()
    {
    }

    // 0x827F1830
    operator int()
    {
        return mTarget->mValue;
    }

    void Set(int value);

    // 0x827F1840
    virtual tVarLabel *GetTarget()
    {
        return mTarget;
    }

private:
    void Link();
};

/// A reference to a colour console variable.
class cVarRgbaRef : public cVarRef
{
    friend class cVarRef;   // cVarRef::Link calls Link

    rw::RGBA mDefault;
    tVarRgba *mTarget;

public:
    cVarRgbaRef(const char *section, const char *label, const char *title, const rw::RGBA &defv, void (*update)());

    // 0x8374CE80
    virtual ~cVarRgbaRef()
    {
    }

    operator rw::RGBA();

    void Set(const rw::RGBA &value);

    // 0x8374CE78
    virtual tVarLabel *GetTarget()
    {
        return mTarget;
    }

private:
    void Link();
};

/// A reference to a 2D vector console variable.
class cVarVector2Ref : public cVarRef
{
    friend class cVarRef;   // cVarRef::Link calls Link

    rw::math::vpu::Vector2 mDefault;
    rw::math::vpu::Vector2 mMinValue;
    rw::math::vpu::Vector2 mMaxValue;
    tVarVector2 *mTarget;

public:
    cVarVector2Ref(const char *section, const char *label, const char *title, const rw::math::vpu::Vector2 &defv, const rw::math::vpu::Vector2 &minv, const rw::math::vpu::Vector2 &maxv, void (*update)());

    // 0x82A7C478
    virtual ~cVarVector2Ref()
    {
    }

    // 0x82A7C490
    operator rw::math::vpu::Vector2()
    {
        return mTarget->mValue;
    }

    void Set(const rw::math::vpu::Vector2 &value);

    // 0x82A7C4B0
    virtual tVarLabel *GetTarget()
    {
        return mTarget;
    }

private:
    void Link();
};

/// A reference to a 3D vector console variable.
class cVarVector3Ref : public cVarRef
{
    friend class cVarRef;   // cVarRef::Link calls Link

    rw::math::vpu::Vector3 mDefault;
    rw::math::vpu::Vector3 mMinValue;
    rw::math::vpu::Vector3 mMaxValue;
    tVarVector3 *mTarget;

public:
    cVarVector3Ref(const char *section, const char *label, const char *title, const rw::math::vpu::Vector3 &defv, const rw::math::vpu::Vector3 &minv, const rw::math::vpu::Vector3 &maxv, void (*update)());

    // 0x8374D0D0
    virtual ~cVarVector3Ref()
    {
    }

    operator rw::math::vpu::Vector3();

    void Set(const rw::math::vpu::Vector3 &value);

    // 0x8374D0C8
    virtual tVarLabel *GetTarget()
    {
        return mTarget;
    }

private:
    void Link();
};

/// A reference to a 4D vector console variable.
class cVarVector4Ref : public cVarRef
{
    friend class cVarRef;   // cVarRef::Link calls Link

    rw::math::vpu::Vector4 mDefault;
    rw::math::vpu::Vector4 mMinValue;
    rw::math::vpu::Vector4 mMaxValue;
    tVarVector4 *mTarget;

public:
    cVarVector4Ref(const char *section, const char *label, const char *title, const rw::math::vpu::Vector4 &defv, const rw::math::vpu::Vector4 &minv, const rw::math::vpu::Vector4 &maxv, void (*update)());

    // 0x8374D1F0
    virtual ~cVarVector4Ref()
    {
    }

    operator rw::math::vpu::Vector4();

    void Set(const rw::math::vpu::Vector4 &value);

    // 0x8374D1E8
    virtual tVarLabel *GetTarget()
    {
        return mTarget;
    }

private:
    void Link();
};

// Character tests and scanners with which tVarEnum::ParseEnumTags reads an enumeration's values
// string (consolevar.cpp).
bool isSpace(char c);

bool isDigit(char c);

void skipWhite(const char *&p);

void skipIdent(const char *&p);

void skipInt(const char *&p);

#endif // SCAFFOLD_CORE_CONFMAN_CONSOLEVAR_H
